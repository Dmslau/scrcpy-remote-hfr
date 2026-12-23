# scrcpy-remote-hfr

本项目基于 [wsvn53/scrcpy-mobile](https://github.com/wsvn53/scrcpy-mobile) 修改，仅记录相对上游的改动。

## 高刷新率优化

- 增加基于 `CADisplayLink` 的帧调度，替代 SDL 主线程逐帧渲染方式，并缓存 `CMVideoFormatDescriptionRef`。
- 硬件渲染层改为单槽最新帧提交，避免高帧率下帧缓冲被覆盖和频繁跳帧。
- `Scrcpy-Remote-Info.plist` 开启 `CADisableMinimumFrameDurationOnPhone`，解锁 90Hz 高刷显示。
- 在硬件渲染层模式下仅为触摸映射保留必要帧回调，减少额外转发开销。

## 移除 VNC 功能

- 删除 `VNCClient` 框架及其全部源码、VNC 连接入口和会话配置。
- 删除 VNC 自动识别、强制 VNC 模式、VNC 音频/压缩/质量选项。
- 删除 VNC 手势、修饰键状态、VNC 菜单按钮和 VNC 图标资源。
- 构建脚本不再编译 `libvncclient`，Xcode 工程移除对应 target、依赖和嵌入项。
- 所有会话统一按 ADB 模式处理；主程序直接链接 SDL3，并保留 SDL3 所需的 `CFRunLoopRunInMode_fix` 运行时兼容函数。
- IPA 体积由约 31 MB 降至约 23 MB。

## 界面与中文本地化

- 新增中文翻译：
  - `Enable Hardware Decoding` → `启用硬件解码`
  - `Follow Remote Orientation Change` → `跟随远端屏幕方向变化`
- 修复 `zh-Hans.lproj/Localizable.strings` 混用 UTF-16/UTF-8 编码导致部分中文翻译不生效的问题。
- 会话主机输入框提示改为“主机或 IP 地址”，不再显示 `adb://` 前缀。

## 构建与 CI

- 新增 `.github/workflows/build-highrefresh-ipa.yml`：支持手动触发、选择 runner、上传 IPA 产物并创建 `hfr-build-*` Release。
- 新增 `scripts/build-highrefresh-ipa.sh`：在 macOS runner 上构建依赖、`scrcpy-server`、iOS App 和未签名 IPA。