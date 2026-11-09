"""Rebuild the trailer's original illustration and verified local video roundtrip.

Run with Python, Pillow, NumPy, FFmpeg, FFprobe, and a built Reliquary CLI.
Example: python make_demo.py --cli C:/path/to/media_storage.exe
"""

import argparse
import hashlib
import json
import math
import os
import subprocess
import tempfile
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont


DEST = Path(__file__).resolve().parent


def typeface(size, serif=False):
    fonts = Path(os.environ.get("WINDIR", "C:/Windows")) / "Fonts"
    for name in ([str(fonts / "cambria.ttc"), "DejaVuSerif.ttf"] if serif else
                 [str(fonts / "consola.ttf"), "DejaVuSansMono.ttf"]):
        try:
            return ImageFont.truetype(name, size)
        except OSError:
            continue
    return ImageFont.load_default(size=size)


def make_plate(path):
    rng = np.random.default_rng(19970226)
    w, h, radius = 760, 900, 255
    cx, cy = 380, 394
    image = Image.new("RGB", (w, h), (18, 18, 18))
    draw = ImageDraw.Draw(image)
    for radius_mark in (288, 296, 317):
        draw.ellipse((cx-radius_mark, cy-radius_mark, cx+radius_mark, cy+radius_mark),
                     outline=(76, 57, 42) if radius_mark == 296 else (44, 38, 33))
    for i in range(180):
        angle = math.radians(i * 2)
        length = 10 if i % 15 == 0 else 5 if i % 5 == 0 else 2
        u, v = math.sin(angle), -math.cos(angle)
        draw.line((cx + 298*u, cy + 298*v, cx + (298+length)*u, cy + (298+length)*v),
                  fill=(147, 111, 77) if i % 5 == 0 else (70, 57, 47))
    for x, y in [(63, cy), (697, cy), (cx, 77), (cx, 711)]:
        draw.line((x-7, y, x+7, y), fill=(174, 137, 94))
        draw.line((x, y-7, x, y+7), fill=(174, 137, 94))

    side = radius * 2 + 1
    y, x = np.mgrid[-radius:radius+1, -radius:radius+1].astype(float) / radius
    z = np.sqrt(np.maximum(0, 1 - x*x - y*y))

    def field(count):
        tile = Image.fromarray(rng.normal(0, 1, (count, count)).astype("float32"))
        return np.asarray(tile.resize((side, side), Image.Resampling.BICUBIC))

    # Several terrain scales give the copper engraving fine grain and dark maria.
    land = .66*field(8) + .34*field(21)
    rough = .005*field(34) + .0018*field(86) + .00065*field(190)
    maria = np.clip((-land - .18)*1.2, 0, 1)
    for count, r_min, r_max in [(16, 25, 48), (68, 9, 24), (1050, 1.2, 8)]:
        for _ in range(count):
            a, b = rng.uniform(0, side, size=2)
            r = rng.uniform(r_min, r_max)
            # Crater rims flatten along the radial direction toward the lunar limb.
            nx, ny = (a-radius)/radius, (b-radius)/radius
            distortion = max(.23, math.sqrt(max(0, 1-nx*nx-ny*ny)))
            theta = math.atan2(ny, nx)
            px, py = int(a), int(b)
            extent = math.ceil(r*1.5)
            region = np.s_[max(0, py-extent):min(side, py+extent+1),
                           max(0, px-extent):min(side, px+extent+1)]
            dx, dy = x[region]*radius + radius-a, y[region]*radius + radius-b
            radial = (dx*math.cos(theta)+dy*math.sin(theta)) / distortion
            tangent = dy*math.cos(theta)-dx*math.sin(theta)
            distance = np.hypot(radial, tangent) / r
            rim = .24*np.exp(-((distance-.87)/.13)**2)
            basin = -.46*np.maximum(1-distance**2, 0)**1.5
            rough[region] += r/radius * (rim+basin) * (.84 if r < 10 else .67)
    grad_y, grad_x = np.gradient(rough, 1/radius)
    normal = np.stack([x-grad_x*z, y-grad_y*z, z], axis=-1)
    normal /= np.maximum(.001, np.linalg.norm(normal, axis=-1, keepdims=True))
    light = np.maximum(0, normal @ np.array([-.8, -.38, .46]))
    luminance = (.12 + .92*light**.78) * (1-.36*maria)
    luminance += .014*field(216) + .012*rng.normal(0, 1, light.shape)
    luminance = np.clip(luminance, 0, 1.2)
    colors = np.stack([15+218*luminance, 13+155*luminance**1.13,
                       13+95*luminance**1.32], axis=-1)
    sphere = Image.fromarray(np.uint8(np.clip(colors, 0, 255)))
    coverage = np.uint8(np.clip((1-np.hypot(x,y))*radius+.5, 0, 1)*255)
    image.paste(sphere, (cx-radius, cy-radius), Image.fromarray(coverage))

    orange, pale = (224, 154, 94), (235, 219, 193)
    draw.line((37, 50, 723, 50), fill=(128, 95, 66))
    draw.text((38, 21), "SELENOGRAFİ", font=typeface(18), fill=pale)
    draw.text((722, 21), "YÜZEY ETÜDÜ   /   01", font=typeface(16), fill=orange, anchor="ra")
    draw.text((34, 732), "Ay atlası", font=typeface(90, True), fill=pale)
    draw.text((719, 806), "LEVHA  01", font=typeface(16), fill=orange, anchor="rs")
    draw.line((37, 842, 723, 842), fill=(128, 95, 66))
    draw.text((38, 854), "RÖLYEF  /  YÜZEY DOKUSU", font=typeface(15), fill=orange)
    image.quantize(colors=192, dither=Image.Dither.NONE).save(path, optimize=True)


def run_roundtrip(cli):
    with tempfile.TemporaryDirectory(prefix="reliquary-trailer-") as temp:
        work = Path(temp)
        source, recovered, video = work/"atlas.png", work/"recovered.png", work/"atlas.mkv"
        make_plate(source)
        subprocess.run([cli, "encode", source, video, "--reliability-profile",
                        "high-capacity", "--no-probe"], check=True)
        subprocess.run([cli, "decode", video, recovered], check=True)
        original, restored = source.read_bytes(), recovered.read_bytes()
        if original != restored:
            raise ValueError("Recovered PNG differs from source")
        stream = json.loads(subprocess.check_output([
            "ffprobe", "-v", "error", "-select_streams", "v:0", "-count_frames",
            "-show_entries", "stream=codec_name,width,height,nb_read_frames",
            "-of", "json", video]))["streams"][0]
        frame = work/"frame.png"
        subprocess.run(["ffmpeg", "-v", "error", "-i", video, "-frames:v", "1",
                        "-pix_fmt", "gray", frame], check=True)
        evidence = dict(source_name=source.name, source_bytes=len(original),
                        source_sha256=hashlib.sha256(original).hexdigest(),
                        recovered_sha256=hashlib.sha256(restored).hexdigest(),
                        bytes_equal=True, encoding_mode="high-capacity", repair_percent=5,
                        block_side=4, bits_per_block=1,
                        video_codec=stream["codec_name"], video_width=stream["width"],
                        video_height=stream["height"], video_frames=int(stream["nb_read_frames"]),
                        frame_index=0)
        (DEST/"atlas.png").write_bytes(original)
        (DEST/"frame.png").write_bytes(frame.read_bytes())
        (DEST/"evidence.json").write_text(json.dumps(evidence, indent=2)+"\n", encoding="utf-8")
        print(json.dumps(evidence, indent=2))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cli", type=Path, required=True)
    run_roundtrip(parser.parse_args().cli.resolve())
