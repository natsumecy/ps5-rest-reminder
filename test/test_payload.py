# SPDX-License-Identifier: GPL-3.0-or-later
"""跑真正的 main.c（系统调用由 fake_ps5.c 顶替），“1 分钟”缩成 100 毫秒。"""
import json, os, pathlib, shutil, subprocess, sys, time

exe, root = os.path.abspath(sys.argv[1]), pathlib.Path(sys.argv[2])
MIN = 0.1
VERSION = pathlib.Path("VERSION").read_text().strip()
failures = 0
procs = []


def check(name, ok, detail=""):
    global failures
    failures += not ok
    print("ok  " if ok else "FAIL", name, "" if ok else detail)


def screen(c):
    (root / "screen.tmp").write_text(c)
    os.replace(root / "screen.tmp", root / "screen")


def notes():
    f = root / "toasts"
    if not f.exists(): return []
    out = []
    for line in f.read_text().splitlines():
        pid, payload = line.split(" ", 1)
        view = json.loads(payload)["rawData"]["viewData"]
        out.append((pid, view["message"]["body"], view["subMessage"]["body"]))
    return out


def launch():
    p = subprocess.Popen([exe], stdout=subprocess.PIPE, text=True)
    procs.append(p)
    return p, p.stdout.read().strip()  # 读到 EOF 说明它已和启动者脱开


def play(m):
    screen("g"); time.sleep(m * MIN)


shutil.rmtree(root, ignore_errors=True)
root.mkdir(parents=True)
try:
    (root / "language").write_text("11")
    screen("h")
    a, out = launch()
    check("启动后脱离启动者，留在后台", out == f"rest-reminder {VERSION}: running" and a.poll() is None, out)

    time.sleep(0.5)
    check("第一次安装后启动，弹一次“已启动”", [n[1] for n in notes()] == ["Rest Reminder 已启动"], notes())
    (root / "toasts").unlink()

    b, _ = launch()
    try: a.wait(3)
    except subprocess.TimeoutExpired: pass
    check("12 连续启动两次，只留后一个", a.poll() is not None and b.poll() is None)

    screen("n"); time.sleep(55 * MIN)
    screen("e"); time.sleep(10 * MIN)
    check("再次启动不弹“已启动”；系统应用、读取失败时不提醒", notes() == [], notes())

    play(40)
    check("不到时间不提醒", notes() == [], notes())
    play(20)
    check("第一次提醒", len(notes()) == 1 and notes()[0][1] == "已连续游玩 50 分钟", notes())
    play(25)
    check("第二次提醒", len(notes()) == 2, notes())
    screen("h"); time.sleep(10 * MIN)
    check("桌面上不弹", len(notes()) == 2, notes())
    play(3)
    check("回来了", len(notes()) == 3 and notes()[2][1] == "休息完成", notes())
    check("通知都来自同一个实例", {n[0] for n in notes()} == {str(b.pid)}, notes())

    icon = json.loads((root / "toasts").read_text().splitlines()[-1].split(" ", 1)[1])["rawData"]["viewData"]["icon"]
    check("通知用自己的图标，图标文件完整", icon["parameters"].get("url") == f"/user{root}/round-cup.png"
          and (root / "round-cup.png").read_bytes() == pathlib.Path("assets/icon.png").read_bytes(), icon)

    (root / "language").write_text("1")
    (root / "reject").touch()
    play(52)
    plain = root / "notifications"
    check("系统改成英文后用英文；新样式被拒绝时退回旧样式", len(notes()) == 3 and plain.exists()
          and plain.read_text().count("50 minutes of play") == 1)

    # 日志超过上限时清空重写，不会无限增长
    log = root / "reminder.log"
    text = log.read_text()
    check("日志记录了版本、切换和提醒", all(w in text for w in
          (f"start version={VERSION} ", "PLAYING", "AWAY", "notify first rc=0x0", "notify welcome-back", "focus rc=0x80a10009")), text)
    with log.open("a") as f: f.write("x" * 300_000)
    screen("h"); time.sleep(0.5)
    check("日志限制大小", log.stat().st_size < 1000, log.stat().st_size)
    check("全程没有崩溃", b.poll() is None, b.poll())
finally:
    for p in procs:
        if p.poll() is None: p.kill()
sys.exit(failures != 0)
