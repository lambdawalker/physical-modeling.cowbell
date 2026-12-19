# Foundry

Play a physically modeled salsa cowbell by choosing **where the stick lands, how hard it hits and when your hand damps the ring**. Front, Bend and Side are three playable areas on one vibrating shell. The classic five keys per bell are still available. Build a rack of up to 13 bells and arrange two-bar phrases.

[Try the surface](#playing-by-position) · [Hear nine strikes](Demos/Surface-XY.wav) · [How a strike works](docs/strike-model.md)

[Player guide](https://lambdawalker.github.io/physical-modeling.pulso.cowbell/) · [Releases](https://github.com/lambdawalker/physical-modeling.pulso.cowbell/releases) · [Builds](https://github.com/lambdawalker/physical-modeling.pulso.cowbell/actions/workflows/release.yml)

![Foundry showing four bells, the XY pad and the shared Pulso keyboard](Screenshots/Viewport.png)

[Model + I/O and output pairs](#modeling-and-capture) · [Pulso feature guide](https://github.com/lambdawalker/physical-modeling.pulso/blob/main/docs/roadmap.md)

## Microphones, effects and 3D navigation

Open **Mic + FX** in the upper left of the viewport. The microphone follows the selected slot and shares its controls with the mixer. Neutral keeps the original uncolored pickup.

- **Dynamic** emphasizes the impact and body of a hit.
- **Condenser** brings out the first edge and high-frequency detail.
- **Ribbon** rounds the attack and adds warmth at close range.

Start at the same distance and angle when comparing models. Turn a knob by dragging vertically or click its number, type a value and press Enter. Use **Bypass FX** to compare processing while keeping the mic and the existing room sound.

Low cut, tone and compression operate on each source with shared settings. Reverb adds a stereo tail with adjustable decay. Echo has time in milliseconds and feedback. Both returns start at zero. In either split mode, listen to the Room output for the returns. The new controls are available for host automation.

In 3D, drag the middle mouse button to orbit, hold Shift while dragging it to pan, and use Ctrl with the middle button or the wheel to zoom. Home resets the view when the editor has keyboard focus. Left and right buttons retain the playing gestures.

### Virtual studio

**Mics** gives each selected source two microphone paths. On paired engines the controls apply to both channels. A starts on Classic and B starts off. With Radiation enabled, Classic A uses an omnidirectional reference. For placement, select Omni, Cardioid, Supercardioid or Figure 8. The model controls the capsule color independently. Start with Cardioid at 24 cm and a 0° angle. Drag the polar plot horizontally for azimuth and vertically for elevation. Shift-drag changes the distance. These edits move the capsule in the 3D view. Orbiting the camera never changes the mix.

- Azimuth 0° faces the player. Positive angles move right. Elevation +90° is above the source. Angle rotates the capsule off axis. Face away reverses the aim. On the 2D plot the bright dot shows placement and amber indicates negative polarity. In the 3D overlay amber identifies A, teal identifies B and lavender indicates reversed polarity.
- Select a pickup pattern on B to enable the second mic. Try a close dynamic and a more distant ribbon. Mute either channel to hear the other. Flip B changes polarity. With two physical patterns, Align delays each earlier path to the corresponding later arrival. The pair feeds the existing source pan and bus.
- **Shape** controls attack and sustain, drive, a peaking EQ with adjustable frequency and Q, compression and a stereo-linked sample peak limiter. The limiter is off at 0 dB. A negative ceiling enables it. The input compressor is the same control as on Strip.
- **Space** selects Booth, Wood, Stone or Hall. Raise Early for the first wall reflections and IR mix for the later synthetic stereo response. Reverb adds a separate diffuse tail. Set Echo above zero, then choose Free for milliseconds or a tempo division. T means triplet and D means dotted. The clock follows host tempo when available, then the internal tempo or 120 BPM. Bypass FX leaves the microphones and original instrument ambience active.
- **Compare** switches between two editor memories for the current source and shared effects. Switch to B, edit, then click A to return. Copy overwrites the other memory. Level match uses a smoothed RMS estimate for each source before the room returns. It cannot match a muted mic or compensate for a deep polar null. Allow several hits to settle.
- Save and load three user slots separately for All, Mics, Inserts or Space. Saved presets are shared across Pulso editors on the same account. Only the current settings live in host automation. A/B scratch memories last until the editor closes. No operation changes a tuning, note map or execution profile.

With **Radiation** enabled, each capsule receives separate contributions from the parts of the instrument that produce sound. Distance and angle affect their arrival and tone. The drawing compresses long distances. Built-in rooms are synthetic. **Custom IR** uses a WAV you supply.

## Execution profiles

Click the small rectangle above a key to edit it without playing it. Scroll to reach any MIDI note from 0 to 127. The color at the tip matches the destination in the instrument selector. Play the key itself to audition the result.

**Edit on the 3D model.** With the key editor open, the amber point marks the saved offset before MIDI movement. The teal area shows the variation shape, radii and angle from **Position**. Click or drag on the assigned bell to move the point without playing a note. A new click can select another playable face. A drag stays on the face where it started. Middle-drag to orbit, Shift + middle-drag to pan and scroll to zoom. If the point is hidden, rotate the model to bring it into view. Use **Copy** first to edit just this key.

![A custom execution projected onto the 3D instrument and its square position map](Screenshots/Execution.png)

**Studio** starts with the live controls. **Rock**, **Cha-cha**, **Salsa** and **Timba** each suggest a different fingering for C4–B4 (MIDI 60–71). They are editable maps. You supply the rhythm. Changing an assignment affects only the current layout.

Select a bell, its gesture, grip and release. The position belongs to the front, bend or side. Try **Salsa** on C4 for the bend, D4 for the side and F4 for the mouth.

- Select a destination or execution with the arrows to assign it, or click **Assign** to accept the displayed pair. **Silence** disables a key. **Default** restores that layout's original behavior for the key.
- Slots 01–08 start with factory executions. Edits affect every key using that execution, even in another layout. **Copy** assigns a free slot from 09–16 to the selected key for independent editing. **Rename** accepts up to 12 printable ASCII characters. Press Enter to save. Click **Reset** twice to restore the shared execution.
- On **Position**, drag the point or set each coordinate from 0 to 127. Choose an ellipse or rectangle, adjust the two radii independently and rotate the area. Zero fixes an axis before rotation. Both radii at zero disable position variation. Each note adds the channel's signed movement to the offset, then samples within both the area and the playable bounds.

### MIDI input for assigned keys

| Mode | X | Y |
| --- | --- | --- |
| Switches (default) | CC102, negative if CC112 ≥ 64 | CC103, negative if CC113 ≥ 64 |
| Bipolar | CC102 − 64 | CC103 − 64 |
| Separate | CC102 − CC112 | CC103 − CC113 |

Select the mode on **MIDI input**. It applies to every layout in the instance. CC121 resets movement on that channel. The host saves the maps and profiles with the project. Standalone keeps the mappings with the kit.

## Editing controls

The top bar shows the full preset name and an abbreviation on each numbered slot. Use the wheel over the slots or click the arrows at the ends to reach all 13. The piano shows note names and octaves alongside the typing shortcuts. MIDI note 60 is C4. Click **Strike** beside the keyboard to hear the selected bell at the chosen point.

Drag a knob up or down. Click its number once to type in the displayed unit. Press **Enter** to apply or **Esc** to cancel. A dim **CC --** is unassigned. Click any CC badge, type a controller number from 0 to 119 and press **Enter**. Press **Delete** while editing a badge to clear its override and restore any available factory mapping.

Drag the amber center up or down to change a value. Drag the teal outer ring to change its variation, or click either number to type. At 0% the ring is off. A depth of 25% on a 0–100 control allows 60 to range from 35 to 85. The engine picks a new value for each strike or movement and leaves the knob at its base setting.

The panel left of the piano contains Gesture, X, Y and Grip. Choose a face and press Strike to play the target. Set audition velocity and decay on Play. Edit sequenced velocity and timing on Steps.

### Surface point

Drag the amber point beside the piano. Click X or Y to type a coordinate. The arrow opens a larger view with separate sliders for X and Y variation. Click either teal percentage to type it or its badge to assign a controller. Right-click the pad to center it. Right-click a slider to reset that axis.

Choose the ellipse for a rounded area or the rectangle for independent X and Y movement. The teal area stays within the current surface. Set one slider to zero to move along a line, or both to zero to repeat the same target. Press Strike to hear the point. MIDI notes use the incoming coordinates for their channel.

## Install

[Download Foundry](https://github.com/lambdawalker/physical-modeling.pulso.cowbell/releases/latest) for Linux, Windows or macOS. The release includes `SHA256SUMS` for package verification.

Starting with 3.1.5, each installer asks where to put **Foundry.vst3** and **FoundryMulti.vst3**. Choose the folder your DAW scans, then rescan after installation. The standalone application has a separate location.

| Platform | Installer | Default VST3 folder |
| --- | --- | --- |
| Windows x64 | `*-Setup.exe` | `%LOCALAPPDATA%\Programs\Common\VST3` |
| Debian / Ubuntu amd64 | `*.deb` | `/usr/lib/vst3` |
| macOS 11+ Intel and Apple silicon | `*.dmg` | `~/Library/Audio/Plug-Ins/VST3` |

Get an installer from Releases. For a newer untagged build, sign in to GitHub and download `foundry-packages` or `foundry-macos-installer` from the successful build run. Extract the artifact ZIP before opening the installer.

- **Windows** — Click Browse to choose a writable directory. Silent setup accepts `/S /VST3DIR="D:\Audio\VST3"`. Remove Foundry through Installed apps.
- **Linux** — Run `sudo apt install ./Foundry-3.6.0-Linux-amd64.deb` from the download folder. Enter an absolute path when prompted. Package managers that suppress prompts use the default on first install. Run `sudo dpkg-reconfigure foundry-cowbell` to choose again. The package manages links in the selected folder. For a per-user installation, extract the Linux VST3 ZIP to `~/.vst3`.
- **macOS** — Open the disk image and run **Install Foundry**. Click **Choose Folder** to change the destination. The standalone app goes in `~/Applications`. To uninstall, remove Foundry.app and the two Foundry VST3 bundles.

Windows Setup is unsigned. The Mac installer and bundles are ad hoc signed and unnotarized. Linux VST3 uses SSE4.2. The portable standalone archives need no plug-ins.

## First notes

Press **Q W E R T** for open mouth, muted body, open body, muted mouth and choke. Try **N** for a two-bell phrase. Select a numbered position, then click the profile name to choose from 35 shells. The picker and arrows follow alphabetical order, with ES-8 before ES-10. Saved kits keep their original profile numbers. The [full control reference](Source/standalone/PLAY.txt) covers MIDI, kit files and the step editor.

To try [XY strikes](#playing-by-position), choose **Front**, **Bend** or **Side** and click the shell. For a local build, see [Linux development](#native-linux-development).

### Hand Bloom and edge strikes

The shared Pulso keyboard shows six phrase keys followed by five keys per bell. Drag the keys or scroll bar to move across a large rack. Selecting a numbered bell brings its keys into view.

For a lip hit, choose **Front**, **Bend** or **Side** and click close to the open end. Move up the wall and listen as the edge sound fades. **Edge** adjusts the stick angle and sliding speed. **Contact** adjusts flex, friction and sensitivity to a second impact.

To hear the hand release, select Bell 1, open **Hand Bloom** and switch it on. Set Grip to 90% and press **R**. The fingers let go over 100 ms, leaving the remaining vibration to ring. Switch it off and compare. **T** always chokes Bell 1.

For keyboard strokes and classic MIDI, **Contact → Classic gesture** still offers all seven CC26 choices. Try **Q** with Direct edge, Glancing edge and Double contact. The original parameter IDs and kit values are unchanged.

[Listen to the eight strikes](Demos/Hand-Bloom.wav) individually, then together at 0:08. [Drag the one-bar MIDI example](Demos/Hand-Bloom.mid) into a track with Foundry 3.4.0 or later. Use Bell 1 with the default controller map and keep the CC events. The example changes grip and gesture on each eighth note. It resets both to zero at the bar line.

### Compare the sounds

[Hear the original 15 bells before and after the update](https://lambdawalker.github.io/physical-modeling.pulso.cowbell/Classic-before-after.wav). Each four-second group plays mouth and body in 3.2.0, then the same two notes in 3.2.1. [Find your bell’s start time](docs/reference-bells.md#original-bells).

[Hear all 20 reference profiles](Demos/Reference-bells.wav). Each pair starts with an open mouth strike and ends with an open body tap. Try **LP ES-13 Claro** for a short, bright handheld sound, **Herch 9″** for a deep ring, or **La Rosa 4″** for a high accent. See [measurements and demo timings](docs/reference-bells.md) for the fitting method and its limits.

## Build from source

Install [uv](https://docs.astral.sh/uv/getting-started/installation/) for the Python tools. Run scripts with `uv run`. The first run can download the interpreter and dependencies declared in each script.

Clone with submodules to get DPF, Pugl, bgfx, bx and bimg at their pinned revisions.

```sh
git clone --recurse-submodules https://github.com/lambdawalker/physical-modeling.pulso.cowbell.git
cd physical-modeling.pulso.cowbell
```

For local testing, use the [native Linux scripts](#native-linux-development). For the full release build on Ubuntu 24.04 x86-64, install the packages listed in the pinned [build job](https://github.com/lambdawalker/physical-modeling.pulso.common/blob/3d436111a38d489223c40458fb58f217052f756d/.github/workflows/build-vst.yml) and put `uv` on PATH.

For all platforms, start with an empty dependency directory. The Linux build uses Zig for the standalone cross-builds and MinGW-w64 for the Windows VST3s.

```sh
export DEPS="$(mktemp -d)"
export CC=gcc-14 CXX=g++-14
Source/standalone/setup.sh
scripts/build.sh
packaging/linux-windows.sh
```

The build checks controller routing, strikes, kits and knob ranges. It also compares stereo renders for 93 controls and measures alternating strikes on all 35 profiles. The reference tests check the main mouth and body frequencies, block size independence and imported model priority. Run `scripts/test.sh` again after changing DSP code. Run `make -C Source render-test` in a graphical session to exercise the shared renderer. To build the Mac installer, copy the generated universal ZIP in `dist/` and `Source/standalone/{font,mesh}.inc` to the same paths in a macOS checkout with submodules. Run `packaging/macos.sh` with Xcode installed. This builds universal VST3s and the installer. Windows and macOS plug-in editors share the standalone software renderer and display it through OpenGL. The Linux editor uses Cairo and bgfx.

## Native Linux development

Run these commands from a checkout. The scripts initialize the pinned submodules and keep build products inside the repository. On Ubuntu 24.04 or Debian, the setup command is the only step that installs system packages.

```sh
./scripts/linux/setup.sh --install  # once, if dependencies are missing
./scripts/linux/run.sh              # build if needed, then open Foundry
./scripts/linux/test.sh --smoke     # DSP, UI, and a dummy-device launch
./scripts/linux/build.sh vst3       # stereo and Multi, then load-check both
```

See [Linux build options](scripts/linux/README.md) for dependencies, paths and the headless tests.

## Playing by position

**Build check.** Look for Front, Bend and Side beside the keyboard. If your installed release predates these controls, use a [successful main build](https://github.com/lambdawalker/physical-modeling.pulso.cowbell/actions/workflows/release.yml?query=branch%3Amain) or [build locally on Linux](#native-linux-development).

A note selects a bell and an open or muted stroke. With XY active, you place the tip yourself. A low hit can catch the rolled lip on any of the three areas. Each hit adds energy to the bell that is already ringing.

### Try it with the mouse

Choose **Front**, **Bend** or **Side** beside the keyboard to face the selected bell. Drag **X**, **Y** and **Grip** up or down, or click a number and type it. The teal ring previews your aim. Click **Strike** for an open hit or right-click it for a muted one. Try X 64, Y 5 and velocity 105, then raise Y to 95 and compare.

You can also click the shell directly. The area under the crosshair turns teal. The amber ring marks the last XY hit and the knobs remember the point for a repeat. Each bell has its own audition settings for this editor session. These controls leave incoming MIDI, host automation and saved kits alone. **Classic position** and its variation apply to keyboard and classic MIDI strokes.

Drag to rotate, scroll to zoom and use **Show kit** to return to the rack. The broad front, the rounded bend and the flat left side each have the full X range. Y follows the same height on all three. The loop, interior, rear and stand stay outside the playing area.

![The rounded bend highlighted under the pointer, with the previous hit shown in amber](Screenshots/ES15.png)

To play across the fold, hold Y steady. Start at Front X 64, move down to X 0, switch to Bend X 127 and sweep to X 0. Continue on Side from X 127. Each pair of touching endpoints describes the same physical point and gives the same excitation. Turn off variation for a repeatable comparison.

### Play the same point from MIDI

Send the area, X and Y before the note on the same channel. For example, send CC104 = 64, CC102 = 64 and CC103 = 8, then play note 60 at velocity 105. With the factory map this hits Bell 1 near the lip in the middle of the bend. Change only CC103 to 95 and play again to hear the wall.

| Input | Meaning |
| --- | --- |
| CC102 | X from 0 to 127, left to right in the chosen area view |
| CC103 | Y from 0 at the mouth to 127 just below the clamp |
| CC104 | 0–42 Front, 43–84 Bend, 85–127 Side |
| Note On | Use the existing note map to choose the bell and stroke. Velocity 1–127 sets strength. |
| CC20 or CC121 | Return this channel to the classic position model. CC20 also sets its original position control. |

Live MIDI takes write CC104 values 0, 64 and 127 for Front, Bend and Side. If you automated the earlier two-area build, use 0 for Front and 127 for Side. Values 43–84 now select Bend. Side X covers only the flat part of the wall.

Any of the three XY controllers enables positional playing. Missing coordinates start at 64 and the default face is front. The next note on the **same MIDI channel** captures the current point. Each of the 16 channels keeps its own position until you change it or reset it. MIDI Learn takes precedence. Mouse strikes do not change MIDI aim.

In XY, the stick automatically catches the rolled lip when it is close enough. Stick diameter, tilt, edge radius and shell length determine how far up the wall this happens. **Edge proximity** scales the effect. Set it to zero to disable lip contact. A glancing or second contact can occur only within reach of the lip. CC26 can still enable hand release in XY with Hand Bloom or Edge + Bloom.

Use the bell number as the MIDI channel for CC1 (grip), CC21 (angle) and CC105 (tangential velocity). These controls belong to the bell. XY coordinates belong to the incoming note channel. For example, send CC105 on channel 1 to adjust Bell 1 even when you play its notes on channel 10.

### Compare one variable at a time

[Listen to nine strikes](Demos/Surface-XY.wav) or [open the same MIDI sequence](Demos/Surface-XY.mid) in a DAW. The render uses the Original profile at 48 kHz, note 60, velocity 105 and zero variation. It preserves the natural level differences. Start with a fresh instance and keep both MIDI channels and all controllers.

| Start | Area | X | Y |
| --- | --- | --- | --- |
| 0 s | Classic placement | — | — |
| 1 s | Front, near mouth | 64 | 8 |
| 2 s | Bend, near mouth | 64 | 8 |
| 3 s | Side, near mouth | 64 | 8 |
| 4 s | Front | 64 | 95 |
| 5 s | Bend, near Front | 111 | 95 |
| 6 s | Bend, center | 64 | 95 |
| 7 s | Bend, near Side | 16 | 95 |
| 8 s | Side | 64 | 95 |

See [One bell, three playable areas](docs/strike-model.md) for a MIDI exercise across a join, recorded takes, the 16-mode shell model and the assumptions behind the sound of the bend.

## Repository

| Path | Contents |
| --- | --- |
| `Source/` | Foundry voice, playable areas, MIDI map, profiles, scene, panel and DPF plug-in |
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

The [shared engine guide](https://github.com/lambdawalker/physical-modeling.pulso.common/blob/3d436111a38d489223c40458fb58f217052f756d/docs/Engines.md) separates event transport and MIDI recording from strike physics. Foundry maps its own playable surfaces to that code. Other [Pulso instruments](https://github.com/lambdawalker/physical-modeling.pulso) can model different kinds of motion.

## Modeling and capture

Open **Model + I/O** beside **Mic + FX** in Foundry 3.6.0. Start with the factory map. To compare one control, keep velocity fixed and turn off Player humanization and variation.

- **Follow the bend.** Choose Front, Bend or Side. Keep X centered and move from Y 8 to 95. Listen for the rolled lip giving way to the wall.
- **Isolate one bell.** Under Bodies, turn Sympathetic off to remove both sympathy and stand transfer. Listen again with two mounted bells and coupling enabled.
- **Rest a hand.** Select Part 1 on the damper pad. While a bell rings, increase Pressure and move the point. Return Pressure to zero before comparing two attacks.

**Sympathy** starts at 16% on a new rack. Set it to zero to remove sympathy. Switching off **Sympathetic** also bypasses stand transfer. For a steady attack, check the original Alternation and Fatigue controls as well as the Player tab.

**Inspect** shows the spectrum and a slow-motion illustration of a mode. Switch on **Pickup 3D** under Outputs to see how each microphone faces the source. For a measured room, choose **Import WAV** in the plug-in or drop a WAV on the standalone window. Enable **Custom IR** and raise **IR level**.

### Foundry Multi routing

Open **Outputs**, leave **Independent outs** on and click the route name. Each number below is a stereo pair in your DAW.

| Route | What to connect |
| --- | --- |
| One mix | Pair 1 carries the complete mix by default. The standard VST3 and standalone always use stereo. |
| By instrument | Bells 1–4 use pairs 1–4. Bells 5–13 use pairs 6–14. Room uses pair 5. |
| By mic | A stays on the original part pairs. B uses pairs 15–27 in the same order. Room stays on 5. |

Select **Live stage** on the current strip to activate B. If the host shows fewer than 27 pairs, rescan Multi and enable the additional returns. To restore the older split layout, select **By instrument**.

[Strike model](docs/strike-model.md) · [Controls and IR formats](https://github.com/lambdawalker/physical-modeling.pulso.common/blob/main/docs/Modeling.md) · [Compare takes in Escenario](https://github.com/lambdawalker/physical-modeling.pulso/blob/main/docs/escenario.md#compare-and-listen)
