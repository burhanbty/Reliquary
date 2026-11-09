# Reliquary Tanıtım Fragmanı (Remotion 60 FPS Studio)

Bu dizin, **Reliquary** projesi için kodla üretilmiş 40 saniyelik, 1920×1080, 60 FPS tanıtım filmini (`media/Reliquary-Promo-TR.mp4`) ve özel prosedürel 48 kHz stereo müzik/efekt motorunu içerir.

## Bileşenler
- **Görsel Motor**: Remotion (React + TypeScript + HTML5 Canvas + CSS 3D Glassmorphism)
- **Ses & Müzik**: `audio/generate_score.py` ile 120 BPM tempoda sentezlenen 48 kHz stereo `public/assets/soundtrack.wav`
- **Gerçek Proje Varlıkları**: `public/assets/` altında resmi Reliquary logosu (`reliquary-logo.png`), High Capacity kodlanmış kare (`real-frame.png`) ve YouTube gidiş-dönüş kesitleri (`returned-1.png`..`returned-4.png`)

## Komutlar

Bağımlılıkları yüklemek için:
```powershell
cd tools\promo
npm install
```

Sesi yeniden sentezlemek için:
```powershell
python audio\generate_score.py
```

İnteraktif Remotion Studio önizlemesini açmak için:
```powershell
npm run studio
```

Tam 60 FPS MP4 çıktısını (`media/Reliquary-Promo-TR.mp4`) üretmek için:
```powershell
npm run render
```

Tek kare (PNG) incelemek için:
```powershell
npm run still -- stills/frame-1860.png --frame=1860
```
