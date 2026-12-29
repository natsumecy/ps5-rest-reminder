# Rest Reminder

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/cover-dark.png">
  <img alt="Rest Reminder" src="docs/cover-light.png">
</picture>

> **Free and open source.** The only official source is [GitHub](https://github.com/natsumecy/ps5-rest-reminder/releases).
> If you paid for it, or got it in a paid pack or subscription, you were scammed.
>
> 本项目完全免费、开源，唯一官方渠道是 GitHub。如果你是花钱买到的（包括付费整合包、付费订阅），说明你被骗了。

> Unofficial project, not affiliated with Sony Interactive Entertainment. Use at your own risk.
> **Tested on firmware 13.60 only.** Other versions may work, but nobody has tried them yet. If you
> do, please report how it went.

A tiny background payload (ELF) for jailbroken PS5 consoles. When you have been playing for a while,
it suggests a break. That is all it does. [中文说明](README.zh-CN.md)

**No system file is changed.** It writes only to its own folder, `/data/rest-reminder/`, and uses no
network. Restart the console and it is gone, unless you start it automatically.

## Why I made this

I get motion sickness. After a while in a game I start to feel sick, sooner than most people do. Much
of the time the reason is simple: I was enjoying myself and didn't stop in time. Then the game I was
looking forward to ends with me feeling unwell.

I don't think I'm the only one. Many people love games as much as I do and put up with the same
thing. I made Rest Reminder for them, and for anyone who loses track of time: a quiet word at the
right moment, so that you stop while it still feels good and look forward to coming back.

The idea comes from Nintendo. I miss the days when its games looked after you from the inside: in the
middle of an adventure, *Super Mario 3D Land* would suggest a rest before you got tired. It never felt
like a warning, more like part of the game. I wanted some of that kindness on the PS5.

A break may not prevent motion sickness, and this is not medical advice. If you already feel unwell,
don't wait for a reminder.

## What you will see

| When | Notification |
|---|---|
| Every time it starts | **Rest Reminder is on**<br>Suggests a break after 50 min of play. |
| After 50 minutes of play | **50 minutes of play**<br>Take a break on the home screen. |
| After 75 minutes, if you haven't had a break | **75 minutes of play**<br>Take a break before you feel tired. |
| When you return from a shorter break (1 to 5 minutes), if you had been reminded | **Welcome back**<br>Timer resumed. Try 5 min next time. |
| After 25 more minutes of play | **Another 25 minutes**<br>Take a full 5 minute break this time. |
| When you return from a break, if you had been reminded | **Break complete**<br>The timer has been reset. |

If you keep playing after 75 minutes, or after the 25 minute reminder, it stays quiet until you have had a break, even a short one.

**What counts as a break:** 5 minutes away from the game, either on the home screen or with the console in rest mode. A shorter break pauses the timer but doesn't reset it; if you had been reminded, the next reminder comes after 25 more minutes of play. Pausing inside the game doesn't count, because the game is still on screen.

Notifications follow your system language: English, Simplified and Traditional Chinese, Japanese, Korean, French and German. Other languages get English.

## Install

You need a jailbroken PS5 that can run ELF payloads, and `rest-reminder.elf`. Download it from the [Releases page](https://github.com/natsumecy/ps5-rest-reminder/releases), or [build it yourself](#build).

**With [Payload Manager](https://github.com/itsPLK/ps5-payload-manager)**

1. Import `rest-reminder.elf`, from a USB drive or from its web page.
2. Launch it. A notification confirms that it is on. The first reminder comes after 50 minutes of play.

**From a computer**, if an ELF loader is listening on port 9021:

```sh
nc <PS5 IP address> 9021 < rest-reminder.elf
```

> **Keep notifications on.** Reminders are ordinary PS5 system notifications. If you turn off pop-up
> notifications, block them during games or use Do Not Disturb, you may not see any reminders.

### Start it automatically

A payload doesn't survive a restart. To avoid launching it by hand every time, add `rest-reminder.elf` to the **Autoload** tab in Payload Manager. It will then start whenever Payload Manager does.

### Update

Launch the new version. It replaces the running one, and the timer starts over. See the [changelog](CHANGELOG.md) for what has changed.

## Turn it off

There is no settings screen: if it is running, it is on.

- **For now:** end `rest-reminder.elf` in Payload Manager's process list, or restart the console.
- **For good:** also remove it from Autoload. You can then delete `/data/rest-reminder/`.

## How it works

- It reads which app is on screen every 2 seconds, and sends notifications.
- It writes only to `/data/rest-reminder/`: a small log (up to about 256 KB), a lock file and the icon.
- It doesn't use the network, patch the kernel, inject into other processes, or change system files, games or saves.
- It keeps no play history. The log holds only the times you entered and left a game, reminders and errors, and it stays on your console.

## Known limits

- Video apps such as YouTube or Netflix may be counted as games. This hasn't been tested.
- If you leave a game on screen and walk away, the timer keeps running. It doesn't watch the controller.
- The Japanese, Korean, French and German texts haven't been checked by native speakers. Corrections are welcome.
- The 50 and 75 minute marks are product choices, not medical advice.

If something goes wrong, include `/data/rest-reminder/reminder.log` and your firmware version in the report. Each "start" line in the log shows which version you are running.

## Build

You need the [PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk) and LLVM.

```sh
make PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk   # builds into build/
make test                                       # runs the tests on your computer
```

`build/rest-reminder-test.elf` turns minutes into seconds (a short break is 4 seconds and a full one 20), so you can see every notification in a couple of minutes. Launch the normal version afterwards to replace it.

The design notes are in [docs/SPEC.md](docs/SPEC.md) (Chinese).

The icon is drawn by `tools/make_icon.py` (`make icon`) and the cover by `tools/make_cover.py` (Archivo, SIL OFL).

Thanks to [ps5-payload-dev](https://github.com/ps5-payload-dev/sdk) for the SDK and its notification
samples; to [PS5-Control-Hub](https://github.com/coru182/PS5-Control-Hub) and
[ps-floppy](https://github.com/codevski/ps-floppy), whose source shows how to tell which app is on
screen; and to [ShadowMountPlus](https://github.com/Fenix46/ShadowMountPlus-14.23) and
[Dcord](https://github.com/abhi245y/dcord), whose source and notes explain the notification format.

[GPL-3.0-or-later](LICENSE) licence. Author: natsumecy.
