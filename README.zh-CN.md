# 终末地 PlayCover 120 帧插件

[English](README.md)

Endfield120FPS 是供 Apple 芯片 Mac 上的 PlayCover 使用的独立插件。终末地开始渲染后，插件会立即将 Unity 的帧率目标设置为 120 FPS，并将后续帧率请求固定为 120。无需启动 bridge、运行命令行客户端或调整游戏内帧率档。实际帧率取决于显示器、画质与场景负载。

## 构建和安装

1. 在装有 Xcode Command Line Tools、CMake、Git、Ninja 且能访问 GitHub 的 macOS 上，从本项目根目录运行 `./build.sh`。产物为 `build/Endfield120FPS.dylib`（arm64 Mac Catalyst）。
2. 退出终末地。在支持**自定义插件**的 PlayCover 版本中，打开终末地的应用设置，选择**自定义插件 → 添加…**，导入 dylib。如果已启用其他帧率 hook，启动前请先停用。
3. 正常启动终末地。用下面的命令或「控制台」查看 Unity 帧率目标，用 PlayCover 的 Metal HUD 查看实际渲染帧率。
4. 卸载时先退出游戏，再从**自定义插件**移除 `Endfield120FPS.dylib` 并重启游戏。

```sh
/usr/bin/log show --last 5m --style compact \
  --predicate 'process == "Endfield" AND eventMessage CONTAINS "[Endfield120FPS]"'
```

也可以直接运行 CMake：

```sh
cmake -S . -B build -G Ninja --toolchain cmake/MacCatalyst.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build --target Endfield120FPS
```

## 兼容性

C++ 插件等待 Unity 创建显示链接，然后解析 IL2CPP 帧率设置函数，核对 ARM64 函数序言后安装 hook。游戏更新后若函数不再匹配，插件会记录原因并跳过 hook。CMake FetchContent 将固定版本的 [Dobby](https://github.com/jmpews/Dobby/commit/5dfc8546954ce3b3198132ab13fddb89ee92cdd7) 拉取到构建目录，应用 Mac Catalyst 兼容补丁并静态链接。下载的源码包含 Dobby 的 Apache-2.0 许可证。
