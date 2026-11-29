# intaglio

> **AI-assisted project.** This codebase was created with [Claude](https://claude.com/claude-code)
> (Anthropic), directed and reviewed by a human author. On macOS it has been loaded into
> Resolume Arena 7.29 only through Arena's REST API, to check its presets on a still test card,
> and **never used in a show**. Everything below is measured by an offline harness that drives
> the real plugin class in a headless GL context: the lines counted against the pitch, the ink
> coverage against the weight curve, a solid plate at the dark end and bare paper at the light
> end, and the angles the lines actually come out at. Each check runs at two rasters and fails if
> they disagree, a run against a wrong model fails if any check passes, and a control sweep fails
> if any parameter does nothing. The numbers are under [Status](#status).

Engraving for Resolume Arena and Avenue, as an FFGL effect. It turns your clip into
a ruled plate, the way a banknote or an old book illustration is drawn. An engraver
can't choose a grey, because the plate only has lines, so tone is made by how close
together they are and how fat each one is. The lines follow the shapes in the
picture, swelling into the shadows and tapering away in the light.

<!-- downloads:start -->

## Download

**[v0.1.1](https://github.com/stoatworks-labs/intaglio/releases/tag/v0.1.1)** — prebuilt for macOS and Windows. Pick your platform:

<details>
<summary><b>macOS</b> — Universal (Apple Silicon + Intel)</summary>

| Build | Download | Size |
| --- | --- | --- |
| Universal (Apple Silicon + Intel) · .dmg disk image | [`intaglio-0.1.1-macos-universal.dmg`](https://github.com/stoatworks-labs/intaglio/releases/download/v0.1.1/intaglio-0.1.1-macos-universal.dmg) | 256 KB |
| Universal (Apple Silicon + Intel) · .zip archive | [`intaglio-macos-universal.zip`](https://github.com/stoatworks-labs/intaglio/releases/latest/download/intaglio-macos-universal.zip) | 214 KB |

</details>

<details>
<summary><b>Windows</b> — x64</summary>

| Build | Download | Size |
| --- | --- | --- |
| x64 · .exe installer | [`intaglio-0.1.1-windows-x86_64-setup.exe`](https://github.com/stoatworks-labs/intaglio/releases/download/v0.1.1/intaglio-0.1.1-windows-x86_64-setup.exe) | 263 KB |
| x64 · .zip archive | [`intaglio-windows-x86_64.zip`](https://github.com/stoatworks-labs/intaglio/releases/latest/download/intaglio-windows-x86_64.zip) | 138 KB |

</details>

All builds, checksums and release notes: [github.com/stoatworks-labs/intaglio/releases](https://github.com/stoatworks-labs/intaglio/releases).

macOS builds are signed and notarised and open normally. The Windows builds are unsigned, so SmartScreen warns once.

<!-- downloads:end -->

## The one idea

**Tone is carried by the line rather than the pixel.** A line swells where the
tone darkens and tapers where it lightens; at the dark limit it's as wide as
the pitch and the plate goes solid, and at the light limit it tapers to
nothing and leaves bare paper. Cross-hatching adds a second and a third set at
other angles when one set runs out of range.

What falls out of that without anyone arranging it:

- **The shading of an engraving.** Nothing here draws a grey; the greys are
  what a ruled line does when you look at it from far enough away.
- **Detail survives in the darks as line weight rather than as mud**, because
  the lines only close up where the model says the coverage has actually
  reached one.
- **The moiré where two hatch sets cross**, which real plates do too, and this
  one does for the same reason.

And the lines obey the picture, because they follow a flow field built from
the structure tensor of the tone (the same field [nib](https://github.com/stoatworks-labs/nib)
uses, copied from it rather than worked out a second time).

## This is not nib

nib draws the edges. Intaglio draws the tone: lines everywhere, whose spacing
and weight carry the shading, and which happen to obey the edges because they
follow the same flow field.

The test that separates them is a flat grey area. nib draws nothing there,
because there's no edge. Intaglio has to fill it with evenly spaced lines of
the pitch and weight that grey calls for:

![A flat grey panel filled with evenly spaced diagonal lines](docs/flat-panel.png)

<sub>A crop of the flat panel on the harness's test card, a region with no
edge anywhere inside it. Rendered by `igtest --crop` rather than captured from
Resolume.</sub>

![The test card as an engraving: rings, a flat panel, a disc, a tone ramp](docs/hero.png)

<sub>The whole card. The rings on the left are the analytic part: their
tangent is known in closed form, which is what makes the flow field a
measurement. The flat panel is the crop above; the strip along the bottom is a
tone ramp through every weight the curve can ask for. Rendered by the plugin's
own offline harness (`igtest`).</sub>

[![Intaglio — engraving as an effect, for Resolume](docs/video-thumb.png)](https://www.youtube.com/watch?v=nMA4ogsfsdQ)

*[Watch it](https://www.youtube.com/watch?v=nMA4ogsfsdQ) (56 seconds): tone
carried by line weight alone, a plain hatch bending round the form as
Coherence comes up, cross-hatching arriving with the shadows, Invert as a
white-line engraving, and the ink, paper, etch and burr controls, ending in
banknote green. It's all the plugin's own output. An FFGL plugin doesn't have a
window to film, so the footage comes from this repo's offline harness
(`igtest --pipe`, driven by a cue sheet) rather than a screen, and the clips are
Resolume's bundled demo media.*

## Controls

- **Flow** — Detect On (which channel carries the picture; a red line on a blue
  field has enormous chroma contrast and almost no luminance contrast, so
  Saturation isn't an exotic setting), Detail (the scale the structure is read
  at), Flow Smoothing, Coherence, Angle Offset. **Coherence at zero ignores the
  picture's structure entirely** and rules a plain global hatch at Angle
  Offset, which is what this effect would be without the idea in it. That A/B
  is one control away on purpose.
- **Line** — Line Pitch (the ruling, in lines across the frame, not in pixels),
  Weight Curve, Min Weight, Max Weight, Taper. Min and Max Weight are the two
  ends of the claim: at Max Weight 1 a black input makes the plate solid, and
  at Min Weight 0 a white input leaves bare paper.
- **Cross-hatch** — Sets (1/2/3), Cross Angle, Engage Threshold, Engage
  Softness. The second set arrives progressively below the threshold, so it
  comes in with the shadows rather than switching on.
- **Plate** — Ink, Paper, Plate Tone (the veil a wiped plate keeps), Bite (how
  irregular the etch is), Burr (the curl of metal a drypoint needle throws up
  on one side of the furrow, which holds extra ink; it's what tells a
  drypoint from an engraving across a room).
- **Output** — Mix, Invert. Invert makes a *white-line* engraving: the burin
  cuts the highlights instead of the shadows. It isn't a colour swap: the
  lines still follow the picture's own structure, so what comes out is a
  different drawing rather than the same one photographed as a negative.

Every length is a fraction of the frame height rather than a number of pixels,
so the same settings give the same drawing at 720p and at 4K. That's checked
rather than just claimed: the measurements run at two rasters and fail if they
disagree. Up to v0.1.0 it wasn't true at the top of Flow Smoothing, whose blur
stopped at 32 pixels: above about 0.73 at 1080p and 0.56 at 4K the control fell
short of what it asked for. v0.1.1 smooths by the amount it says at every size
(`igtest --smoothing`), and below those points renders are byte-identical to
v0.1.0's. A show saved above them looks calmer than it did.

## Presets in Resolume's own menu

Intaglio puts six presets in **Resolume's own preset menu** for the effect, the
dropdown at the top of its panel:

- **Steel Engraving**: fine black cross-hatching at 60° on white.
- **Banknote Green**: very fine green lines in three sets.
- **Drypoint**: coarser lines with plate tone, bite and a heavy burr.
- **Woodcut**: one set of heavy, flowing lines and no cross-hatch.
- **White Line**: light lines on dark paper, inverted so the picture still
  reads as a positive.
- **Blueprint**: straight white hatching on blue, inverted the same way.

There's nothing to install. The first time Arena or Avenue loads the plugin, it
writes them into

```
~/Documents/Resolume Arena/Presets/Video Effects/SW Intaglio/
```

before Resolume reads that folder, so they're there on the first launch. They
are ordinary Resolume presets. Intaglio only replaces a file it wrote and you
haven't changed since: edit one and yours stays, delete one and it stays
deleted (delete the whole `SW Intaglio` folder to have them all back). Set the
environment variable `STOATWORKS_ARENA_PRESETS=off` to stop it writing
anything. The presets leave Detect On and Detail (which depend on your
footage), Angle Offset (your angle: the cross-hatch follows it), Mix and
Arena's own Opacity alone.

## Status

**v0.1.1, and still early days.** v0.1.0 was built on 2026-09-22 and released
on 2026-09-23.

User guide: [docs/USER-GUIDE.md](docs/USER-GUIDE.md), also at https://stoatworks-labs.com/software/intaglio/guide/

On macOS, a local build of v0.1.1 has been loaded into Resolume Arena 7.29 on an
Apple M4 Max and driven through Arena's REST API: all six presets are listed and
each recalls exactly. They were drawn on a still test card, so nothing about
moving video has been seen in Resolume, and it has never been used in a show.
Everything else here comes from the offline harness, which drives the real
plugin class headless. `oxbow probe` reads the bundle the way a host does and
finds `SW Intaglio` / `IG01` / effect. There's no OpenFX port. The
[browser demo](https://intaglio-demo.stoatworks-labs.com) runs the plugin's own seven
passes ported to WebGL2, and `demo/tools/check_shaders.py` holds that GLSL
character for character against `source/Shaders.cpp`, but the `Controls.cpp`
conversions and the buffer sizing beside it are a hand translation and nothing
checks those. The render cost is measured on
macOS (Apple Silicon) only: **0.59 ms/frame at 720p, 1.19 at 1080p,
4.57 at 4K** (medians of three runs; the 720p figure jitters between 0.59
and 0.75). v0.1.1's wider Flow Smoothing costs about the same (4.3 to 4.8 ms
at 4K) and takes about 44 MB more memory at 4K. The universal build has never
run on an Intel Mac.

The checks have run on a second rasteriser. GitHub's macOS runner has no GPU,
so CI (`.github/workflows/ci.yml`) runs `--flow`, `--pitch`, `--weight`, `--limits`, `--perpendicular`, `--crosshatch` and `--negative` and the control sweep
(`tools/sweep.py`) on Apple's software renderer, and on 2026-09-23 all of them
passed. The Windows x64 DLL has been compiled with MSVC by `release.yml` on
GitHub.

In Resolume Arena 7.27.1 on software rendering, v0.1.1 passes the fleet's Arena gate: it loads, draws and stays up, all 26 controls it probes change the picture, and all 6 presets are listed and recall exactly. Before that, on Windows, a CI build of the v0.1.0 source went through the fleet's Arena gate on 2026-09-23 (Resolume Arena 7.27.1 on win-lab, Mesa llvmpipe, no GPU) and passed 9 of 9. It loads from Extra Effects, registers as `SW Intaglio` / `IG01` / effect, all 31 host parameters (Arena's Opacity plus these 30) match the declaration in name, order, type, range and default, it renders, Arena's log stays clean, and all 26 controls the gate probes moved the picture. That says nothing about speed or a real GPU.

The plugin shows 30 parameters in all (`igtest --list`): the 25 controls and a
five-entry About block (About, User guide, Project page, Source on GitHub,
Support the work). `source/StoatworksAbout.h` is generated by the fleet's
`sync-about.py` and `ATTRIBUTIONS.md` by `sync-attributions.py`.

What's measured, on this Mac:

| | |
| --- | --- |
| the flow field | 6.74° from the rings' analytic tangent at the least-smoothed setting, 0.49° at the best — a **93%** improvement at 960×540 and 87% at 480×270, against a floor of 33% |
| the ruling | 33 lines counted across a window that is 32.0 pitches wide, at both rasters, identical |
| the weight curve | worst error **0.0005** in coverage across five tones, against a tolerance of 0.005; the two rasters agree to 0.0000 |
| the two limits | a black input prints **1.000000** and a white one **0.000000**, for one, two and three sets, at both rasters |
| perpendicularity | lines **0.00°** and **0.02°** from perpendicular to a known gradient, at the two rasters |
| the cross-hatch angle | **62.00°** measured for 62° asked, at both rasters |
| the cross-hatch union | one, two and three sets reach the tone asked for to **0.0009**, except three at exactly 60°, which over-cover by 0.025 |
| Flow Smoothing | at 0.8, 0.9 and 1.0 the blur is within **1.6%** of the amount the control names, at 1920×1080 and 480×270, and the two agree to 0.8% (v0.1.0's fell 6%, 24% and 45% short at 1080p) |
| the host's drawing state | **0 of 22** items changed after loading, five frames and unloading, and a host that leaves blending on doesn't reach the picture (v0.1.0 changed 38) |
| negative controls | six deliberately wrong models, **all six** detected |
| dead controls | **25** parameters, all live |

What **isn't** verified yet:

- **The hatch coordinate is an approximation, and it has to be.** An evenly
  spaced family of curves following an arbitrary direction field doesn't
  exist (which is why real engravings bifurcate), so where the flow turns
  sharply the lines converge, shear and split. It's exact for a uniform field
  and for concentric circles wherever they're centred, which are the two cases
  the harness can measure, and it's an approximation everywhere else.
  See `AGENTS.md`.
- **Three hatch sets at exactly 60° are phase-locked** and over-cover by about
  2.5%. Two sets at any angle, and three at any other angle, are exact.
- At the very finest rulings on a 4K frame the phase is sampled below the
  ruling's own Nyquist rate and the finest lines alias.

## Build

C++17 + GLSL 4.10, CMake, FFGL 2.1 (SDK vendored as a submodule). macOS builds
are universal (arm64 + x86_64); Windows needs GLEW via vcpkg.

    git clone --recursive https://github.com/stoatworks-labs/intaglio
    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build
    cmake --install build          # into Resolume's Extra Effects

## Building and testing

The offline harness renders the plugin class itself, headless:

    ./build/igtest --out /tmp/frame.png       the test card, engraved
    ./build/igtest --pitch                    the ruling, counted
    ./build/igtest --weight                   coverage against the weight curve
    ./build/igtest --limits                   solid at one end, bare at the other
    ./build/igtest --perpendicular            the lines against a known gradient
    ./build/igtest --crosshatch               the second set, and its angle
    ./build/igtest --flow                     the flow field, in degrees
    ./build/igtest --smoothing                Flow Smoothing's blur, at two rasters
    ./build/igtest --negative                 every check above, against a wrong model
    ./build/igtest --glstate                  the host's GL state handed back as found
    ./build/igtest --diag                     the log folder, made without a shell
    ./build/igtest --bench                    720p through 4K (honours --set)
    ./build/igtest --pipe --size 1920x1080 --script cues.txt
                                              raw RGBA frames in and out, for filming
    python3 tools/sweep.py                    no control is silently dead
    tools/verify.sh                           all of it, in about twenty seconds

<!-- attributions:start -->
This project is built on other people's work — see [ATTRIBUTIONS.md](ATTRIBUTIONS.md).
<!-- attributions:end -->

## Licence

MIT.

The method is from the published computer-graphics literature: the structure
tensor as the right way to average orientations, and the edge tangent flow
built from it (Kang, Lee and Chui, and the coherence-enhancing filtering line
of work it sits in). Both are described in papers, and nothing was copied from
anyone's source; the implementation here is this fleet's own, taken from nib.
