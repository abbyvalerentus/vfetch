DEPENDENCIES
============

Build Tools
-----------
* GNU Make
* C99-compliant compiler (ISO/IEC 9899:1999)
* pkg-config (optional, discovers FFmpeg headers and libraries)

Libraries (Runtime & Development Headers)
-----------------------------------------
* FFmpeg shared libraries and headers (libavformat, libavcodec,
  libavfilter, libavutil, and libswresample)

Audio Output
------------
* Linux uses PulseAudio, ALSA, or JACK when available.
* OpenBSD uses sndio or audio(4). NetBSD uses audio(4).
* FreeBSD and DragonFly BSD use OSS.

Optional Lua formatting
-----------------------
* Build with make LUA_PKG=lua5.4 (or the name your pkg-config uses for Lua).


SPECIFY A DIFFERENT COMPILER
----------------------------

By default, make looks for clang, gcc, then cc.
The build uses C99 and POSIX.1-1996, with XPG4v2 (UNIX 95)
interfaces for Unix file and process support. Terminal sizing and
native audio also use the interfaces supplied by the host OS.
FreeBSD and DragonFly use their native header namespace for C99 and OSS.
To select a compiler:

   make CC=<compiler>

Make adds optimizations and hardening for GCC and Clang. Other compilers
get the required build options only. Set C99_CFLAGS if your compiler
needs a flag to select C99, or THREAD_FLAGS if it needs different
threading options.

Development checks use Lua 5.4 (interpreter and development headers),
FFmpeg's CLI, Clang with its sanitizers, clang-tidy, clang-format, and
include-what-you-use. Run make check and make fuzz. If your Lua interpreter
is named lua54, use make LUA=lua54 check. When exercising FFmpeg decoder
threads under make debug-threaded, link to FFmpeg libraries built with
ThreadSanitizer as well. This lets ThreadSanitizer observe FFmpeg's atomic
frame reference counts.


USAGE
=====

   vfetch
   vfetch fetch --no-logo --text-modules os,kernel,memory
   vfetch fetch --list-modules
   vfetch fetch --logo openbsd
   vfetch play clip.mp4 --loop
   vfetch frame clip.mp4 --at 1.5 --size 60
   vfetch cache clip.mp4 --rebuild-cache --timings
   vfetch crop detect clip.mp4
   vfetch crop preview clip.mp4 --crop 640:360:0:60

With no command, vfetch shows system information and a system logo, or plays
the video selected by the config. The fetch command always shows the static
report. play shows the video alongside system information. frame writes one rendered
frame to standard output. cache prepares the frames and exits. crop detect
prints a --crop argument you can pass to crop preview or play.

Use 'vfetch --help' for the command list, 'vfetch <command> --help' for the
options available to a command, and 'vfetch --help-all' for the full reference.
For example, 'vfetch help crop detect' lists the settings for crop detection.
Place -- before an input path beginning with a dash. Options go before --.

Audio, looping, and the system information panel belong to play. Cache
settings belong to play and cache. Decoder threads apply whenever video
frames are read. Symbol, palette, and multiplexer options depend on --format.


CONFIGURATION
=============

vfetch reads config.ini from $XDG_CONFIG_HOME/vfetch, or ~/.config/vfetch if
XDG_CONFIG_HOME is unset or relative. Put --config <path> before the command
to select another file, or use --config none to use built-in defaults. CLI
values override the file. Video paths use the current working directory for
relative paths and can be overridden by an explicit path.

    [text]
    modules = title, os, kernel, memory, home-disk
    logo = auto
    interval = static

    [module.home-disk]
    type = disk
    path = "/home"
    label = "Home"

    [video]
    # file = "/home/me/Videos/clip.webm"
    format = kitty
    loop = true

    [layout]
    video = left

Use # for whole-line comments. Values can be plain or quoted with single or
double quotes. In quoted values, a backslash escapes the matching quote or
another backslash. Boolean video options use true or false. Video settings
use their long option names without the leading --. Named module instances
can set type, label, and an optional Lua format. Set label to "" to print just
the value. For disk, path selects a mount or directory. For dns, path selects
the resolver configuration file. A custom module uses value for literal text.

    [module.announcement]
    type = custom
    label = "Status"
    value = "Ready"

Set logo to auto to use the detected system, none to omit it, or any name
listed by --list-logos. Colors are enabled on a terminal. Set NO_COLOR=1 for
plain text.

With Lua enabled, a module's lua setting is a Lua chunk. It receives module,
label, and value as strings. Return the full formatted row or nil to hide it.

    [module.memory]
    lua = "return label .. ' -> ' .. value"

Lua exposes basic functions and the string, table, and math libraries.
The format runs with instruction and memory limits.

COMMAND REFERENCE
=================

--file <path>
    Specify the input video by option. With a subcommand you can pass the
    video path as a positional argument instead.

--help, -h
    Show the command list or help for the selected command.

--help-all
    Show every option, including the legacy action flags.

--size <W>x<H> or --size <W>
    Sets the dimensions of the animation output in character cells.
    Format:
      <W>: Automatically calculates the correct height to preserve the video's aspect ratio, based on the --cell-aspect.
      <W>x<H>: Forces the animation to specific dimensions, ignoring aspect ratio.
    Default: 80

--cell-aspect <value>
    Specifies the aspect ratio (Width / Height) of a single character cell in
    your terminal. This is used to calculate the correct image height when only
    the width is provided in --size.
    Most terminal fonts are twice as tall as they are wide. Therefore:
    Default: 0.50

--cell-size <WxH>
    Override the pixel width and height of one terminal cell. Useful for
    pixel graphics if automatic terminal cell sizing is unavailable.

--fit <contain|cover|stretch>
    Choose how the video fills the canvas. Contain preserves its aspect
    ratio with black padding. Cover fills the canvas with a centered crop.
    Stretch fills the canvas by scaling each axis. Default: stretch.

--layout <left|right|above|below>
    Put the video in this position relative to the system information.
    Default: left. With --fetch-tool none the video uses its normal padding.

--pad <X>:<Y> or --pad <int>
    Sets the positioning offset (padding) of the animation relative to the
    terminal's top-left corner.
    X (Horizontal): The number of spaces to indent from the left.
    Y (Vertical): The number of lines to push down from the top.
    Format:
      <X>:<Y>: Sets specific values (e.g., 10:5 shifts 10 spaces right and 5 lines down).
      <int>: Applies the same number to both X and Y (e.g., 5 becomes 5:5).
    Default: 4:2

--fps <value>
    Sets the target FPS for the animation.
    Accepts floating-point numbers with up to two decimal places (e.g., 23.97, 29.98).
    Cannot be higher than video's native FPS.
    Default: Source video's native FPS.

--refresh-rate <value>
    Sets the target refresh rate for the terminal animation in Hz.
    Default: 60
    Values: A positive integer from 1 to 65535
    NOTE: This controls the screen redraw rate, which is independent of the
    video's frame rate (--fps). A high refresh rate will not generate new video
    frames but can make the animation appear more fluid.

--audio [path]
--audio-file <path>
    Use --audio to play the input video's audio or --audio-file to play a
    separate file. The optional path after --audio works with legacy syntax.
    The audio starts with the video. It is cut off or padded with silence to
    fit the video duration during forward playback.

--no-audio-sync
    Time the video using the system's monotonic clock. By default the video
    follows the audio device clock for either audio source. Pause, seek, loop,
    and playback speed still apply to both tracks.

--loop
    Enables infinite looping of the animation. If this flag is not provided,
    the program will play the video once and then exit automatically.

--playback-speed <value>
    Set the speed of both video and audio. Default: 1.0.
    Range: 0.01 to 100.00, with up to two decimal places.
    Playback skips video frames when the source runs ahead of the display
    refresh rate. Slowing down holds frames longer. Audio pitch follows speed.
    Expect distortion and lost detail at extreme speeds.

--start <seconds>
--duration <seconds>
    Select a section of the source video to cache and play. Start is zero
    by default. Omit duration to play to the end. Times accept up to three
    decimal places. Video and audio start at the same source time.

--loop-mode <repeat|ping-pong>
    Enable looping and choose how it repeats. Ping-pong alternates playback
    direction across the selected clip. --reverse starts the first pass
    backwards.

--reverse
    Play cached frames and audio backwards. Works with --loop and
    --playback-speed. Reverse audio is decoded to a temporary PCM cache so
    it can be read backwards and reused across loops.

--text-modules <name,...>
    Select and order modules for fetch or play. Use --list-modules to find
    built-in names. You can also select named instances from the config.
    Some information depends on hardware, the desktop session, and the OS.

--list-modules
    List the built-in system information modules.

--list-logos
    List all logo names and aliases.

--logo <name|auto|none>
    Select the logo for the static report. The default is auto.

--no-logo
    Print the static system information without the logo.

--no-text
    Play video without the system information panel. --fetch-tool none is
    accepted as an alias for existing playback commands.

--text-interval <seconds|static>
    Update the side panel after the given interval. Default: 5.0 seconds.
    Enter a non-negative number with up to two decimal places, or static to
    collect once. Zero refreshes with a 50 ms minimum interval.
    --fetch-interval is an alias.

--verbose
    Enables verbose console output, showing high-level information about
    caching, command execution, and pipeline steps.
    By default, this output goes to stdout. If used with --debug, all verbose
    output is redirected to stderr.

--debug
    Enables highly detailed developer output to stderr for troubleshooting.
    This includes low-level details like worker thread activity and raw command
    outputs on failure.
    This flag also enables --verbose and forces all diagnostic output to stderr.

--format <mode>
    Sets the output format for rendering in the terminal. The fidelity and
    compatibility vary significantly.
    Default: symbols.
    Values:
      symbols: (Default) Renders using Unicode characters.
      sixels:  Renders a high-quality bitmap image.
               Requires a Sixel-compatible terminal (e.g., Xterm, WezTerm).
      kitty:   Renders a pixel-perfect image.
               Requires a Kitty-compatible terminal.
      iterm2:  Renders a pixel-perfect image.
               Requires an iTerm2-compatible terminal.

--passthrough <none|screen|tmux>
    Wrap Kitty or Sixel graphics for the selected multiplexer. Default: none.
    The outer terminal must still support the graphics protocol, and
    passthrough must be enabled in the multiplexer.

VIDEO EDITING
=============

--crop <W>:<H>:<X>:<Y>
    Keep a rectangle of width W and height H at position X,Y in the
    decoded source frame. The origin is the top-left pixel, and the
    rectangle must fit inside the original frame. Applied before rotation.

crop detect <video>
    Sample the video for black bars, print a suggested --crop value, and
    exit. The suggestion preserves the largest content area seen across
    samples. Confirm it with crop preview. Legacy flag: --detect-crop.

crop preview <video> --crop <W:H:X:Y> [--at <seconds>]
    Render a single cropped frame and exit. Requires --crop. With no time
    specified, preview the midpoint. A time may have up to three decimal
    places. Geometry, color and renderer options also affect the preview.
    Legacy flag: --preview-crop [seconds].

frame <video> [--at <seconds>]
    Render one frame and exit. The time is relative to --start and accepts
    up to three decimal places. The default time is the start of the clip.
    The renderer uses the selected crop, fit, color and geometry options.
    Legacy flag: --frame-at <seconds>.

--rotate <degrees>
    Rotate by a multiple of 90 degrees. Positive values turn counter-clockwise.
    Width-only --size uses the rotated aspect ratio. Explicit WxH keeps the
    supplied canvas geometry. Default: 0.

--mirror
    Flip the video horizontally after cropping and rotation.

--contrast <value>
    Adjust contrast from -1000.0 to 1000.0. Default: 1.0.

--brightness <value>
    Adjust brightness from -1.0 to 1.0. Default: 0.0.

--saturation <value>
    Set color intensity from 0.0 (grayscale) to 3.0. Default: 1.0.

--gamma <value>
    Adjust mid-tones from 0.1 (dark) to 10.0 (bright). Default: 1.0.

--hue <degrees>
    Rotate hue from -180.0 to 180.0. Default: 0.0.

--sharpen <value>
    Apply an unsharp mask. Negative values blur. Range: -1.5 to 5.0.
    Default: 0.0.

    Contrast, brightness, saturation, gamma, hue and sharpening accept up to
    two decimal places.

--invert
    Create a photographic negative by inverting the RGB channels.

--chroma <RRGGBB[:similarity]>
    Make colors near an RGB key transparent. Similarity ranges from 0.0
    (exact decoded pixel color) to 1.0, with up to two decimal places.
    Default similarity: 0.15. Example: --chroma 00FF00:0.20.
    The key is applied after the video color adjustments.

CHAFA COLORS, SYMBOLS AND QUALITY
================================

--colors <mode>
    Sets the color mode for the terminal output.
    Values:
      none:  Use the terminal colors with no color escape sequences.
      2:     Use the terminal colors with inverse video.
      8:     Use the 8 standard ANSI colors.
      16/8:  A 16-color compatibility mode that maps to the 8 base colors.
      16:    Use the 16 standard ANSI colors.
      240:   Use a 240-color palette.
      256:   Use the full 256-color xterm palette.
      full:  Use 24-bit truecolor for the highest color fidelity.

--fg <RRGGBB>
    Sets a specific foreground color to be used for all characters. This is
    most effective in 2-color modes but can influence other modes. Color is
    specified as a 6-digit hex string.

--bg <RRGGBB>
    Sets a specific background color. This color will be blended with the
    video's background. Color is specified as a 6-digit hex string.

--fg-only
    Renders only the foreground characters, leaving the background of each
    character cell transparent. This allows the terminal's background color to
    show through.

--color-space <space>
    Specifies the color space to use for calculating color similarity, which
    affects color quantization.
    Values:
      rgb:    RGB color space.
      din99d: A perceptually uniform color space for better visual results.

--symbols <list>
    Controls the set of characters used to render the image.
    You can specify a preset or combine multiple classes with commas
    (e.g., --symbols "block,braille,stipple").

    List of supported values:
      all, none, ascii, braille, space, solid, stipple, inverted,
      block, border, diagonal, dot, half, hhalf, vhalf, quad, sextant, wedge,
      alnum, alpha, digit, latin, wide,
      geometric, technical,
      ambiguous, bad, extra, imported, legacy, narrow, ugly

--fill <symbol-string>
    Fills transparent background areas with repeating characters from the
    provided string. This is not a class selector like --symbols.
    Any valid UTF-8 characters can be used.
    Example: --fill "·." will fill transparent areas with an alternating pattern
    of dots.


--fill-symbols <selectors>
    Select the fill glyphs using Chafa classes or codepoint selectors such as
    solid,stipple. Takes precedence over the literal-character --fill option.

--dither-mode <method>
--dither <method>
    Select none, bayer4 (ordered), floyd-steinberg (error diffusion), or noise.
    Dithering is most useful with a reduced color palette. Default: none.

--dither-grain <WxH>
    Set the dither grain in eighths of a character cell. Each dimension can
    be 1, 2, 4, or 8. Default: 4x4.

--dither-intensity <value>
    Set the strength of the pattern. Enter a non-negative number with up to
    two decimal places. Default: 1.0.

--work <1-9>
    Trade render time for quality. Higher values use more work. Default: 5.

--color-extractor <average|median>
    Select how Chafa extracts colors for each symbol. Default: average.

--preprocess <true|false>
    Allow Chafa to enhance contrast or saturation in applicable modes.
    Can also be written as on or off.

--optimize <mode(s)>
    Choose none, all, or a comma-separated list of reuse-attributes,
    repeat-cells, and skip-cells. The first two compress Chafa's terminal
    sequences. skip-cells omits unchanged symbol rows between frames.
    Default: Chafa's lossless ANSI compression.

--alpha-threshold <0.0-1.0>
    Treat source pixels below this opacity as transparent. Accepts up to two
    decimal places. This also applies to alpha produced by --chroma.
    --threshold uses Chafa's transparency scale and is overridden when
    --alpha-threshold is present.

--threads <-1|0|count>
    Set Chafa's rendering threads for preview and single-worker caches.
    -1 uses Chafa's automatic limit. 0 and 1 render on the calling thread.
    Default: 1. With multiple cache workers, each uses one Chafa thread.
    When the budget leaves room for just one frame, a parallel cache
    request can use up to four Chafa threads unless --threads is set.

--decode-threads <1-64|auto>
    Set FFmpeg's video decoder thread count or let it choose with auto.
    Omit this option to use the decoder's default. Applies to cache generation,
    frame previews, and crop detection. Compatible decoders can use multiple
    threads. MPEG-4 Part 2 uses one thread because of a decoder race.
    This setting applies only to video decoding and shares the existing cache.

cache <video>
    Build or reuse the video cache, then exit. The program skips terminal
    playback, fetch tools and audio setup. Legacy flag: --cache-only.

--cache-workers <1-64|auto>
    Set the maximum number of frames rendered in parallel during cache
    generation. Default: 1. Auto chooses up to four workers based on available
    CPUs and the frame-buffer budget. The actual count can be lower.
    Decoding remains ordered and the same on-disk cache works with any count.

--cache-buffer-mib <1-4096>
    Budget in MiB for decoded frames and rendered results in the worker queue.
    Default: 128. Large frames use fewer workers, with serial rendering as
    the fallback. FFmpeg, Chafa, and the decoder's current frame also use
    memory outside the queue.

--rebuild-cache
    Generate a fresh frame cache for the selected clip and rendering options.
    A previous cache remains available if generation fails or is cancelled.
    Applies to play and cache.

--timings
    Print cache status (hit, miss, or rebuild), total cache preparation time,
    and decode, render, and write times in seconds to stderr. Decode includes
    video filters. Render time sums time across workers and can overlap the
    other stages. A cache hit reports zero for decode, render, and write.
    Run 'vfetch cache <video> --rebuild-cache --timings' for a fresh benchmark.

Frame caches are shared by play, cache, and the original flag syntax when
they select the same clip and effective render settings. Playback options,
thread counts, equivalent option spellings, and settings ignored by the
selected renderer leave the cached frames reusable.

INTERACTIVE CONTROLS
====================

During video playback, these keybindings are available:

* 'q' or 'Q': Quit the program immediately.
* 'p' or 'P': Toggle Pause/Resume.
* Left or Right: Seek backward or forward five seconds, including while paused.


LICENSE
=======

SOURCE CODE
-----------

Original vfetch code, tests, build files, and documentation are released
into the public domain under the Unlicense. See LICENSE for the full text.

Third-party code and data retain their own licenses. In files that combine
original and upstream material, the Unlicense covers the original contributions.
Keep the applicable notices in LICENSES/ when redistributing these files.

DEPENDENCIES
------------

* System probes, logo artwork, and terminal formatting follow Fastfetch 2.72.0 by
  Linus Dierheimer, Carter Li, and contributors. See
  LICENSES/system-probes.MIT for the original MIT notice.
* The POSIX audio playback code follows miniaudio 0.11.26 by David Reid.
  See LICENSES/LICENSE.miniaudio for the MIT No Attribution notice.
* FFmpeg - dynamically linked. The pinned Nix build uses --enable-gpl and
  --enable-version3 and reports GPL-3.0-or-later. The full text is in
  LICENSES/COPYING.GPL-3.0-or-later.
  The FFmpeg source is available at https://ffmpeg.org/download.html#source.
  Other builds may be licensed under the LGPL or GPL, depending on build
  options. See https://ffmpeg.org/legal.html.
* Chafa 1.18.3 by Hans Petter Jansson and contributors. This project includes a
  modified portable renderer derived from Chafa, built into the executable.
  The derived source carries its upstream LGPL-3.0-or-later notices.
  Source: https://github.com/hpjansson/chafa/tree/1.18.3
* Smolscale by Hans Petter Jansson. The included generic scaler uses the
  LGPLv3 option offered by upstream. See LICENSES/NOTICE.smolscale.
* Unicode character data is distributed under the Unicode License v3.
  See LICENSES/LICENSE.unicode.
