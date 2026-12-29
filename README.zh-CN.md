# Rest Reminder

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/cover-dark.png">
  <img alt="Rest Reminder" src="docs/cover-light.png">
</picture>

> **免费、开源。** 唯一官方渠道是 [GitHub](https://github.com/natsumecy/ps5-rest-reminder/releases)。如果你是花钱买到的（包括付费整合包、付费订阅），说明你被骗了。

> 非官方项目，与索尼互动娱乐无关，使用风险自负。
> **只在固件 13.60 上测试过。** 其他版本也许能用，但还没人试过。如果你试了，欢迎告诉我们结果。

一个运行在越狱 PS5 后台的小程序（ELF）。连续玩久了，提醒你休息一下。除此之外什么都不做。[English](README.md)

**不修改任何系统文件。** 它只写自己的目录 `/data/rest-reminder/`，不联网。没有设置自动启动的话，重启主机它就不在了。

## 为什么做这个

我有 motion sickness（晕动症），玩一段时间游戏就会犯恶心，比大多数人来得更早。很多时候原因很简单：玩得正开心，没有及时休息。结果本来期待的游戏，最后以难受收场，好好的体验反而毁了。

我相信我不是一个人。有很多玩家和我一样热爱游戏，也一样受这个问题困扰。Rest Reminder 是为我们做的，也是为每个玩起来就忘了时间的人做的：在合适的时候轻轻说一声，让你在还舒服的时候停下来，也期待下一次再玩。

灵感来自任天堂。我很怀念那个年代，健康提醒是做进游戏里的：《超级马力欧 3D 乐园》会在冒险途中劝你，在感到疲劳之前先休息一下。它不像警告，更像游戏的一部分。我想把这份体贴也带到 PS5 上。

休息不一定能避免晕动症，这也不是医学建议。如果已经觉得不舒服，不用等提醒，现在就休息。

## 你会看到什么

| 时刻 | 通知 |
|---|---|
| 每次启动 | **Rest Reminder 已启动**<br>连续游玩 50 分钟后，会提醒你休息 |
| 连续玩满 50 分钟 | **已连续游玩 50 分钟**<br>在感到疲劳之前，回主画面休息一下吧 |
| 到 75 分钟还没休息 | **已连续游玩 75 分钟**<br>找个合适的时机，休息一下吧 |
| 提醒过之后，只离开了 1 到 5 分钟就回到游戏 | **欢迎回来**<br>已继续计时，下次试试休息满 5 分钟 |
| 之后又玩了 25 分钟 | **又玩了 25 分钟**<br>这次回主画面，休息满 5 分钟吧 |
| 提醒过之后，休息完回到游戏 | **休息完成**<br>已重新开始计时 |

75 分钟那次或“又玩了 25 分钟”之后还接着玩，它会保持安静，直到你休息过，短休息也算。

**怎样算休息**：离开游戏满 5 分钟，回主画面或让主机进入待机模式都可以。不到 5 分钟只会暂停计时，不会清零；如果已经提醒过，再玩 25 分钟会提醒下一次。在游戏里按暂停不算，因为游戏还在屏幕上。

通知跟随主机的系统语言，支持简体中文、繁体中文、日语、韩语、英语、法语和德语，其他语言显示英文。

## 安装

需要一台能运行 ELF payload 的越狱 PS5，以及 `rest-reminder.elf`：从 [Releases 页面](https://github.com/natsumecy/ps5-rest-reminder/releases)下载，或者[自己编译](#编译)。

**用 [Payload Manager](https://github.com/itsPLK/ps5-payload-manager)**

1. 从 U 盘或它的网页导入 `rest-reminder.elf`。
2. 运行它。会弹一条通知，告诉你已经启动。连续玩满 50 分钟才会看到第一条提醒。

**从电脑发送**（主机上的 ELF loader 正在监听 9021 端口时）：

```sh
nc <PS5 的 IP 地址> 9021 < rest-reminder.elf
```

> **请保持系统通知开启。** 提醒就是普通的 PS5 系统通知。如果关闭了弹出式通知、设置了玩游戏时不弹出，或者打开了“请勿打扰”，可能就看不到提醒。

### 自动启动

主机重启后，payload 需要重新运行。不想每次手动启动的话，在 Payload Manager 的 **Autoload** 页面里加上 `rest-reminder.elf`，以后 Payload Manager 启动时就会带上它。

### 更新

直接运行新版本，它会接替正在运行的旧版本，并重新开始计时。每个版本改了什么，见[更新记录](CHANGELOG.md)（英文）。

## 关闭

没有设置界面：在运行，就是开着。

- **暂时关闭**：在 Payload Manager 的进程列表里结束 `rest-reminder.elf`，或者重启主机。
- **不再使用**：再把它从 Autoload 里移除。之后可以删除 `/data/rest-reminder/`。

## 它是怎么工作的

- 每 2 秒看一眼屏幕上是哪个应用，并发送通知。
- 只写 `/data/rest-reminder/` 这一个目录：一份小日志（最多约 256 KB）、一个锁文件和图标。
- 不联网，不打内核补丁，不注入其他进程，不修改系统文件、游戏和存档。
- 不统计游玩历史。日志只记录进出游戏的时间、提醒和错误，而且只留在你的主机上。

## 已知的局限

- YouTube、Netflix 这类视频应用可能会被当成游戏，还没有测试过。
- 游戏开着但人走开了，计时不会停。它不检测手柄。
- 日语、韩语、法语、德语的文案还没有请母语者看过，欢迎指正。
- 50 分钟和 75 分钟是产品的选择，不是医学建议。

遇到问题时，请附上 `/data/rest-reminder/reminder.log` 和你的固件版本。日志里每次启动的那一行，写着你用的是哪个版本。

## 编译

需要 [PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk) 和 LLVM。

```sh
make PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk   # 输出到 build/
make test                                       # 在电脑上运行测试
```

`build/rest-reminder-test.elf` 把分钟缩成了秒（短休息是 4 秒，完整休息是 20 秒），两三分钟就能看完所有通知。看完后运行一次正式版，就能接替它。

设计思路见 [docs/SPEC.md](docs/SPEC.md)。

图标由 `tools/make_icon.py`（`make icon`）绘制，封面由 `tools/make_cover.py` 绘制（字体 Archivo，SIL OFL）。

感谢 [ps5-payload-dev](https://github.com/ps5-payload-dev/sdk) 的 SDK 和通知示例；[PS5-Control-Hub](https://github.com/coru182/PS5-Control-Hub)、[ps-floppy](https://github.com/codevski/ps-floppy) 的源码展示了怎样判断屏幕上是哪个应用；[ShadowMountPlus](https://github.com/Fenix46/ShadowMountPlus-14.23)、[Dcord](https://github.com/abhi245y/dcord) 的源码和文档解释了通知的格式。

许可证：[GPL-3.0-or-later](LICENSE)。作者：natsumecy。
