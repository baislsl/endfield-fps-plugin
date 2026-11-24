# Endfield 120 FPS for PlayCover

[简体中文](README.zh-CN.md)

Endfield120FPS is a standalone PlayCover plugin for Arknights: Endfield on Apple silicon. After the game starts rendering, it sets Unity's frame-rate target to 120 FPS and forces subsequent frame-rate requests to 120. No bridge, command-line client, or in-game setting is required. Actual FPS depends on the display, graphics settings, and workload.

## Build and install

1. On macOS with Xcode Command Line Tools, CMake, Git, Ninja, and access to GitHub, run `./build.sh` from this repository. The output is `build/Endfield120FPS.dylib` (arm64 Mac Catalyst).
2. Quit Endfield. In a PlayCover build that supports **Custom Plugins**, open Endfield's app settings, select **Custom Plugins → Add…**, and choose the dylib. If you use another frame-rate hook, disable it before launching.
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

The C++ plugin waits for Unity's display link, resolves the IL2CPP frame-rate setter, and checks its ARM64 prologue before installing the hook. If a game update changes the setter, the plugin logs the mismatch and skips the hook. CMake FetchContent downloads a pinned [Dobby revision](https://github.com/jmpews/Dobby/commit/5dfc8546954ce3b3198132ab13fddb89ee92cdd7) into the build directory, applies a Mac Catalyst compatibility patch, and links the static library. The downloaded source includes Dobby’s Apache-2.0 license.
