-- SPDX-License-Identifier: Unlicense

local H = dofile("tests/harness.lua")
local argument_sequences = {
  {},
  {"--help",},
  {"fetch", "--no-logo", "--text-modules", "os,cpu",},
  {"--help-all",},
  {"fetch", "--logo", "NixOS", "--list-modules",},
  {"help", "crop", "detect",},
  {"play", "--audio", "clip.mkv", "--loop", "--size", "6x4",},
  {"frame", "clip.mkv", "--at", "0.08", "--format", "sixels",},
  {"frame", "--size", "80", "--", "--help",},
  {"cache", "clip.mkv", "--rebuild-cache", "--timings", "--decode-threads", "auto",},
  {"crop", "preview", "clip.mkv", "--crop", "32:48:8:0", "--at", "1.5",},
  {"frame", "clip.mkv", "--symbols", "block", "--format", "kitty",},
  {"play", "clip.mkv", "--duraton", "1",},
  {"--file", "clip.mkv",},
  {"--file", "clip.mkv", "--start", "2.125", "--duration", "5", "--fit", "contain", "--layout",
   "right", "--loop-mode", "ping-pong", "--cache-only",},
  {"--file", "clip.mkv", "--frame-at", "5.125",},
  {"--file", "clip.mkv", "--cache-only", "--rebuild-cache", "--timings", "--decode-threads", "auto",},
  {"--file", "clip.mkv", "--decode-threads", "4", "--frame-at", "0.5",},
  {"--file", "clip.mpg", "--audio", "--reverse", "--loop", "--verbose", "--debug",
   "--playback-speed", "0.01", "--fetch-tool", "none", "--fetch-interval", "static", "--fps",
   "23.98", "--refresh-rate", "60", "--cache-workers", "auto", "--cache-buffer-mib", "128",},
  {"--file", "clip.mp4", "--audio-file", "audio.ogg", "--no-audio-sync", "--size", "80x24", "--pad",
   "4:2", "--cell-aspect", "0.50", "--cell-size", "6x12",},
  {"--file", "clip.mkv", "--crop", "32:48:8:0", "--preview-crop", "0.125", "--rotate", "-90",
   "--mirror", "--invert", "--contrast", "1.2", "--brightness", "-0.1", "--saturation", "0",
   "--gamma", "1.2", "--hue", "180", "--sharpen", "3", "--detect-crop",},
  {"--file", "clip.mkv", "--format", "kitty", "--colors", "full", "--fg", "FFFFFF", "--bg", "000000",
   "--fg-only", "--color-space", "din99d", "--symbols", "+block,-dot", "--fill", "·.",
   "--fill-symbols", "braille", "--chroma", "00FF00:0.25", "--passthrough", "tmux", "--threads", "4",},
  {"--file", "clip.mkv", "--dither", "noise", "--dither-mode", "bayer4", "--dither-grain", "4x2",
   "--dither-intensity", "0.5", "--work", "9", "--color-extractor", "median", "--preprocess", "true",
   "--optimize", "reuse-attributes,repeat-cells", "--threshold", "0.8", "--alpha-threshold", "0.75",},
  {"--file", "clip", "--size", "65535x65535", "--crop", "2147483647:1:0:0", "--threads",
   "2147483647",},
  {"--file", "clip", "--symbols", "invalid", "--chroma", "00FF00:",},
  {"--file", "clip", "--color-space", "",},
}

local args = {}
for _, sequence in ipairs(argument_sequences) do
  args[#args + 1] = table.concat(sequence, "\0")
  for index = 3, #sequence do
    if sequence[index]:sub(1, 2) == "--" then
      args[#args + 1] = table.concat({sequence[1], sequence[2]}, "\0") .. "\0" ..
                       table.concat(sequence, "\0", index)
    end
  end
end
local build, runs = arg[1], assert(tonumber(arg[2]))
if build:sub(1, 1) ~= "/" then build = process.cwd() .. "/" .. build end
local cache_header = string.pack("=I8",18)
local frame = function(offset,length,pts) return string.pack("=I8I8d",offset,length,pts) end
local seeds = {
  {"args", args},
  {"cache", {string.pack("=I8",1) .. frame(0,1,0),
    cache_header .. frame(0,8,0) .. frame(8,10,0.05),
    cache_header .. frame(0,7,0) .. frame(7,10,0/0),
    cache_header .. frame(0,1,0):sub(1,-2)}},
  {"settings", {
    '[text]\nmodules = shell,disk\n[module.shell]\nlabel = "Shell"\n',
    '[module.home]\ntype=disk\npath="/home"\nlua="return value"\n',
    '[video]\nfile=clip.webm\nformat=sixels\nloop=false\n[layout]\nvideo=below\n',
    '[video]\nsize=6x4\nmirror=true\nchroma=00FF00:0.25\n',
    '[text]\nlogo=NixOS\nmodules=title,separator,colors\n',
  }},
  {"render", {}},
}
for mode = 0, 3 do
  for pass = 0, 2 do
    for optimization = 0, 2 do
      seeds[4][2][#seeds[4][2] + 1] = string.char(mode):rep(6) ..
        string.char((pass << 3) | (optimization << 1) | (mode % 2), 2, 2, 0, 127, 0, 255, 0, 127)
    end
  end
end

local bitmap = string.char(0, 255, 255, 255, 255, 255, 255, 0)
    .. string.char(6, 175, 162, 208) .. string.rep("\0", 9)
    .. string.char(34, 19) .. string.rep("\0", 31)
    .. string.char(0, 0, 0, 252, 0) .. "Example LCD\n " .. string.rep("\0", 55)
assert(#bitmap == 127)
local checksum = 0
for index = 1, #bitmap do checksum = checksum + bitmap:byte(index) end
local identification = bitmap .. string.char(-checksum % 256)
seeds[#seeds + 1] = {"display", {
  identification,
  identification:sub(1, 127),
  identification .. string.rep("\0", 128),
  identification:sub(1, 127) .. string.char((1 - checksum) % 256),
}}

local function run()
  process.mkdir(build .. "/corpus")
  process.mkdir(build .. "/artifacts")
  local env = {ASAN_OPTIONS="detect_leaks=1:halt_on_error=1", UBSAN_OPTIONS="halt_on_error=1",
               TERM="xterm-kitty", COLORTERM="truecolor", LC_ALL="C.UTF-8",
               XDG_CONFIG_HOME=build .. "/config"}
  for _, item in ipairs(seeds) do
    local corpus, artifacts = build .. "/corpus/" .. item[1], build .. "/artifacts/" .. item[1]
    process.mkdir(corpus)
    process.mkdir(artifacts)
    for index, seed in ipairs(item[2]) do
      if #seed > 0 then H.write(corpus .. "/seed-" .. index, seed) end
    end
    print(("Fuzzing %s for %d runs"):format(item[1], runs))
    io.flush()
    local options = H.concat({build .. "/fuzz-" .. item[1], "-runs=" .. runs,
      "-max_len=4096", "-timeout=5", "-artifact_prefix=" .. artifacts .. "/"},
      {table.unpack(arg, 3)}, corpus)
    local fd = process.open("/dev/null", false)
    local pid = H.spawn(options, env, fd, 1, 2)
    process.close(fd)
    H.equal(H.wait(pid, math.huge), 0)
  end
end

local ok, message = xpcall(run, debug.traceback)
H.cleanup()
assert(ok, message)
