  ## Development
  The entire port was created using AI-assisted development, including implementation, debugging, VR rendering work, performance optimization, and platform adaptation.
  
  # The Simpsons: Hit & Run VR for Meta Quest 3

  A standalone VR port of **The Simpsons: Hit & Run** for Meta Quest 3.

  This project is based on [Carlox33/The-Simpsons-Hit-and-Run-Android](https://github.com/Carlox33/The-Simpsons-Hit-and-Run-Android) and adapts the Android version for standalone VR hardware.

  ## Features

  - OpenXR support for Meta Quest 3.
  - Vulkan rendering through OpenXR.
  - Single-pass stereo/multiview rendering.
  - Stereoscopic game world and HUD.
  - VR-compatible menus and settings.
  - VR controller support.
  - Room-scale movement and recentering.
  - Seated mode.
  - Smooth and snap turning.
  - VR steering-wheel vehicle control.
  - Adjustable refresh rate and render scale.
  - Cascaded shadow maps.
  - Enhanced materials and lighting.

  ## Installation

  You must provide your own legal copy of the PC version of **The Simpsons: Hit & Run**. Original game files are not included with this project.

  1. Create a “SimpsonsHitRun” folder on your Quest in the root memory folder (Quest\Internal shared storage\SimpsonsHitRun)
  2. Copy all the files from the PC version of the game (without mods, the original version) into folder SimpsonsHitRun
  3. Install the apk and play

  **Optional PC mods (Quest and PCVR):** put `.lmlm` packages or extracted
  mod folders in `Mods` beside the game data. Open **Mods** in the main menu.
  Use Up/Down to select a mod and A to toggle it. Press Right to grab a row,
  move it with Up/Down, then press A to drop or B to undo the move. B outside
  move mode discards the draft. Select **Apply and Restart** to save. From
  the first row, Up jumps directly to the apply button.

  You can also edit `Mods/enabled.txt` manually and restart. For example:

  ```text
  MyCars
  OtherMod.lmlm
  ```

  The first entry takes priority. Use the exact folder name, e.g.
  `Mods/MyCars/CustomFiles/art/...`. Packages must be uncompressed LSPA v5
  under 4 GiB. Check `Mods/load.log` for unsupported requirements.
  The loader supports `CustomFiles`, `PathRedirections`, `OccludedPath` and
  `AdditionalFiles`, Lua 5.4 file handlers, `ModSettings.ini`, `CustomLimits.ini`,
  and selected mission, vehicle, audio, video and shader extensions.
  `RequiredMod` searches `Mods` by `InternalName`. Explicit entries have file
  priority; dependency scripts start first. Missing dependencies and cycles
  are logged. Main mods use `ModSaves/<InternalName>/`.
  Windows DLLs and some launcher APIs are unsupported. Large conversions
  remain unverified. Remove `enabled.txt` and restart to disable mods.
  Based on [hit-and-run-linux](https://github.com/zeropaulsy/hit-and-run-linux/tree/74b44812a315d1ab55c458aadd6c397968bcf609).

  ## Project Status

  The port is actively developed. Core gameplay, VR rendering, menus, HUD, and controller support have been adapted for Quest 3. PCVR development has started; see the [PCVR port plan](docs/PCVR_PORT_PLAN.md).

  ## Vulkan renderer

  Vulkan is the production renderer for the VR port and permanently replaces
  the previous OpenGL ES renderer. It provides the shared graphics backend for
  standalone Quest builds and the planned PCVR version.

  Build the Quest version with:

  ```powershell
  .\android-project\gradlew.bat -p android-project assembleDebug
  ```

  Vulkan is selected by default; no renderer option is required.

  The work-in-progress PCVR target uses a vcpkg manifest for its Win64
  dependencies. Set `VCPKG_ROOT` (or clone vcpkg into the repository as
  `vcpkg`) and run `build-pcvr.bat`; the script locates Visual Studio, installs
  the manifest dependencies, configures, and builds the Win64 target. It
  currently initializes and
  submits OpenXR stereo frames; gameplay swapchain rendering is still under
  development.

  ## Based On

  This project is based on:

  [Carlox33/The-Simpsons-Hit-and-Run-Android](https://github.com/Carlox33/The-Simpsons-Hit-and-Run-Android)

  Special thanks to the original Android port authors and everyone contributing to the community effort to bring the game to modern platforms.

  ## Legal Notice

  **The Simpsons: Hit & Run** is the intellectual property of its respective rights holders. This project does not include original game assets and does not distribute pirated copies of the game.
