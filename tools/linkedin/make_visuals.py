"""Reliquary lansman görselleri.

GitHub sosyal önizlemesini (1280x640), README görsellerini (TR/EN) ve
LinkedIn kapak görselini (1584x396) gerçek proje varlıklarından üretir.

Proje kökünden çalıştırın:
    python tools/linkedin/make_visuals.py
"""

from __future__ import annotations

import argparse
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parents[2]
ASSETS = ROOT / "tools" / "promo" / "public" / "assets"
FONTS = Path("C:/Windows/Fonts")

BG_TOP = (11, 17, 19)
BG_BOTTOM = (4, 6, 8)
TEAL = (86, 201, 207)
TEAL_SOFT = (86, 201, 207, 60)
AMBER = (245, 182, 42)
GREEN = (127, 216, 168)
TEXT = (236, 242, 243)
MUTED = (150, 172, 177)

COPY = {
    "tr": {
        "headline": ["Dosyaları video", "karelerine sakla."],
        "sub": "YouTube'a yükle, geri indir, birebir aynısını çıkar.",
        "stats": [("4/4", "YouTube'dan dönen parça"), ("SHA-256", "birebir eşleşme"), ("500+", "otomatik test")],
        "card_title": "YOUTUBE'DAN GERİ İNDİRİLEN GERÇEK KARE",
        "card_note": "4×4 piksellik her blok 1 bit taşıyor",
        "card_ok": "32 MiB · 4 parça · SHA-256 eşleşti",
        "badge": "Açık kaynak · v1.5.1",
        "banner_title": "Dosyaları video karelerine saklıyorum.",
        "banner_sub": "Reliquary · C++23 · Qt 6 · FFmpeg · açık kaynak",
        "thumb": ["Bu bir video değil.", "Bu bir dosya."],
        "end_title": "Dosyalarını video karelerine sakla.",
        "end_sub": "Açık kaynak · Windows · C++23 · Qt 6 · FFmpeg",
    },
    "en": {
        "headline": ["Store files inside", "video frames."],
        "sub": "Upload to YouTube, download, recover it bit-exact.",
        "stats": [("4/4", "parts back from YouTube"), ("SHA-256", "exact match"), ("500+", "automated tests")],
        "card_title": "REAL FRAME DOWNLOADED FROM YOUTUBE",
        "card_note": "every 4×4 pixel block carries 1 bit",
        "card_ok": "32 MiB · 4 parts · SHA-256 matched",
        "badge": "Open source · v1.5.1",
        "banner_title": "I store files inside video frames.",
        "banner_sub": "Reliquary · C++23 · Qt 6 · FFmpeg · open source",
        "thumb": ["This is not a video.", "It's a file."],
        "end_title": "Store your files inside video frames.",
        "end_sub": "Open source · Windows · C++23 · Qt 6 · FFmpeg",
    },
}


def font(name: str, size: int) -> ImageFont.FreeTypeFont:
    return ImageFont.truetype(str(FONTS / name), size)


def background(size: tuple[int, int]) -> Image.Image:
    w, h = size
    img = Image.new("RGB", size, BG_BOTTOM)
    px = ImageDraw.Draw(img)
    for y in range(h):
        t = y / max(h - 1, 1)
        c = tuple(int(BG_TOP[i] * (1 - t) + BG_BOTTOM[i] * t) for i in range(3))
        px.line([(0, y), (w, y)], fill=c)

    # Hafif sinyal ızgarası
    grid = Image.new("RGBA", size, (0, 0, 0, 0))
    g = ImageDraw.Draw(grid)
    for x in range(0, w, 32):
        g.line([(x, 0), (x, h)], fill=(86, 201, 207, 9))
    for y in range(0, h, 32):
        g.line([(0, y), (w, y)], fill=(86, 201, 207, 9))
    img = Image.alpha_composite(img.convert("RGBA"), grid)

    # Sağ tarafta yumuşak turkuaz parıltı
    glow = Image.new("RGBA", size, (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    gd.ellipse([int(w * 0.55), int(-h * 0.2), int(w * 1.15), int(h * 1.1)], fill=(86, 201, 207, 34))
    glow = glow.filter(ImageFilter.GaussianBlur(120))
    return Image.alpha_composite(img, glow)


def logo(size: int) -> Image.Image:
    src = Image.open(ASSETS / "reliquary-logo.png").convert("RGBA")
    src = src.resize((size, int(size * src.height / src.width)), Image.LANCZOS)
    # Gri zemini şeffaflaştır: logonun amber kısımlarında kırmızı kanal maviden
    # belirgin biçimde yüksek, zeminde ise ikisi neredeyse eşit.
    px = src.load()
    for y in range(src.height):
        for x in range(src.width):
            r, g, b, a = px[x, y]
            warmth = max(r - b - 6, 0) / 50
            px[x, y] = (r, g, b, int(a * min(warmth, 1.0)))
    return src


def spaced(draw: ImageDraw.ImageDraw, xy, text: str, fnt, fill, spacing: float) -> int:
    x, y = xy
    for ch in text:
        draw.text((x, y), ch, font=fnt, fill=fill)
        x += draw.textlength(ch, font=fnt) + spacing
    return int(x)


def check(draw: ImageDraw.ImageDraw, x: int, y: int, s: int, fill, width: int = 3) -> None:
    draw.line([(x, y + s * 0.55), (x + s * 0.38, y + s * 0.9), (x + s, y + s * 0.1)], fill=fill, width=width, joint="curve")


def frame_card(lang: str, w: int, h: int) -> Image.Image:
    c = COPY[lang]
    card = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(card)
    d.rounded_rectangle([0, 0, w - 1, h - 1], radius=20, fill=(14, 22, 25, 230), outline=(86, 201, 207, 110), width=2)

    pad = 18
    inner_w = w - 2 * pad
    scale = 2
    crop_w, crop_h = inner_w // scale, 140
    frame = Image.open(ASSETS / "returned-1.png").convert("L")
    frame = frame.crop((0, 0, crop_w, crop_h)).resize((crop_w * scale, crop_h * scale), Image.NEAREST)
    mask = Image.new("L", frame.size, 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, frame.width - 1, frame.height - 1], radius=12, fill=255)
    card.paste(frame.convert("RGBA"), (pad, pad + 34), mask)

    d.text((pad, pad + 4), c["card_title"], font=font("consolab.ttf", 15), fill=TEAL)
    ty = pad + 34 + frame.height + 16
    d.text((pad, ty), c["card_note"], font=font("segoeui.ttf", 19), fill=MUTED)
    check(d, pad, ty + 38, 18, GREEN)
    d.text((pad + 28, ty + 34), c["card_ok"], font=font("seguisb.ttf", 19), fill=GREEN)
    return card


def social(lang: str) -> Image.Image:
    c = COPY[lang]
    W, H = 1280, 640
    img = background((W, H))
    d = ImageDraw.Draw(img)

    lg = logo(84)
    img.alpha_composite(lg, (60, 46))
    spaced(d, (160, 66), "RELIQUARY", font("bahnschrift.ttf", 34), TEXT, 7)
    badge_f = font("seguisb.ttf", 15)
    bw = d.textlength(c["badge"], font=badge_f) + 28
    d.rounded_rectangle([162, 110, 162 + bw, 138], radius=14, outline=(245, 182, 42, 170), width=1)
    d.text((176, 112), c["badge"], font=badge_f, fill=AMBER)

    hf = font("segoeuib.ttf", 58)
    y = 178
    for line in c["headline"]:
        d.text((60, y), line, font=hf, fill=TEXT)
        y += 70
    d.text((62, y + 14), c["sub"], font=font("segoeui.ttf", 23), fill=MUTED)

    # İstatistik kutuları
    sx, sy = 60, 420
    for big, label in c["stats"]:
        bf, lf = font("segoeuib.ttf", 30), font("segoeui.ttf", 15)
        bw = max(d.textlength(big, font=bf), d.textlength(label, font=lf)) + 36
        d.rounded_rectangle([sx, sy, sx + bw, sy + 86], radius=14, fill=(16, 26, 29), outline=(86, 201, 207, 90), width=1)
        d.text((sx + 18, sy + 10), big, font=bf, fill=TEAL if big != "SHA-256" else GREEN)
        d.text((sx + 18, sy + 54), label, font=lf, fill=MUTED)
        sx += bw + 14

    card = frame_card(lang, 470, 430)
    img.alpha_composite(card, (W - 470 - 56, 96))

    mono = font("consola.ttf", 18)
    d.text((62, H - 52), "C++23 · Qt 6 · FFmpeg · libsodium", font=mono, fill=(120, 140, 145))
    url = "github.com/burhanbty/Reliquary"
    d.text((W - 56 - d.textlength(url, font=mono), H - 52), url, font=mono, fill=TEAL)
    return img.convert("RGB")


def banner(lang: str) -> Image.Image:
    c = COPY[lang]
    W, H = 1584, 396
    img = background((W, H))

    # Sağ yarıda gerçek kodlanmış kare dokusu, sola doğru sönümlenen
    frame = Image.open(ASSETS / "real-frame.png").convert("L")
    tex = frame.crop((0, 0, 400, 198)).resize((800, 396), Image.NEAREST).convert("RGBA")
    fade = Image.new("L", tex.size, 0)
    fd = ImageDraw.Draw(fade)
    for x in range(tex.width):
        fd.line([(x, 0), (x, tex.height)], fill=int(70 * (x / tex.width) ** 1.6))
    tex.putalpha(fade)
    img.alpha_composite(tex, (W - tex.width, 0))

    d = ImageDraw.Draw(img)
    # LinkedIn profil fotoğrafı sol altı kapattığı için içerik sağda
    x0 = 560
    lg = logo(70)
    img.alpha_composite(lg, (x0, 92))
    spaced(d, (x0 + 88, 112), "RELIQUARY", font("bahnschrift.ttf", 30), TEXT, 6)
    d.text((x0, 190), c["banner_title"], font=font("segoeuib.ttf", 46), fill=TEXT)
    d.text((x0 + 2, 258), c["banner_sub"], font=font("segoeui.ttf", 22), fill=MUTED)
    d.text((x0 + 2, 300), "github.com/burhanbty/Reliquary", font=font("consola.ttf", 20), fill=TEAL)
    return img.convert("RGB")


def noise_frame(size: tuple[int, int], scale: int = 3, dim: float = 0.45) -> Image.Image:
    """Gerçek High Capacity karesinden, blokları görünür olacak kadar büyütülmüş doku."""
    w, h = size
    frame = Image.open(ASSETS / "real-frame.png").convert("L")
    tex = frame.crop((0, 0, w // scale + 1, h // scale + 1)).resize(((w // scale + 1) * scale, (h // scale + 1) * scale), Image.NEAREST)
    tex = tex.crop((0, 0, w, h)).point(lambda v: int(v * dim))
    return tex.convert("RGBA")


def thumbnail(lang: str) -> Image.Image:
    """LinkedIn videosu için özel kapak görseli (1920x1080)."""
    c = COPY[lang]
    W, H = 1920, 1080
    img = noise_frame((W, H), scale=4, dim=0.55)
    shade = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    sd = ImageDraw.Draw(shade)
    for x in range(W):
        sd.line([(x, 0), (x, H)], fill=(4, 6, 8, int(235 - 120 * (x / W))))
    img = Image.alpha_composite(img, shade)
    d = ImageDraw.Draw(img)
    hf = font("segoeuib.ttf", 132)
    d.text((120, 330), c["thumb"][0], font=hf, fill=TEXT)
    d.text((120, 490), c["thumb"][1], font=hf, fill=TEAL)
    img.alpha_composite(logo(110), (120, 120))
    spaced(d, (250, 150), "RELIQUARY", font("bahnschrift.ttf", 44), TEXT, 9)
    check(d, 124, 820, 38, GREEN, width=6)
    d.text((182, 808), "SHA-256", font=font("segoeuib.ttf", 48), fill=GREEN)
    return img.convert("RGB")


def opening_overlay(lang: str) -> Image.Image:
    """Videonun ilk 3 saniyesinde gürültü karesinin üstüne binen yazı (şeffaf)."""
    c = COPY[lang]
    W, H = 1920, 1080
    img = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    hf = font("segoeuib.ttf", 120)
    lines = c["thumb"]
    widths = [d.textlength(t, font=hf) for t in lines]
    box_w = int(max(widths)) + 140
    x0, y0 = (W - box_w) // 2, 330
    d.rounded_rectangle([x0, y0, x0 + box_w, y0 + 380], radius=36, fill=(4, 6, 8, 215))
    d.text(((W - widths[0]) // 2, y0 + 50), lines[0], font=hf, fill=TEXT)
    d.text(((W - widths[1]) // 2, y0 + 200), lines[1], font=hf, fill=TEAL)
    return img


def caption(text: str) -> Image.Image:
    """Videoya gömülecek alt yazı katmanı (şeffaf, 1920x1080)."""
    W, H = 1920, 1080
    img = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    f = font("segoeuib.ttf", 58)
    tw = d.textlength(text, font=f)
    x0 = int((W - tw) / 2) - 44
    y0 = H - 210
    d.rounded_rectangle([x0, y0, int(x0 + tw + 88), y0 + 112], radius=26, fill=(4, 6, 8, 225), outline=(86, 201, 207, 150), width=3)
    d.text((x0 + 44, y0 + 18), text, font=f, fill=TEXT)
    return img


def end_card(lang: str) -> Image.Image:
    c = COPY[lang]
    W, H = 1920, 1080
    img = background((W, H))
    d = ImageDraw.Draw(img)
    lg = logo(210)
    img.alpha_composite(lg, ((W - lg.width) // 2, 170))
    title_f = font("bahnschrift.ttf", 76)
    word = "RELIQUARY"
    approx = sum(d.textlength(ch, font=title_f) + 16 for ch in word) - 16
    spaced(d, (int((W - approx) / 2), 430), word, title_f, TEXT, 16)
    tf = font("segoeuib.ttf", 60)
    d.text(((W - d.textlength(c["end_title"], font=tf)) / 2, 570), c["end_title"], font=tf, fill=TEXT)
    sf = font("segoeui.ttf", 36)
    d.text(((W - d.textlength(c["end_sub"], font=sf)) / 2, 670), c["end_sub"], font=sf, fill=MUTED)
    uf = font("consolab.ttf", 50)
    url = "github.com/burhanbty/Reliquary"
    uw = d.textlength(url, font=uf)
    d.rounded_rectangle([(W - uw) / 2 - 40, 790, (W + uw) / 2 + 40, 880], radius=45, outline=(86, 201, 207, 200), width=3)
    d.text(((W - uw) / 2, 806), url, font=uf, fill=TEAL)
    return img.convert("RGB")


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--readme-dir", default=str(ROOT / "assets" / "readme"))
    ap.add_argument("--linkedin-dir", default=str(ROOT / "media" / "linkedin"))
    args = ap.parse_args()

    readme_dir, linkedin_dir = Path(args.readme_dir), Path(args.linkedin_dir)
    readme_dir.mkdir(parents=True, exist_ok=True)
    linkedin_dir.mkdir(parents=True, exist_ok=True)

    for lang in ("tr", "en"):
        social(lang).save(readme_dir / f"reliquary-hero-{lang}.png", optimize=True)
    social("en").save(linkedin_dir / "github-social-preview-1280x640.png", optimize=True)
    banner("tr").save(linkedin_dir / "linkedin-banner-tr-1584x396.png", optimize=True)
    banner("en").save(linkedin_dir / "linkedin-banner-en-1584x396.png", optimize=True)
    thumbnail("tr").save(linkedin_dir / "video-kapak-tr-1920x1080.png", optimize=True)
    end_card("tr").save(linkedin_dir / "video-bitis-karti-tr-1920x1080.png", optimize=True)
    print("OK:", readme_dir, linkedin_dir)


if __name__ == "__main__":
    main()
