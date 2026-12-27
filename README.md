# Rest Reminder

[简体中文](README.zh-CN.md)

A tiny background payload for jailbroken PS5 consoles. When you have been playing for a while, it suggests a break. That is all it does.

> It doesn't mind how long you play. It just wants you to feel good afterwards.

## What you will see

| When | Notification |
|---|---|
| The first time you ever launch it | **Rest Reminder is on**<br>Suggests a break after 50 min of play. |
| After 50 minutes of play | **50 minutes of play**<br>Take a break on the home screen. |
| After 75 minutes, if you haven't had a break | **75 minutes of play**<br>Take a break before you feel tired. |
| When you return from a break, if you had been reminded | **Break complete**<br>The timer has been reset. |

After the second reminder it stays quiet until you have had a break.

**What counts as a break:** 5 minutes away from the game, either on the home screen or with the console in rest mode. Shorter breaks pause the timer but don't reset it. Pausing inside the game doesn't count, because the game is still on screen.

Notifications follow your system language: English, Simplified and Traditional Chinese, Japanese, Korean, French and German. Other languages get English.

## Requirements

- A jailbroken PS5 that can run ELF payloads
- Tested on firmware **13.60** only. Other versions may work, but nobody has tried them yet. If you do, please report how it went.

## Install

You need `rest-reminder.elf`. Download it from the [Releases page](https://github.com/natsumecy/ps5-rest-reminder/releases), or [build it yourself](#build).

**With [Payload Manager](https://github.com/itsPLK/ps5-payload-manager)**

1. Import `rest-reminder.elf`, from a USB drive or from its web page.
2. Launch it. The first time, a notification confirms that it is on. After that it starts silently, and the first reminder comes after 50 minutes of play.

**From a computer**, if an ELF loader is listening on port 9021:

```sh
nc <PS5 IP address> 9021 < rest-reminder.elf
```

### Start it automatically

A payload doesn't survive a restart. To avoid launching it by hand every time, add `rest-reminder.elf` to the **Autoload** tab in Payload Manager. It will then start whenever Payload Manager does.

### Update

Launch the new version. It replaces the running one, and the timer starts over. See the [changelog](CHANGELOG.md) for what has changed.

## Turn it off

There is no settings screen: if it is running, it is on.

- **For now:** end `rest-reminder.elf` in Payload Manager's process list, or restart the console.
- **For good:** also remove it from Autoload. You can then delete `/data/rest-reminder/`.

## What it does to your console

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

`build/rest-reminder-test.elf` turns minutes into seconds, so you can see every notification in a couple of minutes. Launch the normal version afterwards to replace it.

The design notes are in [docs/SPEC.md](docs/SPEC.md) (Chinese).

## Credits

- [ps5-payload-dev](https://github.com/ps5-payload-dev/sdk) for the SDK and its notification samples
- [PS5-Control-Hub](https://github.com/coru182/PS5-Control-Hub) and [ps-floppy](https://github.com/codevski/ps-floppy), whose source shows how to tell which app is on screen
- [ShadowMountPlus](https://github.com/Fenix46/ShadowMountPlus-14.23) and [Dcord](https://github.com/abhi245y/dcord), whose source and notes explain the notification format

## License

[GPL-3.0-or-later](LICENSE). Not affiliated with or endorsed by Sony Interactive Entertainment.
