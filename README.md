# TimeGlitch FX — JUCE VST3 effect

A tempo-synced rhythmic buffer effect inspired by Gross Beat-style time and volume
sequencing. This is a new implementation based on the supplied prototype, not a
copy of Image-Line Gross Beat.

## What is included
- VST3 effect and Standalone target
- Host tempo / PPQ sync when the DAW supplies transport information
- Time patterns: Clean, Half-time, Tape Dip, Beat Repeat, 1/8 Stutter,
  1/16 Stutter, Scratch and Glitch
- Volume patterns, resonant low-pass filter, sample-rate reduction and Dry/Wet
- Parameter state saved by the host
- Custom dark UI with a pattern preview

## Build on Windows 11
1. Install **Visual Studio 2022** with the *Desktop development with C++* workload.
2. Install **CMake** (3.22 or newer) and **Git**.
3. Open *x64 Native Tools Command Prompt for VS 2022*.
4. Go to this folder, then run:

   ```bat
   cmake -S . -B build -A x64
   cmake --build build --config Release
   ```

   CMake downloads JUCE 8.0.6 from its official Git repository on the first configure.
   Internet access is needed for this first step.

5. The VST3 will be under:

   `build\TimeGlitchFX_artefacts\Release\VST3\TimeGlitch FX.vst3`

6. Copy the `.vst3` bundle to:

   `%COMMONPROGRAMFILES%\VST3`

7. In FL Studio: **Options → Manage plugins → Find installed plugins**.
   Make sure the VST3 search path includes the common VST3 folder, then scan.

## Notes / known limitations
- This is a source project; a compiled Windows binary is not included.
- The current time engine uses short buffer offsets and rhythmic retrigger-like
  patterns. It is not yet a full Gross Beat-style editable 1/2-bar envelope grid.
- Reverse Beat in the original prototype was only a label: the supplied code
  did not implement reverse playback. This version avoids claiming that it does.
- Test at moderate levels first. Some gate/crush combinations can create sharp
  transients; keep the channel level conservative.


## Automatic Windows build (no Visual Studio installation)

This repository includes a GitHub Actions workflow that builds the VST3 on a
Windows runner and publishes a downloadable ZIP artifact.

1. Create a GitHub account if you do not already have one.
2. On GitHub, create a **new empty repository** (do not add a README or license).
3. Upload the contents of this project folder to that repository, including the
   hidden `.github/workflows/build-windows.yml` file. GitHub's web upload page
   may hide dot-folders; if so, use GitHub Desktop to publish the folder.
4. Open the repository's **Actions** tab. Select **Build Windows VST3** and,
   if needed, press **Run workflow**.
5. Wait for the run to finish with a green check. Open that run and download
   the artifact named **TimeGlitchFX-Windows-x64-VST3**.
6. Extract the downloaded ZIP. Copy the resulting
   `TimeGlitch FX.vst3` folder into `%COMMONPROGRAMFILES%\\VST3`.
7. In FL Studio, open **Options → Manage plugins → Find installed plugins**
   and run a scan.

The GitHub artifact is available for 30 days. The workflow compiles the project;
it does not install the plugin into FL Studio automatically.
