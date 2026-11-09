# Reliquary tanıtım filmleri

## 40 saniyelik lansman filmi

[Türkçe lansman filmini izle](../../media/Reliquary-Duyuru-TR.mp4). Kamera, Ay atlasının yüzeyinden kodlanmış video karesinin içindeki bloklara dalar. Sahnenin 16.800 parçacığı GPU üzerinde çizilir. YouTube deneyinde görünen dört yüzey, platformdan geri indirilen dört ayrı videonun gerçek karelerinden örneklenir.

Filmdeki 120 BPM elektronik beste, stereo testere dalgaları, arpej, synth brass, sub-bas ve elektronik davullarla koddan sentezlenir. Yedi Türkçe replik için yerel EMA Lightning ses modeli kullanıldı. [Enstrümantal müzik](../../media/Reliquary-Lansman-Muzigi.wav) · [Seslendirme kaynağı ve kayıtlar](voice/README.md)

OpenGL 3.3 destekli bir grafik sürücüsü, Python ve PATH üzerinde FFmpeg gerekir. Proje kökünden çalıştırın.

```powershell
python -m pip install numpy scipy pillow opencv-python moderngl
python tools/trailer/launch.py
```

`launch.py --still 20 --output kare.png` seçeneği tek bir kare üretir. Varsayılan film 1920 × 1080, 30 fps H.264 video ve 48 kHz stereo AAC ses içerir. Ekrandaki iki deneyin kaynakları aşağıda açıklanmıştır.

## 32 saniyelik ilk fragman

[32 saniyelik Türkçe fragman](../../media/Reliquary-Fragman-TR.mp4). Görüntü, tipografi, Ay atlası illüstrasyonu ve stereo müzik kodla üretilir. Film şeridinin dokusu ve büyüteçteki bloklar, Reliquary ile kodlanmış bir video karesinden gelir.

## Üretim

Python 3.10+, NumPy, Pillow, OpenCV ve PATH üzerinde FFmpeg gerekir. Yayındaki tipografi için Windows'un Baskerville Old Face, Georgia Italic, Segoe UI ve Consolas yazı tipleri kullanıldı. Diğer sistemlerde bunların yerine DejaVu ailesi seçilir.

```powershell
python -m pip install numpy pillow opencv-python
python tools/trailer/trailer.py
```

Varsayılan çıktı `media/Reliquary-Fragman-TR.mp4` dosyasıdır. Bir kareyi tek başına incelemek için süreyi saniye cinsinden verin.

```powershell
python tools/trailer/trailer.py --still 16 --output kare.png
```

## Görüntülerin kaynağı

- **Ay atlası** fragman için üretilmiş bir illüstrasyondur. [Demo betiği](demo/make_demo.py) bunu yerel CLI ile High Capacity profilinde videoya kodlar, geri çözer ve tüm baytları karşılaştırır. Ölçüler ve SHA-256 değerleri [kanıt dosyasında](demo/evidence.json) bulunur. Demoyu tekrarlamak için `python tools/trailer/demo/make_demo.py --cli <media_storage.exe>` komutunu kullanın. FFprobe da PATH üzerinde olmalıdır.
- **YouTube sahnesi** [projenin ayrı 32 MiB platform testini](../../docs/TECHNICAL_EN.md#real-youtube-validation) gösterir. Dört küçük görüntü, geri indirilen ilgili videoların 1. saniyesinde (480, 240) konumundan alınmış 320 × 180 piksellik gri tonlu kesitlerdir. Bu testin kaynak ve geri alınan dosyalarının ortak SHA-256 özeti `C3EEFBBCB32EE6D0A93DCB13098385985783400C2B64C6E6923523A1FE1F8277` değeridir.
- **Ses** [score.py](score.py) ile 48 kHz stereo sentezlenir. Filmdeki deklanşör, ritim, mekanik geçişler ve son dört nota aynı partisyona aittir.
