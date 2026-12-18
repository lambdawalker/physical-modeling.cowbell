# Foundry on Linux

Run these scripts from any directory. Paths below assume the repository root. A fresh clone needs network access for the pinned submodules. No VST installation or release packaging is required.

| Command | Result |
| --- | --- |
| `./scripts/linux/setup.sh` | List Debian and Ubuntu packages without changing the machine. Add `--install` to install them with apt. |
| `./scripts/linux/run.sh` | Build the standalone if missing or source files changed, then launch it. |
| `./scripts/linux/build.sh` | Rebuild the standalone in `Source/standalone/out/Foundry`. |
| `./scripts/linux/build.sh vst3` | Build and load-check `bin/Foundry.vst3` and `bin/FoundryMulti.vst3`. |
| `./scripts/linux/build.sh all` | Build the standalone and both plug-ins. |
| `./scripts/linux/test.sh` | Generate the includes and run the engine, geometry and editor tests without a display. |
| `./scripts/linux/test.sh --smoke` | Also launch the app with dummy audio and video, play the test sequence and exit. |

The standalone uses a C++20 compiler, Git, pkg-config, SDL2, ALSA, X11, Python 3 with Pillow and fontTools, and the DejaVu fonts. The x86-64 VST3 build also uses Make, Cairo, X11 extensions and OpenGL/EGL development packages. On other distributions install the matching development packages with your package manager. Set `CXX` and `CC` to select compilers, `PYTHON` for the include generator and `JOBS` for VST3 build parallelism (default 2).

If Python cannot import PIL or fontTools after using apt, try `PYTHON=/usr/bin/python3 ./scripts/linux/run.sh`. Rebuild explicitly after changing compilers or dependency revisions.

For a quick comparison, choose **Front**, set **X** to 64 and **Velocity** to 105. Click **Strike** at **Y** 5 and again at **Y** 95. Repeat on **Bend** and **Side**. To check the joins, turn variation off and compare Front X 0 with Bend X 127, then Bend X 0 with Side X 127 at the same Y. For MIDI input connect the device before launch or route notes to the Foundry ALSA sequencer port. See the [coordinate map](../../README.md#playing-by-position).
