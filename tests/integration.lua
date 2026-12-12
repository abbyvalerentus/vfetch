-- SPDX-License-Identifier: Unlicense

local H = dofile("tests/harness.lua")
local equal, has, lacks, concat = H.equal, H.contains, H.absent, H.concat
local cli, units, ffmpeg_binary = table.unpack(arg, 1, 3)
local function absolute(path)
  local joined = path:sub(1, 1) == "/" and path or process.cwd() .. "/" .. path
  local parts = {}
  for component in joined:gmatch("[^/]+") do
    if component == ".." then
      table.remove(parts)
    elseif component ~= "." then
      parts[#parts + 1] = component
    end
  end
  return "/" .. table.concat(parts, "/")
end
cli, units = absolute(cli), absolute(units)
local media = process.mkdtemp(assert(cli:match("^(.*)/[^/]+$")))
local fixture_path = function(name) return media .. "/" .. name end
local tests = {}
local case, env
local common = {"--size", "6x4", "--cell-size", "4x6", "--no-text", "--threads", "2"}
local base_env = {
  TERM = "xterm-kitty", COLORTERM = "truecolor", LC_ALL = "C.UTF-8", NO_COLOR = "",
  ASAN_OPTIONS = "detect_leaks=1:halt_on_error=1", UBSAN_OPTIONS = "halt_on_error=1"
}
local protocols = {kitty = "\27_G", iterm2 = "\27]1337;File=", sixels = "\27P", symbols = "\27["}
local codecs = {
  ["av.mpg"] = {"-c:v", "mpeg1video", "-c:a", "mp2"},
  ["av.mp4"] = {"-c:v", "mpeg4", "-c:a", "aac"},
  ["av.mkv"] = {"-c:v", "ffv1", "-c:a", "pcm_s16le"},
  ["av.webm"] = {"-c:v", "libvpx-vp9", "-c:a", "libopus"},
}

local function invoke(options, status)
  return H.check_output(H.run(case, concat(cli, options), env), status)
end

local function ffmpeg(options, input)
  local prefix = {ffmpeg_binary, "-nostdin", "-hide_banner", "-loglevel", "error", "-threads", "1"}
  H.check_output(H.run(media, concat(prefix, options), base_env, input, 30))
end

local function encode_rgba(name, width, height, fps, frames)
  ffmpeg({"-f", "rawvideo", "-pixel_format", "rgba", "-video_size", width .. "x" .. height,
          "-framerate", tostring(fps), "-i", "pipe:0", "-c:v", "png", "-pix_fmt", "rgba",
          fixture_path(name)}, frames)
end

local function make_fixtures()
  for name, encoding in pairs(codecs) do
    ffmpeg(concat({"-f", "lavfi", "-i", "testsrc2=size=64x48:rate=25:duration=0.6",
                   "-f", "lavfi", "-i", "sine=frequency=440:sample_rate=48000:duration=0.6",
                   "-shortest"}, encoding, fixture_path(name)))
  end
  local rgba = string.char
  local key = (rgba(0, 255, 0, 255):rep(32) .. rgba(255, 0, 0, 255):rep(32)):rep(48)
  local alpha = (rgba(40, 150, 230, 127):rep(32) .. rgba(255, 0, 0, 255):rep(32)):rep(48)
  local border = rgba(0, 0, 0, 255):rep(64 * 8)
  local bars = border .. rgba(200, 50, 100, 255):rep(64 * 32) .. border
  for name, frame in pairs({key = key, alpha = alpha, bars = bars}) do
    encode_rgba(name .. ".mkv", 64, 48, 25, frame:rep(6))
  end
  local timeline = {}
  for _, color in ipairs({{255, 0, 0, 255}, {0, 255, 0, 255}, {0, 0, 255, 255}, {255, 255, 0, 255}}) do
    timeline[#timeline + 1] = rgba(table.unpack(color)):rep(32 * 18 * 15)
  end
  encode_rgba("timeline.mkv", 32, 18, 5, table.concat(timeline))
  local pcm = {}
  for _, value in ipairs({4096, 8192, 12288, 16384}) do
    pcm[#pcm + 1] = string.pack("<i2i2", value, value):rep(48000 * 3)
  end
  local samples = table.concat(pcm)
  local header = string.pack("<c4I4c8I4I2I2I4I4I2I2c4I4",
    "RIFF", 36 + #samples, "WAVEfmt ", 16, 1, 2, 48000, 192000, 4, 16, "data", #samples)
  H.write(fixture_path("timeline.wav"), header .. samples)
  H.write(fixture_path("broken.mkv"), H.read(fixture_path("key.mkv")):sub(1, 16))
end

local alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"
local decode_value = {}
for index = 1, #alphabet do
  decode_value[alphabet:sub(index, index)] = index - 1
end

local function decode64(data)
  assert(#data % 4 == 0, "invalid base64 length")
  local output = {}
  for start = 1, #data, 4 do
    local first, second, third, fourth = data:match("^(.)(.)(.)(.)", start)
    local a, b = assert(decode_value[first]), assert(decode_value[second])
    local c = third == "=" and 0 or assert(decode_value[third])
    local d = fourth == "=" and 0 or assert(decode_value[fourth])
    assert((third ~= "=" and fourth ~= "=") or start + 3 == #data,
           "unexpected base64 padding")
    output[#output + 1] = string.char((a << 2) | (b >> 4))
    if third ~= "=" then output[#output + 1] = string.char(((b & 15) << 4) | (c >> 2)) end
    if fourth ~= "=" then output[#output + 1] = string.char(((c & 3) << 6) | d) end
  end
  return table.concat(output)
end

local function kitty_messages(output)
  local packets = {}
  for message in output:gmatch("\27_G([^\27]*)\27\\") do packets[#packets + 1] = message end
  return packets
end

local function kitty_image(output)
  local parts, header = {}, {}
  for index, message in ipairs(kitty_messages(output)) do
    local separator = message:find(";", 1, true) or (#message + 1)
    if index == 1 then
      for key, value in message:sub(1, separator - 1):gmatch("([^,=]+)=([^,]+)") do
        header[key] = value
      end
    end
    parts[#parts + 1] = message:sub(separator + 1)
  end
  equal(header.f, "32")
  local image = {width = assert(tonumber(header.s)), height = assert(tonumber(header.v)),
                 pixels = decode64(table.concat(parts))}
  equal(#image.pixels, image.width * image.height * 4)
  return image
end

local function pixel(image, x, y)
  local offset = (y * image.width + x) * 4 + 1
  return {string.byte(image.pixels, offset, offset + 3)}
end

local function expect_pixel(image, x, y, expected)
  local actual = pixel(image, x, y)
  equal(actual[4], expected[4])
  for channel = 1, 3 do
    assert(math.abs(actual[channel] - expected[channel]) <= 2,
           ("pixel (%d,%d) channel %d expected %d, got %d"):format(
             x, y, channel, expected[channel], actual[channel]))
  end
end

local function preview(name, flags, mode, crop)
  return invoke(concat({"--file", fixture_path(name)}, common,
    {"--crop", crop or "64:48:0:0", "--preview-crop", "0.08", "--format", mode or "kitty"},
    flags or {})).stdout
end

local function only_file(root, name)
  local files = H.walk(root, name)
  equal(#files, 1, name)
  return files[1]
end

local function read_cache(directory)
  local metadata = only_file(directory, "frames.meta")
  local parent = metadata:match("^(.*)/[^/]+$")
  assert(process.stat(parent .. "/_SUCCESS", true))
  return {H.read(metadata), H.read(parent .. "/frames.dat")}
end

local function cached_zero(stderr)
  assert(stderr:match("cache=hit total=[%d.]+ decode=0%.000000 render=0%.000000 write=0%.000000"),
         stderr)
end

function tests.library_units()
  H.check_output(H.run(case, {units}, H.copy_env(env, {TEST_MEDIA_DIR = media}), nil, 30))
end

function tests.help_and_cli_errors()
  local help = invoke({"--unknown", "--help"}).stdout
  for _, label in ipairs({"Commands", "vfetch play", "vfetch frame", "vfetch cache", "vfetch crop"}) do
    has(help, label)
  end
  lacks(help, "--playback-speed")
  equal(invoke({"-h"}).stdout, help)
  local all = invoke({"--help-all"}).stdout
  for _, label in ipairs({"Legacy action flags", "Cache generation", "Playback only",
                          "--playback-speed", "--decode-threads", "--timings", "--rebuild-cache"}) do
    has(all, label)
  end
  has(invoke({"play"}, 64).stderr, "Filename required")
  has(invoke({"--unknown"}, 64).stderr, "Unrecognized option")
  for _, name in ipairs({"missing.mkv", "broken.mkv", "https://127.0.0.1:9/video.mkv"}) do
    local path = name:match("^https:") and name or fixture_path(name)
    local result = invoke(concat({"--file", path}, common), 65)
    has(result.stderr, "ERROR:")
    has(result.stderr, name:match("^https:") and "127.0.0.1:9/video.mkv" or path)
  end
end

function tests.command_help_and_applicability()
  local help = invoke({"help", "crop", "detect"}).stdout
  equal(invoke({"crop", "detect", "--help"}).stdout, help)
  has(help, "--decode-threads")
  lacks(help, "--size")
  local cache = invoke({"cache", "--help"}).stdout
  has(cache, "--timings")
  lacks(cache, "--audio")
  local cases = {
    {{"ply", "clip.mkv"}, "Did you mean 'play'?"},
    {{"help", "other"}, "Unknown help topic 'other'"},
    {{"crop"}, "'vfetch crop detect' or 'vfetch crop preview'"},
    {{"crop", "preview", "clip.mkv"}, "crop preview requires --crop"},
    {{"frame", "clip.mkv", "--duraton", "1"}, "Did you mean '--duration'?"},
    {{"frame", "clip.mkv", "--size", "--debug"}, "--size requires"},
    {{"frame", "clip.mkv", "--symbols", "block", "--format", "kitty"}, "--symbols requires --format symbols"},
    {{"frame", "clip.mkv", "--symbols", "block", "--format", "sixels"}, "current format is sixels"},
    {{"cache", "clip.mkv", "--loop"}, "Use it with 'vfetch play'"},
    {{"play", "clip.mkv", "--at", "1"}, "Use it with 'vfetch frame'"},
    {{"play", "clip.mkv", "--file", "other.mkv"}, "already specified"},
    {{"frame", "clip.mkv", "other.mkv"}, "takes one video"},
  }
  for _, entry in ipairs(cases) do
    local result = invoke(entry[1], 64)
    equal(result.stdout, "")
    has(result.stderr, entry[2])
  end
  has(invoke({"frame", "--", "--help"}, 65).stderr, "--help")
end

function tests.command_output_matches_legacy()
  local source = fixture_path("bars.mkv")
  local render = {"--size", "6x4", "--cell-size", "4x6", "--format", "kitty"}
  equal(invoke(concat({"frame", source}, render, {"--at", "0.08"})).stdout,
        invoke(concat({"--file", source}, render, {"--frame-at", "0.08"})).stdout)
  equal(invoke(concat({"frame", "--file", source}, render)).stdout,
        invoke(concat({"--file", source}, render, {"--frame-at", "0"})).stdout)
  local crop = invoke({"crop", "detect", source}).stdout
  equal(crop, invoke({"--file", source, "--detect-crop"}).stdout)
  local options = {}
  for token in crop:gmatch("%S+") do options[#options + 1] = token end
  equal(invoke(concat({"crop", "preview", source}, render, options)).stdout,
        invoke(concat({"--file", source}, render, options, "--preview-crop")).stdout)
  local cached = invoke(concat({"cache", source}, render, "--timings"))
  equal(cached.stdout, "")
  has(cached.stderr, "cache=miss ")
  local played = invoke(concat({"play", source}, render,
    {"--timings", "--no-text", "--playback-speed", "100"}))
  cached_zero(played.stderr)
  has(played.stdout, protocols.kitty)
end

function tests.failure_diagnostics_identify_cause_and_input()
  local missing, broken, video = fixture_path("missing-video.mkv"), fixture_path("broken.mkv"),
                                  fixture_path("key.mkv")
  local cases = {{missing, "System error", {}}, {broken, "FFmpeg error", {}},
                 {video, "audio stream", {"--audio-file", video}}}
  for _, entry in ipairs(cases) do
    local result = invoke(concat("--file", entry[1], common, entry[3]), 65)
    has(result.stderr, entry[1])
    has(result.stderr, entry[2])
  end
  env.XDG_CACHE_HOME = case .. "/not-a-directory"
  H.write(env.XDG_CACHE_HOME, "")
  local result = invoke(concat("--file", video, common, "--cache-only"), 74)
  has(result.stderr, env.XDG_CACHE_HOME .. "/vfetch")
  has(result.stderr, "System error")
end

function tests.failure_diagnostics_include_option_requirements()
  local video = fixture_path("key.mkv")
  local grain = invoke({"--file", video, "--dither-grain", "3x4"}, 64).stderr
  has(grain, "--dither-grain '3x4'")
  has(grain, "1, 2, 4, or 8")
  local crop = invoke(concat("--file", video, common, {"--crop", "65:48:0:0"}), 64).stderr
  has(crop, "--crop 65:48:0:0")
  has(crop, "64x48 source frame")
  has(invoke({"play", video, "--fetch-tool", "external"}, 64).stderr,
      "System information is built in")
end

function tests.detect_crop_and_preview_geometry()
  equal(invoke(concat("--file", fixture_path("bars.mkv"), common, "--detect-crop")).stdout,
        "--crop 64:32:0:8\n")
  local image = kitty_image(preview("bars.mkv", nil, nil, "64:32:0:8"))
  equal({image.width, image.height}, {24, 24})
  has(invoke(concat("--file", fixture_path("key.mkv"), common,
                    {"--crop", "2:2:63:47", "--preview-crop"}), 64).stderr:lower(), "crop")
end

function tests.decoded_pixels()
  local red, green = {255, 0, 0, 255}, {0, 255, 0, 255}
  local original = kitty_image(preview("key.mkv"))
  expect_pixel(original, 2, 12, green)
  expect_pixel(original, 21, 12, red)
  expect_pixel(kitty_image(preview("key.mkv", {"--mirror"})), 2, 12, red)
  local rotated = kitty_image(preview("key.mkv", {"--rotate", "90"}))
  expect_pixel(rotated, 12, 2, red)
  expect_pixel(rotated, 12, 21, green)
  expect_pixel(kitty_image(preview("key.mkv", {"--invert"})), 2, 12, {255, 0, 255, 255})
  expect_pixel(kitty_image(preview("key.mkv", {"--mirror"}, nil, "32:48:32:0")), 2, 12, red)
  local keyed = kitty_image(preview("key.mkv", {"--chroma", "00FF00:0.02"}))
  equal(pixel(keyed, 2, 12)[4], 0)
  equal(pixel(keyed, 21, 12)[4], 255)
  for _, entry in ipairs({{"0",127},{"0.25",127},{"0.75",0},{"1",0}}) do
    local alpha = kitty_image(preview("alpha.mkv", {"--alpha-threshold", entry[1]}))
    equal(pixel(alpha, 2, 12)[4], entry[2])
    equal(pixel(alpha, 21, 12)[4], 255)
  end
  local gray = kitty_image(preview("key.mkv", {"--saturation", "0", "--contrast", "1.2", "--brightness", "0.1"}))
  local a, b, c = table.unpack(pixel(gray, 2, 12))
  assert(math.max(a,b,c) - math.min(a,b,c) <= 3)
end

function tests.render_modes()
  local count = 0
  local function check(mode, colors, space, symbols, fg_only)
    local opts = {"--colors", colors, "--color-space", space, "--symbols", symbols}
    if fg_only then opts[#opts+1] = "--fg-only" end
    local data = preview("key.mkv", opts, mode)
    if mode == "symbols" then
      local rows = data:gsub("\27%[[0-9;:]*[A-Za-z]", "")
      local _, lines = rows:gsub("\n", "")
      equal(lines, 4, mode .. "/" .. colors .. "/" .. symbols)
      assert(utf8.len(rows))
      if symbols == "ascii" then
        assert(not rows:find("[\128-\255]"))
      end
    else
      has(data, protocols[mode])
    end
    count = count + 1
  end
  for mode in pairs(protocols) do
    for _, colors in ipairs({"none", "2", "8", "16/8", "16", "240", "256", "full"}) do
      for _, space in ipairs({"rgb", "din99d"}) do
        for _, symbols in ipairs({"ascii", "block,braille", "none"}) do
          check(mode, colors, space, symbols, false)
          check(mode, colors, space, symbols, true)
        end
      end
    end
    local selectors = "all braille space solid stipple inverted block border diagonal dot half hhalf vhalf " ..
      "quad sextant wedge alnum alpha digit latin wide geometric technical ambiguous bad extra imported legacy narrow ugly"
    for symbol in selectors:gmatch("%S+") do check(mode, "full", "rgb", symbol, false) end
  end
  equal(count, 504)
  for _, mode in ipairs({"tmux", "screen"}) do
    has(preview("key.mkv", {"--passthrough", mode}), "\27P")
  end
  for _, mode in ipairs({"bayer4", "floyd-steinberg", "noise", "none"}) do
    assert(utf8.len(preview("alpha.mkv", {"--chroma","286496:0.3", "--dither-mode",mode,
      "--dither-grain","4x2", "--dither-intensity","0.5", "--colors","16", "--fg","DDEEFF",
      "--bg","102030", "--fg-only", "--fill","·.", "--work","9", "--preprocess","true",
      "--optimize","reuse-attributes,repeat-cells", "--color-extractor","median"}, "symbols")))
  end
end

function tests.single_pixel_sixel_diffusion()
  has(invoke({"--file", fixture_path("key.mkv"), "--size", "1x3", "--cell-size", "1x1",
              "--no-text", "--threads", "1", "--format", "sixels", "--dither-mode", "floyd-steinberg",
              "--crop", "64:48:0:0", "--preview-crop", "0.08"}).stdout, protocols.sixels)
end

function tests.low_work_sixel_palette()
  has(preview("key.mkv", {"--work", "1"}, "sixels"), protocols.sixels)
end

function tests.cache_reuse_and_corrupt_metadata_recovery()
  local args = concat("--file", fixture_path("key.mkv"), common,
    {"--format", "kitty", "--fps", "20", "--refresh-rate", "120", "--debug"})
  local cold = invoke(args)
  local meta = only_file(case, "frames.meta")
  local bytes = H.read(meta)
  assert(#bytes > 0)
  process.utime(meta, 1)
  local warm = invoke(args)
  equal(process.stat(meta).mtime, 1)
  has(warm.stderr, "Cache is valid")
  local outside = case .. "/outside-cache"
  process.mkdir(outside)
  H.write(outside .. "/keep", "keep")
  local nested = meta:match("^(.*)/[^/]+$") .. "/nested"
  process.mkdir(nested)
  process.symlink(outside, nested .. "/outside")
  H.write(meta, bytes .. "x")
  local recovered = invoke(args)
  equal(H.read(meta), bytes)
  assert(not process.stat(nested))
  equal(H.read(outside .. "/keep"), "keep")
  equal(kitty_messages(cold.stdout), kitty_messages(warm.stdout))
  equal(kitty_messages(cold.stdout), kitty_messages(recovered.stdout))
end

function tests.cache_lock_rejects_symlink()
  local args = concat("--file", fixture_path("key.mkv"), common, "--cache-only")
  invoke(args)
  local lock = only_file(case, function(name) return name:match("%.lock$") end)
  assert(os.remove(lock))
  local target = case .. "/outside"
  H.write(target, "keep")
  process.symlink(target, lock)
  has(invoke(args, 74).stderr, "Could not open cache lock")
  equal(H.read(target), "keep")
end

function tests.concurrent_cache_generation()
  local source = fixture_path("av.mkv")
  local args = concat("--file", source, common, {"--format", "kitty", "--timings"})
  local commands = {
    concat(args, {"--optimize", "all"}),
    {"cache", source, "--size", "6x4", "--cell-size", "4x6", "--format", "kitty", "--timings"},
    concat(args, {"--cache-workers", "3"}),
  }
  local running = {}
  for _, command in ipairs(commands) do
    running[#running + 1] = {H.start_capture(case, concat(cli, command), env)}
  end
  local misses, hits, video = 0, 0, false
  for _, entry in ipairs(running) do
    local result = H.check_output(H.finish_capture(entry[1], entry[2], 15))
    misses = misses + (result.stderr:find("cache=miss ", 1, true) and 1 or 0)
    hits = hits + (result.stderr:find("cache=hit ", 1, true) and 1 or 0)
    video = video or result.stdout:find(protocols.kitty, 1, true)
  end
  equal(#H.walk(case, "_SUCCESS"), 1)
  equal(misses, 1)
  equal(hits, 2)
  assert(video)
  has(invoke(args).stdout, protocols.kitty)
end

local function staging(root)
  return H.walk(root, function(name) return name:match("%.building$") or name:match("%.previous$") end)
end

function tests.cache_timings_and_rebuild()
  local args = concat("--file", fixture_path("av.mkv"), common,
    {"--format", "kitty", "--cache-only", "--timings", "--cache-workers", "2"})
  local cold = invoke(args)
  equal(cold.stdout, "")
  assert(cold.stderr:match("cache=miss total=[%d.]+ decode=[%d.]+ render=[%d.]+ write=[%d.]+"))
  local expected = read_cache(case)
  local meta = only_file(case, "frames.meta")
  process.utime(meta, 1)
  local warm = invoke(concat(args, {"--decode-threads", "2"}))
  equal(warm.stdout, "")
  cached_zero(warm.stderr)
  equal(process.stat(meta).mtime, 1)
  local rebuilt = invoke(concat(args, {"--rebuild-cache", "--decode-threads", "auto"}))
  equal(rebuilt.stdout, "")
  has(rebuilt.stderr, "cache=rebuild ")
  assert(process.stat(meta).mtime > 1)
  equal(read_cache(case), expected)
  equal(#staging(case), 0)
  local directory = meta:match("^(.*)/[^/]+$")
  assert(os.rename(directory, directory .. ".previous"))
  cached_zero(invoke(args).stderr)
  equal(read_cache(case), expected)
  equal(#staging(case), 0)
end

function tests.decoder_threads_and_option_scope()
  for name in pairs(codecs) do
    local args = concat("--file", fixture_path(name), common, {"--frame-at", "0.2", "--format", "kitty"})
    local expected = invoke(args).stdout
    for _, threads in ipairs({"1", "2", "auto"}) do
      local result = invoke(concat(args, {"--decode-threads", threads, "--debug"}))
      equal(result.stdout, expected)
      has(result.stderr, "Video decoder threads:")
      if name == "av.mp4" then
        has(result.stderr, "Video decoder threads: 1.")
      end
    end
  end
  local args = concat("--file", fixture_path("av.mkv"), common, {"--frame-at", "0.2"})
  for _, flags in ipairs({{"--decode-threads"}, {"--decode-threads", "0"},
      {"--decode-threads", "-1"}, {"--decode-threads", "65"}, {"--decode-threads", "a"},
      {"--timings"}, {"--rebuild-cache"}}) do
    has(invoke(concat(args, flags), 64).stderr, flags[1])
  end
end

function tests.equivalent_render_options_reuse_frames()
  local variants = {
    {"kitty", {"--optimize","all", "--symbols","block", "--colors","16", "--fg","FF0000",
      "--dither","noise", "--work","1", "--preprocess","off"}, {}},
    {"iterm2", {"--passthrough","screen", "--bg","000000", "--alpha-threshold","0"}, {}},
    {"kitty", {"--duration",".20", "--start","0.00", "--rotate","360", "--brightness","0.00",
      "--contrast","1.0", "--gamma","1.00", "--saturation","1.0"}, {"--duration","0.2"}},
    {"kitty", {"--threshold","0.80", "--alpha-threshold","0.51"}, {"--threshold","0.49"}},
    {"symbols", {"--colors","full", "--preprocess","off", "--work","5", "--dither","noise",
      "--color-space","din99d", "--symbols","all", "--optimize","all", "--cell-size","6x10"},
      {"--optimize","repeat-cells,reuse-attributes", "--cell-size","4x6"}},
    {"symbols", {"--optimize","skip-cells", "--fill","x", "--fill-symbols","block"},
      {"--optimize","none", "--fill","y", "--fill-symbols","block,block"}},
    {"symbols", {"--colors","none", "--optimize","reuse-attributes", "--color-extractor","median",
      "--fg-only", "--work","1"}, {"--colors","none", "--optimize","none", "--work","2"}},
    {"symbols", {"--work","7"}, {"--work","9"}},
    {"sixels", {"--colors","16/8", "--dither","ordered", "--dither-intensity","1.00",
      "--bg","ff0000", "--work","1"}, {"--colors","16", "--dither-mode","bayer4", "--bg","FF0000"}},
    {"sixels", {"--colors","none", "--dither","floyd-steinberg", "--dither-grain","8x2",
      "--dither-intensity","2.0"}, {"--colors","2", "--dither-mode","fs", "--dither-grain","1x1"}},
    {"sixels", {"--dither","noise", "--dither-intensity","0"}, {}},
  }
  local source = fixture_path("alpha.mkv")
  for index, entry in ipairs(variants) do
    local directory = case .. "/" .. index
    env.XDG_CACHE_HOME = directory
    local flags = {"--size", "6x4", "--format", entry[1], "--timings"}
    local old = concat("--file", source, "--cache-only", flags, entry[2])
    local new = concat("cache", source, flags, entry[3])
    has(invoke(old).stderr, "cache=miss ")
    local expected = read_cache(directory)
    local frames = only_file(directory, "frames.dat")
    process.utime(frames, 1)
    cached_zero(invoke(new).stderr)
    equal(process.stat(frames).mtime, 1)
    equal(read_cache(directory), expected)
    env.XDG_CACHE_HOME = directory .. "-fresh"
    has(invoke(new).stderr, "cache=miss ")
    equal(read_cache(env.XDG_CACHE_HOME), expected)
  end
end

function tests.render_changes_get_distinct_caches()
  local source = case .. "/clip.mkv"
  H.write(source, H.read(fixture_path("alpha.mkv")))
  local cases = {
    {"kitty", {}, {{"--duration",".08"}, {"--crop","32:48:0:0"}, {"--cell-size","8x12"},
      {"--passthrough","tmux"}, {"--alpha-threshold","0.25"}, {"--bg","FFFFFF"}}},
    {"symbols", {}, {{"--optimize","none"}, {"--fg","FFFFFF"}, {"--symbols","block"},
      {"--color-extractor","median"}}},
    {"sixels", {"--colors","16"}, {{"--dither","bayer4"}, {"--colors","8"}}},
  }
  for _, entry in ipairs(cases) do
    local args = concat({"cache", source, "--size", "6x4", "--format", entry[1], "--timings"}, entry[2])
    has(invoke(args).stderr, "cache=miss ")
    for _, options in ipairs(entry[3]) do
      has(invoke(concat(args, options)).stderr, "cache=miss ")
    end
    cached_zero(invoke(args).stderr)
  end
  process.utime(source, 1)
  has(invoke({"cache", source, "--size", "6x4", "--format", "kitty", "--timings"}).stderr, "cache=miss ")
end

function tests.parallel_cache_matches_serial()
  local samples = {
    {"av.mpg", "symbols", {"--colors", "16", "--dither-mode", "noise"}},
    {"av.webm", "sixels", {"--rotate", "90", "--mirror"}},
    {"av.mp4", "iterm2", {"--invert", "--brightness", "0.1"}},
    {"alpha.mkv", "kitty", {"--crop", "56:44:4:2", "--alpha-threshold", "0.75"}},
    {"key.mkv", "symbols", {"--chroma", "00FF00:0.05", "--fill", "·."}},
  }
  for _, entry in ipairs(samples) do
    local args = concat("--file", fixture_path(entry[1]), common,
      {"--format", entry[2], "--playback-speed", "100", "--debug"}, entry[3])
    local outputs = {}
    for _, workers in ipairs({"1", "2", "4", "auto"}) do
      env.XDG_CACHE_HOME = case .. "/" .. entry[1] .. "-" .. workers
      local result = invoke(concat(args, {"--cache-workers", workers, "--cache-buffer-mib", "1"}))
      outputs[workers] = read_cache(env.XDG_CACHE_HOME)
      if workers == "2" or workers == "4" then
        has(result.stderr, "Cache render: " .. workers .. " workers")
        assert(tonumber(result.stderr:match("Cache queue peak reservation: (%d+) bytes")) <= 1024^2)
      end
    end
    for _, workers in ipairs({"2", "4", "auto"}) do
      equal(outputs[workers], outputs["1"], entry[1] .. " / " .. workers)
    end
    env.XDG_CACHE_HOME = case .. "/" .. entry[1] .. "-1"
    local warm = invoke(concat(args, {"--cache-workers", "4", "--cache-buffer-mib", "8"}))
    has(warm.stderr, "Cache is valid")
    lacks(warm.stderr, "Cache render:")
  end
end

function tests.cache_worker_budget_and_cancellation()
  local source = case .. "/large.mkv"
  ffmpeg({"-f", "lavfi", "-i", "testsrc2=size=640x480:rate=25:duration=1.6", "-c:v", "ffv1", source})
  local args = concat("--file", source, common, {"--format", "kitty", "--debug"})
  local small = invoke(concat(args, {"--cache-workers", "64", "--cache-buffer-mib", "1", "--playback-speed", "100"}))
  has(small.stderr, "Cache render: 1 worker, no queue.")
  local expected = read_cache(case)
  env.XDG_CACHE_HOME = case .. "/explicit-threads"
  local explicit = invoke(concat(args, {"--cache-workers","4", "--cache-buffer-mib","1", "--threads","2",
                                       "--playback-speed","100"}))
  has(explicit.stderr, "Chafa threads: 2.")
  equal(read_cache(env.XDG_CACHE_HOME), expected)
  local directory = case .. "/parallel"
  env.XDG_CACHE_HOME = directory
  local result = invoke(concat(args, {"--cache-workers","64", "--cache-buffer-mib","5", "--playback-speed","100"}))
  local workers = assert(tonumber(result.stderr:match("Cache render: (%d+) workers")))
  assert(workers > 1 and workers < 5)
  equal(read_cache(directory), expected)

  local cancelled = case .. "/cancelled"
  for _, entry in ipairs({{cancelled, {"--size","100x45"}},
      {directory, {"--cache-buffer-mib","5", "--cache-only", "--rebuild-cache"}}}) do
    env.XDG_CACHE_HOME = entry[1]
    local command = concat(cli, args, {"--cache-workers","4"}, entry[2])
    local pid, files = H.start_capture(case, command, env)
    local deadline = process.monotonic() + 8
    while not H.read(files .. "/stderr"):find("Cache render:", 1, true) do
      assert(process.monotonic() < deadline, "cache pipeline did not start")
      process.sleep(1)
    end
    process.kill(pid, process.SIGTERM)
    has(H.check_output(H.finish_capture(pid, files, 10)).stderr, "Caching cancelled")
  end
  equal(#H.walk(cancelled, "_SUCCESS"), 0)
  equal(#H.walk(cancelled, "frames.dat"), 0)
  equal(read_cache(directory), expected)
  equal(#staging(directory), 0)
end

function tests.clip_frame_and_cache_only()
  local args = concat("--file", fixture_path("timeline.mkv"), common, {"--format", "kitty"})
  local result = invoke(concat(args, {"--start", "4", "--duration", "3", "--frame-at", "2.5"}))
  expect_pixel(kitty_image(result.stdout), 6, 6, {0, 0, 255, 255})
  equal(#H.walk(case, "frames.dat"), 0)
  invoke(concat(args, {"--start", "4", "--duration", "2", "--frame-at", "2"}), 64)
  invoke(concat(args, {"--start", "12", "--cache-only"}), 64)
  local serial = case .. "/serial"
  env.PATH = case
  local outputs = {}
  for _, workers in ipairs({"1", "4"}) do
    env.XDG_CACHE_HOME = workers == "1" and serial or case .. "/parallel"
    local clip = invoke(concat(args, {"--start","2.95", "--duration","3.25", "--cache-only",
      "--cache-workers",workers, "--audio-file", case .. "/unused.wav"}))
    equal(clip.stdout, "")
    outputs[workers] = read_cache(env.XDG_CACHE_HOME)
  end
  equal(outputs["1"], outputs["4"])
  local metadata, data = table.unpack(outputs["1"])
  local frames = {}
  for pos = 1, #metadata, 24 do
    local offset, count, pts = string.unpack("=I8I8d", metadata, pos)
    frames[#frames + 1] = {offset, count, pts}
  end
  for _, entry in ipairs({{1, 0, {255,0,0,255}}, {2, 0.05, {0,255,0,255}},
                           {#frames, 3.05, {0,0,255,255}}}) do
    local offset, count, pts = table.unpack(frames[entry[1]])
    assert(math.abs(pts - entry[2]) < 1e-7)
    expect_pixel(kitty_image(data:sub(offset + 1, offset + count)), 6, 6, entry[3])
  end
  env.XDG_CACHE_HOME = serial
  local warm = invoke(concat(args, {"--start","2.950", "--duration","3.250", "--layout","above",
                                    "--loop-mode","ping-pong", "--cache-only", "--debug"}))
  has(warm.stderr, "Cache is valid")
end

function tests.fit_modes()
  local args = concat("--file", fixture_path("bars.mkv"), common,
                {"--size","6x2", "--format","kitty", "--frame-at","0"})
  local frames = {}
  for _, mode in ipairs({"contain","cover","stretch"}) do
    frames[mode] = kitty_image(invoke(concat(args, "--fit", mode)).stdout)
    equal({frames[mode].width, frames[mode].height}, {24, 12})
  end
  expect_pixel(frames.contain, 1, 6, {0,0,0,255})
  expect_pixel(frames.stretch, 12, 0, {0,0,0,255})
  assert(pixel(frames.cover, 12, 0)[1] > 150)
end

function tests.video_layouts()
  local settings = case .. "/report.ini"
  H.write(settings, '[text]\nmodules = shell, terminal\n[module.shell]\nlabel = ""\n' ..
                    '[module.terminal]\nlabel = ""\n')
  env.SHELL, env.TERM = "/bin/Wide 日本", "Line2"
  for _, entry in ipairs({{"left","2;5","2;15"},{"right","2;18","2;5"},
                         {"above","2;5","7;5"},{"below","5;5","2;5"}}) do
    local result = invoke({"--config", settings, "play", fixture_path("key.mkv"), "--size", "6x4",
      "--cell-size", "4x6", "--text-interval", "static", "--format", "kitty", "--layout", entry[1]})
    has(result.stdout, "\27[" .. entry[2] .. "H" .. protocols.kitty)
    has(result.stdout, "\27[" .. entry[3] .. "HWide")
  end
end

local function pty_playback(flags, callback)
  H.pty(concat(cli, "--file", fixture_path("timeline.mkv"), common,
               {"--format", "kitty"}, flags), env, {}, function(terminal)
    callback(terminal)
    terminal:stop()
  end)
end

local function playback_color(terminal)
  local marker = "\27[?25l"
  while true do
    terminal:read_until(marker)
    local first, last = terminal.pending:find(marker, 1, true)
    local frame = terminal.pending:sub(1, first - 1)
    terminal.pending = terminal.pending:sub(last + 1)
    if frame:find(protocols.kitty, 1, true) then
      local red, green, blue = table.unpack(pixel(kitty_image(frame), 6, 6))
      return {red > 128, green > 128, blue > 128}
    end
  end
end

function tests.seek_while_paused()
  local red, green, yellow = {true,false,false}, {false,true,false}, {true,true,false}
  pty_playback({"--loop"}, function(terminal)
    equal(playback_color(terminal), red)
    terminal:write("p")
    for _, entry in ipairs({{"C",green}, {"C",yellow}, {"D",green}}) do
      terminal:write("\27[" .. entry[1])
      equal(playback_color(terminal), entry[2])
    end
  end)
end

function tests.ping_pong_turnarounds()
  local red, green, blue = {true,false,false}, {false,true,false}, {false,false,true}
  for _, reverse in ipairs({false,true}) do
    local first, last = red, blue
    local flags = {"--start","2.6", "--duration","3.8", "--playback-speed","6", "--loop-mode","ping-pong"}
    if reverse then
      first, last = blue, red
      flags[#flags + 1] = "--reverse"
    end
    pty_playback(flags, function(terminal)
      local colors = {}
      for _ = 1, 40 do
        local color = playback_color(terminal)
        local previous = colors[#colors]
        if not previous or color[1] ~= previous[1] or color[2] ~= previous[2] or color[3] ~= previous[3] then
          colors[#colors+1] = color
        end
        if #colors == 5 then break end
      end
      equal(colors, {first, green, last, green, first})
    end)
  end
end

function tests.text_panel_static_and_live()
  env.PATH, env.SHELL = case, "/bin/report-test-shell"
  for _, interval in ipairs({"static", "0.03"}) do
    local result = invoke({"play", fixture_path("av.mkv"), "--size", "6x4", "--cell-size", "4x6",
      "--format", "kitty", "--text-modules", "shell", "--text-interval", interval})
    has(result.stdout, "Shell: report-test-shell")
  end
end

function tests.text_only_and_configured_video()
  env.PATH = case
  has(invoke({}).stdout, "Kernel: ")
  equal(#H.walk(case, "frames.meta"), 0)
  local directory = env.XDG_CONFIG_HOME .. "/vfetch"
  process.mkdir(env.XDG_CONFIG_HOME)
  process.mkdir(directory)
  local settings = directory .. "/config.ini"
  H.write(settings, ([=[[text]
modules = first, second
logo = none
interval = static
[module.first]
type = shell
label = "Primary shell"
[module.second]
type = shell
label = "Secondary shell"
[video]
file = "%s"
format = kitty
size = 6x4
cell-size = 4x6
playback-speed = 100
[layout]
video = right
]=]):format(fixture_path("key.mkv")))
  env.SHELL = "/bin/report-test-shell"
  local primary = "Primary shell: report-test-shell"
  equal(invoke({"fetch"}).stdout, primary .. "\nSecondary shell: report-test-shell\n")
  equal(#H.walk(case, "frames.meta"), 0)
  equal(invoke({"fetch", "--text-modules", "first"}).stdout, primary .. "\n")
  local played = invoke({})
  has(played.stdout, protocols.kitty)
  has(played.stdout, primary)
  cached_zero(invoke({"play", "--no-text", "--timings"}).stderr)
  equal(invoke({"--config", "none", "fetch", "--no-logo", "--text-modules", "shell"}).stdout,
        "Shell: report-test-shell\n")
  H.write(settings, "[text]\nunknown = bad\n")
  has(invoke({"fetch"},64).stderr, settings .. ":2:")
end

function tests.optional_lua_format()
  local settings = case .. "/lua.ini"
  local args = {"--config",settings,"fetch"}
  local function set(script)
    H.write(settings, ('[text]\nmodules = shell\nlogo = none\n[module.shell]\nlua = "%s"\n'):format(script))
  end
  env.SHELL = "/bin/test-shell"
  set("return module .. ' -> ' .. string.upper(value)")
  if os.getenv("TEST_LUA") == "1" then
    equal(invoke(args).stdout, "shell -> TEST-SHELL\n")
    set("return nil")
    equal(invoke(args).stdout, "")
    set("while true do end")
    has(invoke(args,64).stderr, "instruction limit exceeded")
    set("return string.rep('a', 2000000)")
    has(invoke(args,64).stderr, "memory")
    set("return string.char(27, 91, 53, 74) .. value")
    lacks(invoke(args).stdout, "\27[5J")
  else
    has(invoke(args,64).stderr, "Lua support requires building with LUA_PKG")
  end
end

function tests.symbol_updates_skip_only_unchanged_rows()
  local unchanged = string.char(20, 200, 20, 255):rep(64 * 24)
  local frames = string.char(200, 20, 20, 255):rep(64 * 24) .. unchanged ..
                 string.char(20, 20, 200, 255):rep(64 * 24) .. unchanged
  encode_rgba("row-change.mkv", 64, 48, 4, frames)
  local flags = concat("--file",fixture_path("row-change.mkv"),common,
    {"--format","symbols", "--fit","stretch", "--preprocess","false", "--dither-mode","none"})
  local all = invoke(concat(flags, "--optimize","reuse-attributes,repeat-cells")).stdout
  local changed = invoke(concat(flags, "--optimize","reuse-attributes,repeat-cells,skip-cells")).stdout
  local _, all_top = all:gsub("\27%[2;5H", "")
  local _, all_bottom = all:gsub("\27%[5;5H", "")
  local _, changed_top = changed:gsub("\27%[2;5H", "")
  local _, changed_bottom = changed:gsub("\27%[5;5H", "")
  equal({all_top, all_bottom, changed_top, changed_bottom}, {2,2,2,1})
end

function tests.repaints_after_font_size_changes()
  local clear = "\27[H\27[2J\27[3J"
  for mode, protocol in pairs(protocols) do
    local flags = {cli, "--file",fixture_path("key.mkv"), "--size","6x4", "--no-text",
                   "--format",mode, "--optimize","all", "--loop"}
    H.pty(flags, env, {xpixel = 400, ypixel = 144}, function(terminal)
      local frame = "\27[2;5H" .. protocol
      terminal:read_until(frame)
      for _, size in ipairs({{12,50}, {24,100}}) do
        terminal.pending = ""
        process.terminal_size(terminal.slave, size[1], size[2], 400, 144)
        process.kill(terminal.pid, process.SIGWINCH)
        terminal:read_until(clear)
        local _, last = terminal.pending:find(clear, 1, true)
        terminal.pending = terminal.pending:sub(last + 1)
        terminal:read_until(frame)
      end
      terminal:stop()
      lacks(terminal.pending, "Sanitizer")
      lacks(terminal.pending, "runtime error:")
    end)
  end
end

function tests.pty_controls_restore_termios()
  local flags = concat(cli, "--file", fixture_path("av.mkv"), common,
    {"--format","symbols", "--loop", "--reverse", "--playback-speed","0.75", "--text-interval","static"})
  for _, interrupt in ipairs({false,true}) do
    H.pty(flags, env, {}, function(terminal)
      terminal:read_until("\27[?25l")
      terminal:read_until("\27[2;5H")
      if interrupt then
        terminal:stop(process.SIGINT)
      else
        terminal:write("p")
        process.sleep(150)
        terminal:write("p")
        terminal:stop()
      end
      lacks(terminal.pending, "Sanitizer")
      lacks(terminal.pending, "runtime error:")
    end)
  end
end

function tests.logo_palette_and_plain_output()
  local settings = case .. "/logo.ini"
  H.write(settings, "[text]\nlogo = NixOS\nmodules = title, separator, kernel, break, colors\n")
  env.USER = "terminal-test"
  local args = {cli, "--config", settings, "fetch"}
  local first = "▗▄▄▄"
  local result = invoke({"--config", settings, "fetch"})
  has(result.stdout, first)
  has(result.stdout, "terminal-test@")
  has(result.stdout, "Kernel:")
  lacks(result.stdout, "\27")
  H.pty(args, env, {}, function(terminal)
    terminal:read_until("\27[107m   \27[m")
    has(terminal.pending, "\27[34m" .. first)
    has(terminal.pending, "\27[1;34mterminal-test\27[m@")
    has(terminal.pending, "\27[1;36mKernel\27[m:")
    equal(H.wait(terminal.pid, 3), 0)
  end)
  env.NO_COLOR = "1"
  H.pty(args, env, {}, function(terminal)
    terminal:read_until("Kernel:")
    lacks(terminal.pending, "\27")
    equal(H.wait(terminal.pid, 3), 0)
  end)
  H.write(settings, "[text]\nlogo = logo-that-does-not-exist\n")
  has(invoke({"--config", settings, "fetch"},64).stderr, "Unknown logo")
end

function tests.logo_and_module_discovery()
  local logos = invoke({"fetch", "--list-logos"})
  has(logos.stdout, "\nnixos\n")
  local _, count = logos.stdout:gsub("\n", "\n")
  assert(count > 500, "the built-in logo catalog is incomplete")
  local modules = invoke({"fetch", "--list-modules"})
  local listed = {}
  for name in modules.stdout:gmatch("[^\n]+") do
    assert(not listed[name], "listed twice: " .. name)
    listed[name] = true
  end
  for _, name in ipairs({"display", "packages", "de", "wm", "theme", "gpu", "colors"}) do
    assert(listed[name], "missing module: " .. name)
  end
  env.XDG_CONFIG_HOME = case
  process.mkdir(case .. "/vfetch")
  H.write(case .. "/vfetch/config.ini", "[video]\nfile = nonexistent.webm\n")
  equal(invoke({"--list-modules"}).stdout, modules.stdout)
  equal(invoke({"fetch", "--logo", "none", "--text-modules", "shell"}).stdout,
        invoke({"fetch", "--no-logo", "--text-modules", "shell"}).stdout)
  has(invoke({"fetch", "--logo", "NIXOS", "--text-modules", "kernel"}).stdout, "▗▄▄▄")
  has(invoke({"play", fixture_path("key.mkv"), "--list-logos"}, 64).stderr,
      "Use it with 'vfetch fetch'")
end

function tests.desktop_session_modules()
  env.XDG_CURRENT_DESKTOP = "distribution:GNOME"
  env.GNOME_SHELL_SESSION_MODE = "classic"
  env.XDG_SESSION_TYPE = "wayland"
  env.XCURSOR_THEME, env.XCURSOR_SIZE = "Test Cursor", "28"
  env.HYPRCURSOR_THEME = ""
  process.mkdir(env.XDG_CONFIG_HOME)
  for _, version in ipairs({3, 4}) do
    local dir = env.XDG_CONFIG_HOME .. "/gtk-" .. version .. ".0"
    process.mkdir(dir)
    H.write(dir .. "/settings.ini", "[Settings]\n"
        .. 'gtk-theme-name = "Example Dark"\n'
        .. "gtk-icon-theme-name=Icons " .. version .. "\n"
        .. "gtk-font-name=Generic 11\n")
  end
  local modules = {"fetch", "--no-logo", "--text-modules", "de,wm,wmtheme,theme,icons,font,cursor"}
  equal(invoke(modules).stdout, "DE: GNOME Classic\nWM: Mutter (Wayland)\n"
        .. "WM Theme: Example Dark\nTheme: Example Dark [GTK3/4]\nIcons: Icons 3 [GTK3], Icons 4 [GTK4]\n"
        .. "Font: Generic 11 [GTK3/4]\nCursor: Test Cursor (28px)\n")
  env.TERM_PROGRAM = ""
  env.TERM_PROGRAM_VERSION = ""
  local terminal_options = {"fetch", "--no-logo", "--text-modules", "terminal,terminalfont"}
  process.mkdir(env.XDG_CONFIG_HOME .. "/kitty")
  H.write(env.XDG_CONFIG_HOME .. "/kitty/kitty.conf",
          "  font_family\tExample Mono\nfont_size 12.5\n")
  equal(invoke(terminal_options).stdout, "Terminal: kitty\nTerminal Font: Example Mono (12.5pt)\n")
  env.TERM = "foot-extra"
  process.mkdir(env.XDG_CONFIG_HOME .. "/foot")
  H.write(env.XDG_CONFIG_HOME .. "/foot/foot.ini",
          "[main]\nfont=Example Mono:size=9,serif:size=8\n")
  equal(invoke(terminal_options).stdout, "Terminal: foot\nTerminal Font: Example Mono (9pt)\n")
  env.XDG_CURRENT_DESKTOP = "niri"
  equal(invoke({"fetch", "--no-logo", "--text-modules", "wm,de"}).stdout,
        "WM: niri (Wayland)\nDE: Unavailable\n")
end

function tests.inventory_and_custom_modules()
  local settings, dns = case .. "/inventory.ini", case .. "/resolv.conf"
  H.write(dns, [[
# nameserver 1.2.3.4
nameserver ::1
nameserver 192.0.2.4 # comment
  nameserver 2001:db8::53;comment
other nameserver 192.0.2.6
nameserver 256.0.0.1
nameserver
]])
  H.write(settings, ([[
[text]
logo = none
modules = announcement, resolver, editor, datetime
[module.announcement]
type = custom
value = "Checking the computer"
[module.resolver]
type = dns
path = "%s"
label = "Resolvers"
]]):format(dns))
  env.VISUAL = "'/opt/apps/my editor' --graphical"
  env.EDITOR = "other-editor"
  local result = invoke({"--config", settings, "fetch"}).stdout
  has(result, "Checking the computer\nResolvers: 192.0.2.4 ::1 2001:db8::53\nEditor: my editor\n")
  assert(result:match("Date & Time: %d%d%d%d%-%d%d%-%d%d %d%d:%d%d:%d%d\n$"), result)
  env.VISUAL = ""
  equal(invoke({"fetch", "--no-logo", "--text-modules", "editor,terminalsize"}).stdout,
        "Editor: other-editor\nTerminal Size: Unavailable\n")
  env.NO_COLOR = "1"
  H.pty({cli, "fetch", "--no-logo", "--text-modules", "terminalsize"}, env,
        {rows = 25, columns = 90, xpixel = 900, ypixel = 500}, function(terminal)
    terminal:read_until("Terminal Size: 90 columns x 25 rows (900px x 500px)")
    equal(H.wait(terminal.pid, 3), 0)
  end)
end

function tests.all_report_modules_run_locally()
  local names = {}
  for name in invoke({"fetch", "--list-modules"}).stdout:gmatch("[^\n]+") do
    names[#names + 1] = name
  end
  env.PATH = case
  local report = invoke({"fetch", "--no-logo", "--text-modules",
                         table.concat(names, ",")})
  equal(report.stderr, "")
  for _, label in ipairs({"OS:", "Kernel:", "DNS:", "Date & Time:", "Terminal Font:"}) do
    has(report.stdout, label)
  end
  assert(report.stdout:find("\nPower Adapter:", 1, true)
      or report.stdout:find("\nPower Adapter (", 1, true), report.stdout)
end

function tests.report_disk_path()
  local settings = case .. "/filesystem.ini"
  H.write(settings, ([[
[text]
logo = none
modules = root, missing
[module.root]
type = disk
path = /
[module.missing]
type = disk
path = "%s/missing"
label = "Missing disk"
]]):format(case))
  local report = invoke({"--config", settings, "fetch"}).stdout
  assert(report:match("^Disk %(/%): .+ / .+ %(%d+%%%)"), report)
  has(report, "Missing disk: Unavailable\n")
  local mounts = io.open("/proc/self/mounts", "r")
  if mounts then
    local root_type
    for line in mounts:lines() do
      local kind = line:match("^%S+ / (%S+)")
      if kind then root_type = kind end
    end
    mounts:close()
    if root_type then has(report, " - " .. root_type) end
  end
end

function tests.presentation_preserves_frame_cache()
  local source = fixture_path("key.mkv")
  local flags = {"--size","6x4", "--cell-size","4x6", "--format","kitty", "--timings"}
  has(invoke(concat("cache", source, flags)).stderr, "cache=miss ")
  local before = read_cache(case)
  local play = concat("play", source, flags, {"--playback-speed","100"})
  for _, mode in ipairs({"shell", "kernel,host,os"}) do
    cached_zero(invoke(concat(play,"--text-modules",mode)).stderr)
  end
  cached_zero(invoke(concat(play, "--no-text")).stderr)
  equal(read_cache(case), before)
end

function tests.source_lint_lexing()
  local fixture = case .. "/source.c"
  local command = {absolute(arg[-1]), "tests/lint_comments.lua"}
  H.write(fixture, 'const char *text = "http://example"; /* // */\r\n'
    .. '??=if CHECK("//") /* separate */\r\n%:endif /* CHECK("//") */\r\n'
    .. '#endif_extra /* a separate directive */\r\n'
    .. '#undef CHECK /* CHECK */\r\n')
  for _, mode in ipairs({{}, {"--endif"}, {"--undef"}}) do
    H.check_output(H.run(case, concat(command, mode, fixture), env))
  end
  H.write(fixture, "/* comment */\n/??/\n/ joined\n"
    .. "%:if ENABLED\n%:endif /* WRONG */\n# undef FLAG /* WRONG */\n")
  local cases = {{ {}, 2, "use /* */ comments"},
                 {{"--endif"}, 5, "expected #endif /* ENABLED */"},
                 {{"--undef"}, 6, "expected #undef FLAG /* FLAG */"}}
  for _, entry in ipairs(cases) do
    local result = H.check_output(H.run(case, concat(command, entry[1], fixture), env), 1)
    has(result.stderr, fixture .. ":" .. entry[2] .. ": " .. entry[3])
  end
end

local function main()
  make_fixtures()
  local names = {}
  for name in pairs(tests) do names[#names + 1] = name end
  table.sort(names)
  local failures, count = 0, 0
  for _, name in ipairs(names) do
    if not arg[4] or name:find(arg[4], 1, true) then
      case = process.mkdtemp(media)
      env = H.copy_env(base_env, {XDG_CACHE_HOME = case, XDG_CONFIG_HOME = case .. "/config"})
      io.write(name .. " ... ")
      io.flush()
      local ok, message = xpcall(tests[name], debug.traceback)
      H.cleanup()
      H.remove_tree(case)
      if ok then
        print("ok")
      else
        print("FAIL")
        io.stderr:write(message .. "\n")
        failures = failures + 1
      end
      count = count + 1
    end
  end
  equal(failures, 0)
  print(("Ran %d integration tests"):format(count))
end

local ok, message = xpcall(main, debug.traceback)
H.cleanup()
H.remove_tree(media)
assert(ok, message)
