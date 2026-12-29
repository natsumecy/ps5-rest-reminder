# SPDX-License-Identifier: GPL-3.0-or-later
"""Runs the real main.c, with fake_ps5.c for the system calls and minutes shortened to 100 ms.
usage: test_payload.py <fake_payload> <data folder>"""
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
    return p, p.stdout.read().strip()  # EOF: it has let go of its launcher


def play(m):
    screen("g"); time.sleep(m * MIN)


shutil.rmtree(root, ignore_errors=True)
root.mkdir(parents=True)
try:
    (root / "language").write_text("11")
    screen("h")
    a, out = launch()
    check("lets go of its launcher and stays in the background", out == f"rest-reminder {VERSION}: running" and a.poll() is None, out)

    time.sleep(0.5)
    check("launch says that it is on", [n[1] for n in notes()] == ["Rest Reminder 已启动"], notes())
    (root / "toasts").unlink()

    b, _ = launch()
    try: a.wait(3)
    except subprocess.TimeoutExpired: pass
    check("a second launch replaces the first", a.poll() is not None and b.poll() is None)

    screen("n"); time.sleep(55 * MIN)
    screen("e"); time.sleep(10 * MIN)
    check("every launch says so; system apps and failed calls are not games", len(notes()) == 1 and notes()[0][0] == str(b.pid), notes())
    (root / "toasts").unlink()

    play(40)
    check("nothing before the time is up", notes() == [], notes())
    play(20)
    check("first reminder", len(notes()) == 1 and notes()[0][1] == "已连续游玩 50 分钟", notes())
    play(25)
    check("second reminder", len(notes()) == 2, notes())
    screen("h"); time.sleep(10 * MIN)
    check("nothing on the home screen", len(notes()) == 2, notes())
    play(3)
    check("welcome back", len(notes()) == 3 and notes()[2][1] == "休息完成", notes())
    play(49)
    screen("h"); time.sleep(3 * MIN)
    play(3)
    check("short break", [n[1] for n in notes()[3:]] == ["已连续游玩 50 分钟", "欢迎回来"], notes())
    play(25)
    check("again after a short break", len(notes()) == 6 and notes()[5][1] == "又玩了 25 分钟", notes())
    check("all notifications come from one instance", {n[0] for n in notes()} == {str(b.pid)}, notes())

    icon = json.loads((root / "toasts").read_text().splitlines()[-1].split(" ", 1)[1])["rawData"]["viewData"]["icon"]
    check("uses its own icon, written in full", icon["parameters"].get("url") == f"/user{root}/round-cup.png"
          and (root / "round-cup.png").read_bytes() == pathlib.Path("assets/icon.png").read_bytes(), icon)

    (root / "language").write_text("1")
    (root / "reject").touch()
    screen("h"); time.sleep(10 * MIN)
    play(52)
    plain = root / "notifications"
    check("follows a change to English; plain fallback when refused", len(notes()) == 6 and plain.exists()
          and plain.read_text().count("50 minutes of play") == 1)

    # The log starts over when it reaches its limit.
    log = root / "reminder.log"
    text = log.read_text()
    check("log has the version, changes and reminders", all(w in text for w in
          (f"start version={VERSION} ", "PLAYING", "AWAY", "notify first rc=0x0", "notify welcome-back", "focus rc=0x80a10009")), text)
    with log.open("a") as f: f.write("x" * 300_000)
    screen("h"); time.sleep(0.5)
    check("log size is limited", log.stat().st_size < 1000, log.stat().st_size)
    check("still running at the end", b.poll() is None, b.poll())
finally:
    for p in procs:
        if p.poll() is None: p.kill()
sys.exit(failures != 0)
