# 云音 · yunyin

基于 **[Blood](https://github.com/anomalyco/blood)** 语言编写的原生网易云音乐桌面播放器，参考 **[bloodym](https://github.com/gusquadri/bloodym)** 的架构与自研音频引擎，内置零依赖网易云 `weapi` 加密与二维码生成，**无需任何外部后端服务、Python 或 Docker**。

- **极致轻量**：macOS ARM64 安装包 `yunyin.dmg` 仅 **~5.1 MB**（应用包 `~9.3 MB`），无 Electron、无浏览器内核
- **原生渲染**：Metal GPU 界面 + macOS 原生 SF Pro / PingFang SC 系统字体与清晰光学字号
- **独立音频引擎**：精简纯音频 LGPL FFmpeg `9.0.1` + macOS `AudioToolbox` / `CoreAudio`（开启 `--enable-securetransport`，原生支持 macOS 15+ 与系统钥匙串证书）
- **完全本地直连**：纯 C17 双层 AES-128-CBC + 1024-bit RSA `weapi` 与 MIT `qrcodegen` 二维码渲染，直连网易云官方接口
- **ChatGPT 式 AI 对话选歌**：支持接入任意 OpenAI 兼容大模型（DeepSeek / OpenAI / 通义千问 / 本地 Ollama 等），多轮有记忆对话式微调，气泡内嵌可直接点击播放的歌单卡片，并支持展开查看 **思考过程与接口调用记录**

## 界面预览

| AI 对话选歌（内嵌可播歌单卡片） | 歌单详情与分页过滤 |
| --- | --- |
| ![AI 对话选歌界面](docs/images/ai-chat.png) | ![歌单详情与播放队列](docs/images/playlist.png) |

## 功能特性

- **扫码登录与持久化**：客户端内直接生成网易云二维码并自动轮询扫码状态，登录 Cookie 保存于 `~/.config/mymusic/cookies.json`，支持退出登录与切换账号
- **核心曲库与发现**：每日推荐、私人 FM、我的歌单（自建与收藏）、云端「我喜欢的音乐」（自动定位 `special_type == 5`），支持分页加载与「过滤无版权灰歌」开关
- **搜索与歌手详情**：支持 `/weapi/search/get/web` 并在触发 `405` 限流时自动回退到轻量 `GET /api/search/get` + 批量 `/weapi/v3/song/detail` 补全封面与元数据；点击歌手名可查看热门歌曲
- **歌词与播放控制**：实时同步 LRC 歌词（含翻译与罗马音，点击任意行跳转）、可滚动播放队列、全屏「正在播放」舞台视图、进度条拖拽、音量调节、随机/循环播放、`⌘K` 命令面板
- **AI 对话选歌与自定义歌单**：
  - ChatGPT 风格多轮聊天界面，自动携带历史上下文支持追问微调
  - 回复气泡内嵌完整歌单卡片，点击任意歌曲即可播放或「保存歌单」到左侧「自定义歌单」
  - 对话历史与歌单自动持久化至 `~/.config/mymusic/ai_history.json` 与 `library.json`，重启后历史歌单依然可点播
  - 气泡右上角提供可折叠的「**▸ 思考/调用**」按钮，可查看 LLM 耗时、`reasoning_content`（如 DeepSeek-R1）、逐首网易云搜索结果与批量补全日志
- **独立设置页**：左侧边栏「**设置**」集中管理 AI 模型预设与参数、连接测试、网易云登录态、灰歌过滤偏好与对话历史清理

## 项目结构

```text
.
├── workspace.blood          # Blood 0.0.28 工作区与依赖授权
├── package.lock             # 锁定依赖版本
├── packages/
│   ├── api/                 # 网易云 weapi 客户端、JSON 解析、Cookie 会话、AI 大模型客户端
│   │   └── c/               # 纯 C17 weapi.c (AES-128-CBC + RSA) 与 MIT qrcodegen.{c,h}
│   ├── audio/               # C FFI 音频引擎（FFmpeg + AudioToolbox / PulseAudio）
│   ├── core/                # UI 无关状态机、队列/随机/循环、收藏与本地存储
│   ├── lanes/               # 后台异步工作通道（曲库、搜索/AI、歌词、音频控制）
│   └── gui/                 # 原生 GPU 桌面 UI（Metal/Vulkan）、封面缓存、设置页、ChatGPT 式对话页
├── macos/                   # Info.plist、图标生成脚本 (icon.swift)、动态库打包脚本 (bundle_libs.py)
├── scripts/
│   ├── ffmpeg               # 编译精简纯音频 LGPL FFmpeg 9.0.1（macOS SecureTransport / 15.0+）
│   └── package-macos        # 一键构建、签名并生成 out/yunyin.dmg
└── assets/fonts/            # Linux 备用字体资源
```

## 环境要求

- macOS 15+（Apple Silicon）
- [Blood](https://github.com/anomalyco/blood) `0.0.28`
- Xcode Command Line Tools（`clang`、`swift`、`iconutil`、`codesign`）
- Homebrew FFmpeg（仅用于本地日常 `blood build` / 开发运行；`scripts/package-macos` 会自动编译精简版纯音频 FFmpeg 打包进 `.app`）

安装 Blood：

```bash
curl -fsSL https://blood-lang.org/install.sh | sh
export PATH="$HOME/.blood/bin:$PATH"
```

## 构建与运行

```bash
# 类型与所有权检查
blood check

# 运行单元测试
blood test

# 编译可执行文件
blood build gui.main --opt 3 -o ./yunyin

# 运行实网端到端自检（验证二维码、登录态、搜索、歌手、歌词、直链与音频解码）
./yunyin --smoke

# 直接启动播放器
./yunyin
```

## 打包 macOS DMG

```bash
./scripts/package-macos
```

脚本会自动完成：
1. 编译精简纯音频 LGPL FFmpeg `9.0.1`（仅保留 4 个动态库，总计 `~2.2 MB`，`LSMinimumSystemVersion = 15.0`）
2. 以 `--opt 3` 编译 `yunyin` 主程序
3. 生成 `.icns` 图标、打包动态库并重写 `@executable_path/../Frameworks/...`
4. 执行 ad-hoc 签名并生成 [out/yunyin.dmg](out/yunyin.dmg)（约 `5.1 MB`）

## 本地配置目录

所有用户数据仅保存在本机 `~/.config/mymusic/`：

| 文件 | 说明 |
| --- | --- |
| `cookies.json` | 网易云扫码登录态（`MUSIC_U` / `__csrf` 等） |
| `library.json` | 本地喜欢的歌曲与 AI 生成的自定义歌单 |
| `state.json` | 音量、循环模式、上次播放曲目与进度 |
| `ai.json` | AI 大模型配置（`api_base` / `api_key` / `model`） |
| `ai_history.json` | 多轮 AI 对话记录、内嵌歌单与调用轨迹 |

## 致谢与声明

- 架构、音频引擎与打包思路参考 [gusquadri/bloodym](https://github.com/gusquadri/bloodym)
- 编程语言与 UI/HTTP 工具链：[anomalyco/blood](https://github.com/anomalyco/blood)
- 二维码生成库：[nayuki/QR-Code-generator](https://github.com/nayuki/QR-Code-generator)（MIT）
- 网易云 `weapi` 接口参考本地开源实现 `cloud-music-mcp` / `pyncm`
- 音频解码库：[FFmpeg](https://ffmpeg.org/)（LGPL v2.1，打包时随附 `FFmpeg-LGPL.txt`）

> 本项目仅用于学习与个人研究，请勿用于商业用途。
