# Endfield 120 FPS for PlayCover

[简体中文](README.zh-CN.md)

Endfield120FPS is a standalone PlayCover plugin for Arknights: Endfield on Apple silicon. After the game starts rendering, the plugin checks Unity’s frame-rate target once per second and reapplies 120 FPS whenever the game changes it. No bridge, command-line client, or in-game setting is required. Actual FPS depends on the display, graphics settings, and workload.

## Build and install

1. On macOS with Xcode Command Line Tools, CMake, and Ninja installed, run `./build.sh` from this repository. The output is `build/Endfield120FPS.dylib` (arm64 Mac Catalyst).
2. Quit Endfield. In a PlayCover build that supports **Custom Plugins**, open Endfield's app settings, select **Custom Plugins → Add…**, and choose the dylib. Disable other frame-rate plugins before launching to avoid competing changes.
3. Launch Endfield normally. To verify the Unity target, run the command below or use Console.app. PlayCover's Metal HUD reports the actual render rate.
4. To uninstall, quit the game, remove `Endfield120FPS.dylib` from **Custom Plugins**, and relaunch.

```sh
/usr/bin/log show --last 5m --style compact \
  --predicate 'process == "Endfield" AND eventMessage CONTAINS "[Endfield120FPS]"'
```

To run CMake directly:

```sh
cmake -S . -B build -G Ninja --toolchain cmake/MacCatalyst.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build --target Endfield120FPS
```

## Compatibility

The plugin waits for Unity’s display link, validates the IL2CPP frame-rate getter and setter against the UnityFramework code section, and calls them on the main queue. If a game update makes either entry point unavailable, the plugin logs the failure and leaves the target alone. The build uses only the macOS SDK and requires no dependency download.
