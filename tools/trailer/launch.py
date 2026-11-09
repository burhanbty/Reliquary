"""Render the 40-second Reliquary launch film or inspect a single frame."""

import argparse
import hashlib
import json
import math
from functools import lru_cache
from pathlib import Path

import cv2
import moderngl
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

from launch_mix import mix
from trailer import FONT_DIR, HERE, ROOT, W, H, ease, render


SECONDS = 40
WHITE = (244, 247, 252)
ICE = (156, 222, 255)
SILVER = (191, 205, 219)
DEMO = HERE / "demo"


@lru_cache(None)
def face(weight, size):
    fonts = {
        "book": ("segoeui.ttf", "DejaVuSans.ttf"),
        "medium": ("seguisb.ttf", "DejaVuSans.ttf"),
        "light": ("segoeuil.ttf", "DejaVuSans-ExtraLight.ttf"),
        "mono": ("consola.ttf", "DejaVuSansMono.ttf"),
    }
    primary, fallback = fonts[weight]
    try:
        return ImageFont.truetype(str(FONT_DIR / primary), size)
    except OSError:
        return ImageFont.truetype(fallback, size)


@lru_cache(maxsize=256)
def type_mask(text, weight, size):
    # Optical tracking is baked before animation, so a moving title never reflows.
    font = face(weight, size)
    tracking = -0.052 * size if size >= 80 else 0
    advance = font.getlength(text) + tracking * (len(text) - 1)
    left, top, _, bottom = font.getbbox(text, anchor="ls")
    pad = 8
    mask = Image.new("L", (math.ceil(advance) + 2 * pad + 10, bottom - top + 2 * pad))
    draw = ImageDraw.Draw(mask)
    for i, ch in enumerate(text):
        x = pad - left + font.getlength(text[:i + 1]) - font.getlength(ch) + i * tracking
        draw.text((x, pad - top), ch, fill=255, font=font, anchor="ls")
    return mask, top - pad, advance


def title(im, text, x, baseline, size, time=1.0, weight="medium", color=WHITE,
          centered=False, opacity=1.0):
    p = ease(time / 0.52)
    if not p or opacity <= 0:
        return
    mask, offset, advance = type_mask(text, weight, size)
    if centered:
        x -= advance / 2
    if p < 1:
        mask = mask.filter(ImageFilter.GaussianBlur(4.2 * (1 - p)))
    alpha = min(1, opacity * p)
    if alpha < 1:
        mask = mask.point(lambda v: round(v * alpha))
    xy = (round(x - 8), round(baseline + offset + size * .30 * (1 - p)))
    im.paste(color, (xy[0], xy[1], xy[0] + mask.width, xy[1] + mask.height), mask)


def eyebrow(im, text, x, baseline, p=1):
    title(im, text, x, baseline, 26, weight="mono", color=ICE, opacity=p)


class GlassStudio:
    """Ray intersections and moving optical reflections on the four returned videos."""

    def __init__(self):
        self.size = (1600, 900)
        self.ctx = moderngl.create_standalone_context(require=330)
        with self.ctx:
            vs = """#version 330
            void main() {
                vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
                gl_Position = vec4(p*2.0-1.0,0.0,1.0);
            }"""
            self.program = self.ctx.program(vertex_shader=vs,
                                            fragment_shader=(HERE / "launch_optics.frag").read_text())
            self.vao = self.ctx.vertex_array(self.program, [])
            layers = []
            for i in range(1, 5):
                with Image.open(DEMO / f"returned-{i}.png") as source:
                    layers.append(np.asarray(source.convert("L")))
            self.texture = self.ctx.texture_array((320, 180, 4), 1, np.stack(layers).tobytes())
            self.texture.build_mipmaps()
            self.texture.filter = (moderngl.LINEAR_MIPMAP_LINEAR, moderngl.LINEAR)
            self.texture.repeat_x = self.texture.repeat_y = False
            self.target = self.ctx.simple_framebuffer(self.size, components=3)
            self.program["resolution"] = self.size
            self.program["returns"] = 0

    def __call__(self, t):
        with self.ctx:
            self.target.use()
            self.ctx.viewport = (0, 0, *self.size)
            self.texture.use(0)
            self.program["time"] = t
            self.vao.render(mode=moderngl.TRIANGLES, vertices=3)
            data = self.target.read(components=3, alignment=1)
        image = Image.frombytes("RGB", self.size, data, "raw", "RGB", 0, -1)
        return image.resize((W, H), Image.Resampling.BILINEAR)


class LaunchFilm:
    def __init__(self):
        from launch_matter import make_matter

        self.info = json.loads((DEMO / "evidence.json").read_text())
        path = DEMO / "atlas.png"
        digest = hashlib.sha256(path.read_bytes()).hexdigest()
        if (digest != self.info["source_sha256"] or digest != self.info["recovered_sha256"]
                or not self.info["bytes_equal"] or path.stat().st_size != self.info["source_bytes"]):
            raise ValueError("The displayed atlas differs from the roundtrip evidence")
        atlas = Image.open(path).convert("RGB")
        frame = Image.open(DEMO / "frame.png").convert("RGB")
        self.matter = make_matter(atlas, frame)
        self.glass = GlassStudio()
        self.tile = atlas.resize((140, 166), Image.Resampling.LANCZOS)
        self.mark = Image.open(ROOT / "assets/windows/reliquary-source.png").convert("RGB")
        self.mark.thumbnail((111, 111), Image.Resampling.LANCZOS)
        x = np.linspace(0, 1, W, dtype=np.float32)
        left = np.clip((0.59 - x) / 0.35, 0, 1)
        mask = (left * left * (3 - 2 * left) * 65).astype(np.uint8)
        self.scrim = Image.fromarray(mask.reshape(1, -1)).resize((W, H))
        gx, gy = np.meshgrid(np.linspace(-16/9,16/9,480), np.linspace(-1,1,270))
        self.radial = np.hypot(gx-.60,gy+.03)

    def impact(self, im, elapsed):
        # One travelling highlight at the musical downbeat, never a flashing cut.
        radius = 0.07 + 3.1 * (1 - (1 - elapsed / .8)**2)
        edge = np.exp(-((self.radial-radius)/.077)**2)
        halo = np.exp(-((self.radial-radius)/.21)**2)
        alpha = (edge*62+halo*32)*(1-elapsed/.8)**.8
        mask = Image.fromarray(alpha.astype(np.uint8)).resize((W,H),Image.Resampling.BILINEAR)
        im.paste((166, 213, 255), (0,0,W,H), mask)

    def count_title(self, im, p):
        # Match the camera dive with a scale change that resolves into the frame count.
        digits = str(self.info["video_frames"])
        mask, _, _ = type_mask(digits, "medium", 360)
        zoom = 1 + .90*(1-ease(p/.82))
        alpha = min(1., .53+1.7*p)
        m = mask.resize((round(mask.width*zoom),round(mask.height*zoom)),Image.Resampling.BILINEAR)
        if alpha < 1:
            m = m.point(lambda v: round(v*alpha))
        x, y = (W-m.width)//2, round(487-m.height*.53)
        im.paste(WHITE,(x,y,x+m.width,y+m.height),m)
        title(im,"video karesi",W/2,721,70,time=p+.02,weight="light",centered=True)

    def text(self, im, t):
        x = 112
        if t < 6:
            title(im, "Bir video", x, 457, 144, time=t + .58)
            title(im, "ne taşıyabilir?", x, 605, 144, time=t + .46, weight="light")
        elif t < 10:
            p = t - 6
            eyebrow(im, "atlas.png", x+4, 649, ease((p+.11)/.42))
            title(im, "Bir Ay atlasının", x, 788, 128, time=p + .13)
            title(im, "tamamını.", x, 925, 139, time=p - .02, weight="light")
        elif t < 14:
            p = t - 10
            count = self.info["source_bytes"]
            shown = round(count*(.18+.82*ease(p/.78)))
            title(im, f"{shown:,}".replace(",", "."), x - 8, 544, 201, time=p+.18)
            title(im, "bayt, piksellere dönüşüyor.", x+3, 649, 56,
                  time=p-.02, weight="light")
        elif t < 18:
            p = t - 14
            self.count_title(im,p)
        elif t < 22:
            p = t - 18
            title(im, "Atlas geri geldi.", x, 716, 116, time=p+.1)
            q = ease((p - .36) / .52)
            if q:
                pos = (x+4, round(762+12*(1-q)))
                im.paste(self.tile, pos, Image.new("L", self.tile.size, round(255*q)))
                eyebrow(im, "YEREL KURTARMA", x+172, 830, q)
                title(im, "SHA-256 eşleşti.", x+172, 891, 43, opacity=q, weight="book")
        elif t < 28:
            p = t - 22
            eyebrow(im, "32 MiB   /   AYRI BİR DOSYAYLA TEST", x+4, 300, ease((p+.1)/.5))
            title(im, "YouTube", x, 472, 139, time=p+.10)
            title(im, "dört videoyu da", x, 591, 104, time=p-.04, weight="light")
            title(im, "yeniden kodladı.", x, 711, 104, time=p-.17, weight="light")
        elif t < 30:
            p = t-28
            title(im, "Dosya geri gelir mi?", W/2, 573, 105, time=p+.06, centered=True)
        elif t < 33:
            p = t-30
            eyebrow(im, "YOUTUBE TESTİ", x+4, 298, ease((p+.10)/.35))
            travel = 425*(1-ease(p/.70))
            title(im, "4/4", x-12+travel, 598, 309, time=p+.29)
            title(im, "Dört parça da geri döndü.", x+2, 711, 58, time=p+.04, weight="light")
        elif t < 36:
            p = t-33
            title(im, "Tek bayt", x-4, 451, 142, time=p+.20)
            title(im, "fark yok.", x-3, 611, 158, time=p+.04, weight="light")
            eyebrow(im, "32 MiB   /   SHA-256 EŞLEŞTİ", x+4, 722, ease((p-.13)/.44))
        else:
            p = t-36
            mark_opacity = ease((p+.08)/.50)
            im.paste(self.mark,((W-self.mark.width)//2,189),
                     Image.new("L",self.mark.size,round(mark_opacity*255)))
            title(im, "Reliquary", W/2, 501, 198, time=p+.22, centered=True)
            title(im, "Dosyaları video karelerinde sakla.", W/2, 622, 56,
                  time=p, weight="light", centered=True)
            title(im, "github.com/burhanbty/Reliquary", W/2, 996, 34, time=p-.27,
                  weight="mono", color=SILVER, centered=True)

    def frame_at(self, t):
        if not 0 <= t < SECONDS:
            raise ValueError(t)
        im = self.glass(t) if (22 <= t < 30 or t >= 36) else self.matter(t)
        if t < 28 or 30 <= t < 36:
            im.paste((4, 7, 15), (0, 0, W, H), self.scrim)
        if 30 <= t < 30.8:
            self.impact(im,t-30)
        self.text(im, t)
        return im


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=ROOT / "media/Reliquary-Duyuru-TR.mp4")
    parser.add_argument("--still", type=float, help="Write one frame at the given time (seconds)")
    args = parser.parse_args()
    cv2.setNumThreads(2)
    film = LaunchFilm()
    if args.still is None:
        render(film, args.output, seconds=SECONDS, soundtrack=mix)
    else:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        film.frame_at(args.still).save(args.output)
