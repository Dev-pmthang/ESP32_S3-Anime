#!/usr/bin/env python3
"""Đổi một video nhân vật trên nền trắng thành đoạn hoạt hình cho màn hình lăng kính (main/clip_<tên>.bin).

  python make_chibi_clip.py <video.mp4> <out.bin> [thư mục xem trước]

Không vẽ lại gì: chỉ tách khung hình, bỏ nền trắng (đen = trong suốt), thu nhỏ và nén theo đoạn ngang.
Cần Pillow, numpy và ffmpeg (trong PATH, hoặc gói imageio-ffmpeg).

Định dạng (mọi số 16 bit, little-endian, trừ điểm ảnh):
  'CLP1', w, h, số khung, khung/giây, feet (hàng mặt đất trong khung), 0
  u32 offset[số khung + 1]                     (tính từ đầu tệp)
  mỗi khung, mỗi hàng: n, rồi n đoạn {x, dài, điểm ảnh RGB565 big-endian (thứ tự byte của ST7789)}
"""
import os, shutil, struct, subprocess, sys, tempfile
import numpy as np
from PIL import Image

FPS = 12            # khung/giây lấy từ video
OUT_W = 240         # bề ngang khung (cả màn hình)
BOX_H = 196         # chiều cao tối đa trên màn hình
LOOP_BLEND = 5      # số khung cuối hoà dần về khung đầu để vòng lặp không giật


def ffmpeg_exe():
    exe = shutil.which("ffmpeg")
    if exe:
        return exe
    import imageio_ffmpeg
    return imageio_ffmpeg.get_ffmpeg_exe()


def grow(m, allow=None):
    g = m.copy()
    g[1:, :] |= m[:-1, :]; g[:-1, :] |= m[1:, :]; g[:, 1:] |= m[:, :-1]; g[:, :-1] |= m[:, 1:]
    return g if allow is None else g & allow


def flood(seed, allow, steps=100000):
    m = seed & allow
    for _ in range(steps):
        nx = grow(m, allow)
        if (nx == m).all():
            break
        m = nx
    return m


def matte(a):
    """Khung RGB trên nền trắng -> (RGB trên nền đen, mặt nạ phần giữ lại, điểm trắng còn giữ, điểm hồng nhạt còn giữ, phần trắng lẫn trong màu)."""
    a = a.astype(np.int16)
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    mx, mn = a.max(2), a.min(2)
    white = (mn > 150) & (mx - mn < 34)                                   # trắng / xám nhạt: có thể là nền
    glow = (r >= mx - 2) & (r - g > 20) & (np.abs(g - b) < 45) & (mn > 90)  # hồng nhạt: quầng lửa hoà vào nền trắng
    edge = np.zeros(white.shape, bool)
    edge[0, :] = edge[-1, :] = edge[:, 0] = edge[:, -1] = True
    bg = flood(edge, white)                                               # nền: loang từ mép khung, chỉ qua điểm trắng
    # quầng: loang tiếp từ nền, chỉ qua điểm hồng nhạt (không quay lại vùng trắng, nên không lọt vào tóc hay mặt)
    reach = flood(grow(bg), glow & ~white) | bg
    out = a.astype(np.float32)
    gl = reach & glow & ~white                                            # quầng: bỏ phần trắng, giữ phần màu = ánh sáng trên nền đen
    w = np.clip((mn - 90) / 80.0, 0, 1)
    out[gl] -= (mn * w)[gl][:, None]
    rim = grow(bg) & ~bg & (mx - mn < 40)                                 # viền xám do khử răng cưa giữa nét đen và nền trắng
    out[rim] *= 0.25
    out[bg] = 0
    return out.clip(0, 255).astype(np.uint8), ~bg, white & ~bg, glow & ~white & ~reach, (mn * w).astype(np.uint8)


def main():
    video, dst = sys.argv[1], sys.argv[2]
    prev = sys.argv[3] if len(sys.argv) > 3 else None
    tmp = tempfile.mkdtemp(prefix="clip_")
    try:
        subprocess.run([ffmpeg_exe(), "-hide_banner", "-loglevel", "error", "-y", "-i", video,
                        "-vf", "fps=%d,scale=640:-2:flags=lanczos" % FPS, os.path.join(tmp, "f%04d.png")], check=True)
        names = sorted(os.listdir(tmp))
        frames, masks, extra = [], [], []
        for n in names:
            o, m, hw, hg, wh = matte(np.asarray(Image.open(os.path.join(tmp, n)).convert("RGB")))
            frames.append(o); masks.append(m); extra.append((hw, hg, wh))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    n = len(frames)
    # Mảng nền trắng bị lửa vây kín: loang từ mép không tới. Phân biệt với tóc, da, dây xích (cũng trắng / hồng nhạt) bằng
    # cách xem mảng đó có dính vào phần trắng "cố định" không (trắng ở hầu hết các khung); không dính -> là nền lọt trong lửa.
    core = np.mean([hw | hg for hw, hg, wh in extra], axis=0) > 0.6
    for o, m, (hw, hg, wh) in zip(frames, masks, extra):
        cls = hw | hg
        loose = cls & ~flood(core, cls, 14)                               # tóc chỉ xê dịch vài điểm quanh vị trí cố định
        kill = loose & hw
        o[kill] = 0; m[kill] = False
        fade = loose & hg                                                 # hồng nhạt: bỏ phần trắng, giữ phần màu
        o[fade] = (o[fade].astype(np.int16) - wh[fade][:, None]).clip(0, 255).astype(np.uint8)
    H, W = masks[0].shape

    # thân nhân vật = phần có mặt ở hầu hết các khung (lửa và tàn lửa thì thay đổi) -> tâm ngang và mặt đất
    stable = np.mean(masks, axis=0) > 0.9
    ys, xs = np.nonzero(stable)
    cx, feet, top_body = (xs.min() + xs.max()) / 2.0, ys.max() + 1, ys.min()
    anyrow = np.nonzero(np.any(masks, axis=0).mean(axis=1) > 0.01)[0]
    top = min(top_body, anyrow.min())
    s = min(BOX_H / float(feet - top), 1.0)
    src_w = OUT_W / s
    x0 = int(round(cx - src_w / 2)); x1 = int(round(cx + src_w / 2))
    out_h = int(round((feet - top) * s))
    print("frames %d, body x %d..%d, top %d, feet %d, scale %.3f -> %dx%d" % (n, xs.min(), xs.max(), top, feet, s, OUT_W, out_h))

    small = []
    for o, m in zip(frames, masks):
        rgba = np.dstack([o, np.where(m, 255, 0).astype(np.uint8)])
        im = Image.fromarray(rgba, "RGBA")
        canvas = Image.new("RGBA", (x1 - x0, feet - top))
        canvas.paste(im.crop((max(0, x0), top, min(W, x1), feet)), (max(0, -x0), 0))
        pm = np.asarray(canvas).astype(np.float32)
        pm[..., :3] *= pm[..., 3:4] / 255.0                               # nhân sẵn alpha để mép không dính nền
        c = Image.fromarray(pm.astype(np.uint8), "RGBA").resize((OUT_W, out_h), Image.LANCZOS)
        small.append(np.asarray(c).astype(np.float32))
    for k in range(LOOP_BLEND):                                           # hoà các khung cuối về khung đầu
        q = (k + 1) / float(LOOP_BLEND + 1)
        i = n - LOOP_BLEND + k
        small[i] = small[i] * (1 - q) + small[0] * q

    head = struct.pack("<4s6H", b"CLP1", OUT_W, out_h, n, FPS, out_h, 0)
    body = bytearray()
    offs = []
    base = len(head) + 4 * (n + 1)
    shots = []
    for c in small:
        offs.append(base + len(body))
        al = c[..., 3] >= 96
        rgb = np.maximum(c[..., :3], 8).clip(0, 255).astype(np.uint16)    # điểm thuộc nhân vật không bao giờ đen tuyệt đối
        v = ((rgb[..., 0] >> 3) << 11) | ((rgb[..., 1] >> 2) << 5) | (rgb[..., 2] >> 3)
        v = np.where(al, v, 0).astype(np.uint16)
        for y in range(out_h):
            row = v[y]
            nz = np.nonzero(row)[0]
            if len(nz) == 0:
                body += struct.pack("<H", 0); continue
            cuts = np.nonzero(np.diff(nz) > 3)[0]                         # khe trong suốt <= 2 điểm thì gộp luôn vào đoạn
            st = np.concatenate([[nz[0]], nz[cuts + 1]]); en = np.concatenate([nz[cuts], [nz[-1]]])
            body += struct.pack("<H", len(st))
            for a, b in zip(st, en):
                body += struct.pack("<2H", int(a), int(b - a + 1)) + row[a:b + 1].astype(">u2").tobytes()
        if len(body) & 2:
            body += b"\0\0"
        shots.append(v)
    offs.append(base + len(body))
    with open(dst, "wb") as f:
        f.write(head + struct.pack("<%dI" % (n + 1), *offs) + body)
    print("wrote %s %d bytes" % (dst, base + len(body)))

    if prev:
        pick = [0, n // 6, n // 3, n // 2, 2 * n // 3, n - 3, n - 1]
        sh = Image.new("RGB", (OUT_W * len(pick), out_h), (0, 0, 0))
        for k, i in enumerate(pick):
            v = shots[i]
            rgb = np.stack([(v >> 11) * 255 // 31, ((v >> 5) & 63) * 255 // 63, (v & 31) * 255 // 31], -1).astype(np.uint8)
            sh.paste(Image.fromarray(rgb), (OUT_W * k, 0))
        sh.save(os.path.join(prev, "clip.png"))


if __name__ == "__main__":
    main()
