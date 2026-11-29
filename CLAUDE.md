# intaglio

Engraved line shading — an FFGL effect plugin for Resolume Arena/Avenue that
turns a clip into a ruled copper plate, where tone is carried by the pitch and
weight of the line. C++/GLSL, CMake MODULE → universal `.bundle` (macOS) +
Windows `.dll`. MIT. ID `IG01`, display name `SW Intaglio`.

Read `AGENTS.md` before changing the phase pass, the coverage arithmetic, or
anything about how the hatch sets combine.

## Commands (CMake)
- Configure: `cmake -B build -DCMAKE_BUILD_TYPE=Release`
- Fast dev build: add `-DCMAKE_OSX_ARCHITECTURES=arm64`
- Build: `cmake --build build`
- Install to Resolume: `cmake --install build`
- Render offline: `./build/igtest --out /tmp/frame.png`
- The test card on its own: `./build/igtest --card /tmp/card.png`
- One region of a frame, for a figure: `./build/igtest --out docs/flat-panel.png --crop 0.53,0.34,0.73,0.88`
- List parameters: `./build/igtest --list`
- Set anything by name: `./build/igtest --set "Coherence=0" --set "Sets=2"`
- Film it: `ffmpeg ... -f rawvideo -pix_fmt rgba - | ./build/igtest --pipe --size 1920x1080 --script cues.txt | ffmpeg -f rawvideo -pix_fmt rgba -s 1920x1080 -i - out.mp4` (cue lines: `frame Parameter Name value`)

## Verify
- Everything: `tools/verify.sh` (~20 s: fresh universal build, every check, the
  host checks, the sweep, the Arena presets, lipo, plist, ad-hoc signature,
  `oxbow probe`)
- **The ruling**: `./build/igtest --pitch` — lines counted across a flat field
  against width over pitch, at two rasters, which must agree exactly.
- **The weight curve**: `./build/igtest --weight` — coverage at five tones, plus
  the cross-hatch union at one, two and three sets.
- **The two limits**: `./build/igtest --limits` — solid at black, bare at white,
  checked against the model *and* against the render.
- **The angles**: `./build/igtest --perpendicular` and `--crosshatch`.
- **The flow field**: `./build/igtest --flow` — nib's measurement, re-run
  against this repo's copy of the shader.
- **Flow Smoothing**: `./build/igtest --smoothing` — the blurred tensor's sigma
  measured across an edge at 0.8, 0.9 and 1.0, at 1920×1080 and 480×270,
  against the sigma the control names (3%), and the two rasters must agree.
  v0.1.0's blur stopped at 32 texels and fails it.
- **The checks can fail**: `./build/igtest --negative` — every check above run
  against a deliberately wrong model (six of them), and required to fail.
- **The host's GL state**: `./build/igtest --glstate` — 22 items handed back as
  found after InitGL, five frames and DeInitGL, and a host that left blending
  on doesn't reach the picture.
- **The log folder**: `./build/igtest --diag` — made without a shell, with an
  apostrophe and double quotes in its path. Runs before any GL, in a process
  of its own (`diag::init()` happens once per process).
- No dead controls: `python3 tools/sweep.py`
- Render cost: `./build/igtest --bench`; it honours `--set`, so a worst case
  can be timed (`--bench --set "Flow Smoothing=1"`)
- The Arena presets are current: `python3 <kit>/arena_presets.py build . --check`
  (verify.sh's "Arena presets" step; skipped when the kit isn't checked out)
- The browser demo still runs the plugin's GLSL: `python3 demo/tools/check_shaders.py`
- Universal + exports: `lipo -archs` and `nm -gU … | grep _plugMain` — never
  trust the build log for either.

## Notes
- **Tone is carried by the line.** Coverage is a function of the local
  darkness; the line's half-width is half the coverage times the pitch. The two
  ends are the claim: coverage 1 is a solid plate, coverage 0 is bare paper.
- **The hatch coordinate is an integral, not a projection.** The phase pass
  walks from the frame centre to each phase texel accumulating `n . dq` and
  `t . dq`. Exact for a uniform field and for concentric circles; an
  approximation elsewhere, and necessarily so. Don't replace it with
  `dot( p - centre, n( p ) )` — that shatters far from the centre, and the
  reason is in AGENTS.md.
- **One walk serves all three sets.** A set at `phi` has coordinate
  `( cos phi * A + sin phi * B ) / pitch`.
- **Every length is a fraction of the frame height**, never pixels. That is what
  makes the plugin scale-invariant and what lets every check run at two rasters
  and demand agreement.
- **Two sets at the same angle are one set.** `FoldCoincidentSets` — without it
  Cross Angle at 90° with three sets prints the same share twice in the same
  place and the plate comes out 11% short.
- **The flow is believed by `sqrt( l1 - l2 )`, not by anisotropy.** Anisotropy
  is scale free, so steering by it makes the plate follow the noise floor across
  every plain area in the picture.
- All host parameters are 0..1 and mapped in `Controls.cpp`. `SetParamInfo`
  clamps a standard default into 0..1 before `SetParamRange` can widen it.
  Option parameters hold the element value.
- `patch`, `sample`, `input`, `output`, `filter`, `common`, `active`, `half`,
  `layout`, `flat` are GLSL reserved words, and `step`, `distance`, `mix` are
  built-ins that must not be shadowed. Shader errors surface only at runtime,
  in the diagnostics log. `tools/verify.sh` greps for the reserved ones because
  glslc is optional and skips.
- Randomness in shaders is integer hashing (PCG-style), never `fract(sin(...))`.
- Override `SetTextParameter` to return `FF_SUCCESS` for the About block, or no
  host can instantiate the plugin at all.
- `intaglio_core` is an OBJECT library, not STATIC — the plugin registers itself
  from a file-scope constructor nothing references by name.
- **Hand the host's GL state back; don't lean on `ffglex::Scoped*`**, which
  reset to 0 rather than restore. `HostGLState` (Intaglio.cpp) wraps InitGL
  and ProcessOpenGL: it saves the framebuffers, viewport, program, vertex
  array, array buffer, active unit, the textures on units 0 and 1 and the
  clear colour, switches blend, scissor, depth test and culling off for the
  passes, and puts all of it back. It makes unit 0 active on the way in,
  because `PassBuffer::Ensure` and `GenerateMipmaps` bind on whichever unit is
  active. `igtest --glstate` is the check.
- **The tensor blur reads whole mip levels.** Past 32 texels of reach
  `tensorBlurFor` spreads its 32 taps out and reads the first whole level at
  least the stride wide. Never a fractional `textureLod`: that's a trilinear
  read, and it doubled the blur's cost at 4K on Apple Silicon.
- Arena presets: `presets/arena.json` (hand-written; `keep` lists Opacity,
  Detect On, Detail, Angle Offset and Mix) → `python3 <kit>/arena_presets.py
  build .` → committed `presets/arena/Video Effects/SW Intaglio/*.xml` →
  compiled in by `cmake/ArenaPresets.cmake` (each XML is a configure
  dependency, so the next build reconfigures). The kit is
  `~/Projects/infrastructure/stoatworks-backend/resolume-presets/`
  (`ARENA_PRESETS_KIT` overrides); `presets/arena-schema.json` is harvested
  from a running Arena by `arena_presets.py harvest`. `source/ArenaPresets.*`
  and `cmake/ArenaPresets.cmake` are vendored: fix them in the backend, then
  `sync.sh`. `installBundled()` runs at the end of the constructor, once per
  process, and does nothing outside Arena/Avenue; `STOATWORKS_ARENA_PRESETS=off`
  stops it.
- macOS build must be universal. Verify with `lipo`, never the build log.
- 30 parameters (`./build/igtest --list`): 25 controls, then the five-entry
  About block (About, User guide, Project page, Source on GitHub, Support the
  work). `PT_ABOUT_BUTTON_4` exists because the guide link made four buttons;
  a `static_assert` against `about::kParamCount` keeps the enum honest.
- `source/StoatworksAbout.h` is GENERATED by stoatworks-backend's
  `sync-about.py` and `ATTRIBUTIONS.md` by `sync-attributions.py` — re-run
  those, never hand-edit. The user guide is `docs/USER-GUIDE.md` (the only copy
  anyone edits); `docs/USER-GUIDE.pdf` and
  https://stoatworks-labs.com/software/intaglio/guide/ are rendered from it by
  the website's `build_guides.py`.

## Released
- Public at github.com/stoatworks-labs/intaglio (created 2026-09-23), released
  at v0.1.0 on 2026-09-23. Registered on the website (projects.json, beta, with
  a guide) and in stoatworks-backend (sync-about TARGETS, names.json,
  visibility.json, derived.json).
- CI (`ci.yml`) runs on GitHub's GPU-less macOS runner, i.e. Apple's software
  renderer: `igtest --flow --pitch --weight --limits --perpendicular
  --crosshatch --negative` and `tools/sweep.py` all passed there on
  2026-09-23. The Windows x64 DLL has been compiled with MSVC by `release.yml`.
  The Windows Arena result is recorded in README Status and AGENTS.md.
- v0.1.1: six presets in Resolume's own menu, Flow Smoothing past 32 texels,
  the host's GL state handed back, the log folder made without a shell. On
  macOS it was loaded into Arena 7.29 on an Apple M4 Max (a local build,
  driven through Arena's REST API): all six presets listed and recalled
  exactly, drawn on a still test card. `tools/verify.sh` passes. Windows:
  In Resolume Arena 7.27.1 on software rendering, v0.1.1 passes the fleet's Arena gate: it loads, draws and stays up, all 26 controls it probes change the picture, and all 6 presets are listed and recall exactly.

## Not done yet
- On macOS, only the REST-driven Arena 7.29 run above: never used in a show,
  and never seen on moving video in Resolume. No OFX port. Never built on
  Linux; the universal build has never run on an Intel Mac; render cost is
  measured on macOS (Apple Silicon) only.

## Browser demo

`demo/` is the page at **intaglio-demo.stoatworks-labs.com**: the plugin's own
seven passes, copied across unedited, plus a hand port of `Controls.cpp`, the
buffer sizing and `tensorBlurFor` in `Intaglio.cpp` (so the page carries the
v0.1.1 Flow Smoothing fix). The kit in `demo/vendor/` is vendored from
`infrastructure/stoatworks-backend/resolume-demo/` by its `sync.sh` — fix a kit
bug THERE, never here. There is no build step; `cf-run npx wrangler deploy` from
the repo root uploads `demo/` as it stands, and the page is verified by content
rather than by status code. `AGENTS.md` has what the page leaves out and why.

## Diagnostics

`source/Diag.{h,cpp}` — log file only, no crash handler (this runs inside
Resolume). It exists for the failure that actually happens: a shader that will
not compile, which otherwise looks like "the plugin does nothing" with no
message anywhere. It records which of the seven passes it was, and the GL
vendor/renderer next to it.

    ~/Library/Logs/intaglio/intaglio.YYYY-MM-DD.log

`InitGL` calls `diag::init()` before anything else. **nib does not**, which is
why nib's log has never been written — see AGENTS.md. In Resolume the preset
installer's one line (written only when it installs or updates something) can
open the log earlier, from the constructor. The folder is made with `mkdir(2)`,
never a shell (v0.1.0's `mkdir -p '<path>'` broke on an apostrophe in the
path); `INTAGLIO_LOG_DIR` overrides it, and `igtest --diag` checks it.
