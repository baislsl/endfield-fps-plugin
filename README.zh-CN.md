# endfield-fps-plugin

[English](README.md)

endfield-fps-plugin 是供 Apple 芯片 Mac 使用的终末地 PlayCover 独立插件。Unity 就绪后，插件会立即检查目标帧率，前 60 秒每秒检查一次，之后每 10 秒检查一次。发现目标偏离 120 FPS 时会自动重新设置。

## 从 GitHub Release 安装

请先在支持 **自定义插件（Custom Plugins）** 的 PlayCover 版本中安装终末地。

1. 打开 [GitHub Releases](https://github.com/baislsl/endfield-playcover-120fps/releases)，在最新版本的 **Assets** 里下载 `endfield-fps-plugin.dylib`。
2. 退出终末地。在 PlayCover 的应用库里右键点击终末地，选择**设置**，打开**杂项（Misc）**。
3. 在 **自定义插件（Custom Plugins）** 下点击 **Add…（添加）**，选择下载好的 `endfield-fps-plugin.dylib`。如果 PlayCover 弹出确认提示，点击 **Add Anyway** 继续选取文件。若已启用其他帧率插件，请先停用，以免设置冲突。
4. 从 PlayCover 正常启动终末地，插件会自动生效。

**可选。** 启动游戏前，可在同一页打开**启用 Metal 性能面板（Metal HUD）**。进入游戏后，面板会显示实际 FPS。显示器、画质和场景负载都会影响帧率。

升级时，请先从**自定义插件**移除旧版，再导入新文件。

卸载时先退出终末地，在**自定义插件**里点击 `endfield-fps-plugin.dylib` 旁的减号，再重新启动游戏。

## 本地构建

在装有 Xcode Command Line Tools、CMake 3.25 及以上版本和 Ninja 的 macOS 上，从本项目根目录运行 `./build.sh`。产物为 `build/endfield-fps-plugin.dylib`（arm64 Mac Catalyst），可按上面的步骤导入。构建使用 macOS SDK，无需下载第三方依赖。

也可以直接运行 CMake：

```sh
cmake -S . -B build -G Ninja --toolchain cmake/MacCatalyst.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build --target endfield-fps-plugin
```

## 查看日志

启动游戏后，运行下面的命令，或在 macOS「控制台」中搜索 `[endfield-fps-plugin]`。日志出现 `readback=120` 表示 Unity 的目标帧率已设为 120。

```sh
/usr/bin/log show --last 5m --style compact \
  --predicate 'process == "Endfield" AND eventMessage CONTAINS "[endfield-fps-plugin]"'
```

## 兼容性

插件等待 Unity 创建显示链接，确认 IL2CPP 帧率读取和设置函数都位于 UnityFramework 的代码段，再从主队列调用。游戏更新后若任一入口不可用，插件会记录原因并保留游戏当前设置。
