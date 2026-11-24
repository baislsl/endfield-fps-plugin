# Endfield 120 FPS for PlayCover

[简体中文](README.zh-CN.md)

Endfield120FPS is a standalone plugin for Arknights: Endfield on Apple silicon Macs. Once Unity is ready, the plugin checks its frame-rate target immediately, then every second for the first 60 seconds and every 10 seconds afterward. It reapplies 120 FPS whenever the target differs.

## Install from GitHub Releases

You’ll need Endfield installed in a PlayCover version that supports **Custom Plugins**.

1. Open [GitHub Releases](https://github.com/baislsl/endfield-playcover-120fps/releases) and download `Endfield120FPS.dylib` from the latest release’s **Assets**.
2. Quit Endfield. In the PlayCover library, right-click Endfield, select **Settings**, and open the **Misc** tab.
3. Under **Custom Plugins**, click **Add…** and select the downloaded `Endfield120FPS.dylib`. If PlayCover shows a confirmation, click **Add Anyway** to open the file picker. Disable any other frame-rate plugin to avoid competing settings.
4. Launch Endfield normally from PlayCover. The plugin runs automatically.

**Optional.** Before launching the game, enable **Metal HUD** in the same **Misc** tab to see the actual FPS on screen. The result depends on your display, graphics settings, and the scene.

To uninstall, quit Endfield, click the minus button beside `Endfield120FPS.dylib` under **Custom Plugins**, and launch the game again.

## Build locally

On macOS with Xcode Command Line Tools, CMake 3.25+, and Ninja, run `./build.sh` from this repository. The output is `build/Endfield120FPS.dylib` (arm64 Mac Catalyst), which you can import using the same steps above. The build uses the macOS SDK and requires no third-party dependency downloads.

To run CMake directly:

```sh
cmake -S . -B build -G Ninja --toolchain cmake/MacCatalyst.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build --target Endfield120FPS
```

## View logs

After launching the game, run the command below or search for `[Endfield120FPS]` in Console.app. A log entry with `readback=120` confirms the Unity target.

```sh
/usr/bin/log show --last 5m --style compact \
  --predicate 'process == "Endfield" AND eventMessage CONTAINS "[Endfield120FPS]"'
```

## Compatibility

The plugin waits for Unity’s display link, validates the IL2CPP frame-rate getter and setter against the UnityFramework code section, and calls them on the main queue. If a game update makes either entry point unavailable, the plugin logs the failure and leaves the target alone.
