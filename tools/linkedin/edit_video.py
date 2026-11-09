"""Reliquary kanıt videosu kurgusu.

Ham ekran kayıtlarını bir kurgu listesine (JSON) göre keser, hızlandırır,
altyazıyı videoya gömer, başa gürültü karesi açılışı ve sona bitiş kartı
ekler. Aynı zamanda LinkedIn'e yüklemek için bir SRT dosyası yazar.

Proje kökünden çalıştırın:
    python tools/linkedin/edit_video.py tools/linkedin/kurgu.ornek.json

Gereken: PATH üzerinde ffmpeg ve ffprobe, Python için Pillow.
"""

from __future__ import annotations

import argparse
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import make_visuals as mv  # noqa: E402

ROOT = mv.ROOT
FPS = 30
BG_HEX = "0x040608"
X264 = ["-c:v", "libx264", "-preset", "medium", "-crf", "18", "-pix_fmt", "yuv420p", "-r", str(FPS)]


def run(cmd: list[str]) -> None:
    result = subprocess.run(cmd, capture_output=True, text=True)
    if result.returncode != 0:
        sys.stderr.write(result.stderr[-3000:])
        raise SystemExit(f"ffmpeg başarısız: {' '.join(cmd[:6])} …")


def duration(path: Path) -> float:
    out = subprocess.run(
        ["ffprobe", "-v", "error", "-show_entries", "format=duration", "-of", "default=nw=1:nk=1", str(path)],
        capture_output=True, text=True, check=True,
    )
    return float(out.stdout.strip())


def srt_time(t: float) -> str:
    ms = int(round(t * 1000))
    h, ms = divmod(ms, 3_600_000)
    m, ms = divmod(ms, 60_000)
    s, ms = divmod(ms, 1000)
    return f"{h:02}:{m:02}:{s:02},{ms:03}"


def make_opening(lang: str, seconds: float, work: Path) -> Path:
    bg = work / "opening-bg.png"
    ov = work / "opening-overlay.png"
    mv.noise_frame((1920, 1080), scale=2, dim=0.75).convert("RGB").save(bg)
    mv.opening_overlay(lang).save(ov)
    frames = int(seconds * FPS)
    out = work / "00-opening.mp4"
    zoom = f"zoompan=z='1+0.18*on/{frames}':x='iw/2-(iw/zoom/2)':y='ih/2-(ih/zoom/2)':d=1:s=1920x1080:fps={FPS}"
    run([
        "ffmpeg", "-y", "-loop", "1", "-framerate", str(FPS), "-t", f"{seconds}", "-i", str(bg),
        "-loop", "1", "-framerate", str(FPS), "-t", f"{seconds}", "-i", str(ov),
        "-filter_complex",
        f"[0:v]scale=3840:2160:flags=neighbor,{zoom}[bg];"
        f"[1:v]format=rgba,fade=in:st=0.35:d=0.35:alpha=1[ov];"
        f"[bg][ov]overlay=0:0:shortest=1,format=yuv420p[v]",
        "-map", "[v]", "-frames:v", str(frames), *X264, str(out),
    ])
    return out


def make_segment(index: int, seg: dict, work: Path) -> tuple[Path, float]:
    src = (ROOT / seg["src"]).resolve() if not Path(seg["src"]).is_absolute() else Path(seg["src"])
    if not src.exists():
        raise SystemExit(f"Kaynak bulunamadı: {src}")
    start, end = float(seg.get("start", 0)), float(seg["end"])
    speed = float(seg.get("speed", 1.0))
    out = work / f"{index:02}-segment.mp4"
    base = (
        f"[0:v]setpts=(PTS-STARTPTS)/{speed},"
        f"scale=1920:1080:force_original_aspect_ratio=decrease,"
        f"pad=1920:1080:(ow-iw)/2:(oh-ih)/2:color={BG_HEX},fps={FPS},format=yuv420p"
    )
    cmd = ["ffmpeg", "-y", "-ss", f"{start}", "-t", f"{end - start}", "-i", str(src)]
    text = seg.get("caption", "").strip()
    if text:
        cap = work / f"{index:02}-caption.png"
        mv.caption(text).save(cap)
        cmd += ["-loop", "1", "-i", str(cap)]
        graph = f"{base}[b];[1:v]format=rgba[c];[b][c]overlay=0:0:shortest=1[v]"
    else:
        graph = f"{base}[v]"
    cmd += ["-filter_complex", graph, "-map", "[v]", "-an", *X264, str(out)]
    run(cmd)
    return out, duration(out)


def make_end(lang: str, seconds: float, work: Path) -> Path:
    png = work / "end.png"
    mv.end_card(lang).save(png)
    out = work / "99-end.mp4"
    run([
        "ffmpeg", "-y", "-loop", "1", "-framerate", str(FPS), "-t", f"{seconds}", "-i", str(png),
        "-vf", "fade=in:st=0:d=0.4,format=yuv420p", "-frames:v", str(int(seconds * FPS)), *X264, str(out),
    ])
    return out


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("edit_list", help="Kurgu listesi (JSON)")
    ap.add_argument("--keep-temp", action="store_true", help="Ara dosyaları silme")
    args = ap.parse_args()
    # Windows konsolu (cp1254) "→" gibi karakterleri yazamıyor
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")

    for tool in ("ffmpeg", "ffprobe"):
        if not shutil.which(tool):
            raise SystemExit(f"{tool} PATH üzerinde bulunamadı")

    plan = json.loads(Path(args.edit_list).read_text(encoding="utf-8"))
    lang = plan.get("lang", "tr")
    output = (ROOT / plan["output"]).resolve()
    output.parent.mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix="reliquary-edit-"))

    pieces: list[Path] = []
    cues: list[tuple[float, float, str]] = []
    t = 0.0

    opening = float(plan.get("opening_seconds", 3))
    if opening > 0:
        pieces.append(make_opening(lang, opening, work))
        cues.append((0.0, opening, " ".join(mv.COPY[lang]["thumb"])))
        t += opening

    for i, seg in enumerate(plan["segments"], start=1):
        path, dur = make_segment(i, seg, work)
        pieces.append(path)
        if seg.get("caption", "").strip():
            cues.append((t, t + dur, seg["caption"].strip()))
        t += dur
        print(f"  parça {i}: {dur:5.1f} sn  {seg.get('caption', '')}")

    end_seconds = float(plan.get("end_card_seconds", 4))
    if end_seconds > 0:
        pieces.append(make_end(lang, end_seconds, work))
        cues.append((t, t + end_seconds, "github.com/burhanbty/Reliquary"))
        t += end_seconds

    listing = work / "concat.txt"
    listing.write_text("".join(f"file '{p.as_posix()}'\n" for p in pieces), encoding="utf-8")
    silent = work / "joined.mp4"
    run(["ffmpeg", "-y", "-f", "concat", "-safe", "0", "-i", str(listing), "-c", "copy", str(silent)])

    music = plan.get("music")
    if music:
        music_path = (ROOT / music).resolve()
        vol = float(plan.get("music_volume", 0.35))
        fade_at = max(t - 2.0, 0)
        run([
            "ffmpeg", "-y", "-i", str(silent), "-i", str(music_path),
            "-filter_complex", f"[1:a]volume={vol},afade=t=in:d=0.5,afade=t=out:st={fade_at:.2f}:d=2[a]",
            "-map", "0:v", "-map", "[a]", "-c:v", "copy", "-c:a", "aac", "-b:a", "192k", "-shortest",
            "-movflags", "+faststart", str(output),
        ])
    else:
        run(["ffmpeg", "-y", "-i", str(silent), "-c", "copy", "-movflags", "+faststart", str(output)])

    srt = output.with_suffix(".srt")
    srt.write_text(
        "\n".join(f"{n}\n{srt_time(a)} --> {srt_time(b)}\n{text}\n" for n, (a, b, text) in enumerate(cues, start=1)),
        encoding="utf-8",
    )

    if args.keep_temp:
        print("Ara dosyalar:", work)
    else:
        shutil.rmtree(work, ignore_errors=True)
    print(f"Video: {output}  ({duration(output):.1f} sn)\nAltyazı: {srt}")


if __name__ == "__main__":
    main()
