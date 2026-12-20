# Polandballtale · 波兰球传说

**beta1.0 · Windows x64 · 中文**

操纵心形，躲开德国球的飞刀、导弹和环形弹幕，在自己的回合选择攻击、检查、使用物品或饶恕。

[下载 Windows 版](https://github.com/DSCS2009/Polandballtale/releases/download/beta1.0/Polandballtale-beta1.0-Windows-x64.zip) · [版本说明](https://github.com/DSCS2009/Polandballtale/releases/tag/beta1.0) · [反馈问题](https://github.com/DSCS2009/Polandballtale/issues)

## 开始游戏

完整解压发布包，保留同目录下的 DLL 和 `resources`，双击 `Polandballtale.exe`。需要安静运行时，在解压目录打开 PowerShell，执行 `.\Polandballtale.exe --mute`。

| 操作 | 按键 |
| --- | --- |
| 移动心形、选择菜单或物品 | 方向键 |
| 蓝心跳跃 | 按住 ↑，松开可提前下落 |
| 继续已显示完的对话、确认、锁定攻击位置 | Enter |
| 返回上一级菜单 | X 或 Esc |
| 死亡后退出 | Enter |

蓝色飞刀会伤害移动中的心形，橙色飞刀会伤害静止的心形。留意红色攻击。

## beta1.0 的变化

- 保留 alpha 2.6 的九个战斗回合。第十回合起仍沿用原版的占位流程，没有新增剧情或结局。
- 逻辑固定每秒 60 次。渲染开启垂直同步，按窗口所在显示器当前刷新率运行，最高 120 FPS。移动、转角和攻击滑块使用插值。左上角显示实测渲染帧率。
- 切换显示器时会更新频率。驱动不支持垂直同步时使用软件限帧。游戏不会修改 Windows 的显示设置。
- 碰撞先检查包围盒，再检测边界和包含关系。平移复用已变换的碰撞体，限制活动弹丸和文字纹理数量。
- 统一清理窗口、渲染器、字体、纹理、混音器和音轨。修复退出时重复释放、最后一件物品的选择越界以及跳跃计时问题。

### 存档

游戏只保存死亡计数。Windows 存档位于 `%APPDATA%\DSCS2009\Polandballtale\`。备份时请同时保留 `beta.win` 和 `beta.key`。此版本使用本地随机密钥和 AES-GCM，不读取硬盘序列号。存档校验失败时，本次运行会禁用写入，避免覆盖原文件。

beta 使用独立的存档格式，死亡计数从零开始。alpha 的 `data.win` 保持原样，不自动导入。

## 从源码构建

安装带 MinGW64 的 RedPanda-C++，确认编译器位于 `C:/Program Files/RedPanda-Cpp/MinGW64/bin/g++.exe`。构建脚本使用 C++17、PowerShell、Windows 自带的 curl 和同一工具链里的 mingw32-make。首次构建需要联网。

```powershell
git clone https://github.com/DSCS2009/Polandballtale.git
cd Polandballtale
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\build.ps1 -Test
.\build\Polandballtale.exe --mute
```

省略 `-Test` 可只构建游戏。用 `-Jobs 4` 调整并行度。依赖压缩包和解压目录缓存在 `.deps`，输出写入 `build`。VS Code 可使用默认构建任务。

| 库 | 版本 | 用途 |
| --- | --- | --- |
| [SDL](https://github.com/libsdl-org/SDL/releases/tag/release-3.4.22) | 3.4.22 | 窗口、输入、渲染和计时 |
| [SDL_image](https://github.com/libsdl-org/SDL_image/releases/tag/release-3.4.10) | 3.4.10 | PNG 贴图 |
| [SDL_ttf](https://github.com/libsdl-org/SDL_ttf/releases/tag/release-3.2.2) | 3.2.2 | 中文文字 |
| [SDL_mixer](https://github.com/libsdl-org/SDL_mixer/releases/tag/release-3.2.6) | 3.2.6 | 音乐、音效和离线混音 |
| [JsonCpp](https://github.com/open-source-parsers/jsoncpp/releases/tag/1.9.8) | 1.9.8 | 存档序列化 |
| [Crypto++](https://github.com/weidai11/cryptopp/releases/tag/CRYPTOPP_8_9_0) | 8.9.0 | 存档加密和校验 |

构建脚本从上游获取指定版本并校验 SHA-256。SDL 系列使用官方 x64 MinGW 二进制包，JsonCpp 和 Crypto++ 随项目从源码编译。

### 测试

`build.ps1 -Test` 会自动完成以下检查，均不会向扬声器播放声音，也不会读写玩家存档。

- 碰撞边界、旋转、凹多边形、跳帧追赶上限、固定时钟和中间帧像素。
- 在独立临时目录测试存档写入、更新、读回和截断文件处理。
- 按 60、75、120、144 Hz 的模拟时序运行同一套输入，比较九回合的逻辑帧数、累计伤害、位置和绘制指令峰值。测试会恢复玩家血量以覆盖后续回合。
- `--smoke-test` 用隐藏窗口和软件渲染器绘制 240 帧，音频仅混入内存。

可另行运行 `.\build\Polandballtale.exe --display-test`。它会短暂使用隐藏窗口报告实际显示刷新率、垂直同步状态和测得的帧率，随后自动退出。实际帧率受硬件和系统负载影响。

## 制作与许可

游戏设计由 MOTB 晨曦参与，程序开发由 DSCS2009 完成。

本项目程序源码按 [GNU GPL v3.0](LICENSE)（`GPL-3.0-only`）发布。游戏素材与第三方依赖的权利归属见 [NOTICES.md](NOTICES.md)。
