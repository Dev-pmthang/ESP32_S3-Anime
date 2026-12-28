#!/usr/bin/env python3
"""Cắt hai tấm ảnh nhân vật chibi 12 cung hoàng đạo thành main/chibi_art.bin.

  assets/zodiac_chibi_stickers.png : nhân vật toàn thân (tách khỏi nền bằng cách loang từ mép từng ô)
  assets/zodiac_chibi_sheet.png    : dải tên cung và 6 khuôn mặt biểu cảm
Không vẽ lại gì: chỉ cắt, thu nhỏ và bỏ nền (màu đen = trong suốt trên lăng kính).
Mỗi cung: nhân vật CW x CH (RGB565 little-endian), dải tên TW x TH và 6 khuôn mặt FW x FH (RGB565 big-endian, đúng thứ tự byte của ST7789).

  python tools/make_chibi_art.py [thư_mục_xem_trước]
"""
import os, sys
from PIL import Image, ImageFilter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET = os.path.join(ROOT, "assets", "zodiac_chibi_sheet.png")
STICKERS = os.path.join(ROOT, "assets", "zodiac_chibi_stickers.png")
OUT = os.path.join(ROOT, "main", "chibi_art.bin")

CW, CH = 160, 200        # nhân vật toàn thân
TW, TH = 104, 26         # ký hiệu + tên cung
FW, FH = 76, 80          # khuôn mặt biểu cảm
NF = 6
PW, PH = 384, 341.33     # kích thước một ô nhân vật trên tấm ảnh 1536 x 1024

# Mỗi cung: (x bắt đầu dải tên, tâm x của hai cột khuôn mặt) tính trong ô của cung đó
PANELS = [
    ("ARIES", 188, (248.0, 331.5)), ("TAURUS", 180, (249.5, 333.0)), ("GEMINI", 174, (239.5, 324.5)), ("CANCER", 160, (236.5, 321.5)),
    ("LEO", 192, (250.0, 332.5)), ("VIRGO", 192, (251.5, 334.0)), ("LIBRA", 186, (244.0, 328.0)), ("SCORPIO", 168, (243.0, 327.0)),
    ("SAGITTARIUS", 162, (251.0, 333.5)), ("CAPRICORN", 177, (252.5, 334.0)), ("AQUARIUS", 166, (244.5, 328.0)), ("PISCES", 190, (243.0, 326.5)),
]
FACE_Y = [(111.0, 197.5, 280.0), (108.0, 195.0, 278.5), (108.0, 193.5, 277.5)]   # tâm y của ba hàng khuôn mặt, theo hàng ô


def key(im, lo=34, hi=84):
    """Làm tối nền: điểm ảnh có kênh sáng nhất < lo thành đen, > hi giữ nguyên."""
    px = im.load()
    w, h = im.size
    for y in range(h):
        for x in range(w):
            r, g, b = px[x, y]
            v = max(r, g, b)
            if v >= hi:
                continue
            k = 0.0 if v <= lo else (v - lo) / (hi - lo)
            k = k * k * (3 - 2 * k)
            px[x, y] = (int(r * k), int(g * k), int(b * k))
    return im


def feather(im, n):
    """Mờ dần ra bốn mép để không thấy đường cắt chữ nhật."""
    px = im.load()
    w, h = im.size
    for y in range(h):
        for x in range(w):
            d = min(x, y, w - 1 - x, h - 1 - y)
            if d < n:
                k = (d + 0.5) / n
                r, g, b = px[x, y]
                px[x, y] = (int(r * k), int(g * k), int(b * k))
    return im


def rgb565le(im):
    b = rgb565be(im)
    return bytes(b[i ^ 1] for i in range(len(b)))


def rgb565be(im):
    out = bytearray()
    for r, g, b in im.getdata():
        c = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
        out += bytes((c >> 8, c & 0xFF))
    return bytes(out)


def load_characters():
    """Tách 12 nhân vật khỏi nền xám: nền = vùng loang từ mép các ô qua những điểm kề nhau gần giống màu.
    Trả về 12 ảnh CW x CH, cùng một tỉ lệ thu nhỏ, đặt sát đáy và giữa khung; điểm thuộc nhân vật không bao giờ đen tuyệt đối."""
    import numpy as np
    from collections import deque
    im = Image.open(STICKERS).convert("RGB")
    assert im.size == (1536, 1024), im.size
    a = np.asarray(im).astype(np.int16)
    H, W, _ = a.shape
    bg = np.zeros((H, W), bool)
    q = deque()
    seeds = [(y, x) for x in range(W) for y in (0, 341, 683, H - 1)] + [(y, x) for y in range(H) for x in (0, 384, 768, 1152, W - 1)]
    for y in range(790, 880):                      # khoảng nền xám bị vây kín giữa cây cung và người Nhân Mã
        for x in range(235, 295):
            r, g, b = (int(v) for v in a[y, x])
            if max(r, g, b) < 125 and min(r, g, b) > 28 and abs(r - g) < 22 and abs(g - b) < 22:
                seeds.append((y, x))
    for y, x in seeds:
        if not bg[y, x]:
            bg[y, x] = True; q.append((y, x))
    while q:
        y, x = q.popleft()
        for dy, dx in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            yy, xx = y + dy, x + dx
            if 0 <= yy < H and 0 <= xx < W and not bg[yy, xx] and np.abs(a[yy, xx] - a[y, x]).max() <= 11 and a[yy, xx].max() < 205:
                bg[yy, xx] = True; q.append((yy, xx))
    rgba = np.dstack([np.asarray(im), np.where(bg, 0, 255).astype(np.uint8)])
    cells, boxes = [], []
    for i in range(12):
        x0, y0 = (i % 4) * 384, round((i // 4) * PH)
        c = Image.fromarray(rgba[y0:y0 + 341, x0:x0 + 384], "RGBA")
        bb = c.getchannel("A").point(lambda v: 255 if v else 0).filter(ImageFilter.MedianFilter(5)).getbbox()   # bỏ đốm lẻ
        cells.append(c.crop(bb)); boxes.append(bb)
    s = min((CW - 2) / max(c.width for c in cells), (CH - 2) / max(c.height for c in cells))
    out = []
    for c in cells:
        w, h = max(1, round(c.width * s)), max(1, round(c.height * s))
        c = c.resize((w, h), Image.LANCZOS)
        px = c.load()
        o = Image.new("RGB", (CW, CH))
        op = o.load()
        ox, oy = (CW - w) // 2, CH - 1 - h
        for y in range(h):
            for x in range(w):
                r, g, b, al = px[x, y]
                if al < 96:
                    continue
                k = al / 255.0
                op[ox + x, oy + y] = (max(8, int(r * k)), max(8, int(g * k)), max(8, int(b * k)))
        out.append(o)
    print("character scale %.3f" % s)
    return out


def cut(sheet, i):
    name, tx, fx = PANELS[i]
    ox, oy = (i % 4) * PW, (i // 4) * PH
    # dải tên: khung bao phần sáng trong vùng tiêu đề, thu cho vừa TW x TH
    reg = sheet.crop((int(ox) + tx, int(oy) + 10, int(ox) + 378, int(oy) + 58))
    bb = reg.point(lambda v: 255 if v > 120 else 0).convert("L").getbbox()
    reg = reg.crop((max(0, bb[0] - 3), max(0, bb[1] - 3), min(reg.width, bb[2] + 3), min(reg.height, bb[3] + 3)))
    s = min(TW / reg.width, TH / reg.height)
    reg = key(reg.resize((max(1, round(reg.width * s)), max(1, round(reg.height * s))), Image.LANCZOS), 40, 110)
    ti = Image.new("RGB", (TW, TH))
    ti.paste(reg, ((TW - reg.width) // 2, (TH - reg.height) // 2))
    # khuôn mặt: 2 cột x 3 hàng, giữ nguyên cỡ gốc; vát bốn góc như khung trên tấm ảnh
    faces = []
    for r in range(3):
        for c in range(2):
            cx, cy = ox + fx[c], oy + FACE_Y[i // 4][r]
            f = sheet.crop((round(cx - FW / 2), round(cy - FH / 2), round(cx - FW / 2) + FW, round(cy - FH / 2) + FH))
            fp = f.load()
            for y in range(FH):
                for x in range(FW):
                    if min(x, FW - 1 - x) + min(y, FH - 1 - y) < 9:
                        fp[x, y] = (0, 0, 0)
            faces.append(key(f, 26, 60))
    return ti, faces


def main():
    sheet = Image.open(SHEET).convert("RGB")
    assert sheet.size == (1536, 1024), sheet.size
    blob = bytearray()
    cuts = []
    chars = load_characters()
    for i in range(12):
        ti, faces = cut(sheet, i)
        ch = chars[i]
        cuts.append((ch, ti, faces))
        blob += rgb565le(ch) + rgb565be(ti)      # nhân vật: little-endian cho bộ vẽ sprite; tên và mặt: thứ tự byte của màn hình
        for f in faces:
            blob += rgb565be(f)
    assert len(blob) == 12 * 2 * (CW * CH + TW * TH + NF * FW * FH)
    open(OUT, "wb").write(blob)
    print("wrote", OUT, len(blob), "bytes")
    if len(sys.argv) > 1:
        d = sys.argv[1]
        os.makedirs(d, exist_ok=True)
        for g in range(3):                                   # bảng khuôn mặt phóng 2.5 lần để gán nhãn
            im = Image.new("RGB", (6 * 196 + 150, 4 * 196), (40, 40, 40))
            for k in range(4):
                ch, ti, faces = cuts[g * 4 + k]
                im.paste(ch.resize((140, 175)), (4, k * 196 + 3))
                for j, f in enumerate(faces):
                    im.paste(f.resize((190, 190), Image.LANCZOS), (150 + j * 196, k * 196 + 3))
            im.save(os.path.join(d, "faces%d.png" % g))
        im = Image.new("RGB", (6 * (CW + 6), 2 * (CH + TH + 10)), (40, 40, 40))
        for i, (ch, ti, _) in enumerate(cuts):
            x, y = (i % 6) * (CW + 6) + 3, (i // 6) * (CH + TH + 10) + 3
            im.paste(ti, (x + (CW - TW) // 2, y)); im.paste(ch, (x, y + TH + 3))
        im.resize((im.width * 2, im.height * 2), Image.NEAREST).save(os.path.join(d, "chars.png"))


if __name__ == "__main__":
    main()
