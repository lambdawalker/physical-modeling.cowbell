# Foundry

A physically modeled salsa cowbell instrument. Build a rack of up to 13 bells, play five articulations per bell, and arrange two-bar phrases. The audio engine synthesizes impacts and resonances in real time.

[Player guide](https://lambdawalker.github.io/physical-modeling.cowbell/) · [Releases](https://github.com/lambdawalker/physical-modeling.cowbell/releases) · [Builds](https://github.com/lambdawalker/physical-modeling.cowbell/actions/workflows/release.yml)

![Foundry showing four bells and MIDI controls](Screenshots/Viewport.png)

## Install

Get an installer from Releases. Before the first tagged release, open the latest successful build under Builds and download its artifacts while signed in to GitHub.

| Platform | Installer | Contents |
| --- | --- | --- |
| Windows x64 | `*-Setup.exe` | Standalone, current-user Start menu entry and uninstaller |
| Debian / Ubuntu amd64 | `*.deb` | Standalone, desktop entry and two VST3 instruments under `/usr/lib/vst3` |
| macOS 11+ Intel and Apple silicon | `*.pkg` | Universal standalone in Applications |

Portable builds are also available. Extract the complete archive. The Windows and macOS installers are unsigned. The Mac app is ad hoc signed and unnotarized. Linux VST3 uses SSE4.2. Choose the stereo edition unless you want separate mixer buses.

## First notes

Press **Q W E R T** for open mouth, muted body, open body, muted mouth and choke. Try **N** for a two-bell phrase. Select a numbered position, then use the arrows around the profile name to change its sound. The [full control reference](Source/standalone/PLAY.txt) covers MIDI, kit files and the step editor.

## Build from source

Clone with submodules to get DPF, Pugl, bgfx, bx and bimg at their pinned revisions.

```sh
git clone --recurse-submodules https://github.com/lambdawalker/physical-modeling.cowbell.git
cd physical-modeling.cowbell
```

On Ubuntu 24.04 x86-64, install the packages listed in [the build job](.github/workflows/release.yml) and put `uv` on PATH. To build only the Linux VST3 instruments use `make -C Source -j2 vst3` and `make -C Source -j2 MULTI=1 vst3`. Both bundles land in `bin/`.

For all platforms, start with an empty dependency directory. The Linux build uses Zig for Windows and both macOS architectures.

```sh
export DEPS="$(mktemp -d)"
export CC=gcc-14 CXX=g++-14
Source/standalone/setup.sh
scripts/build.sh
packaging/linux-windows.sh
```

The build checks controller routing, strikes, kits and slider ranges. It also compares stereo renders for 78 controls and measures alternating strikes on all 15 profiles. Run `scripts/test.sh` again after changing DSP code. Run `make -C Source render-test` in a graphical session to exercise the shared renderer. To build the Mac installer, transfer the generated universal ZIP in `dist/` to the same directory in a macOS checkout and run `packaging/macos.sh`.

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
