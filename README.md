# Foundry

A physically modeled salsa cowbell instrument. Build a rack of up to 13 bells, play five articulations per bell, and arrange two-bar phrases. The audio engine synthesizes impacts and resonances in real time.

[Player guide](https://lambdawalker.github.io/physical-modeling.cowbell/) · [Releases](https://github.com/lambdawalker/physical-modeling.cowbell/releases) · [Builds](https://github.com/lambdawalker/physical-modeling.cowbell/actions/workflows/release.yml)

![Foundry showing four bells and MIDI controls](Screenshots/Viewport.png)

## Editing controls

The top bar shows the full preset name and an abbreviation on each numbered slot. Use the wheel over the slots or click the arrows at the ends to reach all 13. The piano shows note names and octaves alongside the typing shortcuts. MIDI note 60 is C4. Click the articulation name to hear the selected slot.

Drag a knob up or down. Click its number once to type in the displayed unit. Press **Enter** to apply or **Esc** to cancel. A dim **CC --** is unassigned. Click any CC badge, type a controller number from 0 to 119 and press **Enter**. Press **Delete** while editing a badge to clear its override and restore any available factory mapping.

The teal knob varies the adjacent value on each hit. A depth of 25% allows a change of up to a quarter of the full range in either direction. On a 0–100 scale, 60 can become 35–85 and 95 can become 70–100. At 0% the value stays fixed. At 100% the whole range is available. Click the vertical switch to bypass variation or restore its last depth. Up is on and down is off. Existing projects keep their parameter values. Nonzero variation may sound wider than in earlier versions.

## Install

Starting with 3.1.5, each installer asks where to put **Foundry.vst3** and **FoundryMulti.vst3**. Choose the folder your DAW scans, then rescan after installation. The standalone application has a separate location.

| Platform | Installer | Default VST3 folder |
| --- | --- | --- |
| Windows x64 | `*-Setup.exe` | `%LOCALAPPDATA%\Programs\Common\VST3` |
| Debian / Ubuntu amd64 | `*.deb` | `/usr/lib/vst3` |
| macOS 11+ Intel and Apple silicon | `*.dmg` | `~/Library/Audio/Plug-Ins/VST3` |

Get an installer from Releases. For a newer untagged build, sign in to GitHub and download `foundry-packages` or `foundry-macos-installer` from the successful build run. Extract the artifact ZIP before opening the installer.

- **Windows** — Click Browse to choose a writable directory. Silent setup accepts `/S /VST3DIR="D:\Audio\VST3"`. Remove Foundry through Installed apps.
- **Linux** — Run `sudo apt install ./Foundry-3.4.0-Linux-amd64.deb` from the download folder. Enter an absolute path when prompted. Package managers that suppress prompts use the default on first install. Run `sudo dpkg-reconfigure foundry-cowbell` to choose again. The package manages links in the selected folder. For a per-user installation, extract the Linux VST3 ZIP to `~/.vst3`.
- **macOS** — Open the disk image and run **Install Foundry**. Click **Choose Folder** to change the destination. The standalone app goes in `~/Applications`. To uninstall, remove Foundry.app and the two Foundry VST3 bundles.

Windows Setup is unsigned. The Mac installer and bundles are ad hoc signed and unnotarized. Linux VST3 uses SSE4.2. The portable standalone archives need no plug-ins.

## First notes

Press **Q W E R T** for open mouth, muted body, open body, muted mouth and choke. Try **N** for a two-bell phrase. Select a numbered position, then click the profile name to choose from 35 shells. The picker and arrows follow alphabetical order, with ES-8 before ES-10. Saved kits keep their original profile numbers. The [full control reference](Source/standalone/PLAY.txt) covers MIDI, kit files and the step editor.

### Hand Bloom and edge strikes

When the rack extends beyond the piano, drag the keys or the scroll bar horizontally. Selecting a numbered bell brings its keys into view. The six keys before middle C play the salsa phrases.

On Bell 1, move the **Articulation** knob beside the piano to **Hand Bloom**. Set Grip to 90% and press **R**. The fingers let go over 100 ms, leaving the remaining vibration to ring. Try **Q** with **Direct edge**, **Glancing edge** and **Double contact**. Select **Original** to return to the usual strokes. **T** always chokes Bell 1.

[Listen to the eight strikes](Demos/Hand-Bloom.wav) individually, then together at 0:08. [Drag the one-bar MIDI example](Demos/Hand-Bloom.mid) into a track with Foundry 3.4.0 or later. Use Bell 1 with the default controller map and keep the CC events. The example changes grip and gesture on each eighth note. It resets both to zero at the bar line.

### Compare the sounds

[Hear the original 15 bells before and after the update](https://lambdawalker.github.io/physical-modeling.cowbell/Classic-before-after.wav). Each four-second group plays mouth and body in 3.2.0, then the same two notes in 3.2.1. [Find your bell’s start time](docs/reference-bells.md#original-bells).

[Hear all 20 reference profiles](Demos/Reference-bells.wav). Each pair starts with an open mouth strike and ends with an open body tap. Try **LP ES-13 Claro** for a short, bright handheld sound, **Herch 9″** for a deep ring, or **La Rosa 4″** for a high accent. See [measurements and demo timings](docs/reference-bells.md) for the fitting method and its limits.

## Build from source

Clone with submodules to get DPF, Pugl, bgfx, bx and bimg at their pinned revisions.

```sh
git clone --recurse-submodules https://github.com/lambdawalker/physical-modeling.cowbell.git
cd physical-modeling.cowbell
```

On Ubuntu 24.04 x86-64, install the packages listed in [the build job](.github/workflows/release.yml) and put `uv` on PATH. To build only the Linux VST3 instruments use `make -C Source -j2 vst3` and `make -C Source -j2 MULTI=1 vst3`. Both bundles land in `bin/`.

For all platforms, start with an empty dependency directory. The Linux build uses Zig for the standalone cross-builds and MinGW-w64 for the Windows VST3s.

```sh
export DEPS="$(mktemp -d)"
export CC=gcc-14 CXX=g++-14
Source/standalone/setup.sh
scripts/build.sh
packaging/linux-windows.sh
```

The build checks controller routing, strikes, kits and knob ranges. It also compares stereo renders for 93 controls and measures alternating strikes on all 35 profiles. The reference tests check the main mouth and body frequencies, block size independence and imported model priority. Run `scripts/test.sh` again after changing DSP code. Run `make -C Source render-test` in a graphical session to exercise the shared renderer. To build the Mac installer, copy the generated universal ZIP in `dist/` and `Source/standalone/{font,mesh}.inc` to the same paths in a macOS checkout with submodules. Run `packaging/macos.sh` with Xcode installed. This builds universal VST3s and the installer. Windows and macOS plug-in editors share the standalone software renderer and display it through OpenGL. The Linux editor uses Cairo and bgfx.

## Repository

| Path | Contents |
| --- | --- |
| `Source/` | Shared DSP, profiles, scene, panel and DPF plug-in |
| `Source/standalone/` | SDL2 application, asset generation and portable packager |
| `Source/tests/`, `Source/tools/` | Tests and demo renderers |
| `packaging/`, `scripts/` | Installers, builds and verification |
| `docs/`, `Demos/`, `Screenshots/` | Pages site, synthesized examples and UI previews |

## Release process

Pushes to main, pull requests and manual runs build test artifacts. Update `VERSION`, `Source/Foundry.cpp` and the first line of `Source/standalone/PLAY.txt` together. Pushing a matching `vMAJOR.MINOR.PATCH` tag publishes a GitHub Release with all installers, portable packages, the Linux VST3 ZIP and SHA-256 checksums after all platform checks pass. The documentation deploys independently through Pages.

Pushing the tag alone is enough. If you create the release in GitHub first, the workflow keeps its title and notes and uploads the missing files. Rerunning the publish job skips identical assets and stops before uploading if a same-named asset has a different or unavailable SHA-256 digest.

## Credits

Foundry code uses the [MIT license](LICENSE). Dependencies retain their own licenses. The embedded shaders come from bgfx's cubes example. The optional calibration data in `Source/fit1.txt` derives from [VSCO 2 Community Edition](https://github.com/sgossner/VSCO-2-CE). Model names identify acoustic references. Foundry is independent of the manufacturers. Private reference recordings, user kits, build products and installed applications stay outside Git.

## Shared Pulso dependencies

After cloning or pulling, run `git submodule update --init --recursive` from this repository. The product pins [Common](https://github.com/lambdawalker/physical-modeling.pulso.common) for DSP, MIDI, editor and build code and [Art](https://github.com/lambdawalker/physical-modeling.pulso.art) for procedural 3D models. Both are build-time dependencies under `Source/vendor/pulso/`. No separate library installation is needed to play the instrument.
