"""Render the 32-second Turkish Reliquary film. See README.md for commands."""

import argparse
from functools import lru_cache
import hashlib
import json
import math
import os
from pathlib import Path
import subprocess
import tempfile

import cv2
import numpy as np
from PIL import Image, ImageDraw, ImageFont

from score import render_score


HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
W, H, FPS, SECONDS = 1920, 1080, 30, 32
INK = (23, 24, 22)
CREAM = (245, 237, 215)
GOLD = (235, 173, 96)
RUST = (128, 66, 30)
MUTED = (185, 178, 160)
FONT_DIR = Path(os.environ.get("WINDIR", "C:/Windows")) / "Fonts"
FAMILIES = {
    "roman": ("BASKVILL.TTF", "DejaVuSerif.ttf"),
    "italic": ("georgiai.ttf", "DejaVuSerif-Italic.ttf"),
    "sans": ("segoeui.ttf", "DejaVuSans.ttf"),
    "mono": ("consola.ttf", "DejaVuSansMono.ttf"),
}


@lru_cache(None)
def font(face, size):
    preferred, fallback = FAMILIES[face]
    try:
        return ImageFont.truetype(str(FONT_DIR / preferred), size)
    except OSError:
        return ImageFont.truetype(fallback, size)


def ease(value):
    value = min(1., max(0., value))
    return value * value * (3. - 2. * value)


def label(im, x, y, value, color, size=24, face="mono"):
    ImageDraw.Draw(im).text((round(x), round(y)), value, font=font(face, size), fill=color, anchor="ls")


def line(im, points, color, width=1):
    ImageDraw.Draw(im).line(points, fill=color, width=width)


def reveal(im, x, baseline, value, face, size, color, t, delay=0):
    p = ease((t-delay)/.57)
    if p <= 0:
        return
    if p >= 1:
        label(im, x, baseline, value, color, size, face)
        return
    f = font(face, size)
    left, top, right, bottom = f.getbbox(value, anchor="ls")
    layer = Image.new("RGBA", (right-left+8, bottom-top+8))
    ImageDraw.Draw(layer).text((4-left, 4-top+(1-p)*(bottom-top+12)), value,
                               font=f, fill=color, anchor="ls")
    im.paste(layer, (round(x+left-4), round(baseline+top-4)), layer)


def stock(paper):
    rng = np.random.default_rng(442 if paper else 390)
    y, x = np.mgrid[:H, :W].astype(np.float32)
    r = ((x-W*.67)/W)**2 + ((y-H*.42)/H)**2
    s = rng.normal(0, .95 if paper else .85, (H, W)).astype(np.float32)
    if paper:
        tone = (1 - 2.7*r)*6 + s
        colors = [226, 217, 193]
    else:
        tone = np.exp(-r*8)*9 + s
        colors = [12, 14, 14]
    return Image.fromarray(np.uint8(np.clip(np.stack([tone+c for c in colors], axis=-1), 0, 255)))


def top(im, name, light=False, on_film=False):
    color = (77, 72, 57) if light else (198, 190, 167)
    rule = (154, 146, 124) if light else (66, 63, 53)
    label(im, 100, 85, "RELIQUARY", color, 25)
    width = font("mono", 24).getlength(name)
    if on_film:
        label(im, 267, 85, "/   " + name, color)
    else:
        label(im, W-100-width, 85, name, color)
    line(im, (100, 108, 1820, 108), rule)


def ticks(im, x, y, length, color):
    d = ImageDraw.Draw(im)
    d.line((x, y, x+length, y), fill=color)
    for i in range(0, length+1, 12):
        h = 14 if i % 60 == 0 else 6
        d.line((x+i, y, x+i, y+h), fill=color)


def warp(im, texture, quad):
    """Project a texture into its quad, limiting the warp to the visible region."""
    q = np.asarray(quad, np.float32)
    x0, y0 = np.maximum(0, np.floor(q.min(axis=0)).astype(int)-2)
    x1, y1 = np.minimum([W, H], np.ceil(q.max(axis=0)).astype(int)+3)
    if x1 <= x0 or y1 <= y0:
        return
    h, w = texture.shape[:2]
    src = np.float32([[0, 0], [w-1, 0], [w-1, h-1], [0, h-1]])
    local = q - [x0, y0]
    transform = cv2.getPerspectiveTransform(src, local.astype(np.float32))
    warped = cv2.warpPerspective(texture, transform, (x1-x0, y1-y0), borderMode=cv2.BORDER_REPLICATE)
    mask = np.zeros((y1-y0, x1-x0), np.uint8)
    cv2.fillConvexPoly(mask, np.rint(local*16).astype(np.int32), 255, cv2.LINE_AA, shift=4)
    im.paste(Image.fromarray(warped), (x0, y0), Image.fromarray(mask))


def plate(cx, cy, w, h, pitch, yaw, roll):
    X = np.array([-w/2, w/2, w/2, -w/2])
    Y = np.array([-h/2, -h/2, h/2, h/2])
    a,b,c = np.radians([pitch, yaw, roll])
    xx = X*np.cos(b) + Y*np.sin(a)*np.sin(b)
    yy = Y*np.cos(a)
    z = -X*np.sin(b) + Y*np.sin(a)*np.cos(b)
    scale = 1930/(1930-z)
    return np.column_stack((cx+scale*(xx*np.cos(c)-yy*np.sin(c)),
                            cy+scale*(xx*np.sin(c)+yy*np.cos(c))))


def proofsha(value):
    return value[:12].upper() + " … " + value[-8:].upper()


class Film:
    def __init__(self):
        self.info = json.loads((HERE/"demo/evidence.json").read_text())
        data = (HERE/"demo/atlas.png").read_bytes()
        if not (self.info["bytes_equal"] and len(data) == self.info["source_bytes"] and
                hashlib.sha256(data).hexdigest() == self.info["source_sha256"] == self.info["recovered_sha256"]):
            raise ValueError("The atlas and recorded roundtrip do not match")
        self.atlas = Image.open(HERE/"demo/atlas.png").convert("RGB")
        self.frame = Image.open(HERE/"demo/frame.png").convert("RGB")
        self.bw = np.asarray(self.frame.convert("L"))
        self.card = np.asarray(self.atlas)
        self.paper, self.dark = stock(True), stock(False)
        self.paper_orbit = self.paper.copy()
        orbit = ImageDraw.Draw(self.paper_orbit)
        for r in (365, 488, 505, 682):
            orbit.ellipse((1394-r, 542-r, 1394+r, 542+r), outline=(194, 183, 156), width=1)
        for k in range(144):
            a = math.tau*k/144
            length = 14 if k%6 == 0 else 4
            orbit.line([(1394+math.cos(a)*r, 542+math.sin(a)*r) for r in (488,488+length)],
                       fill=(168,154,125), width=1)
        self.plates = [self.make_plate(i) for i in range(3)]
        self.macro = self.make_microscope()
        self.capture = self.atlas.resize((630,746), Image.Resampling.LANCZOS)
        self.returned = [self.make_returned(i) for i in range(1,5)]
        self.logo = Image.open(ROOT/"assets/windows/reliquary-source.png").convert("RGB")
        self.logo.thumbnail((120,120), Image.Resampling.LANCZOS)
        from film import make_film
        self.ribbon = make_film(self.frame)

    def make_plate(self, i):
        tex = Image.new("RGB", (880, 544), (45+i*2, 43+i*2, 36+i*2))
        region = self.frame.resize((824, 462), Image.Resampling.LANCZOS)
        if i == 2:
            region = self.frame.crop((526, 204, 526+496, 204+278)).resize((824,462), Image.Resampling.NEAREST)
        gray = np.asarray(region.convert("L")).astype(np.float32)/255
        tinted = gray[:,:,None]*np.array([170,137,91])+[33,31,25]
        tex.paste(Image.fromarray(tinted.astype(np.uint8)), (28,43))
        d = ImageDraw.Draw(tex)
        d.rectangle((1,1,878,542), outline=(204,176,119), width=2)
        label(tex,28,29, "R E L I Q U A R Y", (224,204,162),16)
        label(tex,28,530,"FFV1    /    ATLAS.PNG", (219,201,171),15)
        return np.asarray(tex)

    def make_returned(self,i):
        img = Image.open(HERE/f"demo/returned-{i}.png").convert("L")
        block = Image.new("RGB",(340,239),INK)
        block.paste(img.convert("RGB"),(10,10))
        label(block,14,221,f"P0{i}",CREAM,21)
        label(block,225,221,"1080p",GOLD,20)
        return np.asarray(block)

    def make_microscope(self):
        # Preserve the shape of the real signal. Subdivide each source pixel
        # with a fine sampling grid and mark the four-pixel block boundaries.
        patch = self.bw[400:456, 784:884]
        zoom = 16
        mono = np.repeat(np.repeat(patch,zoom,axis=0),zoom,axis=1).astype(np.float32)/255
        palette = np.array([181,153,105],np.float32)
        color = np.uint8([31,32,29] + mono[:,:,None]*palette)
        color[::zoom] = color[::zoom]*.65
        color[:,::zoom] = color[:,::zoom]*.65
        for x in range(0,color.shape[1],4*zoom):
            cv2.line(color,(x,0),(x,color.shape[0]),(97,84,62),2)
        for y in range(0,color.shape[0],4*zoom):
            cv2.line(color,(0,y),(color.shape[1],y),(97,84,62),2)
        return color

    def opening(self,t):
        im = self.ribbon(t,False)
        top(im, "DENEYSEL ARŞİVLEME", on_film=True)
        label(im,103,306,"ATLAS.PNG",GOLD,25)
        label(im,94,478,"Bir dosya",CREAM,153,"roman")
        label(im,93,628,"film olsaydı?",CREAM,118,"italic")
        ticks(im,103,871,300,(153,117,77))
        label(im,103,937,"PNG    →    VİDEO    →    PNG",MUTED,25)
        return im

    def source(self,t):
        im = self.paper_orbit.copy()
        top(im,"KAYNAK DOSYA",True)
        dolly = (1-ease(t/1.1))**2
        q = plate(1362 - 210*dolly,543+120*dolly, 608+18*t+945*dolly,720+21*t+1119*dolly,
                  6-1.3*t,-16+2*t,-8+1.08*t)
        # A soft offset shadow gives the illustrated sheet physical scale.
        mask = np.zeros((H//4,W//4), np.uint8)
        cv2.fillConvexPoly(mask, np.rint((q+[15,28])/4).astype(np.int32),135)
        shadow = Image.fromarray(cv2.GaussianBlur(mask,(0,0),5)).resize((W,H),Image.Resampling.BILINEAR)
        im.paste((44,35,25), (0,0,W,H), shadow)
        warp(im,self.card,q)
        reveal(im,102,299,"KODLANACAK GÖRSEL","mono",26,RUST,t,.27)
        reveal(im,92,479,"Bir Ay","roman",171,INK,t,.25)
        reveal(im,93,641,"atlası.","italic",156,INK,t,.36)
        length = 582*ease((t-.4)/.7)
        if length:
            line(im,(104,742,104+length,742),(156,145,122))
        reveal(im,104,802,self.info["source_name"],"sans",42,INK,t,.42)
        dimensions = " × ".join(map(str, self.atlas.size))
        bytecount = f'{self.info["source_bytes"]:,}'.replace(",",".")
        reveal(im,104,854,f"{dimensions} px    /    {bytecount} bayt","mono",25,(95,83,66),t,.53)
        return im

    def encode(self,t):
        if t >= 3.55:
            return self.microscope(t-3.55)
        im = self.dark.copy()
        top(im,"VİDEOYA KODLAMA")
        stage = ease(t/.95)
        for i,texture in enumerate(self.plates):
            depth = i-1
            q = plate(1375-depth*(59+52*stage)+19*math.sin(.7*t),
                      538+depth*(28+30*stage)+12*math.cos(.8*t),
                      864, 537, -14+2*t,-27+2*t,-10+.8*t)
            warp(im,texture,q)
        label(im,103,288,"HIGH CAPACITY   /   FFV1",GOLD,24)
        reveal(im,94,462,"Pikseller","roman",148,CREAM,t+.2)
        reveal(im,96,613,"veri taşır.","italic",125,CREAM,t,.07)
        label(im,105,731,"Bir dosyanın baytları",CREAM,39,"sans")
        label(im,105,782,"görüntüye dönüşür.",CREAM,39,"sans")
        # A magnifying loupe samples an actual region of the encoded frame.
        p = ease((t-1.55)/.8)
        if p:
            n = int(83*p)
            cx,cy = 1544,718
            x = 708+round(12*math.sin(t))
            crop = self.frame.crop((x,256,x+32,288)).resize((2*n,2*n),Image.Resampling.NEAREST) if n else None
            if crop:
                mask = Image.new("L",crop.size)
                ImageDraw.Draw(mask).ellipse((0,0,2*n-1,2*n-1),fill=255)
                im.paste(crop,(cx-n,cy-n),mask)
                ImageDraw.Draw(im).ellipse((cx-n-4,cy-n-4,cx+n+4,cy+n+4),outline=GOLD,width=4)
                line(im,(cx+n*.72,cy+n*.72,cx+n+38,cy+n+28,cx+n+94,cy+n+28),GOLD,2)
        ticks(im,104,873,324,(132,112,82))
        label(im,104,936,f'{self.info["video_frames"]} KARE   /   1920 × 1080',MUTED)
        return im

    def microscope(self,t):
        im = self.dark.copy()
        # The loupe becomes a moving full-height detail shot on the next beat.
        z = 1 + .19*ease(t/3.44)
        q = plate(1570-31*t,524+8*t,1580*z,1074*z,11+.75*t,-18+2*t,-13+.6*t)
        warp(im,self.macro,q)
        # Leave a solid caption rail like the opaque edge of a physical negative.
        rail = 640
        im.paste(self.dark.crop((0,0,rail,H)),(0,0))
        line(im,(rail,0,rail,H),GOLD,3)
        label(im,95,87,"RELIQUARY",MUTED,25)
        label(im,95,307,"BÜYÜTÜLMÜŞ KARE",GOLD,25)
        side = self.info["block_side"]
        reveal(im,77,555,f"{side}×{side}","roman",197,CREAM,t+.4)
        label(im,96,660,f'PİKSEL  /  {self.info["bits_per_block"]} BİT',CREAM,37,"mono")
        ticks(im,97,875,300,(142,118,84))
        label(im,96,937,"GERÇEK VERİ DOKUSU",MUTED,22)
        # Centre the reticle on a physical block, including the perspective warp.
        src=np.float32([[0,0],[1599,0],[1599,895],[0,895]])
        transform=cv2.getPerspectiveTransform(src,q.astype(np.float32))
        block=np.float32([[[704,384],[768,384],[768,448],[704,448]]])
        corners=cv2.perspectiveTransform(block,transform)[0]
        points=[(round(a),round(b)) for a,b in corners]
        line(im,points+[points[0]],(255,213,129),6)
        return im

    def recover(self,t):
        im = self.dark.copy()
        top(im,"VİDEODAN KURTARMA")
        x,y=163,163
        w,h=self.capture.size
        raw = self.frame.crop((450+round(14*math.sin(t)),100,1300,1080)).resize((w,h),Image.Resampling.NEAREST)
        im.paste(raw,(x,y))
        progress = ease((t-.15)/2.38)
        edge = round(h*progress)
        if edge:
            im.paste(self.capture.crop((0,0,w,edge)),(x,y))
        if 0 < edge < h:
            d = ImageDraw.Draw(im)
            d.rectangle((x-10,y+edge-3,x+w+10,y+edge+2),fill=(253,196,111))
        for xx,dx in [(x-13,1),(x+w+13,-1)]:
            for yy,dy in [(y-12,1),(y+h+12,-1)]:
                line(im,(xx+dx*28,yy,xx,yy,xx,yy+dy*28),GOLD,2)
        label(im,x,979,"ATLAS.PNG    /    YEREL KURTARMA",MUTED,22)
        label(im,944,299,"KURTARILAN DOSYA",GOLD,25)
        reveal(im,937,439,"Videoyu oku.","roman",117,CREAM,t+.1)
        reveal(im,938,570,"Atlası geri al.","italic",101,CREAM,t,.13)
        line(im,(946,678,1722,678),(91,82,66))
        if progress >= 1:
            reveal(im,946,760,"Bayt bayt aynı.","sans",49,CREAM,t-2.48)
            label(im,947,835,"SHA-256  /  " + proofsha(self.info["source_sha256"]),GOLD,24)
        else:
            label(im,946,760,f"Okunuyor   %{int(progress*100):02d}",MUTED,39,"sans")
        return im

    def youtube(self,t):
        im = self.paper.copy()
        top(im,"PLATFORM TESTİ",True)
        label(im,105,287,"YOUTUBE GİDİŞ-DÖNÜŞ TESTİ",RUST,25)
        reveal(im,88,577,"4/4","roman",305,INK,t+.18)
        reveal(im,101,690,"parça geri döndü.","italic",74,INK,t,.05)
        line(im,(105,760,829,760),(151,139,117))
        label(im,106,830,"32 MiB dosya kurtarıldı.",INK,41,"sans")
        label(im,106,887,"SHA-256 eşleşti.",RUST,37,"sans")
        for i,tex in enumerate(self.returned):
            col,row=i%2,i//2
            p=ease((t-i*.12)/.74)
            q=plate(1195+col*378 + (1-p)*94,402+row*281-(1-p)*54,
                    345,242,4*(1-p),-17*(1-p),(-7+col*2)*(1-p))
            warp(im,tex,q)
            confirm=ease((t-.42-i*.36)/.25)
            if confirm:
                px,py=q[3]*.54+q[2]*.46
                pts=[(px-7,py-19),(px-2,py-14),(px+10,py-26)]
                line(im,pts[:2],GOLD,3)
                line(im,[pts[1],(px-2+12*confirm,py-14-12*confirm)],GOLD,3)
        label(im,1025,889,"GERİ İNDİRİLEN DÖRT VİDEODAN KESİTLER",(84,76,61),22)
        return im

    def end(self,t):
        im = self.ribbon(t,True)
        top(im,"AÇIK KAYNAK",on_film=True)
        im.paste(self.logo,(101,221))
        reveal(im,88,538,"Reliquary","roman",175,CREAM,t+.16)
        reveal(im,101,644,"Dosyadan filme.","sans",52,CREAM,t,.10)
        reveal(im,101,714,"Filmden dosyaya.","sans",52,CREAM,t,.19)
        line(im,(104,842,782,842),(122,101,68))
        label(im,104,906,"github.com/burhanbty/Reliquary",GOLD,31)
        return im

    def frame_at(self,t):
        for cut, old, new, previous in [(11,self.source,self.encode,5),(24,self.recover,self.youtube,18)]:
            if cut-.20 <= t < cut+.20:
                # The projector pulls the outgoing frame through its gate.
                p=ease((t-cut+.20)/.40)
                offset=round((H+20)*p)
                im=Image.new("RGB",(W,H),INK)
                im.paste(old(t-previous),(0,-offset))
                im.paste(new(max(0,t-cut)),(0,H+20-offset))
                if .05<p<.95:
                    speed=int(5*math.sin(math.pi*p))*2+1
                    im=Image.fromarray(cv2.blur(np.asarray(im),(1,speed)))
                return im
        for start, end, draw in [(0,5,self.opening),(5,11,self.source),(11,18,self.encode),
                                 (18,24,self.recover),(24,28,self.youtube),(28,32,self.end)]:
            if start <= t < end:
                return draw(t-start)
        raise ValueError(t)


def render(film, path, seconds=SECONDS, soundtrack=render_score):
    path.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="reliquary-film-",dir=path.parent) as tmp:
        wav=Path(tmp)/"score.wav"
        video=Path(tmp)/"master.mp4"
        soundtrack(wav)
        args=["ffmpeg","-hide_banner","-loglevel","error","-y","-f","rawvideo","-pix_fmt","rgb24",
              "-s",f"{W}x{H}","-r",str(FPS),"-i","pipe:0","-i",str(wav),"-vf",
              "scale=out_color_matrix=bt709:out_range=tv,format=yuv420p","-c:v","libx264",
              "-preset","fast","-crf","18","-threads","8","-colorspace","bt709","-color_primaries","bt709",
              "-color_trc","bt709","-c:a","aac","-b:a","256k","-movflags","+faststart",str(video)]
        with subprocess.Popen(args,stdin=subprocess.PIPE) as proc:
            try:
                for i in range(FPS*seconds):
                    proc.stdin.write(film.frame_at(i/FPS).tobytes())
                    if i%(FPS*4)==0:
                        print(f"{i//FPS:02d}s / {seconds}s",flush=True)
            finally:
                proc.stdin.close()
            if proc.wait():
                raise RuntimeError("FFmpeg did not finish the film")
        video.replace(path)


if __name__ == "__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output",type=Path,default=ROOT/"media/Reliquary-Fragman-TR.mp4")
    parser.add_argument("--still",type=float,help="Render one frame at this time to --output (PNG)")
    args=parser.parse_args()
    cv2.setNumThreads(2)
    film=Film()
    if args.still is None:
        render(film,args.output)
    else:
        args.output.parent.mkdir(parents=True,exist_ok=True)
        film.frame_at(args.still).save(args.output)
