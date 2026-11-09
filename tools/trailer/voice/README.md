# Türkçe seslendirme

Seslendirme, Canberk Aslan'ın **EMA Lightning** modeliyle bu fragman için yerel olarak üretildi. Modelin sesi, yazılı bir tariften tasarlanmış sentetik bir Türkçe sestir. Model ve kod Apache 2.0 lisanslıdır. [Model kartı](https://huggingface.co/canberkkkkkk/ema-lightning)

Yedi kayıt 48 kHz, 16 bit, mono PCM biçimindedir. Başlangıç zamanları saniye cinsinden [cues.json](cues.json) içinde yer alır. Film sesini yeniden oluşturmak için hazır WAV dosyaları yeterlidir.

Seslendirmeyi tekrar üretmek için Python 3.11 ile aşağıdaki komutları çalıştırın. İlk çalıştırma yaklaşık 34 MB model ağırlığı indirir.

```powershell
python -m pip install "ema-lightning==1.1.2" "normalizer-tr==0.8.1" scipy
python tools/trailer/voice/render_voice.py
```
