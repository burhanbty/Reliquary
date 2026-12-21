<p align="center">
  <img src="assets/readme/reliquary-hero-tr.png" alt="Reliquary: dosyaları video karelerine sakla, YouTube'a yükle, birebir aynısını geri çıkar" width="100%">
</p>

<p align="center">
  Türkçe | <a href="README_EN.md">English</a>
</p>

<p align="center">
  <a href="https://github.com/burhanbty/Reliquary/releases/latest"><img src="https://img.shields.io/github/v/release/burhanbty/Reliquary?label=indir&color=56c9cf" alt="Son sürüm"></a>
  <img src="https://img.shields.io/badge/platform-Windows%20x64-56c9cf" alt="Platform: Windows x64">
  <img src="https://img.shields.io/badge/C%2B%2B-23-56c9cf" alt="C++23">
  <a href="LICENSE.txt"><img src="https://img.shields.io/badge/lisans-GPL--3.0-56c9cf" alt="Lisans: GPL-3.0"></a>
</p>

# Reliquary

**Reliquary, dosyaları video karelerine gömen, bu videolar YouTube'a yüklenip geri indirildikten sonra orijinal dosyayı bit-bit aynı şekilde geri çıkaran deneysel bir C++ uygulaması.**

<!-- Kanıt videosu hazır olunca GitHub'da bu dosyayı düzenleyip MP4'ü buraya sürükleyin (10 MB altı). -->

| | |
|---|---|
| **Ne yapıyor?** | Dosyayı parçalara bölüyor, her parçayı ayrı bir videoya dönüştürüyor. Videolar YouTube'a yüklenip geri indirildikten sonra parçaları birleştirip orijinal dosyayı çıkarıyor. |
| **Gerçekten çalışıyor mu?** | 32 MiB'lık bir dosya 4 video olarak YouTube'a yüklendi. YouTube'un yeniden kodladığı 1080p sürümler geri indirildi ve kurtarılan dosyanın SHA-256 değeri orijinaliyle birebir eşleşti. Tek video stres testinde sonuç 6/6. |
| **Nasıl?** | Her 4×4 piksellik blok 1 bit taşıyor. %5 onarım verisi küçük kayıpları telafi ediyor. Parçalar, dosya adları veya sıraları değişse bile birbirini buluyor. |
| **Tek kriter** | Geri çıkan dosyanın SHA-256 değeri orijinaliyle birebir eşleşmiyorsa iş bitmiş sayılmıyor. |

```mermaid
flowchart LR
    A["Dosya"] --> B["Parçalara böl<br/>+ %5 onarım verisi"]
    B --> C["Video kareleri<br/>4×4 piksel = 1 bit"]
    C --> D[("YouTube<br/>videoyu yeniden sıkıştırır")]
    D --> E["Geri indir"]
    E --> F["Birleştir ve doğrula"]
    F --> G["Aynı dosya<br/>SHA-256 eşleşti"]
```

> **Not:** Reliquary deneysel bir proje. Video sıkıştırmasındaki kayıplara karşı birçok doğrulama ve onarım katmanı içerse de YouTube bu algoritmaları ve süreçleri açıklamadığı için güvenilir bir arşiv servisinin yerine geçmez. Önemli dosyalarınızın ayrıca bir yedeğini tutun.

## İndir

Windows x64 için hazır installer ve portable ZIP [Releases](https://github.com/burhanbty/Reliquary/releases/latest) sayfasında: `Reliquary-Setup-v1.5.2-x64.exe` ve `Reliquary-v1.5.2-portable-x64.zip`. Bütünlüğü `SHA256SUMS.txt` ile doğrulayabilirsiniz:

```powershell
Get-FileHash .\Reliquary-Setup-v1.5.2-x64.exe -Algorithm SHA256
```

Paketler şu an imzasız, bu yüzden Windows SmartScreen uyarı verebilir. Hash'in `SHA256SUMS.txt` ile eşleştiğini kontrol ettikten sonra uyarıda **Ek bilgi → Yine de çalıştır** diyebilirsiniz. Ayrıntılar: [Code signing policy](#code-signing-policy).

## Neden?

Depolama, bugünün en yaygın sorunlarından biri. YouTube, Twitch, Instagram gibi platformlar ise neredeyse sınırsız video yüklememize izin veriyor. Biz de şunu merak ettik: bu platformlara videolarımız dışında başka dosyalar da saklayabilir miyiz?

YouTube, saatlerce uzunlukta ve çok büyük boyutlu videolar yüklemeye izin veriyor. Asıl soru, verinin YouTube'un kayıplı sıkıştırmasından sağ çıkıp çıkamayacağıydı. Reliquary bu soruyu ölçmek için yazıldı.

*Reliquary: kutsal emanetlerin saklandığı ve sergilendiği süslü kutu, sandık veya kap.*

## Nasıl çalışıyor

Varsayılan **High Capacity** profilinde her veri biti, kare üzerinde 4×4 piksellik bir blokla temsil ediliyor. Buradaki denge önemliydi: bloklar küçüldükçe aynı kareye daha fazla veri sığıyor, ama video sıkıştırması, yeniden ölçekleme ve platform kaynaklı bozulmalar karşısında hata riski artıyor. Bu yüzden yalnız kapasiteyi değil, okunabilirlik ile veri yoğunluğu arasındaki dengeyi hedefledik. Daha dayanıklı senaryolar için 8×8 blok kullanan **Resilient** profilini de koruyoruz.

Video üretmeden önce dosya bağımsız parçalara ayrılıyor. Her parçaya set kimliği, sıra bilgisi ve bütünlük verisi ekleniyor. Ayrıca yaklaşık %5 onarım verisi üretilerek küçük kayıplarda veya hasarlı parçalarda kurtarma şansı artırılıyor. Böylece sistem yalnızca "kareleri tekrar okuyabiliyor muyum?" sorusuna değil, "eksik veya bozulmuş veriyi ne kadar tolere edebilirim?" sorusuna da cevap veriyor.

Masaüstünde Qt 6 ile yazılmış bir arayüz ve bir komut satırı aracı var. İkisi de aynı C++ altyapısını kullanıyor.

İlk denemelerde tek bir ayarla yetinmedim. 4×4 ve 8×8 blok boyutlarını, 1-bit ve 2-bit veri yoğunluklarını, farklı sinyal seviyelerini ve onarım oranlarını denedim. Yerelde iyi görünen bazı kombinasyonlar YouTube'dan geri döndüğünde tutmadı. Bu yüzden README'deki sayılar tahmini değil, gerçek yükleme-indirme turlarından geliyor.

## Profiller

Masaüstü arayüzünde yeni bir Video Set açtığınızda varsayılan profil **High Capacity**: 1920×1080, 30 FPS, 4×4 blok, 1-bit yoğunluk, %5 onarım (config id: `538F2B009FAB`). 4×4 blok, aynı karede 8×8'e göre kabaca dört kat daha fazla veri taşıyor. Tek video stres testinde 6/6, Video Set testinde 4/4 parça tam SHA eşleşmesiyle geri geldi. Bu yüzden varsayılan olarak bunu seçtik.

**Resilient** ise 8×8 blok kullanıyor. Daha büyük ve daha uzun videolar çıkarıyor ama bozulmalara karşı daha toleranslı. Komut satırı ve C API'de geriye dönük uyumluluk için varsayılan hâlâ bu.

## Video Set

Büyük bir dosyayı tek bir videoya sıkıştırmak pratik değil. Bu yüzden dosya parçalara bölünüyor ve her parça kendi içinde doğrulanan ayrı bir videoya dönüşüyor. Video kimliği ve parçanın dosyadaki yeri videonun içine gömülü olduğu için dosya adlarını değiştirseniz veya sıralarını karıştırsanız bile Reliquary doğru parçaları buluyor. Eksik parça varsa dosya oluşturulmuyor, bozuk parça bulunursa kurtarma duruyor.

## YouTube ile kullanım

Google Cloud ya da OAuth kurulumu gerekmiyor. Akış şöyle:

1. Reliquary ile videoları oluşturun.
2. Video Set klasörünü açın, videoları YouTube'a elle yükleyin (mümkünse **Liste dışı** olarak).
3. Hepsini tek bir oynatma listesine koyun ve YouTube'un 1080p işlemesini bitirmesini bekleyin.
4. Kurtarma zamanı geldiğinde oynatma listesi linkini Reliquary'ye verin, parçaları indirip **Kurtar** işlemini başlatın.
5. Son olarak SHA-256 sonucunu kontrol edin.

Videoları Reliquary yerine kendiniz indirirseniz mümkünse **H.264 (avc1)** biçimini seçin; ölçülen tüm YouTube turları H.264 ile yapıldı ve Reliquary'nin kendi indirmesi de onu öne alıyor. YouTube bir videoyu yalnızca AV1 olarak sunarsa Reliquary onu da çözer (dav1d) ve sonucu her zamanki gibi parça ve SHA-256 kontrolleriyle doğrular.

Liste dışı videoların bağlantısına sahip herkes şifresiz bir dosyayı geri çıkarabilir. Bunu istemiyorsanız Video Set oluştururken ilk adımda **Videoları parolayla şifrele**'yi seçin; kurtarırken aynı parolayı kurtarma sayfasına girin. Reliquary parolayı hiçbir yerde saklamaz, kaybedilirse dosya kurtarılamaz.

OAuth tabanlı otomatik senkronizasyon (Experimental YouTube Sync) da var, ama Google Cloud/API kurulumu gerektirdiği için standart akışın parçası değil. `Gelişmiş → Deneysel` altında bulunuyor.

## Kaynaktan derleme

Visual Studio Build Tools 2022, MSVC v143, CMake 3.22+, Git ve vcpkg gerekiyor (proje C++23; FFmpeg ve libsodium şart, arayüz için Qt 6):

```
git clone --recurse-submodules https://github.com/burhanbty/Reliquary.git
cd Reliquary

cmake -S . -B build `
  -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake `
  -DVCPKG_TARGET_TRIPLET=x64-windows `
  -DVCPKG_MANIFEST_FEATURES=gui `
  -DBUILD_TESTS=ON

cmake --build build --config Release --parallel
```

`VCPKG_ROOT` tanımlıysa aynı ayarlar hazır preset'lerle de kullanılabilir: `cmake --preset windows-dev`, `cmake --build --preset windows-dev`, `ctest --preset windows-dev`. Dağıtım derlemesi için `windows-release`, AddressSanitizer ile testler için `windows-asan`, fuzz hedefleri için `windows-fuzz` var.

CLI örneği:

```
build\Release\media_storage.exe encode input.rar output.mkv --reliability-profile high-capacity
build\Release\media_storage.exe decode output.mkv restored.rar
```

Şifreleme istiyorsanız encode'a `--encrypt --password-stdin`, decode'a `--password-stdin` ekleyin. Parola konsolda ekrana yazılmadan sorulur ya da standart girişin ilk satırından okunur. `--password "parola"` da çalışır, ama parola komut satırında diğer süreçlere görünür ve kabuk geçmişine düşebilir. Video Set'i (`set-encode --resume`) yarıda kaldığı yerden sürdürürken ilk kodlamadaki parolayı kullanmanız gerekir; farklı parola reddedilir.

> **Güvenlik notu:** Rastgele dosya kimliği (`file_id`) düzeltmesinden önceki sürümler, Argon2id tuzu ve XChaCha20-Poly1305 nonce öneki olarak sabit bir 16 baytlık kimlik kullanıyordu. Bu düzeltmeden önce aynı parolayla şifrelenmiş arşivler (çok parçalı şifreli Video Set'ler dahil) eşleşen chunk indekslerinde anahtar akışını tekrar kullandığı için zayıflamış sayılmalıdır; hassas arşivler düzeltilmiş sürümle yeniden kodlanmalıdır. Eski sürümlerle şifrelenmiş mevcut arşivler çözülmeye devam eder.

## Sınırlamalar

YouTube garanti verilmiş bir depolama servisi değil. Videoları yeniden kodluyor ve davranışı zamanla değişebilir. Hiçbir profil gelecekteki platform değişikliklerine karşı kesin garanti vermiyor. Resilient videolar kaynak dosyadan epey büyük olabilir, Video Set v1'de parçalar arası ortak parity yok ve proje şu an Windows odaklı. Kısacası: önemli dosyalar için Reliquary'nin yanında ayrı bir yedek bulundurun ve kurtarmadan sonra SHA-256'yı kontrol etmeyi atlamayın.

## Code signing policy

Windows sürümleri şu an **imzasız** yayımlanıyor. Aralık 2026'da [SignPath Foundation](https://signpath.org) ücretsiz açık kaynak imza programına başvurduk. Program, imza vermeden önce projenin daha geniş bir topluluk ilgisi ve bilinirlik kazanmasını beklediği için başvuru şimdilik kabul edilmedi. Proje büyüdükçe yeniden başvuracağız. İmza altyapısı (GitHub Actions iş akışı ve SignPath ayarları) depoda hazır bekliyor.

Bu arada sürüm dosyaları, SmartScreen'in yanlış uyarısı için Microsoft'a analize gönderiliyor. Microsoft dosyayı temiz bulursa o dosyadaki uyarı kalkabilir. Bu imzanın yerini tutmaz.

İmzalama başladığında şu kurallar geçerli olacak:

- Yalnızca bu depodaki kaynaktan GitHub Actions ile derlenen Reliquary dosyaları imzalanır: `Reliquary.exe`, `media_storage.exe`, `media_storage.dll` ve kurulum programı. Qt, FFmpeg, yt-dlp gibi üçüncü taraf dosyalar kendi yayıncılarının imza durumunu korur.
- Committers and reviewers / Approvers: [Burhan Talha Yazıcı (@burhanbty)](https://github.com/burhanbty). Her imza isteği elle onaylanır.
- Gizlilik: Bu program, kullanıcı ya da programı kuran/çalıştıran kişi özellikle istemedikçe başka ağ sistemlerine bilgi aktarmaz. YouTube'a bağlanma, yükleme ve indirme yalnızca kullanıcının başlattığı işlemlerde yapılır.

İmzanın nasıl üretildiği ve doğrulandığı: [docs/CODE_SIGNING.md](docs/CODE_SIGNING.md).

## Kaynak ve lisans

Reliquary, Brandon Li'nin (PulseBeat02) açık kaynak [yt-media-storage](https://github.com/PulseBeat02/yt-media-storage) projesi üzerine kuruldu. Temel kodlama/çözme, Wirehair onarım kodları, şifreleme ve ilk Qt arayüzü o projeden geliyor. Reliquary bunun üzerine Video Set, YouTube'da doğrulanmış High Capacity profili, YouTube Test Lab, Fast Local formatı, güvenli kurtarma, baştan tasarlanmış Türkçe/İngilizce arayüz ve Windows paketlemesini ekliyor. Orijinal telif bildirimleri korunuyor. Proje GPL-3.0-or-later ile dağıtılıyor, ayrıntılar için [LICENSE.txt](LICENSE.txt).

## Geliştirici

**Burhan Talha Yazıcı (BTY)** · [LinkedIn](https://www.linkedin.com/in/burhanbty)

---

Komut satırı seçenekleri, C API, Fast Local formatı ve Capacity/Test Lab gibi teknik ayrıntılar için [İngilizce teknik referansa](docs/TECHNICAL_EN.md) bakabilirsiniz.
