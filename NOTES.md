# Buriki One recomp: working notes

## Folder layout
- `buriki.zip`, `hng64.zip`: original dumps (keep untouched)
- `roms/buriki`, `roms/hng64`: extracted copies
- `work/buriki_program_be.bin`: rebuilt main program image (big-endian, 8 MB)
- `tools/`: analysis scripts (`build_image.py` rebuilds the image above)
- `work/buriki_code_80000000.bin`: the 1 MB code block on its own (ROM 0x100000–0x1FFFFF)
- `work/ghidra/`: Ghidra project `buriki` (code loaded at 0x80000000)
- `third_party/`: toolchain (see below)
- `recomp/`: N64Recomp config (`buriki.toml`), generated C (`generated/`), the hand-written
  runtime (`runtime/`), and the built `buriki.exe`
- `work/recomp_rom.bin`: game code + BIOS joined into the single ROM file N64Recomp reads

## Toolchain (set up 2026-11-09, all in `third_party/`, nothing installed system-wide)
- `N64Recomp/` (commit 598ce20), built with clang: `N64Recomp/build/N64Recomp.exe`.
  Supports "raw ROM + symbols file" input (`[input] rom_file_path` + `symbols_file_path`),
  which is our route since there's no ELF.
- `mame/`: sparse checkout (commit d077ea2) holding only `src/mame/snk/hng64*` (driver,
  3D, sprites, video, audio) plus the MIPS, NEC V-series and TLCS-870 CPU cores.
  This is the hardware reference.
- `ghidra_12.2_PUBLIC/`: needs Java 25. It's pointed at `jdk-25.0.5+8/` via
  `support/launch.properties`. Headless runs:
  `support/analyzeHeadless.bat`, with scripts in `tools/ghidra_scripts/`.
  The first auto-analysis of the code block found 2,118 functions; the list is in
  `work/ghidra_functions.txt`.
- Downloads were checked against the published SHA-256 checksums. The installer zips are
  in `third_party/downloads/` (safe to delete).

## Findings (2026-11-09)

### BIOS (`hng64.zip`)
- `brom1.bin` (plus the `bios_us` / `bios_export` / `bios_korea` variants) is 512 KB of
  big-endian MIPS code. The CPU starts executing at its first byte (reset vector 0xBFC00000).
- The game calls BIOS services through a jump table at 0x9FC08000 (BIOS + 0x8000).
  So the recomp must either recompile the BIOS too or reimplement those services by hand.
- `tmp87ph40an.bin`: I/O microcontroller (inputs/coins).
- `rom1.bin`: starts with "POF", so it's an Altera FPGA configuration file. It's hardware
  config, not code.
- `from1.bin`: blank (all zeros).
- `lvs-*.u2/u3`: small 256-byte EEPROM/config chips.

### Game program (`007pr01b` + `007pr02b`)
- These two ROMs interleave in 16-bit chunks. Read the result as little-endian 32-bit words
  and byte-swap to get normal big-endian MIPS code.
- Header: "Buriki One" at 0x0, "HYPER NEOGEO64" at 0x60, boot code at about 0x88.
- **Main game code is ROM 0x100000–0x1FFFFF (1 MB, about 2,800 functions).** Calls in it
  point to addresses 0x100000 lower, so this block is copied to the start of RAM
  (0x80000000) and runs from there. 966 of 1,161 call targets match that rule.
- The rest of the 8 MB is data.
- `007pr03a`–`06a` don't decode as code under any byte order. They're data
  (models, animations, or similar).

### Graphics/sound ROMs
- `sc` = tilemaps, `sp` = sprites, `tx` = 3D textures, `vt` = polygon data,
  `sd` = sound program and samples.

## First recompile (2026-11-09): done

Rebuild everything with `tools\build_recomp.ps1` (add `-Ghidra` to redo function discovery).

1. Ghidra auto-analysis, then `tools/ghidra_scripts/SeedAndExport.java`. That script adds
   every call target, plus the code right after each return, as function entries.
   Result: **2,811 functions**, and the code ends at 0x800D1498. Everything after that in
   the 1 MB block is data.
2. `tools/make_symbols.py` writes `recomp/buriki.syms.toml`: one section at
   vram 0x80000000, with each function cut at the next one's start.
3. `tools/find_kernel_funcs.py` found only **3 functions** using CPU control instructions
   N64Recomp can't translate (listed in `recomp/kernel_funcs.txt`). They're marked
   `ignored` in `recomp/buriki.toml`, with placeholders in `recomp/runtime/kernel.c`:
   - `func_800C2420`: exception handler (reads Cause/EPC)
   - `func_800C5C90`: TLB setup (not needed with a flat memory map)
   - `func_800C5D30`: reads the cycle counter. The placeholder *assumes* it returns in v0;
     confirm in Ghidra.
4. N64Recomp translated all 2,808 remaining functions with no errors (about 22 MB of C in
   `recomp/generated/`). Its only messages were 4 notes about tail calls.
5. clang compiles all of it with no errors. `recomp/buriki_linktest.exe` links and runs.
   It does **not** start the game yet.

What the generated code expects from the runtime (placeholders in `recomp/runtime/stubs.c`):
`get_function` (function-pointer lookup table), `cop0_status_read/write`, `switch_error`,
`do_break`, `pause_self`, `recomp_syscall_handler`.

Not yet verified:
- Whether every function boundary is right. A wrong split usually shows up later as a
  crash or a jump-table error. The boot step will expose these.
- The float mode (`uses_mips3_float_mode`). It's left at the default; check the FR bit
  the BIOS/game writes to Status.
- Code outside this 1 MB block: the BIOS services at 0x9FC08000, plus any code the game
  loads elsewhere at runtime.

> Corrections from step 3: the float mode *is* FR=1, and the game *does* call BIOS services.
> The 3 placeholder kernel functions are now real implementations (`runtime/kernel.cpp`),
> and `func_800C5D30` turned out to be the random number generator. See below.

## Step 3, boot to the main loop (2026-11-09): done

Build: `tools\build_recomp.ps1`. Run headless: `tools\run_recomp.ps1 -Frames N` (log in
`recomp\run.log`). Exe options: `--frames N`, `--ticks-per-frame N`, `--io-log N`,
`--trace-io`, `--roms DIR`.

**Result:** the game boots and runs its frame loop for 3,600+ frames (one minute of game
time) with no errors. Vblank (irq 0) and "3D list processed" (irq 3) interrupts are
delivered. The game uploads its sound program and starts the sound CPU, initialises save
memory, video registers, tilemaps and palette, and starts sending 3D display lists around
frame 770. Two runs give an identical RAM fingerprint: **fully deterministic**.
Nothing is shown on screen yet (no renderer), so "how far into attract mode" is unverified.

### How booting works (from BIOS 0xBFC06444)
- The cart header gives the copy: +0x50 source (0x04100000), +0x54 destination (0),
  +0x58 word count (0x340000 = 13 MB). So RAM 0x80000000-0x80D00000 = cart 0x100000+.
- Then the BIOS copies its service block (BIOS 0x8000-0xBFFF) to RAM 0x80004000. The game
  ROM has zeros there.
- It jumps to header +0x5C = **0x80008000** (sets sp=0x80400000, gp=0x800F11D0, copies data,
  clears BSS, calls main at 0x800080B0). The heuristics missed this entry point, so it's
  listed in `tools/extra_functions.txt`.
- The runtime does these copies itself (`hw_boot`) and skips the BIOS self-tests.
- CPU state the BIOS leaves: Status = 0x34000000 (CU1, CU0, **FR=1**), FCSR = 0x01000000.

### Memory map (`runtime/hw.cpp`, from MAME `main_map`)
Physical: RAM 16 MB @0, cart 32 MB @0x04000000, sysregs @0x1F700000 (irq ctrl +0x1100,
DMA +0x1200, RTC +0x2100), nvram @0x1F800000, I/O dualport @0x1F808000, BIOS @0x1FC00000,
sprites @0x20000000, tilemaps @0x20100000, video regs @0x20190000, palette @0x20200000,
tcram @0x20208000, 3D list @0x20300000, framebuffer @0x30000000, sound RAM @0x60000000,
sound comms @0x68000000. Everything above 0x1FFFFFFF is reached through the TLB, which the
game sets up (19 entries; e.g. 0xC0000000 -> 0x20000000, 0xE0000000 -> 0x60000000).

### Runtime design
- **Memory**: generated code is compiled as **C++** so `MEM_W(...)` etc. become proxy objects
  (`runtime/hw_mem.h`). RAM through KSEG0/KSEG1 is an inline fast path; everything else goes
  to `hw_read*/hw_write*` (TLB, then device registers or memory areas). Storage is
  host-native 32-bit words, like N64Recomp. `runtime/recomp.h` is generated from
  N64Recomp's header by `tools/make_recomp_header.ps1`.
  `tools/fix_generated.py` makes the output valid C++ (it splits `jr_addend` declarations).
- **Time**: deterministic "ticks" = function entries + branch labels (the fix-up script adds
  `HW_LABEL_TICK()` after every label, so loops without calls still advance time).
  One frame = 50,000 ticks (`--ticks-per-frame`). This number is a guess and not tuned.
- **Interrupts**: at those safe points, if an irq is pending and Status has IE + IM2 with no
  EXL, the runtime saves the whole CPU context, calls the game's dispatcher
  `func_800C2B20` (it reads the level at 0x1F701104 and jumps through the table at
  0x80000400), then restores the context. Buriki's handlers: vblank 0x800C49C4, etc.
- **Float mode**: FR=1, so `uses_mips3_float_mode = true` and `ctx->f_odd = &ctx->f1.u32l`.
  Getting this wrong (the N64 value `&f0.u32h`) made odd float registers read garbage:
  that was the NaN bug.
- **NaN checks** log instead of aborting (`[nan]` lines); there are none now.
- **Diagnostics**: `[io]` first access to each hardware address, `[tlb]`, `[dma]`,
  `[sound]`, `[io-mcu]`; a summary table at exit. A watchdog reports a hang after 3 s.
  On a fatal error it prints the last 64 functions entered.

### BIOS services
The game calls the RAM copy of the BIOS services through function pointers (e.g.
0xA0005B24 = BIOS 0x9B24, cache flush). `runtime/stubs.cpp:get_function` maps
0x80004000/0xA0004000/0x9FC08000/0xBFC08000 + offset onto one copy at 0x9FC08000.
The BIOS is hand-written assembly that N64Recomp mis-parses in places, so the `.bios`
section in `tools/sections.py` only includes listed functions (`only=`). All 4 listed so far
use CPU control instructions and are hand-written in `kernel.cpp` (TLB write, cache
control). If the game calls another service, the runtime stops with
"indirect call to ..."; add it to `only=` (or hand-write it).

### Kernel functions (`runtime/kernel.cpp`, listed `ignored` in `buriki.toml`)
`func_800C2420` crash screen (stops with a report), `func_800C5C90` TLB write,
`func_800C5D30` random number generator (uses a tick-based Count, so it's deterministic),
`func_9FC08100` BIOS TLB write, `func_9FC09300` BIOS TLB setup, `func_9FC09B04` and
`func_9FC09B24` cache control (no-ops). The build fails if `find_kernel_funcs.py` finds one
that isn't in the ignored list.

### Known gaps (next steps)
- **I/O MCU** isn't emulated. The game polls dualport 0x002 twice a frame; it reads 0
  (probably "no buttons"). The MAME hack for dualport 0x600 (= 1, fighting board) is in.
- **Sound CPU** isn't emulated. The game uploads 1 MB to sound RAM, turns the V53 on and
  polls the sound latch at 0x68000006 every frame; it appears to time out gracefully.
- **No video output** yet: that's step 4.
- Ticks per frame is untuned; if the game needs more work per frame than that, vblank cuts
  in early (gameplay would run slow, not break).

## Step 4, pictures (2026-11-09): done

`recomp\buriki.exe` opens a 1024x896 window (512x448 doubled) at ~59.43 Hz. Esc or closing
the window quits. Headless + frame dumps: `tools\run_recomp.ps1 -Frames N -Extra
'--dump-dir DIR --dump-every 60'`, and `tools\contact_sheet.py DIR out.png [div] [cols] [first] [last]`
turns the .bmp dumps into one PNG.

**Result:** the whole attract sequence draws correctly: HNG64 logo, warning, SNK logo, title,
the fighter intros ("KARATE", "SUMO WRESTLING") with **textured, lit 3D fighters**, arena,
ring floor, and blended Japanese text overlays. Headless speed is ~160 fps, so a window has
plenty of headroom. The RAM fingerprint at frame 3600 is unchanged from step 3, so rendering
has no effect on game logic.

### Renderer (`runtime/video.cpp`, `runtime/video3d.cpp`)
- A port of MAME's `hng64_v.cpp`, `hng64_sprite.ipp`, `hng64_3d.ipp` and the triangle /
  clipper parts of `devices/video/poly.h`, without MAME's tilemap/gfx/bitmap classes.
  Function names match MAME for side-by-side comparison. **Licence: MAME's hng64 files are
  LGPL-2.1+ (poly.h is BSD-3), so these two files carry that licence.**
- Graphics ROMs are loaded and arranged the way MAME's `ROM_START(buriki)` does: scroll tiles
  are 16-bit interleaved plus `hng64_reorder`, sprites are 32-bit interleaved, textures are 16
  pages of 1024x1024, and vertex ROMs are 3-way word-interleaved little-endian.
- Tiles and sprites are decoded on the fly from MAME's gfx_layout bit offsets (nothing is
  pre-decoded). Palettes, including both fade palettes and the 16-brightness 3D palette, are
  rebuilt once per frame from palette RAM + tcram.
- The whole frame is drawn at vblank (MAME can split mid-frame on raster interrupts; Buriki
  hasn't needed that so far). The 3D display list is rendered on each upload to 0x20300200,
  as MAME does. The 3D buffers are cleared at vblank when tcram 0x50 bit 16 is set.
- Sprite-clear registers (0x2000D800-0x2000EFFF) are implemented in `hw.cpp`.
- Output: a plain Win32 window (StretchDIBits), with no extra libraries.

### Fix: "how to play" 3D window (deviation from MAME, 2026-11-09)
The projection packet (0x0012) words 10-13 are the 3D window in screen pixels from the screen
centre. Every scene sends full screen (+-256 x +-224), except "how to play": right 0x60,
left -0xE0, top 0x90, bottom -0x60 (screen x 32-352, y 80-320, the framed monitor), and words
1-2 = -0x40, +0x18. MAME stretches the window over the whole screen (fighters ~1.7x too big,
outside the frame). We project at normal scale, shift the image by words 1-2 (x, and y up),
and clip to the window (`setCameraProjectionMatrix` in `video3d.cpp`). Checked against
hardware footage the user supplied: the fighters now sit centred in the frame, feet on the
health-bar line. Sample frames outside how-to-play are byte-identical before and after.
Debug: set env `BURIKI_LOG3D=1` to log each distinct projection packet.

### Known gaps / next steps
- MAME's own known HNG64 graphics inaccuracies carry over (some blending/priority guesses,
  the "how to play" 3D position).
- No raster-interrupt mid-frame splits.
- **No input** yet (the I/O MCU isn't emulated). **No sound** (the V53 + L7A1045 DSP aren't
  emulated).
- Enhancements (high resolution, widescreen) need the 3D side moved to a GPU or a
  higher-resolution software path. The current renderer is the accurate baseline to
  compare against.

## Step 5a, controls (2026-11-09): done

**Result:** coin -> title -> PLAYER SELECT -> VS -> READY -> a full match works, tested both
with a script and by keyboard.

- **I/O board** (`runtime/io_board.cpp`): runs the real TMP87PH40AN firmware on a TLCS-870 core
  (`runtime/iomcu/`, ported from MAME by a helper agent; BSD-3). Wiring follows MAME's ioport
  handlers: port 1 selects one of 8 input ports read on port 3; port 7 drives the dual-port RAM
  address counter, and its bit-7 falling edge raises main-CPU irq 17; port 0 is the data. A
  main-CPU write to 0x1F7021C4 pulses the MCU's INT0. The MCU gets 8 MHz worth of cycles from
  the tick clock (`io_board_run` every 256 ticks and before any dual-port access), so it stays
  deterministic. Its power-on RAM test takes ~1 s of emulated time; the game waits for it.
- **Controls** (`runtime/input.cpp`), sampled once per frame at vblank:
  P1 arrows + Z X C V, start 1, coin 5. P2 R F D G + A S Q W, start 2, coin 6. Service 9,
  Test F2. XInput gamepads 1/2: stick/d-pad, X Y A B = buttons 1-4, Start, Back = coin.
  Coins are short pulses, like MAME's PORT_IMPULSE.
- **Scripted input** for tests: `--input-script "1300=coin1;1306=;1400=p1start;1406="`.
  From each frame on, exactly the listed controls are held.

## Step 5b, sound (2026-11-09): done

**Result:** music and effects play through the speakers (Windows waveOut, no extra
libraries). `--wav FILE` records them and `tools\wav_stats.py FILE` prints the loudness over
time. Two runs give a byte-identical WAV and the same RAM fingerprint.

- **Sound CPU** (`runtime/audiocpu/`): NEC V53A (V33A core + TCU/ICU/DMAU/SCU), ported from
  MAME by a helper agent (BSD-3). It runs the sound driver the game uploads ("Sound Driver
  Ver 1.15").
- **Sound chip** (`runtime/l7a1045.cpp`): L7A1045 L6028 DSP-A, a port of MAME's (BSD-3). It
  has 32 voices at 44.1 kHz. Only the stereo pair is mixed; the rear and subwoofer sends are
  dropped.
- **Board glue** (`runtime/sound.cpp`, after MAME `hng64_a.cpp`, LGPL):
  - The V53 sees 16 x 64 KB banks of the 2 MB sound RAM. That RAM is the main CPU's
    0x60200000 area, and V53 byte B = main-CPU byte 0x60200000+B.
  - I/O map: 0x00-0x0F sound chip, 0x100-0x10F mailboxes, 0x200-0x21F bank select.
  - Interrupts: timer 2 -> IRQ2; a main-CPU write of 1 to 0x68000008 -> IRQ5, cleared by
    the V53 writing port 0x10A.
  - 0x6F000000: 0x55AA starts the sound CPU, 0xAA55 holds it.
- **DMA:** the sound chip raises a DMA request every 64 of its clocks (60.47 V53 clocks)
  while DMA is on. **Getting this wrong was the "silent" bug**: at 8 samples per request, the
  driver's sample-RAM clear took 12 s, so the game gave up on sound. Unlike MAME, 16-bit DMA
  memory reads are also bound, so 16-bit transfers carry real data.
- **Timing:** the V53 gets 32 MHz from the tick clock. The chip's output time comes from the
  V53 cycle count, and the chip catches up before every register access (MAME
  `stream->update()`).
- **Debug:** set env `BURIKI_LOGSND=1` to log mailbox traffic, chip control writes, and a
  status line every 30 frames.
- **Speed:** ~79 fps headless with sound (needs 59.4). The V53 interpreter is now the biggest
  cost; it can be optimised if it ever gets tight.

## Step 6b, high-resolution 3D (2026-11-09): done

Display > Graphics: Enhanced (default) or Original; F9 toggles. Quality Auto renders the 3D at
the window's resolution; the presets render the 512x512 buffer at 2x-8x.

- **Recording** (`video3d.cpp`, `hd3d.h`): every polygon the software rasteriser draws is also
  recorded as triangles with full-precision window x/y, depth, clip w, s/t, light, and its
  palette/texture parameters and clip rectangle. `video3d_hd_snapshot()` copies the list when a
  frame is finished, before the vblank clear, so the pause menu can redraw it.
- **GPU** (`hd3d.cpp`, Direct3D 11 via the front end's `hd_hook.h`):
  - The texture ROM goes to the GPU as an R8_UINT array; the 16-brightness 3D palette is
    uploaded each frame.
  - The 3D pass uses the same page/wrap/scroll maths and the same 16-bit colour rule as MAME,
    with a depth test (less) and 4x MSAA. Enhanced also smooths textures: a palette-aware
    bilinear filter that weights out transparent texels.
  - Shaders are compiled at start-up with Windows' d3dcompiler_47.dll.
- **2D split** (`video.cpp`): with Enhanced on, `screen_update` copies the picture before the
  3D into `g_below`. It then draws the front layers a second time into `g_over`, recording
  how each pixel combines with what's behind (alpha FF opaque, C0 50%, 80 additive).
- **Composite** (`hd3d.cpp`): below -> 3D (50% where the hardware blends) -> front layer, with
  MAME's 3D row/scroll mapping. The 2D follows the screen filter (Sharp = nearest, Smooth =
  bilinear).
- The software 512x448 picture is still made every frame. It's used for dumps, for Original
  mode, and whenever the screen can't be split (screen off).
- **Checked:** the intro and the how-to-play screen (viewport + offset) match the software
  picture's layout, with smooth 3D edges and textures. Full 59 fps either way on an RTX 5070 Ti.
- Widescreen and menu art: done, see "Widescreen" and "Menu art" below.

## Review, 2026-11-10

Checked:
- **8-minute scripted play** (`recomp/soak_script.txt`, pseudo-random moves): character
  select, several matches, VS screens, continue, game over, title, new credit, result
  screen. No crashes, hangs or NaNs.
- **CPU budget:** with `BURIKI_LOGVBL=1`, every vblank in fights lands in the idle loop
  `func_800C5C20`, so 50,000 ticks/frame is enough and the game never drops frames. Only scene
  loads (big clears) run past a vblank.
- **Speed** (`[perf]` lines): fights ~100 fps headless with sound, after the parallel 2D
  renderer. The sound board (V53 interpreter) is now the largest cost, ~40%.
- **How-to-play gauges:** present in arcade footage too.

Resolved from the game's own register writes (2026-11-10), without arcade footage:
- **Intro discipline-name screens: FIXED.** The fade register per background group is
  chosen by tcram 0x14 bits 16-17 (bit 16: group L0 uses fade 1; bit 17: group L1 uses fade 1).
  MAME hard-codes the 0001 case. On the style intros the game sets 0007 and loads fade 1 with
  full black, so the arena now fades out behind the title, portrait and 3D fighter. Only those
  5 screens change across the attract loop and 12,000 frames of play. Details in
  `video.cpp` (tilemap_draw_roz_core_line); `BURIKI_MAME_FADE=1` restores MAME's mapping.
- **Fighter entrance "door run": nothing to fix.** Projection words 14-15 hold one value for
  the whole entrance while the camera moves and zooms, so they aren't camera data; most likely
  leftovers in the packet. The renders look right.

Diagnostics for this kind of work: `BURIKI_LOGVID=1` (video/transition register changes per
frame), `BURIKI_HIDE_TM=mask` (hide tilemap layers), `BURIKI_LOG3D=1` (projection packets).

Known gaps (graphics: carried over from MAME's own unknowns, see hng64_v.cpp/hng64_3d.ipp):
- **Tile animation:** the enable bit (videoregs[1] bit 16) is a guess.
- **Sprite-vs-3D priority:** a few doubtful cases.
- **Mosaic + line-scroll:** the interaction is unknown.
- **Raster interrupt (irq level 1):** not generated. Buriki's handler (0x800C4748) only acks
  it, so it has no effect.

Other gaps:
- RTC reads 0 (the operator menu clock).
- The I/O board's serial EEPROM uses MAME's dualport 0x600 hack.
- Sound: the rear/sub outputs and the L7A1045 delay effect aren't implemented (MAME doesn't
  have them either).
- (Installer and player README: done, see "Installer" below.)

## Roadmap

1. **Toolchain**: N64Recomp (MIPS to C translator), Ghidra (disassembler), and a MAME
   build to use as the reference.
2. **First recompile**: turn the 1 MB code block (and the BIOS) into C that compiles,
   even if nothing runs yet.
3. **Boot to a log**: memory map, BIOS calls, and interrupts, until the game reaches
   its main loop. Compare against MAME traces.
4. **Pictures**: port MAME's HNG64 renderer as a correct software baseline.
5. **Sound and input**: emulate the sound CPU and chip, and map controllers through SDL.
6. **Enhancements**: GPU renderer for high resolution and widescreen, then extras.
7. **Netplay/rollback (later)**: the groundwork is keeping all game state in one memory
   block that can be saved and restored, and keeping timing deterministic.
   Plan for that from step 3 on.

## Step 6a, front end (2026-11-09): done

Ported from ReLayer's PC front end (MIT; `recomp/runtime/frontend/`, licence in `LICENSE-ReLayer.txt`).
The build compiles `frontend/` with the other runtime subfolders and links d3d11, dxgi and ole32.

- **Presentation** (`fe_d3d11.cpp`, `fe_window.cpp`): Direct3D 11 flip-model swap chain, GDI fallback
  (`BURIKI_FORCE_GDI=1` to try it). Window / borderless / exclusive full screen (Alt+Enter, F11), window
  sizes, monitor, picture shape (4:3, stretch, whole multiples of 448 lines), filter (sharp, smooth,
  scanlines at 224 line pairs), FPS counter. Pacing: the arcade's 59.43 Hz timer by default; "Display
  vsync" in the menu locks to a ~60 Hz display (1% fast).
- **Pause menu** (`menu.cpp`, `fe_menu_host.cpp`): Tab / Esc or Back + Start. Esc no longer quits; quit
  from System or by closing the window. The pause is inside `video_frame`: `fe_present_frame` loops
  (present, menu, messages) without returning, so no emulated time passes; waveOut is paused meanwhile;
  controls are kept from the game while it's open and until the closing button is released. The watchdog
  in main.cpp also watches `fe_activity()`, so a long pause isn't reported as a hang.
- **Settings**: `settings.ini`, `controls.ini` (keys + pad buttons per player), `nvram.bin` next to the exe.
  Headless runs ignore the region (Japanese BIOS as before) and keep no save memory unless `--nvram FILE`.
- **Region** (menu Game page): Japan `brom1.bin`, USA `bios_us.bin` (default), World `bios_export.bin`;
  applies after restart. **Restart** relaunches the exe with the same command line.
- **Save memory** (`fe_nvram.cpp`): the 16 KB nvram at 0x1F800000, big-endian in the file; loaded after
  hw_init, saved when changed (checked once a second) and at exit. Checked: a second run loads it and the
  game's counters carry on (bytes 0x2087 / 0x20B3 went 1 -> 2).
- **HD hook** (`frontend/hd_hook.h`): `fe_set_hd_draw(fn)`; when set and Graphics = Enhanced, `fn(rtv, x, y,
  w, h)` draws the picture area and the scanlines, menu backdrop, menu and FPS counter go on top.
- **Tests**: `--menu-test PAGE[:pad] --menu-test-at F --menu-shot X.bmp` (pages display audio controls game
  system capture none toast pause), `--test-keys "N:key,..."`, `--set key=value`. The 2400-frame scripted
  run (`1300=coin1;1306=;1400=p1start;1406=`) still gives RAM fingerprint 465E4B3381689AC5, headless and
  windowed with a 4 s menu pause at frame 1350.

## Menu art (2026-11-10): done

The pause menu shows one of the ten fighting-style portraits from the attract mode's style-intro
screens, a different one each time it opens (shuffled rounds, never the same twice in a row).

- **Nothing is shipped.** `runtime/menu_art.cpp` holds only recipes: each portrait's sprite tile
  numbers and block positions, as the game's own sprite list has them. At start-up (after
  `video_init`, ~instant) `video_build_sprite_picture` builds the pictures from the player's sprite
  ROMs with the 256-colour palette at **cart offset 0x3C3440**. The game loads that palette into
  bank 4 for these screens and dims entries 209-223 to ~62%. We use the undimmed ROM colours.
  The 0x3C0400 table only shares the first 17 UI colours.
- How they were found: `BURIKI_SPRITES=<frame>` on each style intro. The portrait is the chained
  block at depth 0x2F5. `tools/find_palette.py` and `tools/find_colours.py` search the cart for a
  captured `[pal N]` palette.
- `BURIKI_DUMP_ART=<dir>` saves them as `portrait_NN.bmp`.
- Front end (`fe_ui_d3d11.cpp`):
  - one texture per portrait; their black backdrop is made see-through;
  - drawn whole at full panel height against the right edge (the 432-wide Professional
    Wrestling one is cropped on the left), under a lighter gradient than photo art gets;
  - `uip_art_next()` runs on each menu open;
  - a `menu_art.png`/`.jpg` next to the exe still replaces them (drawn to cover the panel).
- The eighth portrait (second loop, third style) is Aikido (confirmed by the user). Names aren't shown anywhere.

## Widescreen (2026-11-10): done

Display > Picture shape > **Widescreen** (`picture_shape=3`, needs Enhanced graphics). Fights and
the arena demo scenes fill the window's shape, from 4:3 up to 21:9. Everything else (title,
player select, VS, bracket, how to play, style intros) stays 4:3 in the middle. The HUD keeps its
arcade position. In a window, the window sizes become 16:9 at the same height.

What the game's picture is made of decided the design: in fights **only the fighters are 3D**. The
arena, crowd and floor are 2D tilemaps (the floor is a "line mode" perspective tilemap).

- **2D** (`video.cpp`): the tilemaps are 1024+ pixels wide and the hardware shows a 512-pixel
  window of them. With widescreen on, the two HD layers are drawn 912 wide (`HD_WIDE_MARGIN` =
  200 extra columns each side) by carrying the same per-line maths past the screen edges.
  - Sprites get the same margin (their x is 10-bit signed, so nothing wraps into view).
  - The back layers are drawn once, wide; the normal 512x448 picture starts as their middle 512
    columns, so it costs little extra.
  - Mosaic blocks are still counted from screen x = 0. Without that the 4:3 picture changed by a
    few hundred pixels near the horizon.
- **3D** (`video3d.cpp`): each polygon is also clipped to a view 4x wider than the screen
  (`polygon::hd`) and that copy is what the GPU gets. The software rasteriser still uses MAME's
  clip. The GPU clips to what it shows.
- **GPU** (`hd3d.cpp`): `wide` = output shape / (4/3). The 3D target is `wide` times wider and
  the vertex shader divides x by it. The compositor samples the 2D layers with the margin.
- **When it goes wide** (`wide_scene`): a line-mode tilemap is enabled and not faded to black
  (`HdLayers::arena`), and every polygon uses the full-screen window. The fade test keeps the
  style intros 4:3: their arena is blacked out and the opponent waits just off screen.
  `BURIKI_WIDE_ALWAYS=1` widens everything, which shows why the flat screens don't: their
  tilemaps wrap around and repeat in the margins.
- **Front end**: `picture_rect_wide` (as tall as the 4:3 area, up to 64:27 wide). If the HD
  renderer can't draw the frame, the normal 4:3 picture is shown.
- **Checked:**
  - The software picture is byte-identical with widescreen on and off (40 frames over the first
    6000 of the soak script, windowed), and headless still matches `frames_soak_ref`.
  - 15000-frame soak in 16:9: fights, READY/FIGHT, K.O., replay, winner, bracket, VS, continue.
  - 21:9 window with scanlines.
- **Known:** the winner banner's dark bar is only 4:3 wide.
- **Possible, not seen in testing:** a sprite that slides in from off screen would first appear
  inside the margin, at its starting position.
- **Test options added:** `--shot-every N --shot-dir DIR` (window screenshots),
  `BURIKI_WINDOW=WxH` (any window shape).

## Installer (2026-11-10): done

`python tools/install/make_package.py` makes `dist/ReBuriki-Setup/` and `dist/ReBuriki-Setup.zip`
(311 MB unpacked, 78 MB zipped). Modelled on ReLayer's installer (`tools/install` in D:/ReLayer).
The package has **no ROM data and nothing made from the ROMs**: Setup builds the game on the
player's PC from their own `buriki.zip` and `hng64.zip`.

- **Names** are in one place, `tools/install/product.py`: product "ReBuriki", exe `ReBuriki.exe`,
  version 0.1.0, publisher QuietClubGames. The user confirmed the name ReBuriki (2026-11-10).
- **Package contents:** `Setup.exe`, `README.txt` (player guide), `licenses/`, and `files/`:
  - `python/`: trimmed Python, standard library only;
  - `clang/`: 64-bit clang++ from llvm-mingw with the C++ and Windows headers and libraries;
  - `n64recomp/`: `N64Recomp.exe` and its `recomp.h`;
  - `source/`: the tracked build inputs (`recomp/runtime`, `recomp/buriki.toml`, the build tools,
    `tools/data`).
- **`Setup.exe`** (`setup_win32.c`, adapted from ReLayer's): two ROM rows, install folder,
  shortcuts, progress from the build's `@@progress` lines, `setup.log`, per-user "Apps" entry,
  and `Uninstall.exe` (asks whether to keep settings). It finds the zips next to itself, one
  folder up, or in Downloads. Test switches: `/rom= /bios= /dest= /silent /noshortcuts
  /noregister /shot=`.
- **Look (2026-11-10, asked for by the user):** dark, in the pause menu's colours. Only the text
  boxes and buttons are Windows controls (buttons and tick boxes owner-drawn); labels, hints,
  progress bar and status are painted over a cached background. The title bar is dark on
  Windows 10 2004+.
- **Setup picture:** `setup_art.png` (or .jpg/.webp) in the repo root becomes
  `files/setup_art.png`, shown full height down the right of the window under a dark overlay
  that fades it into the panel. The window widens to fit the picture's shape. Without the file
  the window is the plain dark column. The picture is official Buriki One artwork; the user
  chose to keep it in the repository and the package (2026-11-10).
- **Icon:** `icon_art.png` (or .jpg/.webp) in the repo root becomes the icon of `Setup.exe` and of
  the game: on a black rounded tile, with a thin light outline so the logo's dark navy lettering
  shows against the black. Without the file it's the plain "B1" icon. It is the official
  Buriki One logo, kept in the repository like `setup_art.png` at the user's choice.
- **`build_from_rom.py`** (also runs on the dev machine with the tools on PATH):
  1. finds the 33 game files and 4 system files by size + CRC-32, whatever they're named
     (`brom1.bin` and `tmp87ph40an.bin` required; `bios_us.bin`, `bios_export.bin` optional);
  2. cuts the code images, makes the symbols, runs N64Recomp and `fix_generated.py`;
  3. compiles 60 files in parallel (generated code -O1, runtime -O2) and links `-static
     -mwindows` with icon and version details;
  4. runs the new exe headless for 300 frames as a boot test;
  5. moves the ROM data to `<dest>/roms` and copies the exe.
  Everything is written under `<dest>\_build` (removed afterwards); the source is only read.
- **Function lists** are now tracked in `tools/data/functions_game.txt` and `functions_bios.txt`
  (addresses only, from Ghidra), so a build needs neither Ghidra nor Java. `BURIKI_WORK` points
  the symbol tools at a scratch folder. `make_recomp_header.ps1` became `make_recomp_header.py`
  (same output).
- **Runtime changes for an installed game** (`main.cpp`, `hw.cpp`):
  - the ROM folder defaults to `roms` next to the exe, else one folder up (the source tree);
  - with no console, output goes to `buriki.log` next to the exe (previous run:
    `buriki.old.log`), and a fatal error or crash shows a message box.
- **Licences:** `LICENSE.md` (a draft: MIT for the project's own code, MAME-ported files keep
  LGPL-2.1+ / BSD-3-Clause, ReLayer and N64Recomp parts MIT) and `licenses/`.
- **Checked:**
  - Unzipped the package to a clean temp folder and ran Setup silently with PATH cut down to
    Windows' own folders: installed in ~10 s on this 28-thread PC.
  - The installed exe imports only Windows DLLs. Its frames at 600-3000 of the soak script are
    byte-identical to `frames_soak_ref`. A windowed widescreen run wrote `buriki.log`.
  - Wrong sets give plain messages (not Buriki One; system ROMs missing; files missing).
- **Not tested:** a normal interactive install (shortcuts, the Apps entry) and Uninstall, which
  need clicking through; and a slow or low-memory PC.

## Silber, the hidden twelfth fighter (2026-11-10): found; "Unlock Silber" in the menu

Read from the game's code and confirmed by running it. Addresses are for rev. B.

- **The select screen** (`func_800A85A0`) calls `func_800BE9E4(13)`; non-zero gives 12 selectable
  fighters instead of 11 (count at gp+0x27A8 = 0x800F3978; gp = 0x800F11D0). The twelfth slot,
  blank when locked, becomes "ORIGINAL KARATE": Silber, Germany, rated HARD. He plays as a normal
  player character (checked: selected by script, VS screen, a fight with his name on the bar).
- **The flags** are one 16-bit word in the save memory at nvram offset 0x20F0 (pointer at
  0x80144700 = 0xBF802000, +0xF0), cached at gp+0x27C0 with 0x4000 as the "loaded" marker.
  Bits 0-10: one per normal fighter. Bit 13: Silber unlocked.
  `func_800BE980(n)` sets bit n, and when bits 0-10 are all set it sets bit 13 as well.
  `func_800BEA18(n)` clears a bit. Unlocked = 0x27FF in the file.
- **Two ways the arcade sets them:**
  1. `func_8000D454` sets the bit of the fighter in 0x800F71E5 when gp+0x2847 is non-zero. This
     looks like "finished the game with that fighter", so clearing it with all eleven unlocks
     Silber. Read from the code only: not confirmed by playing through.
  2. A cheat code on the operator menu's COIN DATA > TOTAL COIN DATA screen (`func_800B5B74`,
     table of 12 steps at cart 0x1DBA5C): **Up, Up, Down, Down, Left, Right, Left, Right, Start,
     Start, R button, Start**. A wrong press starts it over. It sets all eleven bits, shows a
     blinking "SILBER" box and plays a sound. Confirmed by script: nvram 0x20F0 became 27 FF.
- Input word bits (0x800FF530 held / 0x800FF532 new presses): 1 up, 2 down, 4 left, 8 right,
  0x10 L button (button 1), 0x20 R button (button 2), 0x40 / 0x80 buttons 3 / 4, 0x4000 start.
- Other fighter variables: 0x80144691 / 0x80144693 are the two sides' fighters (the attract
  demo picks them with random % 11, so Silber never appears in demos); gp+0x27AA is player 1's
  select-screen cursor.
- **Diagnostics added for this** (`hw.cpp`): `BURIKI_RAMDUMP=dir:f1,f2` saves main RAM
  big-endian on those frames; `BURIKI_POKE=f0-f1:ADDR=VV;...` writes RAM bytes at the end of
  each frame in a range (experiments only). The script control name for the Test button is
  `test`.
- **Menu: Game > Unlock Silber** (`unlock_silber` in settings.ini, on by default, asked for by the
  user: "like the Fighting Layer option, unlocked from the start").
  - `hw_set_unlock_silber` (`hw.cpp`): with it on, reads of the flag word return bit 13 set, so
    the select screen offers twelve fighters. Nothing is written for it.
  - When the game writes the word back, bit 13 is stored only if it was already stored or the
    eleven fighter bits are complete. So the save memory holds what was really earned, and
    turning the option off goes back to that.
  - Switching it also fixes up the game's cached copy in RAM, so it applies from the next
    player select screen without a restart.
  - Headless runs leave it off unless given `--set unlock_silber=1`, so reference runs are the
    arcade's behaviour.
  - Checked: blank save + option on: the twelfth slot is "ORIGINAL KARATE", Silber plays a
    fight; the save file's flag word stayed 0000 over two runs and its play counters carried on
    (1 then 2), so the game doesn't treat the save as damaged. Headless frames still match
    `frames_soak_ref`. Not checked by hand: switching the option in the menu mid-session.

## Arcade options in the menu, clock, HUD at the edges (2026-11-10): done

### Arcade options (menu: Game > Free play, and the new Rules page)

- **Where they live** (found by changing each option in the Test menu by script and comparing
  the save memory; one byte each, no checksum, saved when the options page is left through EXIT):
  - coin settings: nvram 0x2030 + n. Free play = 0x2032 (0 / 1). Coin counter / credit display =
    0x2031, 0x2033; coins per credit = 0x2034 and 0x2037.
  - game options: nvram 0x2050 + n in the Test menu's order: DIFFICULTY (1-4), DEMO SOUND,
    COMMAND DISP., ATTACK POWER CPU (1-3), ATTACK POWER VS., PLAY TIME CPU (1-3), PLAY TIME VS.,
    REPLAY, CONTINUE, LANGUAGE (1 Japanese, 2 English), SECOND DISP (0-2), SECOND BTN DISP (0-2),
    1 CREDIT VS, BLOOD DISP. A second copy at 0x2060 looks like the factory defaults.
- **The game copies them into RAM at power on** and then reads only the copies: coin block at
  0x801446E0 + n, game options at 0x801446F0 + n. Changing only the nvram does nothing until
  the next boot; changing the RAM copy works at once (free play: the attract text switches to
  PRESS 1P OR 2P START / FREE PLAY and Start works without a coin).
- `hw_game_option_get / set` (`hw.cpp`) write both, so a change is kept and applies now. The menu
  rows read the game's own values (not settings.ini), so the Test menu and our menu always agree.
  Rows are greyed out until the game has set up its settings (`hw_game_options_ready`).
- **LANGUAGE is left out on purpose:** changing its RAM copy mid-run stopped the game (bad read
  at 08ED83B4 in `func_80060B00`). Region in our menu already covers language, with a restart.
- Left to the Test menu (F2): SECOND DISP, SECOND BTN DISP, 1 CREDIT VS, coin counts. I don't
  know what the first three do well enough to describe them to a player.
- The one-line descriptions on the Rules page come from the option names, and "applies from the
  next fight" is an assumption. Neither is confirmed by play.
- Checked: both pages by screenshot; free play by RAM poke. Not checked: changing an option from
  our menu by hand, and that each rule really changes the fight.

### Clock

- The RTC62423 (MSM6242-style) at 0x1F702100 now returns the PC's local time and date, read once
  per frame (`rtc_read` in `hw.cpp`). Register F reports 24-hour mode. Writes are ignored.
- Headless runs keep the old all-zero clock (`BURIKI_RTC=1` forces the real one, `=0` the zero
  one), so reference runs don't depend on the time of day.
- Checked: the Test menu's CALENDER SETTING screen showed 2026/11/10(TUE) 14:48:59, matching
  the PC.
- For netplay later: both sides would need the same clock value.

### Widescreen: HUD at the screen edges (Display > Widescreen display)

- The fight display is all sprites in the front priority groups (0-3). The arena's decorations
  are sprites in groups 6-7, behind the 3D.
- With the option on, `screen_update` draws the sprite buffer a second time for the wide front
  layer, with each front sprite moved by `hud_shift_for` (`video.cpp`): top band (ends above
  line 80) moves out unless its centre is in the clock's zone (x 192-320); bottom band (from
  line 360) moves by half; in lines 200-350 only what lies wholly left of x 208 or right of
  x 304 (the button guides). Anything across the middle stays (K.O., banners, the coin prompt).
- The shift is the width of the extra picture each side, in arcade pixels, from `hd3d.cpp`
  (`video_set_wide_layers(on, shift)`), and is 0 unless the previous frame went wide. So there is
  a one-frame lag when a scene turns wide or back.
- The normal 512x448 picture is untouched (20 frames compared with the option on and off).
- Checked in a scripted 16:9 fight. Not checked: two-player fights (player 2's guide), 21:9.

### Winner screen

- The dark bar behind the winner's name is inset about 32 pixels from each side in 4:3 as well,
  so its width in widescreen is the arcade's own design. Nothing to change. (An earlier note
  called it a widescreen shortcoming; that was wrong.)

### Sound: the delay ("echo") effect is used by the game but still not emulated

- `BURIKI_LOGFX=1` prints what the game asks of it. Over 6000 frames: voices are sent to the
  delay (register 7, destination 0xF) with send levels 0xFC-0xFE and the "e" nibble from 4 to
  0xC, and register A sets taps on voices 1-3 and 8-10 (feedback, dd = 3), 11 (address 0x2001,
  dd = 2), 12-16 (left) and 22-26 (right) with rising volumes, and 31.
- MAME's source documents the register fields but not how the chip combines them ("How does the
  delay effect work?", "delay effect parameters, unknown encoding"). Writing one from this alone
  would be invention. It needs a recording of a real board to match against, or documentation of
  the Akai S3000's effect section, which the chip comes from.

## Release test pass and review fixes (2026-11-10)

### What was run

- **Soak:** 30,050 frames headless with the soak script: no crash, NaN or stall; all 50 frames
  shared with `frames_soak_ref` byte-identical. Again after the fixes below (12,050 frames, 20
  frames identical).
- **The pause menu driven by `--test-keys`:** picture shape through to Widescreen, HUD to the
  screen edges, Unlock Silber off and on, Free play on, difficulty and attack power changed, then
  a game started with Start alone, Silber picked and a fight played. All took effect live.
- **Modes, each a 2,500-frame windowed run, exit 0:** regions Japan / USA / World; Original
  graphics with Widescreen (stays 4:3); Stretch; whole-number + scanlines; Smooth + widescreen +
  edge HUD; quality Performance and Extreme in widescreen; borderless full screen; the GDI
  fallback; sound on; vsync pacing. Missing ROM folder: plain message, exit 3.
- **Two players:** versus fight in widescreen with the HUD at the edges; both sides mirror.
- **An installed copy** (made with Setup, the 13:42 build, read-only look
  at its logs): 76,200 frames (21 minutes) at a steady 59 fps, no errors. So a click-through
  install with shortcuts and the Apps entry works. That copy predates Silber, the Rules page and
  the edge HUD.
- **Installer edge cases** (silent, temp folder, PATH cut down, never registering):
  - a folder with spaces, letters outside the code page and a trailing backslash: installs, and
    the game runs and logs from it;
  - a folder with other files in it (a `roms` folder): refused before anything is created;
  - reinstall over an install: settings kept;
  - `Uninstall.exe /silent`: game and ROM data removed, settings and save kept, another
    install's shortcut and Apps entry untouched;
  - uninstall from a folder that isn't an install: nothing touched;
  - a damaged zip: plain message, scratch folder removed.

### Fixed from an independent review of the session's code (a subagent, read-only)

- **Setup could delete someone else's `roms` folder.** Install and uninstall removed `<dest>\roms`
  and `_build` whole. Now Setup only installs into a folder that is new, empty, already this
  game's, or a stopped install's leftovers (`has_other_files` in `setup_win32.c`, `check_dest`
  in `build_from_rom.py`); only `roms\buriki` and `roms\hng64` are ever replaced or removed; the
  scratch folder carries a marker file (`_build\.setup-scratch`) and is only deleted with it;
  uninstall does nothing unless the game's exe is in its folder.
- **Folder names outside the PC's code page** broke the build (N64Recomp) and the game (narrow
  file functions). The game and the packaged N64Recomp.exe now carry a manifest with
  `activeCodePage` UTF-8 (Windows 10 1903+). On older Windows the error message suggests a
  plain-letter folder. The game's icon and manifest are copied next to its `.rc`.
- **The game's manifest also declares it DPI-aware**, so a display scaled to 125%+ no longer
  gets a stretched, blurry picture. Not tested on a scaled display (this PC is at 100%).
- **A trailing backslash on the install folder** broke the build's command line. Arguments are
  now quoted properly (`add_arg`), and the folder is trimmed and made absolute.
- **Unexpected problems in the build script** (game running during a reinstall, damaged or
  oddly packed zips, disk full, no write access, timeouts) now end in a plain message and
  remove the scratch folder. The game exe is checked for being in use before the ROM data is
  touched.
- **Closing Setup during a build** now removes the scratch folder (and the folder itself if
  nothing was installed there before). Not tested: it needs a click on a question box.
- **Uninstall:** running the copy named `Uninstall.exe` on its own uninstalls; `/silent` and
  `/purge` added; the Apps entry and shortcuts are only removed if they belong to that folder.
- **A second "stuck" message box** appeared over any fatal error (the watchdog firing while the
  first box was open). One error is reported at a time now (`hw_fatal_claim`).
- **The window's system menu held open for 3 s** stopped the game as "stuck". A 250 ms window
  timer keeps the activity counter moving in Windows' own modal loops. Not tested by hand.
- **`buriki.log`** is written unbuffered, so it is complete after a Task Manager kill; "Restart
  game" lets go of it first so the new copy can keep it as `buriki.old.log`; if it can't be
  opened the error box still shows. A player's log has 40 hardware-trace lines instead of 300,
  and the first `[perf]` line no longer prints garbage.
- **The HD renderer** no longer keeps stale sizes after a failed render-target allocation, and
  steps the quality down (8, 6, 4, 3, 2) when the card can't provide the target, remembering the
  limit.
- Setup scales itself down to fit small or heavily scaled desktops; one unterminated copy in
  the folder picker fixed; `*.bin` is gitignored and dumps / saves are never packaged.
- Left as is: the one-frame lag of the edge HUD when a scene turns wide or back (cosmetic).

### For netplay later: where a frame ends

`BURIKI_LOGVBL=1` now prints the game's stack pointer with the function it is in at each vblank.
Over 12,000 frames of the soak script, every frame of every fight ended in the idle loop
`func_800C5C20` with the same stack pointer (803FFFC0): 600 of 600 in each window from frame
2400 to 9600. Outside fights (boot, scene loads, select and result screens) a handful of
frames per 600 end elsewhere, at other depths. So during fights the game is always at the same
place in the same chain of calls when a frame ends, which is what a save state without copying
the host stack needs. Not yet tried: actually saving and restoring.

## Save states: the feasibility test for rollback netplay (2026-11-10)

**Result: saving and restoring the whole machine works, exactly. Replays are fast enough for one or
two frames of rollback today; the sound board is what limits more.**

### Why it works

The recompiled game is native code on the host's own stack, so a state can only be put back where
the host stack is the same as when it was taken. The game's main loop (`func_800080B0`) sets a
flag at gp+0x2C16 and spins at label `L_800080F0` until the vblank interrupt clears it. Every
frame of a fight ends there: one place in the code, one stack depth (stack pointer 803FFFC0),
with nothing live in host locals. At that point the machine is fully described by its emulated
state, so a copy of that state is a save state. No host stack is copied.

### What a state holds (`savestate.h`, `*_state` in each module), 23.8 MB

- `hw_state`: every writable memory region (main RAM 16 MB, video and sprite RAM, palette, the 3 MB
  framebuffer region, sound RAM 4 MB, save memory, dual-port RAM, system registers), the CPU's
  `recomp_context`, the TLB, interrupt, DMA and timing state.
- `sound_state`: the V53A and L7A1045 objects as raw bytes, the chip's 128 KB sample RAM, the
  latches and scheduler counters. Sound waiting to be played is dropped on a load.
- `io_board_state`: the TLCS-870 object as raw bytes and the board's port state.
- `input_state`: the control latches and coin pulses.
- Not saved: the 3D renderer's buffers and matrices and the 2D picture (rebuilt every frame,
  never read by the game), diagnostics counters, the audio device.
- The chip objects are copied raw because their callbacks and buffer pointers never change after
  start-up (`V53A::state_prepare` empties the one string that owns heap memory first). That is
  fine for rollback, where states never leave the process. A state sent to another PC or kept on
  disk would need field-by-field saving.

### The test (`savestate.cpp`, env `BURIKI_SAVETEST=N,K[,R][,novideo][,nohash][,loop][,nosound]`)

Save at the end of frame N, play K frames noting a fingerprint of main RAM each frame, put the
state back, play the same K frames again with the same scripted controls, and compare every frame
and the whole machine at the end. `loop` chains R such cycles; `novideo` skips drawing in replays.
A frame that doesn't end at the wait point can't be loaded at; such cycles are counted as skipped.

| Run (headless, soak script) | Result |
|---|---|
| `3000,300,2`: one fight, 300 frames, replayed twice | identical both times, all 300 frames |
| `2500,8,1500,loop`: 1,500 cycles of 8 frames, 12,000 frames of fights and scene changes | 1,498 identical, 0 different, 2 skipped |
| `2600,1800,1`: one replay of 1,800 frames, across a K.O. and the next fight starting | identical |
| `600,60,40,loop`: the attract mode, before any credit | 40 of 40 identical |
| `3000,1,600,loop`: save and replay every single frame for 600 frames | 600 of 600 identical |

### Speed (this PC, one process, 8-frame cycles, 400 of them)

| | |
|---|---|
| Save | 1.75 ms (worst 4.1) |
| Load | 1.27 ms (worst 3.4) |
| Replay one frame without drawing | 3.89 ms: sound board about 2.0, I/O board about 0.5, the game itself about 1.4 |
| Play one frame with the software picture | 5.28 ms |

A frame at 60 Hz has 16.7 ms. A frame that rolls back R frames costs about load 1.3 + R x 3.9 +
the frame itself 5.3 + a save 1.75. That fits for R = 1 (12.2 ms) and just about for R = 2
(16.2 ms), before the graphics card's share. Rollback netcode usually wants room for 4 to 8.

### What that means for netplay

- The hard unknown is settled: states are exact, cheap, and available on every frame of a fight.
- (Settled in the next section: the board can be left out of replays.)
- **The sound board has to get cheaper to replay, or be left out of replays.** It can't simply be
  left out: the game reads the sound CPU's replies (`func_800CC434` reads the latch at 0x68000004
  into gp+0x2C78), so its behaviour feeds back into the game's memory. Options, to be tried in
  this order:
  1. Speed up the V53 interpreter. It takes 2 ms for about 540,000 clocks a frame; there is
     likely a several-fold gain in it.
  2. Find out how much of the game's logic really depends on those replies. If only the sound
     driver's own variables do, the board could run outside the rollback.
- The software picture is not needed in a replay, and neither is the audio output.
- Saves could use dirty-page tracking later; at 1.75 ms it isn't the bottleneck.
- Both players need the same ROMs, region, arcade options, save-memory contents and clock. The
  clock must be fixed or agreed (it follows the PC's by default with a window).
- Not looked at yet: the networking itself, how players connect, input delay, and what happens
  on the frames that don't end at the wait point (scene changes: a rollback would have to wait
  for the next frame that does).

## Sound board and rollback: making replays cheap (2026-11-10)

Follows the save-state test above, which found a replayed frame cost 3.89 ms, most of it the
sound board. Two things were done: the board was made faster without changing a single bit of
what it does, and then it was shown that the game does not need it in a replay at all.

| Replay of one frame, not drawing (this PC, `3000,8,400,loop,novideo,nohash`) | |
|---|---|
| At the start | 3.89 ms (save 1.75, load 1.27) |
| Sound board faster, still replayed | 2.86 ms (save 1.30, load 1.29) |
| Sound board left out of replays (`nosound`) | **0.65 ms** (save 1.05, load 1.06, state 19.7 MB) |

A rollback of 8 frames now costs about 1.1 + 8 x 0.65 = 6.3 ms on top of the frame being played,
where it was 32 ms. That is the room rollback netcode wants.

### Part 1: exact speed-ups (every one checked: same RAM fingerprint at frame 6050, same WAV byte for byte, same reference frames)

- **Direct memory for the V53** (`set_fast_memory`, `mem_rb/rw/wb/ww`): its 2 MB of RAM no
  longer goes through a callback per byte. `BURIKI_V53_CALLBACKS=1` puts the old path back.
- **Polygons are not prepared in replays** (`command3d` returns early for packets 0x0100 to
  0x0102 when `savestate_skip_video()`): they carry no state from frame to frame.
- **Saves write into a buffer that is reused** (`StateIO::raw`): 1.75 to 1.3 ms.
- **The idle serial clock.** The V53's built-in serial port is never used by the game, but its
  baud-rate clock was ticking 8,428 times a frame, and every tick ended the CPU's run: 8,846 runs
  a frame for 95,000 instructions. A tick with the port idle only counts a divider
  (`Scu::clock_tick_is_idle`, `skip_idle_ticks`), so the ticks are now applied later, in one go,
  whenever something looks at the port (`brc_sync`, `brc_resched`). Runs a frame: 484.
- **What that broke, and why.** The audio changed slightly. Cause: a REP string instruction
  stops at the end of a run and carries on in the next one, and each stop costs a few extra
  clocks (the loop conditions were `m_icount>0`). MAME's timing has those 8,400 stops a frame,
  so they are part of "the same as MAME". Kept: the REP loops now stop where a tick would have
  ended the run (`m_soft_icount`, `soft_cut_update`, all 56 loop conditions), without the run
  really ending. Audio identical again.

The honest result of that last one: 8,400 fewer runs saved only 0.1 ms (1.91 to 1.82 ms a
frame). The cost is the interpreter itself, about 19 ns an instruction.

Tools added: `BURIKI_SNDPROF=1` (per-frame counts and times), `BURIKI_PROFILE=file` (a sampling
profiler in `main.cpp`; `BURIKI_PROFILE_REPLAY=1` samples the replays only) and
`tools/profile_report.py <exe> <file>`.

### Where a replayed frame's time went (profile of replays only, board still in)

| | |
|---|---|
| V53 sound CPU | 43% |
| I/O board microcontroller | 16% |
| L7A1045 sound chip | 15% |
| saving (once per 8 frames) | 17% |
| the game itself | **5%** |

Neither CPU is idling. A count of where they execute over 3,050 frames: the V53's busiest loop
(0x96F9 to 0x970E) is 13.5% of its instructions and the rest is spread over its sequencer;
the microcontroller's busiest (0xC71A to 0xC73B) is a third of its 45,000 instructions a frame.
So there is no idle loop to skip, and squeezing the interpreters would give tens of percent,
not multiples.

### Part 2: the game does not depend on the sound board in a fight

`BURIKI_SOUND_FREEZE=N` stops the board dead at frame N (no CPU, no chip, replies frozen).

- Frozen from frame 3000 and run to 6050 through the soak script's fights: **main RAM is
  byte-identical to the normal run** at all twelve frames compared (3004, 3100, 3288, 3500,
  3851, 3852, 4200, 4600, 5000, 5400, 5800, 6040) and the final fingerprint matches.
- In those frames the game read the board's reply latch (0x68000004) 141 times, about once per
  command it sent, and the reply was different every time in the normal run. It made no
  difference to anything the game kept.
- `BURIKI_SAVETEST=...,nosound`: the board is left out of the state and not run during
  replays; what the game sends it in a replay is dropped (it was sent the first time those
  frames played). `2500,8,1500,loop,nosound` with a fingerprint every frame: 1,498 of 1,500
  cycles identical, 0 different, 2 skipped, the same score as with the board in.

What the code says (`func_800CC434`, the game's sound-command manager): there *is* a handshake.
gp+0x2C80 holds a command waiting to be acknowledged (0xFFFF = none); the routine compares bit 1
of the reply word at 0xE8000006 with it, copies the reply at 0xE8000004 to gp+0x2C78, and
gp+0x2C82 counts down while waiting for the reply 0x55AA. In all the fight frames tested that
path is idle (the frozen run would have left different values in those variables otherwise).
It is most likely the start-up and sound-bank loading conversation. **That is the caveat:**
tested over 12,000 frames of fights and scene changes, not proven for every screen.

### What this means for netplay (replaces options 1 and 2 above)

- Design: the game, the I/O board and the controls are rolled back; **the sound board runs
  forward only**, like the picture. Replays cost 0.65 ms a frame.
- Still to build for that: when a replay sends the board different commands from the first
  time (the other player's attack arrived late, so its sound starts now), the new ones must be
  passed on and the already-sent ones not repeated. The test only drops everything, which is
  right when the replay is the same as the first pass.
- Safeguard for the caveat: both players' games compare a fingerprint of game memory every so
  often (standard in rollback netcode). If the handshake path ever matters during play it shows
  up as a mismatch in testing instead of a silent drift.
- If it does matter somewhere, the exact fallback is known: keep a log of what the game sent
  the board and when, and re-run the board from a snapshot only when a replay's log differs
  from the first pass. Costs the old 2.3 ms a frame, but only on those frames.
- Saves are now the larger part (1.05 ms each, 19.7 MB). Dirty-page tracking would cut that.

## Online play: rollback, a direct link, and the Online page (2026-11-10): done; untested between two PCs

Two players, a direct UDP link, rollback. Menu: Online. `netplay.cpp` (the session), `pagestate.cpp` (cheap
states), hooks in `hw.cpp`, `input.cpp`, `sound.cpp`. The command-line form:

    ReBuriki.exe --netplay-host 7600 [--netplay-delay 2]
    ReBuriki.exe --netplay-join ADDRESS[:PORT]

`tools\netplay_demo.bat` starts two linked copies of the play copy on one PC.

### How a session starts

Both copies run the whole game from power-on, so there is nothing to synchronise except what
the machine starts with. After the ROMs are loaded and before the game boots (`netplay_start`):

- The joiner says hello with a fingerprint of the cartridge and BIOS and the build name
  (`BUILD` in `netplay.cpp`: **change it whenever the emulation changes**). Different game
  files, region or version: turned away with a message.
- The host sends its input delay, its Unlock Silber setting, its clock, and its 16 KB save
  memory (so free play, difficulty and the rest are the host's). The joiner uses that copy for
  the session and never writes it to its own `nvram.bin`.
- The clock both games read is the host's local time at the start plus game time
  (`netplay_clock`, used by `rtc_read`).

Then the arcade's own flow does the rest: coin, start, "here comes a new challenger".

### Frames, controls, guesses

- `hw_events` calls `netplay_frame()` at every frame boundary, where the controls used to be
  read. A player's controls read at boundary F are for frame F + delay (default 2) and are sent
  at once; every packet repeats all the controls the other side has not acknowledged, so a lost
  packet costs nothing but time.
- Each player uses their own Player 1 keys or first controller; the host is player 1 in the
  game and the joiner player 2. No Service or Test button online.
- When the other player's controls for a frame are not here yet the game plays on with a guess
  (their last known controls), for at most 8 frames (`MAX_PRED`). When the real controls differ,
  the machine is put back to the state saved at that frame and the frames since are played again
  with nothing drawn (`savestate_skip_video`) and the sound board not run.
- A state can be saved when the frame ends with the game waiting in its main loop: not in an
  interrupt, stack pointer 0x803FFFC0 (`WAIT_SP`; `func_800080B0`'s own level, so the chain of
  calls above it is always the same). It can be put back at a boundary that ended at the same
  place in the code (`site`). That is nearly every frame from about frame 15 after power-on.
- A guess is only allowed while a state from no later than the first unconfirmed frame is being
  kept. Otherwise the game waits for the real controls. So start-up and scene changes run in
  step, and everything else runs ahead. A wrong guess found at a boundary that is not a wait
  point is undone at the next one that is.
- Each side works out from the frame numbers and the ping whether it is ahead of the other, and
  sleeps a few milliseconds a frame if so (`pace`). Not tuned yet: in the tests the host tends
  to be about half a frame ahead, which gives it slightly longer rollbacks.

### States that only copy what changed (`pagestate.cpp`)

A full state was 19.7 MB and took 1.4 ms to copy, every frame and again inside rollbacks: a
6-frame rollback took 14.7 ms. Now the large areas (main RAM, sprite, tilemap and framebuffer
memory) are allocated with Windows' write watch, each 4 KB page carries a stamp of when it last
changed, and bringing a saved copy up to date or putting one back only copies pages with a
newer stamp than the copy. In a fight that is about 275 KB.

| | full copies | changed pages only |
|---|---|---|
| Save | 1.45 ms | 0.14 ms |
| Longest rollback in the same test | 14.7 ms (6 frames) | 8.9 ms (6 frames) |
| Replayed frame, all in | 1.87 ms | 1.27 ms (0.87 ms in the windowed test) |

`BURIKI_NOWATCH=1` goes back to plain memory and full copies. Ordinary play is not affected:
same fingerprint (C307A015EBF7970F at frame 6050 of the soak script), and the save-state test
still passes with and without `nosound`.

### Sound in a rollback

The board runs forward only. What the game tells it is noted per frame (a command is the latch
at 0x68000000 when the game raises the command interrupt through 0x68000008; high word the
command, low word 0x0040). In frames played again, commands the board already had for those
frames are dropped; new ones are given to it when the rollback ends (`sound_inject_command`:
latch, interrupt, run the V53 until it acknowledges). A sound that played on a wrong guess is
not taken back. In a 4,000-frame match with 500 rollbacks: about 255 commands, 3 or 4 given
late, 0 or 1 played wrongly.

### Checking the two games against each other

Every 60 frames each side fingerprints main RAM in the state of a frame that is settled (all
controls before it real, no wrong guess outstanding) and sends it; the other compares. A
difference is logged as "OUT OF STEP". None has occurred.

### Tests (`tools\netplay_test.py`)

Two copies on this PC with separate scripts of random controls and a simulated connection
(`BURIKI_NET_SIM=delay,jitter,loss%` on what each copy sends), and a third, ordinary run given
both scripts merged and shifted by the delay. Pass = all three end with the same main RAM and
every comparison on the way matched. The scripts put in a coin each and play a two-player
"Special Match" from about frame 1900.

| Run | Rollbacks (host / joiner) | Deepest | Result |
|---|---|---|---|
| 3,000 frames, perfect link, as fast as possible | 9 / 11 | 6 | pass |
| 6,000 frames, 50 ms +20, 5% loss | 506 / 521 | 6 | pass, 99 of 99 comparisons |
| 6,000 frames, 120 ms +40, 10% loss, as fast as possible | 521 / 526 | 8 | pass, 98 of 98 |
| 5,500 frames, delay 0, 30 ms +10, 2% loss | 489 / 492 | 6 | pass, 91 of 91 |
| 5,500 frames, delay 4, one side 80 ms +60 and 15% loss, the other 20 ms | 92 / 416 | 5 | pass, 91 of 91 |
| 3,600 frames in two real windows (host's save memory, live clock), 40 ms +15, 3% loss | 243 / 252 | 4 | pass, 59 of 59; longest rollback 4.6 ms |
| 3,200 frames with the installer-built exe, 60 ms +20, 5% loss | 194 / 199 | 8 | pass, 53 of 53 |

### The Online page and the screens (2026-11-10)

- Menu page ONLINE (`menu.cpp`): Status, Host a game, Address to join (a typed line, new item type
  `IT_TEXT`; letters, digits, `.`, `:` and `-`; Ctrl+V pastes), Join a game, Input delay, This PC's
  address, Leave the online game. `settings.ini` gains `online_delay`, `online_port` (7600, no menu
  row) and `online_address`.
- Hosting, joining and leaving restart the program with the online options changed
  (`fe_relaunch`): the same mechanism as Restart game, since both machines must start from power on.
- Screens (`ui_dialog`, `ui_notice`; `fe_dialog_frame`, `fe_stall_frame` in `fe_window.cpp`):
  a waiting screen for the host with its address (Esc cancels), a joining screen, "could not
  start" with the reason, "Waiting for the other player" at the top of the picture when the game has
  waited more than 0.4 s (the pause menu still works then), and "The online game has ended" when the
  other player leaves or nothing has arrived for 10 s. Each ends by going back to ordinary play.
- While online the rows that change how the game behaves are switched off (Unlock Silber, free play,
  region, the Rules page, the operator menu, Restart game), and `hw_game_option_set` does nothing.
  The pause badge reads "PAUSED FOR BOTH PLAYERS". The frame-rate counter also shows the ping.
- Tested with simulated key presses (`--test-keys`, `--shot-every` now also saves `menu_`, `dialog_`
  and `stall_` pictures): menu to Host to a joined game; the joiner leaving; the joiner killed
  (notice, then "connection lost", then back to ordinary play); typing an address and a join with
  no answer; Esc on the waiting screen.

### Not done yet

- **The internet.** Direct UDP needs the host's port (7600) reachable: a forwarded port on
  their router, or a VPN-style tool. No hole punching, no lobby. Windows asks once whether to
  allow the game through the firewall.
- **Both players need the same region** (BIOS) chosen before starting; a mismatch is refused,
  not fixed.
- **Only tested on one PC.** Real connections, two different PCs and CPUs (the game's own
  floating-point maths runs on the host CPU: basic operations only, which should give the same
  results everywhere, and the memory comparison would show it if not).
- Speed: the I/O board's microcontroller is now the largest part of a replayed frame.

## Controller layout and flexible bindings (2026-11-11)

What the game uses, checked by script: only the L button (button 1, input bit 0x10) confirms on
PLAYER SELECT; buttons 3 and 4 do not, and show nothing in a fight (they do change later RAM, the
same way as each other, so the game notices them somehow). L and R step left and right; the stick
attacks.

The old default (X Y A B = buttons 1 to 4) put the two buttons that matter on X and Y and nothing
useful on A. Now (`fe_input.cpp`):

- Every one of a player's ten controls (stick up, down, left, right, L, R, buttons 3 and 4, start,
  coin) has one key and a set of controller buttons (`Bindings::pad`, bits of `SRC_*`; the menu
  allows three). A controller button belongs to one control at a time.
- Defaults: L = LT, LB, A. R = RT, RB, B. Buttons 3 and 4 = X, Y. Stick directions = D-pad.
  `attack_stick` = either (left, right or either stick is the arcade stick).
- Remapping (Controls page): a key sets the key; a controller button is added, or taken off if it
  is already on that row (`bind_toggle_pad`).
- `controls.ini`: `p1_b1_pad = lt lb a`, `p1_up_pad = dup`, `p1_attack_stick = either`. A file
  from before (no `attack_stick` line) whose buttons are still exactly the old defaults gets the
  new layout; anything the player had changed is kept. Tested both ways, and that a new file
  loads and saves back unchanged (`BURIKI_TEST_SAVE=1` lets a `--test-keys` run write its files).
- The Controls page has 15 rows now, so menu pages scroll (`VISROWS`, a slim bar on the right).
- Not tested with a real controller in this session: the screenshots and the file round trip only.

## Controls: Select apart from Move, and a page in three groups (2026-11-11)

Asked for by the user: on the cabinet the L button steps left in a fight and also confirms on
the game's own screens. They wanted the two jobs on different buttons (A selects, triggers move),
with the old way still possible, and a Controls page that is not one long list.

### How the game says a fight is on

`0x800F3A51`, one hex digit per side (found by comparing 89 RAM dumps labelled from pictures,
then watched through 30,000 frames with the new `BURIKI_WATCH=ADDR[,ADDR]`, which prints a byte
whenever it changes):

| Value | When |
|---|---|
| 00 | no fight: title, attract, one-player select |
| 44 | a challenger has joined and is choosing |
| 11 | setting up (43 frames) |
| 22 | the walk-in and READY (120 frames) |
| 33 | fighting |
| 77 | a break in the fight (98 frames), then 33 again |
| 55 | over: the finish, JUDGMENT, CONTINUE? |

`hw_fight_in_progress()` is true for 3 and 7. Demo fights count too, which does not matter.

Also found: the R button confirms on PLAYER SELECT as the L button does.

### The split (`fe_read_host`)

Two more controls per player, `FB_SELECT` and `FB_OTHER` ("select", "other" in controls.ini).
The arcade's L button gets Move left in a fight and Select on every other screen; R gets Move
right or Other. Everything else passes straight through. Defaults: Move = LT LB / RT RB, Select
= A, Other = B; on the keyboard the same two keys do both jobs (Z X, and A S for player 2).
A key or button may now be on several controls (yesterday's one-job rule is gone).

Because the choice is made when the controls are read, before they become the arcade's bits,
online play and input scripts are unaffected: both deal in the arcade's bits.

Checked with `BURIKI_TEST_HOLD="1600-1606:select,..."`, which holds named controls of player 1
as a bound key would:

| | Result |
|---|---|
| Select on PLAYER SELECT | fighter chosen |
| Move left on PLAYER SELECT | nothing |
| Select or Other held in a fight | RAM identical to nothing pressed |
| Move left / Move right held in a fight | RAM differs (they act) |

controls.ini from yesterday's build: Select and Other keys follow the L and R keys; if L and R
still had LT LB A / RT RB B, A and B come off them. Tested, with a changed player 2 kept.

### The page

- **Show** switches between three groups, each short enough to need no scrolling: In a fight
  (Move left, Move right, Stick up / down / left / right), The game's screens and the cabinet
  (Select, Other button, Start, Insert coin, Button 3, Button 4), Sticks (Attack stick, dead
  zone). Rows have a `visible` test; layout goes by place among the visible rows.
- Enter on a control opens a box that stays open (`draw_capture`): it shows the key and the
  controller buttons as they change; a button toggles, a key becomes the key, Esc or Enter
  closes, and it closes by itself after 8 s without a press (for controller-only players).
- Not tried with a real controller in this session.

## Controls: schemes, Guard, and sticks that step (2026-11-11)

Asked for by the user: step with the left stick by default, keep the other ways, have a guard
button that is not "both triggers", ready-made schemes and one fully custom.

- **Guarding, from the game:** holding L and R together raises the guard. Seen in a fight with
  both held from the bell (fists up in front of the face; `BURIKI_TEST_HOLD` and the picture).
  The attract mode has no instruction screen to read it from.
- **Guard** (`FB_GUARD`, "guard" in controls.ini): in a fight it holds L and R. Proven the same
  as holding both: identical RAM.
- **Sticks:** each has a job in a fight (`PadLayout::stick`): steps (left / right beyond the dead
  zone hold L / R; up and down do nothing), attacks (the arcade stick), or off. Outside a fight
  any stick not switched off moves the cursor. Left stick left / right gives the same RAM as the
  Move left / right buttons; the right stick the same as the arcade stick.
- **Schemes** (`k_presets`, per player):

  | | Steps | Attacks | Guard |
  |---|---|---|---|
  | Modern (default) | left stick, LT / RT | right stick, D-pad | LB, RB, X |
  | Classic | LT LB / RT RB | both sticks, D-pad | X |
  | Buttons attack | left stick, LT / RT | Y A X B, right stick, D-pad | LB, RB |
  | Custom | the player's | | |

  Select = A and Other = B in all three. Changing a button or a stick's job while on a ready-made
  scheme copies it to Custom and switches (`editable`). Custom is kept when another scheme is
  chosen. Keys are outside the schemes; player 1 has Space for Guard.
- controls.ini: `p1_scheme`, and the `_pad`, `left_stick`, `right_stick` lines are the Custom
  layout. A file without a scheme line whose buttons are any earlier version's untouched defaults
  becomes Modern; otherwise it is kept as Custom (tested with one of each).
- Controls page: Control scheme row; Guard in the fight group; Left stick and Right stick in
  the third group, which also holds Restore defaults now. Every group still fits without scrolling.
- Still not tried with a real controller by me.

## Slow Enhanced mode on weak graphics; the graphics card changes at once (2026-12-04, 0.1.4)

- Ported from ReFury (`D:\Fatal Fury Wild Ambition`, NOTES "2026-12-03: slow Enhanced mode on weak graphics", after
  a Steam Deck report on ReSho 64, the same renderer) by way of ReBusters 2nd's clean port (commit aa4182d, the
  graphics parts only: ReBuriki had SDL2 controllers already in 0.1.3). Here too every quality drew with 4x MSAA,
  the smallest preset (2x = 1024 lines) was more than the Deck's 800 lines, Auto was only the window's size although
  the menu said it stepped down, and the software rasteriser (video3d.cpp `drawShaded`) still drew every 3D frame
  into the 512x512 buffer while Enhanced showed the picture.
- **Low 1x** preset: 512 lines, no anti-aliasing; stored as quality=6 (`QUALITY_LOW`, settings.ini range now 0-6) so
  older settings.ini files keep their choice; the menu lists it second (menu.cpp `k_quality_order`).
- **Auto steps down** (hd3d.cpp `auto_step_tick`): D3D11 timestamp queries around the renderer's work (a ring of 4,
  read with DONOTFLUSH, never waited on). Every 2 s after a 1 s settle: card time over 12.5 ms, or over 8 ms with
  6+ of 120 frames late, steps 4x AA -> 2x -> none -> 3/4 -> 1/2 of the resolution (never below 512 lines); without
  timestamps, 12+ late frames alone. Never steps back up while running; out of video memory in Auto also steps down.
  Each step is a "[hd] Auto quality: ..." line in the log.
- **No software 3D while Enhanced draws the picture** (`video3d_set_software`, decided at the end of `video_frame`
  for the next frame). As in ReBusters 2nd, this game's picture uses the 3D drawn during the same frame, so
  `video_frame` takes `g_picture_has_3d` from the flag in force while the frame was drawn; just after F9 to Original
  (or the menu's Graphics), that one frame is still drawn by the high-resolution renderer (fe_d3d11.cpp,
  `video_picture_has_3d`). Headless runs, `--dump-dir` runs, Original graphics and a frame after Enhanced failed
  (`hd3d_drew_last_frame`) still draw it. Nothing else reads that buffer: the game's state never depends on it,
  it isn't in the save states, and the menu art is made from sprites.
- **Log lines** (fe_window.cpp): "system: Windows | Proton / Wine, processor, threads" at start; every 10 s of play
  "[perf] fps, late, game ms, drawing ms, graphics card ms, Enhanced size / AA / quality / filter / shape" (the pause
  menu stops the count). video.cpp's own "[perf] picture" line every 600 frames stays. advapi32 (RegGetValueA)
  added to the link lines of build_recomp.ps1, build_from_rom.py and icount_build.py.
- **Graphics card changes at once** (also from ReFury): fe_window.cpp `switch_gpu()`, called from `present()` when
  the setting differs from `g_gpu_in_use`: d3d_shutdown, d3d_init on the chosen card (the renderers rebuild on the
  new device by themselves, as after a lost device); if it can't start, the card before is started again, the
  setting goes back and a toast says so; then pacing again and exclusive full screen reclaimed. `g_shown` moved up
  for the test hook `BURIKI_GPU_AT="frame:card,..."` (displayed frames; 0 = automatic, 1.. = the menu's list).
  Menu help: "For PCs with more than one. Changes straight away."
- README: Quality explained (Auto, Low), "The game runs slowly or stutters" rewritten, "Steam Deck and Linux" added,
  the graphics-card hint no longer says it needs a restart. DEVELOPING.md names `BURIKI_FORCE_WARP` and
  `BURIKI_GPU_AT`. RELEASE_NOTES: 0.1.4 (unreleased).
- **Checked** (all without a game window, as the owner asked):
  - `build_recomp.ps1`: builds. Fingerprints the same before (untouched tree, built first) and after: clean boot to
    frame 1900 6E606562242E7439, the soak script to frame 6050 C307A015EBF7970F.
  - `tools/netplay_test.py` (headless, 5000 frames, delay 2): PASS; solo, host and joiner all 9A0AD546C7594DF6,
    83 of 83 memory comparisons the same, 123 rollbacks on the joiner.
  - Setup's own build (`build_from_rom.py` into a scratch folder: -static -mwindows, advapi32 now in LIBS): links,
    and its 300-frame headless check passes.
- **Not tested** (each needs a visible window): Auto stepping down (the way ReBusters 2nd did it: windowed,
  `BURIKI_FORCE_WARP=1`), Low's size in the [perf] line, the frames around F9 having their 3D, the menu's new
  Quality list, switching cards with `BURIKI_GPU_AT`, the "system:" and "[perf]" lines (written
  only by a windowed run). Not tested on a Steam Deck.

## Save states in files: 8 slots with pictures (2026-12-04, 0.1.4)

Copied from ReFury 0.1.6 and 0.1.7 (and its ReBusters 2nd copy), adapted to ReBuriki; the menu keeps its own
look (ReFury's new menu design was not brought over).

- **What the player gets:** a SAVES page in the pause menu after RULES: 4x2 cards with a picture, the slot
  number and the date. Enter (A) loads, F5 (X) saves, Delete (Y) deletes; replacing or deleting asks for a
  second press. Older files show dimmed, "Older version: can't load"; a broken one "Damaged". F1 (Back+Y) opens
  the page; F5 / F8 (Back+RB / Back+LB) quick save / load; F6 / F7 (Back+D-left / D-right) choose the slot
  (setting `save_slot`, 1-8); F4 (Back+LT) undoes the last load, and again redoes it (`undo.state`,
  `undo_next.state`). While Back is held the game doesn't see the D-pad, bumpers, LT, Y or Start; Back let go
  on its own still gives a coin (fe_input.cpp `back_chords`). Off during online play (toast). Files are in
  `saves\` next to the exe (`slot1.state` ... `slot8.state`), about 7.4-7.6 MB each.
- **Controls > Show: Save states:** six actions, each a key (F5 F8 F6 F7 F4 F1 by default) and a pad button
  alone or Hold+button; the "Hold button" row picks Back, Start, LS or RS. Kept in controls.ini as
  `<action>_key` / `<action>_pad` (the pad line holds both, as in `back rb`); the same conflict rules as the other controls. The
  actions are numbered from SS_ACTION = 32, past the 32 player actions.
- **The file** (savefile.cpp, new; from ReBusters 2nd with magic "REBURIKS", test hook `BURIKI_STATEFILE`):
  header with the build's fingerprint (a hash of the exe's code sections), where the stack and memory regions
  were; the registers and native stack from run_game's frame down (RtlCaptureContext in a noinline capture(),
  called from hw_events after savestate_frame); the whole machine (savestate_machine), LZ77-packed. Loading
  puts the machine back, copies the stack back from a scratch stack and carries on with RtlRestoreContext;
  every 8-byte word that points into the old stack or regions is moved by the distance they moved. The menu's
  picture and date go in the file's extra part (fe_slots.cpp, magic "RIX1"; picture 256x144, from the D3D11
  back buffer or GDI).
- **What made files good across runs:**
  - no ASLR: `-Wl,--disable-dynamicbase` on the links in `tools/build_recomp.ps1` and
    `tools/install/build_from_rom.py` (both exes checked: fixed base 0x140000000);
  - the game's memory regions at fixed addresses: pagestate.cpp `place()` puts them in an arena from
    0x10000000000 (`pagestate_alloc_plain` for hw.cpp's add_region, `pagestate_alloc` with write watch);
  - main.cpp `run_game()` (noinline) records the stack top: unlike ReFury, Buriki's netplay only saves at the
    wait point, so savefile keeps its own;
  - the sound chip: L7A1045::keep_buffers() keeps this run's ROM / RAM pointers and DRQ handler after the raw
    bytes come back (sound.cpp), and set_fast_memory is set again.
- **Where saving happens:** at the end of hw_events, wherever the game is. A scan of every frame from 100 to 6045
  of the soak: 5931 at the wait point (1600 bytes of native stack), 15 elsewhere (1904-2176 bytes).
- **Setup / Uninstall:** build_from_rom.py keeps `saves` in the install folder; Uninstall keeps it unless
  settings are deleted too (`/purge` deletes it). `recomp/saves/` is git-ignored.
- **Checked** (all without a game window):
  - Fingerprints the same before (untouched tree, built first) and after: clean boot to 1900 6E606562242E7439,
    soak to 6050 C307A015EBF7970F.
  - Files across runs: saved at 10 points (500 ... 5900, all at the wait point) and 8 points off it (184, 370,
    772, 1302, 1409, 1988, 2177, 2180); each loaded at frame 100 of a fresh run three ways (normal, stack moved
    40 KB with `BURIKI_STACK_SHIFT=40960`, memory moved 37 x 64 KB with `BURIKI_ARENA_SHIFT=37`): 54 of 54 end
    with C307A015EBF7970F. Sound: the last 30 s of `--wav` after loading 1409 (stack moved) and 2177 (memory
    moved) are byte for byte those of the uninterrupted run. A file from the exe before a relink is refused
    ("This save is from another version of the game").
  - `tools/netplay_test.py`: PASS (9A0AD546C7594DF6, 83 of 83), and with `--sim 40,10,3` PASS (345 rollbacks).
    Ports 7611 / 7631 were in use by another program on this PC, so `--port 47123` / `47125`.
  - Setup's own build (build_from_rom.py into a scratch folder, deleted after): links and its check passes.
- **Not tested** (each needs a visible window): the SAVES page and its pictures, the popup, the keys and Back
  chords in a real game, the Controls page's save-state rows, capturing a button. No menu screenshots:
  `--menu-test` opens a window.

## The new pause menu, design A (2026-12-04, 0.1.4)

The owner chose "design A" for every game on 2026-12-03 (D:\Recomp Shared\TRACKER.md, section 3); this is ReFury
0.1.8's menu copied (its NOTES.md, "0.1.8, the new pause menu (design A)"), with ReBuriki's colours and art.

- **Colours, changed the same day (owner's choice "3A"):** first built in the tracker's deep blue 12307A / orange
  FF8A1F; the owner then asked whether that fits Buriki One, so the title screen was looked at (frame 720 of a clean
  boot: red-orange-yellow BURIKI logo with black outlines, a steel-blue badge about 366583, the rest a black and
  grey photo). Five schemes were shown, then three panel colours; the owner chose a black strip 111216, orange
  accent FF8A1F / E25D00, ink 140800, a steel-blue panel shadow 2A5A80 and the fighter art toned in that blue
  (product.h MENU_SHADOW, MENU_TINT, new), the panel as before (0D0E14). Test hook: `BURIKI_MENU_COLOURS=
  "strip,accent,accent2,ink[,shadow[,tint[,panel]]]"` (hex RRGGBB) overrides them for menu pictures (menu.cpp).
- **Look:** a slanted strip down the left (`product.h`, new; GAME_NAME_CAPS "BURIKI ONE"; colours above) with a big italic PAUSE, "BURIKI ONE" under it, and the sections with symbols; the chosen one on
  an orange slanted bar. The chosen section's rows are in a slanted panel on the right with an orange edge, a
  "PAUSED" tag top right ("ONLINE" in an online game), and the button hints in a bar along the bottom. Every
  hard-coded gold of the old menu now follows the accent (menu.cpp `ACC(alpha)`), so the slots' frame, the QUICK
  tag, the chosen row and the boxes are orange.
- **Sections** (ui.h UI_PAGE_*, top to bottom): RESUME (one row, Resume); SAVE STATES (the 8 slots, unchanged
  apart from where they sit; their button hints moved to the bottom bar); PICTURE (the old Display page as it
  was: display mode, window size, monitor, picture shape, widescreen display, graphics, quality with Low / Auto,
  screen filter, frame pacing, graphics card, frame-rate counter); SOUND (the old Audio); CONTROLS (unchanged,
  with Show: Save states); GAME (the old Game page, then the old Rules page's rows under it, as ReFury does);
  ONLINE (unchanged, experimental); SYSTEM (unchanged). Q / E or LB / RB change section, as the tabs did. The menu
  opens on PICTURE the first time (as ReFury), F1 / Back + Y on SAVE STATES.
- **Drawing** (fe_ui_d3d11.cpp, from ReFury): `uip_skew` (parallelograms: the shape test runs in unslanted
  coordinates, so the shader needed no new shape), `uip_art_toned` with pixel-shader mode 4 (the `prm.w > 3.5`
  branch: the art's brightness picks between a dark and a light version of the strip's colour, cut off outside
  the strip's slanted shape), `uip_art_faded`, the italic fonts CAT / HUGE and the ICON font (Segoe UI Symbol, the
  sections' symbols), glyph atlas 2048 x 2048. New here: `uip_art_w` (the art's width at a height).
- **The art** is still the ten fighting-style portraits built from the player's sprite ROMs at start-up
  (menu_art.cpp; nothing shipped). They are drawn as the owner's rules say: only inside the strip, cut off at its
  slanted edge; dark = mix(strip, black, 0.62), light = mix(strip, FFE6D2, 0.58), t = saturate(brightness x 1.15);
  50% strength, fading out to the left and the bottom; the orange edge line drawn after, on top. Two things
  differ from ReFury because of these portraits:
  - they are only three dim greys (black, about 20% and 31%: how the style intros draw them), which came out
    nearly invisible. `tone_for_menu` (menu_art.cpp, after ReFury's: keep_colour 0.85, brightness 0.92) first
    stretches each portrait so its brightest grey is nearly white. `BURIKI_DUMP_ART` still saves the game's own
    greys (it runs before);
  - most are narrower than ReFury's pictures, so at ReFury's place they ended in a straight line inside the
    strip: a narrow one is moved right until it reaches past the strip's edge (draw_menu, `ax`). Their tops end
    in a straight line too (where the game's sprite blocks end), so `uip_art_toned` also fades the top 7%.
  The black backdrop is still made see-through when the textures are made (fe_ui_d3d11.cpp load_art).
- **Narrow windows** (after ReBusters 2nd's copy): the help line breaks into up to four lines; on the save
  slots the QUICK tag moves onto the picture and the date shortens when the card is too narrow.
- **`--hidden-window`** (main.cpp, frontend.h, fe_window.cpp; new): the window is created without WS_VISIBLE and
  never shown, always windowed, any size (not shrunk to the monitor; `BURIKI_WINDOW=1920x1080` sets it); it
  also stops settings being written. With `--menu-test PAGE --menu-test-at 1800 --menu-shot X.bmp --no-sound` it
  makes menu pictures with nothing on screen (the back buffer of a hidden window is drawn and saved as usual;
  the game doesn't read keys or pads while its window isn't in front). The menu-test page names follow the new
  sections (resume saves picture audio controls game online system; display, widescreen and rules still work).
- Comments and strings that named the old pages: "(Game page)" in the Insert coin help and netplay.cpp's
  "different Language / region" message now say "(menu: Game)".
- **Checked** (all without a window on screen):
  - `build_recomp.ps1` builds. Clean boot to frame 1900: 6E606562242E7439; the soak script to frame 6050:
    C307A015EBF7970F (both as before).
  - `tools/netplay_test.py --port 47123`: PASS, solo / host / joiner 9A0AD546C7594DF6, 83 of 83 the same.
  - Setup's own build (build_from_rom.py into a scratch folder, deleted after): builds, its boot check passes,
    and a hidden `--menu-test game` picture from that exe shows the new menu.
  - Menu pictures with `--hidden-window` at 1920 x 1080 (RESUME, SAVE STATES with two quick saves made by
    `--test-keys`, PICTURE, CONTROLS, GAME, ONLINE) and at 1440 x 1080 with controller hints (SAVE STATES,
    CONTROLS), compared with refury_controls.png / refury_saves.png and colours_reburiki.png: the art only in the
    strip, blue, faint, fading left and down, cut at the slanted edge, the orange line over it.
- **Not tested:** on a real screen or a real controller; moving between sections and rows by hand (only by the
  test hooks); the ONLINE tag in a real online game; 16:10 or ultra-wide windows; a player's own menu_art.png
  (it is now drawn toned in the strip too). README's docs/images/menu.png still shows the old menu.

## The menu in two steps, QUIT, Menu mouse, filter preview, sound output, Peek (2026-12-04, 0.1.4)

ReFury's menu work from its 0.1.9 and 0.1.10 (tracker section 3b, with "Four more options" and "Peek"), copied
over. ReBuriki's colours (product.h MENU_*, the BURIKI_MENU_COLOURS override), its art placement and toning in
the strip, its save-state grid, its control capture and its 4-line help all stay as they were.

- **Two steps** (menu.cpp, from ReFury's): the sections are chosen first with up / down, the chosen section's page
  shown dimmed; A / Enter / right goes in, B / Esc comes back, B on the sections resumes, Start (Tab) resumes from
  anywhere. About 0.2 s fades, a flash on A; LB / RB and Q / E still jump sections. On RESUME, A resumes and the
  page slides away while it is lit. The Save states grid, Controls while a button is being recorded and the
  Online text boxes keep their own keys inside. **System > Menu style: Quick** is the old one-step menu.
- **Sections** are now RESUME, SAVE STATES, PICTURE, SOUND, CONTROLS, SYSTEM, ONLINE, QUIT (ui.h UI_PAGE_*).
  Where the old pages went:
  - Display -> PICTURE; Audio -> SOUND; Saves -> SAVE STATES (unchanged);
  - GAME (Unlock Silber, free play, language / region, restart now to apply, arcade save memory, then the Rules
    rows) -> SYSTEM, followed by Arcade operator menu, Pause in the background, Menu style, Menu mouse;
  - the old SYSTEM page (resume, operator menu, restart, quit) -> the QUIT section's box (Back to the game,
    lit first / Restart game / Quit to desktop) and System > Arcade operator menu; its Resume row is gone (the
    RESUME section does it). k_resume, act_quit and the "press again to quit" arming are gone.
  - Text that named the Game page now says System (hw.h's Insert coin help, netplay.cpp's language message,
    make_package.py's READ ME, README).
- **Menu mouse** (System, off by default; settings `menu_mouse`): fe_window.cpp queues mouse moves, clicks and the
  wheel (WM_MOUSEMOVE / LBUTTONDOWN / RBUTTONDOWN / MOUSEWHEEL) for ui_mouse; the pointer shows only while the
  menu is open with it on (WM_SETCURSOR, video_pointer_refresh). Right click goes back, middle button peeks.
- **Pause in the background** (System, off by default; `pause_in_background`): fe_present_frame holds, as the
  menu pause does (no emulated time passes), while another window is in front. Never online, nor with
  `--hidden-window`, `--frames` (new `fe.test_run`), `--test-keys`, `--menu-test`, `--shot-every`, `--no-save`, nor
  while a save state file is being written.
- **Sound** gains **Sound in the background** (on by default; `sound_in_background`; off silences the game while
  another window is in front, in fe_volume) and **Sound output** (`sound_output = NAME`, empty = Automatic).
  audio_out.cpp / .h are ReFury's: still waveOut, with the devices listed by their full Windows names (Core Audio,
  IMMDeviceEnumerator via DRV_QUERYFUNCTIONINSTANCEID, as waveOut's own names are cut to 31 characters), Automatic
  = WAVE_MAPPER (follows the Windows default). Changing it closes and reopens the device at once
  (audio_out_set_device from apply()); a named device that is gone plays on the default. Playback only: nothing
  the game sees changes, so fingerprints, save states and online play are untouched.
- **Screen filter preview** (Picture, while Screen filter is chosen): a card between the strip and the panel shows
  the paused game close up through the chosen filter, captioned with the filter's name and "Hold Y for full
  screen". fe_d3d11.cpp draw_preview renders the picture into its own texture at the card's pixel size, two
  screen pixels per arcade line (448 lines), after draw_picture in both the software and the HD paths; the ui
  shader draws it as mode 5 from t3 (fe_ui_d3d11.cpp uip_preview, ui_d3d_preview_size).
- **Peek**: hold Y, P, or the middle mouse button with Menu mouse on: the menu fades out and the paused game is
  shown full size with the settings as they are; a tag at the top (PEEK, the screen filter, "Let go of Y")
  fades after 1.5 s; the bottom bar shows "Y Peek". Not on Save states (Y deletes there).
- **settings.ini**: new fields `sound_in_background`, `pause_in_background`, `menu_style`, `menu_mouse`,
  `sound_output`; files without them load with the defaults.
- **Test hooks**: `--menu-test` names follow the sections (resume saves picture audio controls system online
  quit; display / widescreen -> picture, game / rules -> system still work) with `PAGE-list`, `PAGE-peek`,
  `quitbox`, `filter`, `PAGE@Row label` and `:pad` (the suffixes are now taken off before the name is matched,
  which ReFury's copy got wrong); `--test-keys` takes `N:click@x@y`; `BURIKI_MENU_ART=N` always draws picture N,
  `"N bare"` only the strip and its picture.
- **Checked** (no window on screen at any time):
  - `build_recomp.ps1` builds. Clean boot to 1900: 6E606562242E7439; the soak script to 6050: C307A015EBF7970F
    (both as before, before and after the last build).
  - `tools/netplay_test.py --port 47123`: PASS 6 times (solo / host / joiner 9A0AD546C7594DF6, 83 of 83 the
    same); one earlier run failed in 31 s with a joiner stopped at frame 0 and did not happen again.
  - Save state file: saved at frame 3000 of the soak, loaded in a fresh run with `BURIKI_STACK_SHIFT=4096`: both
    end C307A015EBF7970F.
  - Hidden-window menu pictures at 1920 x 1080 (frame 1800; the filter card and Peek at frame 3500 of the soak
    script, in a fight): the dimmed section list, PICTURE with the filter
    card, SOUND, SYSTEM (top and bottom rows), the QUIT box, Peek with the tag, RESUME lit with the page slid
    away, SAVE STATES with two saves, controller hints; and a sheet of the ten menu pictures as drawn in the strip.
- **Not tested:** by hand on a real screen, keyboard, controller or mouse (only through the test hooks: no
  real clicks, wheel or pointer); the fades and the A flash in motion; Sound output switching on a PC with
  several devices, or a device unplugged while chosen; Sound / Pause in the background with a real second
  window in front; Peek with the middle mouse button; the Quit box's Restart and Quit; the README pictures
  (docs/images/) still show the old menu.

## Tabs: the third menu style, now the default (2026-12-04, 0.1.6)

The owner chose a third look for the pause menu, first made in ReFury, for all five recomps, and made it the
default everywhere, existing installs included.

- **System > Menu style: Tabs** (`g_settings.menu_style == 2`, `tabs_style()` in menu.cpp). It works exactly as
  Quick (`two_step()` is only style 0); only the drawing differs.
- **draw_tab_band**: a 190-pixel band in MENU_STRIP across the top with an orange MENU_ACCENT edge, the big PAUSE,
  the game's name, and the sections as tabs; the chosen tab on an orange slanted bar that glides (g_tab_x,
  g_tab_w), LB / RB (Q / E) at the ends, clickable (HIT_TAB, HIT_HINT). If the tabs don't fit in UI_FONT_CAT
  they fall back to UI_FONT_HEAD. The left of the screen under the band is darkened a little.
- No strip: the panel starts under the band (py = TAB_BAND + 32), the section title is dropped (the tab names
  it), the blurb moves up and the rows start at py + 84; the save state cards at py + 96.
- **The fighter art inside the panel**, faded (0.30), toned MENU_PANEL / MENU_TINT, clipped to the panel's
  slanted shape. Buriki's portraits are narrower than ReFury's pictures, so x = px + W - max(0.70 h, width + 30)
  keeps the portrait at the panel's right edge.
- **The filter preview card** sits on the left, up to 700 wide and less slanted (chh / 12), its middle at 0.42 of
  the panel's height.
- **Default Tabs, for old installs too:** settings_defaults sets menu_style = 2, and the settings.ini key is
  renamed `menu_style` -> `pause_menu_style` (0-2). An old `menu_style = N` line is an unknown key and ignored,
  so every install starts on Tabs once; the choice made after that is kept under the new key.
- Checked: --menu-test pictures (filter, audio, saves) at 1920 x 1080 in a hidden window; no settings.ini, an old
  one with `menu_style = 0` (both open in Tabs) and `pause_menu_style = 0` (Two steps); the headless fingerprint
  6E606562242E7439 is unchanged. The README pictures (docs/images/) are retaken in Tabs (peek.png, which shows no
  menu, kept).
- **Not tested:** by hand on a real screen, controller or mouse.

## Game buttons in the menu, Shared buttons, keys by place (0.1.7, 2026-12-05, from the GitHub issues)

Tracker section 6 (D:\Recomp Shared\TRACKER.md), matched to ReFury's design and setting names.

- **6a. System > Game buttons in the menu** (`menu_game_buttons`, default 1; ReSho64 #3, arcade cabinets). Each
  player's game keys also work the open menu (`fe_menu_host.cpp` game_key_in_menu / game_pad_in_menu, table
  k_game_menu). Buriki One has a stick and two buttons, so: stick = move (with key repeat), Select = choose, Other
  button = back, Move left / Move right = previous / next section, Button 3 / 4 the same, Start = back to the game.
  The first row of the table that has the key wins: with the default keys Z is Select and Move left, so Z chooses,
  X goes back and C / V change section (the same four keys as ReFury's A B C D). The menu's own keys (arrows,
  Enter, Space, Esc, Backspace, Tab, F5, S, Delete, Q, E, PgUp, PgDn) always win, so a key never does two things.
  Controller: only game buttons on controller buttons the menu doesn't use itself (not A B X Y LB RB Start Back
  or the D-pad); in Modern that adds LT / RT = previous / next section. A button on several controls does one.
- **6b. Start and Insert coin** (Controls > Show: The game's screens, and the cabinet). Both players' keys can be
  changed; checked with --test-keys and BURIKI_TEST_SAVE=1 (controls.ini got p1_start_key = K, p1_coin_key = L,
  p2_start_key = M, p2_coin_key = semicolon). Keys are Windows key codes (the key's character), read back the same
  way, so any layout works. Start / coin defaults 1 2 5 6 are in the same places on US, French, Belgian, German,
  Czech and Dvorak layouts (checked with MapVirtualKeyEx). Two small fixes: the default letter keys now go by
  place (`defaults()` in fe_input.cpp, scan codes: on AZERTY player 1 gets W X C V, where Z X C V are on QWERTY;
  only for players with no controls.ini), and a symbol key shows the character the layout has on it.
- **6c. Controls > Show: In a fight > Shared buttons** (`shared_buttons_give_way`, default 1 = Just the attack; the
  other choice is named "Attack and guard" here, not ReFury's "Attack and step", because in this game the extra is
  Guard). Two clashes found, both for keys and buttons (`pad_bits` and `fe_read_host`):
  - In a fight, Guard on the same button as a stick direction or a step gave the attack and the guard at once
    (X on Stick down and Guard = down + L + R). Now Guard gives way to any of the arcade's own controls.
  - On the game's other screens, a button on both a stick direction and Select / Other moved the cursor while it
    confirmed. The ready-made Buttons attack scheme had this (A = Stick down and Select: "down L" on the fighter
    select screen). Now the direction gives way there.
  - Select and Other do nothing in a fight, so they never clash with an attack there.
- Tests: `BURIKI_FAKEPAD="X"` holds buttons on player 1's controller (a pretend one), `BURIKI_FAKEKEY=VK` (hex) a
  key; the arcade buttons given to the game are logged when they change, with "screens" or "fight" (the demo fight
  starts at frame 6477). Headless, 6600 frames, Just the attack / Attack and guard:

  | Held | Screens | Fight |
  |---|---|---|
  | Buttons attack scheme, A | L / down L | down / down |
  | Modern with X also on Stick down, X | down / down | down / down L R |
  | Modern with LB also on Move left, LB | nothing | L / L R |
  | Guard key = Down arrow | down / down | down / down L R |
  | Select key = Down arrow | L / down L | down / down |
  | Modern untouched, X (Guard) | nothing | L R |

  Menu (hidden window, --menu-test controls --test-keys): 56 (V) moved Controls -> System, 46 (F, player 2 down)
  moved down the rows, 43 (C) moved to Sound, 5A (Z) switched Mute; with `--set menu_game_buttons=0` nothing moved.
  The headless fingerprint at frame 1900 is unchanged (6E606562242E7439).
- **Not tested:** a real controller, arcade stick or non-QWERTY keyboard; by hand in a visible window.
- Building in a git worktree: tools/build_recomp.ps1 has D:\Buriki fixed as its root. A copy with the root set to
  the worktree and third_party left at D:\Buriki\third_party builds there (work\buriki_program_be.bin and
  work\bios_9fc00000.bin copied in first; run with --roms D:\Buriki\roms).

## Coin + Start on the keyboard opens the menu (0.1.8, 2026-12-05, tracker 6h)

For arcade cabinets whose encoders send only the game's keys (no Esc or Tab). ReFury's design, copied:
`coin_start_chord()` in `fe_input.cpp`, per player, on the keyboard keys only (controllers have Back + Start).
- The coin key reaches the game when it is let go (a 3-frame pulse), unless Start came while it was down.
- Start goes through as usual, except while the coin key is down.
- Both down: a request (`bind_take_menu_chord`) that `menu_host_frame` turns into opening the menu, and both keys
  are kept from the game until both are let go.
- `BURIKI_FAKEKEY` now takes `"VK[:FROM-TO],..."` (frames counted by `fe_read_host`), as ReFury's; the test log line
  shows both frame counts.
- Tests (hidden window, `--no-throttle`, keys at frames 400-460): P1 coin then start and start then coin (start
  passes until the coin key goes down, then "menu: Coin + Start", no coin given), coin alone (coin given at release,
  411-413, and the game's state differs from a run without it), the same for player 2 (6 + 2). The headless
  fingerprint at 1900 is unchanged (6E606562242E7439).
- With Game buttons in the menu on, the chord's own Start key-down could close the menu it had just opened: a game
  Start key-down does nothing in the menu while that player's coin key is held (`game_key_in_menu`,
  `bind_key_held`; from ReSho 64 by way of ReFury). Tested with a real key-down event (`--test-keys "450:esc,480:31"`,
  the menu opened by Esc, then Start): with the coin key held (`BURIKI_FAKEKEY=35`) the menu stays open (the run
  stays paused), without it Start closes the menu and the run reaches its last frame.
- README: a "Open the menu" row in the menu table, a paragraph under it, and the keyboard table's Menu row.

## 2026-12-21: Setup tickbox and playing from the zips (done for all the recomps at once)

- **Apps & features tickbox** (ReSho64 #5): a third box in Setup's shortcut row, ticked by default; unticked =
  what `/noregister` does (no registry write). Uninstall.exe is now always copied into the game folder, and
  the uninstall also removes SDL2.dll and gamecontrollerdb.txt.
- **ROMs read from the player's zips** (ReSho64 #6): Setup copies the zips into `<dest>/roms` (`buriki.zip`,
  `hng64.zip`) with `roms/zips.txt` (ROM file, zip copy, entry name, found by checksum) and removes the unpacked
  folders, but only after a short headless run from the zips passes. `runtime/romfs.cpp` (own zip + Deflate
  reader) reads a ROM file from disk if it exists, else from the zip. Install 176 -> 62 MB. Dumped frames
  600 / 1500 / 2999 identical to the unpacked run; update over an old install keeps settings; uninstall removes
  the copies.
