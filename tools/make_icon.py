"""画图标：咖啡杯，透明背景。照着 PS5 系统图标的风格：实心剪影、部件之间留缝、
线条端头平切、圆角很小。生成 assets/icon.png 和 src/icon.inc。
改图标就改这里，同时换掉 src/toast.c 里的文件名，再运行 make icon。"""
import math, pathlib, struct, sys, zlib

SIZE, SAMPLES = 256, 4


def box(x, y, x0, y0, x1, y1, top, bottom):
    """圆角矩形，上下圆角半径分开设。"""
    if not (x0 <= x <= x1 and y0 <= y <= y1): return False
    r = top if y < (y0 + y1) / 2 else bottom
    cx, cy = min(max(x, x0 + r), x1 - r), min(max(y, y0 + r), y1 - r)
    return (x - cx) ** 2 + (y - cy) ** 2 <= r * r


def steam(x, y, x0):
    if not 40 <= y <= 88: return False
    phase = (y - 40) / 48 * 2 * math.pi
    slope = 7 * math.cos(phase) * 2 * math.pi / 48
    return abs(x - x0 - 7 * math.sin(phase)) <= 6.5 * math.hypot(1, slope)


def inside(x, y):
    if y < 96: return steam(x, y, 88) or steam(x, y, 128)
    if box(x, y, 48, 104, 168, 196, 4, 50): return True                       # 杯身
    if x > 160 and 15 <= math.hypot(x - 172, y - 138) <= 30: return True      # 把手
    return box(x, y, 34, 208, 182, 221, 2, 11)                                # 杯碟


def png(rows):
    raw = b"".join(b"\0" + b"".join(bytes(px) for px in row) for row in rows)
    def chunk(kind, data):
        body = kind + data
        return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body))
    head = struct.pack(">IIBBBBB", len(rows[0]), len(rows), 8, 6, 0, 0, 0)
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", head)
            + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


OFFSET_X, OFFSET_Y = 10, -2   # 把整个图形挪到画布正中
steps = [(i + .5) / SAMPLES for i in range(SAMPLES)]
mask = [[round(255 * sum(inside(x + dx - OFFSET_X, y + dy - OFFSET_Y) for dx in steps for dy in steps) / SAMPLES ** 2)
         for x in range(SIZE)] for y in range(SIZE)]
data = png([[(255, 255, 255, a) for a in row] for row in mask])

root = pathlib.Path(__file__).resolve().parent.parent
(root / "assets/icon.png").write_bytes(data)
lines = [", ".join(str(b) for b in data[i:i + 16]) + "," for i in range(0, len(data), 16)]
(root / "src/icon.inc").write_text("/* 由 tools/make_icon.py 生成，不要手改。 */\n" + "\n".join(lines) + "\n")
print(f"icon: {len(data)} bytes")

if len(sys.argv) > 1:  # 预览：深色底，右边是缩到 64 像素的样子
    small = [[sum(mask[y * 4 + j][x * 4 + i] for i in range(4) for j in range(4)) // 16
              for x in range(64)] for y in range(64)]
    wide = [mask[y] + [0] * 20 + (small[y - 96] if 96 <= y < 160 else [0] * 64) + [0] * 20 for y in range(SIZE)]
    shade = lambda a: (round(a * .88), round(a * .88), round(a * .88), 255)
    pathlib.Path(sys.argv[1]).write_bytes(png([[shade(a) for a in row] for row in wide]))
