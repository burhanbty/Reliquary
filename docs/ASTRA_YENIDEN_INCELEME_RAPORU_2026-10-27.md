# Reliquary / VidStoreX — Astra ile karşılaştırmalı yeniden inceleme

**Tarih:** 27 Ekim 2026 · **HEAD:** `f40ddb5952f376aeaf89ca1109960b0de45a2b4b` · **Sürüm:** 1.5.0

Bu belge, [ilk incelemenin](C:/Users/Burhan/VidStoreX/docs/PROJE_INCELEME_RAPORU_2026-10-27.md) yerine yazılmadı; onu tamamlayan ve bazı değerlendirmelerini düzelten ayrı bir rapordur. Uygulama kaynakları değiştirilmedi. Yeniden inceleme, önceki bulguların kanıt gücüne, Video Set devam ettirme işlemlerine, dosya yazma sınırlarına ve geliştirme önceliklerine odaklandı.

## 1. Görüşüm nerede değişti?

**Ana önerim aynı: sonraki geliştirme döneminin merkezinde güvenilir kurtarma olmalı. Ancak önceki rapor, riski eski tek-video çözücüsünde fazla yoğunlaştırmıştı. Video Set'in devam ettirme ve dosya yolu sınırlarında da öncelikli sorunlar var.**

Bu değişiklik yeni kanıta dayanıyor. Paketlenmiş CLI ile, farklı şifreyle devam ettirilen bir setin başarılı ilan edildiğini fakat kullanılan iki şifreden hiçbiriyle bütün olarak kurtarılamadığını doğruladım. Ayrıca değiştirilmiş manifest içindeki dosya adıyla set klasörü dışındaki sentetik bir dosyanın üzerine, `--overwrite` verilmeden yazılabildiğini gösterdim.

Video Set'in parça ve bütün-dosya hash kontrolleri yine değerli. Fakat bunlar tek başına doğru dosyaya yazmayı, bütün parçaların aynı şifre politikasına sahip olmasını veya yarım kalmış bir işin güvenle devam etmesini sağlamıyor. **İçerik doğruluğu ile iş akışının güvenliği ayrı ayrı doğrulanmalı.**

Diğer önemli değişiklikler:

- AVX2 konusunu kanıtlanmış veri kaybıyla aynı öncelikte tutmuyorum. Açık destek hedefi ve gerçek işlemci testi gerektiren bir uyumluluk işi olarak P2'ye indiriyorum.
- CI testlerini ikinci aşamaya bırakmıyorum; ilk güvenilirlik düzeltmeleriyle birlikte devreye alınmalı.
- “En değerli yeni özellik çapraz-video onarım” yargısını geri çekiyorum. Önce taşınabilir kurtarma kiti, güvenilir yerel katalog ve tekrar edilebilir kurtarma kontrolü öneriyorum.
- Büyük GUI dosyasını bölmeyi başlı başına hedef saymıyorum. Önce ortak güvenlik kuralları ve iş durumları tanımlanmalı; bölme işlemi bu davranışları test edilebilir kılmalı.
- “Atomik yayımlama” ifadesini daraltıyorum: aynı dosya sistemindeki tek yeniden adlandırma, mevcut dosyayı yedekleyip değiştirme ve farklı diskler arasında taşıma aynı güvenceye sahip değil.

## 2. Bu turda ne gerçekten doğrulandı?

İlk rapordaki kaynak özeti eşleşmesi yararlıydı, ancak çalıştırılan ikilinin dağıtım paketiyle aynı olduğunu tek başına kanıtlamıyordu. Bu turda yerel portable ZIP, staging ve `build-package-release-x64` çıktılarının SHA-256 değerlerini karşılaştırdım.

| Dosya | Üç konumda da aynı SHA-256 |
|---|---|
| `media_storage.dll` | `0c6ae5cbfa93b3f0cdc852dd91f4eab997d88ee6f8e2db988d68f7e8e0e361b3` |
| `media_storage.exe` | `aa3ad6ca33a7760618ddd426d1abf1e3b99eee5b554f46b8af834b6a802b1e5b` |

Video Set deneyleri doğrudan staging içindeki üretim CLI'sini kullandı. C API kontrolleri dağıtım DLL'siyle, düşük seviyeli kontroller üretim derlemesinin çekirdek kütüphanesine bağlı inceleme programıyla yapıldı. Bu, yerel pakete ilişkin kanıttır; uzaktaki GitHub varlıkları yeniden indirilip doğrulanmadı.

| Kontrol | Bu turdaki gözlem | İddianın sınırı |
|---|---|---|
| Yanlış şifreyle eski kurtarma | Hata kodu 5; mevcut 18 bayt hedef 0 bayt oldu | Üretim C API'sinde doğrulandı |
| Girdi ve çıktı aynı dosya | Başarı kodu 0; 84.491 bayt video 25 bayt çözülen içerikle değiştirildi | Yalnız deney için oluşturulmuş kopya kullanıldı |
| Son-parça işareti olmayan video | Başarı kodu 0; 1.024 bayt çıktı | Yapay olarak işaretsiz üretilmiş video; gerçek yüklemeden kesilmiş video değil |
| Farklı dosya kimlikleri | Çekirdek 2.048 bayt birleşik çıktı kabul etti | Paket düzeyinde sentetik deney; normal playlist'te gözlenmiş karışma değil |
| Türkçe dosya adı | Native yolla mevcut dosya, UTF-8 API çağrısında bulunamadı | Bu Windows ortamı ve API yolu; bütün yerel ayarlar için genelleme yok |
| Bozuk OAuth yüzde kodlaması | Ayrıştırıcı exception üretti | GUI çökmesi denenmedi |
| Aynı şifreyle Video Set resume | Başarı; kurtarılan dosya kaynak SHA-256 ile aynı | Yeni bulgu için olumlu kontrol |
| Farklı şifreyle Video Set resume | Encode başarı; iki şifreyle kurtarma da çıkış 4, final dosyası yok | Yeni doğrulanmış hata |
| Manifest ile klasör dışına yazma | Başarı; kendi sentineli 7.275.938 bayt video ile değişti | Değiştirilmiş yerel devam manifesti gerekiyor |

Video Set deneyi 1 MiB sentetik kaynağı dört parçaya böldü. Birinci parçası tamamlanmış, kalanları bekleyen bir devam durumu oluşturuldu. Bu, gerçek bir işlemi zorla öldürme testi değil; kesilmiş işin durumunu temsil eden kontrollü bir fixture'dır. Aynı şifreyle devam etme ve tam hash eşleşmesi, bu fixture'ın normal yolu da çalıştırdığını gösterdi.

İlk rapordaki **502/502** sonucu aynı günün mevcut test günlüğünden teyit edildi; bu Astra turunda tam paket yeniden çalıştırılmadı. O tur `build-package-final-x64` test derlemesine aitti. Yeni üretim-CLI deneyleriyle bu test sonucunu aynı koşum gibi göstermiyorum. İlk kısıtlı turun **436 geçti / 66 başarısız** kaydı da korunuyor.

## 3. Yeni veya genişleyen bulgular

### A1 — Video Set resume, şifre tutarlılığını korumuyor

**P1 · Üretim CLI'sinde yeniden üretildi.**

Kaynağın hash/boyut ve bölme politikası karşılaştırılıyor, fakat devam edilen işin şifreleme modu veya anahtar tutarlılığı kontrol edilmiyor. Tamamlanmış parçalar video hashleri eşleşince atlanıyor; yeni parçalar o çağrıda verilen şifreyle kodlanıyor. [Resume kontrolü](C:/Users/Burhan/VidStoreX/src/video_set_cli.cpp:631), [atlanan parça](C:/Users/Burhan/VidStoreX/src/video_set_cli.cpp:655), [yeni parçanın şifresi](C:/Users/Burhan/VidStoreX/src/video_set_cli.cpp:689).

Deneyde ilk parça `alpha` ile hazırdı. `beta` ile devam edildiğinde diğer üç parça tamamlandı ve CLI seti yerelde doğrulanmış olarak yayımladı. Bütün set ne `alpha` ne de `beta` ile kurtarılabildi. Aynı başlangıç durumunu `alpha` ile devam ettiren kontrol ise tam kaynak hashini verdi.

Bu bulgu CLI'nin desteklenen `--password` yolu içindir; varsayılan şifresiz GUI kullanımının her seferinde bozulduğu anlamına gelmez. Parçaları farklı şifrelerle ayrı ayrı kurtarmanın olanaksız olduğunu da iddia etmiyorum. Sorun, uygulamanın başarılı dediği setin standart tek-şifre kurtarma sözleşmesini ihlal etmesi.

**Öneri:** Şifreleme politikası iş kimliğine bağlansın. Tamamlanmış şifreli parçanın mevcut anahtarla doğrulanması, parça atlanmadan önce zorunlu olsun. Anahtar veya şifreleme modu değişikliği mevcut işi devam ettirmesin. Manifestte düz şifre veya hızlı, tahmine elverişli bir şifre özeti saklanmasın.

**Kabul ölçütü:** Aynı şifreyle resume tam hash vermeli; farklı şifre, şifreyi kaldırma ve şifresiz işe şifre ekleme ilk yeni yazmadan önce açık hata vermeli. Başarıyla biten set, aynı seçeneklerle uçtan uca kurtarılabilmeli.

### A2 — Devam manifesti, yazılacak dosyayı set klasörünün dışına taşıyabiliyor

**P1 · Üretim CLI'sinde yeniden üretildi; değiştirilmiş manifest koşuluna bağlı.**

`expected_video_filename` manifestten doğrulanmamış metin olarak alınıyor ve doğrudan `staging/videos` ile birleştiriliyor. Bu alan canonical descriptor'ın kapsamına da girmiyor. [Manifest okuma](C:/Users/Burhan/VidStoreX/src/video_set.cpp:900), [dosya yolu oluşturma](C:/Users/Burhan/VidStoreX/src/video_set_cli.cpp:653), [descriptor içeriği](C:/Users/Burhan/VidStoreX/src/video_set.cpp:171).

Yalnız deney alanındaki manifestte ilk video adı `../../outside-video.mkv` yapıldı. Hedefe önceden sentetik bir dosya koyuldu. `set-encode --resume`, `--overwrite` olmadan başarılı döndü ve bu dosyanın üzerine video yazdı. Hedef set/videos klasörlerinin dışındaydı; bütün işlem kendi inceleme çalışma alanında kaldı.

Bu, internetten tek başına tetiklenmiş bir saldırı veya uzaktan kod çalıştırma kanıtı değildir. Ancak kullanıcı değiştirilmiş/bozulmuş devam metadatasını açtığında uygulamanın yazma kapsamını koruyamadığı doğrulanmıştır.

**Öneri:** Video adını doğrulanmış parça kimliğinden üretmek tercih edilmeli. Okunan ad yalnız tek dosya adı olmalı; `..`, mutlak yol, sürücü/UNC, alt dizin ve Windows ADS biçimleri reddedilmeli. Çözümlenen hedefin izinli kök içinde kalması ve junction/symlink davranışı da kontrol edilmeli. Dosya değiştirme izni yalnız üst dizin düzeyinde değil gerçek hedefte uygulanmalı.

**Kabul ölçütü:** Kapsam dışındaki sentinel baytları değişmemeli; işlem ilk çıktı yazımından önce reddedilmeli. Normal resume testi çalışmaya devam etmeli.

### A3 — Eski kurtarma, kaynak videonun kendi üzerine yazılmasına izin veriyor

**P1 · İlk B1 bulgusunun üretim C API'sinde doğrulanan genişlemesi.**

`ms_decode` çağrısına aynı dosya girdi ve çıktı olarak verildiğinde işlem başarı döndü, fakat video dosyası çözülen kaynak içerikle değiştirildi. Bu durumda başarı sonucu, arşivin korunmuş olduğu anlamına gelmiyor. [Çıktı açılışı](C:/Users/Burhan/VidStoreX/src/decoder.cpp:557), [API çağrı yolu](C:/Users/Burhan/VidStoreX/src/media_storage_api.cpp:994).

Yalnız geçici çıktı eklemek yeterli olmayabilir: sonunda o geçici dosya yine kaynak videonun üstüne yayımlanabilir. **Kaynak ile hedefin aynı dosya olmadığı ayrıca doğrulanmalı.** Metin karşılaştırması yerine normalize edilmiş yollar ve mevcut dosyalarda dosya eşdeğerliği kullanılmalı; hardlink gibi aynı dosyaya farklı adla erişim de düşünülmeli.

**Kabul ölçütü:** Aynı yol ve aynı dosyaya çıkan farklı yol reddedilmeli; kaynak hash değişmemeli. Yanlış şifre, iptal ve yazma hatası da mevcut hedefi korumalı.

### A4 — Kurtarma çalışma alanı kaynağa bağlı; yayımlamanın güvencesi koşullu

**P2 · Kaynak kod ve Windows çalışma zamanı uygulaması üzerinden inceleme; gerçek ikinci disk/güç kesintisi testi yok.**

Manifest seçildiğinde rapor ve `.vsx.partial` dosyaları seçilen çıktı klasörüne değil manifestin yanına yazılıyor. Kullanıcı çıktıyı yazılabilir başka bir konuma yönlendirse bile salt okunur kaynak medyada kurtarma engellenebilir. [Çalışma kökü](C:/Users/Burhan/VidStoreX/src/video_set_cli.cpp:1003), [partial yolu](C:/Users/Burhan/VidStoreX/src/video_set_cli.cpp:1016).

Ayrıca partial ile final farklı disklerde olabilir. Buradan “Windows'ta mutlaka rename hatası olur” sonucu çıkarmak yanlış olur: bu makinedeki MSVC 14.44.35207 STL kaynağı `MOVEFILE_COPY_ALLOWED` kullanıyor. Microsoft'a göre bu bayrak diskler arasında kopyala/sil davranışına izin veriyor; dolayısıyla tek bir atomik yeniden adlandırma güvencesi varsayılamaz. [MSVC uygulaması](https://github.com/microsoft/STL/blob/main/stl/src/filesystem.cpp), [Windows taşıma davranışı](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-movefileexw).

Mevcut hedefi değiştiren yol da önce hedefi yedek ada, sonra yeni dosyayı hedef ada taşıyor. Normal exception halinde geri alma var; iki adım arasında süreç/güç kesilmesi için aynı garanti yok. Önceki içerik yedekte kalabilir; bu tek başına kesin veri kaybı demek değildir. [Yayımlama uygulaması](C:/Users/Burhan/VidStoreX/src/video_set_cli.cpp:397).

**Öneri:** Kaynağı salt okunur kabul et. İş durumu ve geçici çıktı için açık çalışma alanı kullan; son doğrulanan partial hedef dosya sisteminde bulunsun. Çökme sonrası yedek/partial durumunu tanıyan yeniden başlama politikası ekle. Farklı disk, salt okunur kaynak ve iki rename arasındaki kesinti ayrı kabul testleri olsun.

### A5 — Video Set metadata'sında da kaynak tüketimi sınırı eksik

**P1 · İlk B4 bulgusunun statik genişlemesi.**

Envelope, parça sayısının sıfır olmamasını ve indeksin sayıdan küçük olmasını denetliyor. Sonraki plan oluşturma, bu sayı ile doğrudan iki vektör boyutlandırıyor. Küçük header uzunluğu büyük `part_count` değerini sınırlamıyor. [Alan kontrolü](C:/Users/Burhan/VidStoreX/src/video_set.cpp:484), [bellek ayırma](C:/Users/Burhan/VidStoreX/src/video_set_cli.cpp:584).

Bellek tüketme/çökertme deneyi yapılmadı. Öneri; düşük seviyeli paket sınırlarına ek olarak set parça sayısı, toplam aday sayısı, metadata boyutu, çözülen bayt ve çalışma diski için açık bütçeler tanımlamak. Sınırlar tahsis öncesinde uygulanmalı; geçerli büyük arşivler için anlaşılır hata veya kontrollü seçenek sunulmalı.

### A6 — Deneysel Sync'te yükleme ile playlist üyeliği aynı tamamlanma sayılıyor

**P2 · Statik durum makinesi bulgusu; gerçek YouTube isteği yapılmadı.**

Video yüklenince durum `Uploaded` olarak kaydediliyor, ardından playlist'e ekleme isteği gönderiliyor. Bu ikinci adım başarısızsa devam işlemi `Uploaded` parçayı atlıyor; eksik playlist üyeliğini ayrı tamamlanacak iş olarak seçmiyor. [Devam seçim koşulu](C:/Users/Burhan/VidStoreX/src/drive_manager_ui.cpp:6908), [durum kaydı ve playlist isteği](C:/Users/Burhan/VidStoreX/src/drive_manager_ui.cpp:7090).

**Öneri:** Yüklendi, playlist'e eklendi, platform işlemesi bitti ve geri indirilen veri doğrulandı durumları ayrı olsun. Tekrar başlatma, eksik adımı tamamlasın; mevcut uzak video/playlist üyeliğini yeniden uzlaştırarak çoğaltma yapmasın. Yerel sahte yanıtlarla “yükleme başarılı, playlist ekleme başarısız, yeniden başlat” testi eklenmeli.

## 4. İlk rapordaki 12 bulguya ilişkin yeni karar

| İlk bulgu | Yeni değerlendirme |
|---|---|
| B1 — Hedefin sıfırlanması | Korunuyor, üretim DLL'siyle tekrarlandı; A3 kaynak videonun korunmasını da ekliyor. |
| B2 — Eksik terminal bilgiyle başarı | Korunuyor. Deney işaretsiz sentetik videoyu kanıtlıyor; gerçek YouTube kesilme sıklığını göstermiyor. |
| B3 — Dosya kimliği karışması | Korunuyor. Çekirdek sınırında doğrulandı; normal playlist geri almada kendiliğinden karıştığı iddiası yok. |
| B4 — Sınırsız tahsis | Korunuyor ve A5 ile Video Set'e genişliyor. Statik bulgu; çalışan exploit veya ölçülmüş maksimum RAM sonucu yok. |
| B5 — Unicode yollar | Korunuyor. Bu ortamda üretim API'siyle doğrulandı; tüm Windows kod sayfaları veya bütün GUI yolları test edilmiş değil. |
| B6 — CI test eksikliği | Korunuyor, ilk düzeltmelerle paralel yapılmalı. Çalışan üründeki hata değil, regresyonları yakalama eksikliği. |
| B7 — AVX2 | P1 → P2. Derleyici bayrağı doğrulanmış; belirli eski CPU'da çökme doğrulanmış değil. Başlık kesin minimum CPU kanıtı gibi okunmamalı. |
| B8 — Sync ağ yönetimi | Korunuyor; A6 ekleniyor. Açık timeout olmaması, OS/Qt'nin hiçbir zaman sonlandırmayacağını kanıtlamaz. |
| B9 — Callback exception | Korunuyor. Ayrıştırıcı exception'ı doğrulandı; GUI çökmesi ve uzaktan istismar gösterilmedi. |
| B10 — OpenMP bayrakları | Hata yolunda veri yarışı değerlendirmesi korunuyor. Günlük başarılı çalışmalarda içerik bozulduğu sonucuna çevrilmemeli. |
| B11 — Eksik build kanıtı | Korunuyor. Elle yapılan mevcut paket doğrulamaları değerli; otomatik girdi kapsamı yine geliştirilmeli. |
| B12 — Büyük GUI | Ölçü tek başına dosya uzunluğu olmamalı. İş durumu ve çıktı politikası ayrıştırması, kozmetik dosya bölmeden önce gelmeli. |

AVX2 bayrağı derleyicinin bu komutları üretmesine izin verir; hangi yürütme yolunun hangi CPU'da başarısız olacağını tek başına söylemez. Dağıtımın desteklediği minimum CPU açıkça seçilmeli, sonra uygun taban derleme veya çalışma anında hızlandırma seçimi uygulanmalı. [Microsoft /arch belgesi](https://learn.microsoft.com/en-us/cpp/build/reference/arch-x64?view=msvc-170).

## 5. Mimari ve ürün için güncellenen öneriler

### Önce ortak kurtarma kuralları

Yeni büyük bir mimari katman veya format değişimiyle başlamak yerine, CLI/C API/GUI'nin paylaşabileceği küçük ve testli kurallar oluşturulmalı:

1. UTF-8 giriş sözleşmesi, native dosya erişimi ve kaynak/hedef eşdeğerliği.
2. Metadata'dan gelen yolların sınırlandırılması ve açık overwrite politikası.
3. Kimlik, beklenen boyut, terminal bilgi, parça ilişkileri ve kaynak bütçesi.
4. Devam edilen işin kaynak, profil, şifreleme ve tamamlanmış çıktı tutarlılığı.
5. Hedefi koruyan geçici yazma, doğrulama, yayımlama ve çökmeden sonra toparlanma.
6. Kullanıcıya gösterilen sonucun hangi kanıta dayandığı: parça kontrolü, kaynak hash eşleşmesi veya haricî güvenilir hash.

Gömülü kaynak hashine eşitlik güçlü bir bütünlük kontrolüdür. Fakat kötü niyetli biri hem veriyi hem beklenen hashi değiştirebiliyorsa, tek başına özgün kaynağın kimliğini kanıtlamaz. Bu bir SHA-256 veya libsodium kırılması iddiası değil; “doğrulandı” etiketinde güvenilen referansın belirtilmesi önerisidir.

### Yeni özellik sırasını değiştiriyorum

| Yeni sıra | İş / özellik | Neden önce geliyor? |
|---|---|---|
| 1 | Kurtarma durumu ve başarısızlık açıklamaları | Başarılı encode, bütün setin doğru şifreyle kurtarılabileceğini tek başına göstermiyor. |
| 2 | Taşınabilir kurtarma kiti | Sürüm, biçim belgesi, uyumlu okuyucu, örnek komut ve test vektörleri uzun süreli erişimi somutlaştırır. Şifre otomatik eklenmemeli. |
| 3 | Yerel katalog ve kurtarma provası | Güvenilir kaynak hashini, kopya konumlarını ve son gerçek geri alma tarihini tutar. Kullanıcının başlattığı kontrol tam hashle sonuçlanır. |
| 4 | Gizlilik kontrollü tanılama paketi | Hataları yeniden üretmeyi kolaylaştırır; yollar, token ve kişisel içerik önizlemeli biçimde ayıklanmalı. |
| 5 | Video Set v2 çapraz-video onarım | Temel iş akışı sağlamlaştıktan sonra bağımsız video kaybına dayanıklılık kazandırır. |
| 6 | Kuyruk, klasör arşivi ve sıkıştırma | Kullanım kolaylığı sağlar; mevcut doğruluk sorunları kapanınca eklenmeli. |

Çapraz-video onarım hâlâ iyi bir aday. Ancak onarım videoları da aynı hesapta/platformdaysa hesabın kaybı veya bütün videoları etkileyen uyumluluk sorunu gibi ortak nedenleri çözmez. Kaç videonun kaybına dayanacağı, ek süre/alan maliyeti ve başka bir yerde tutulan bağımsız kopyayla ilişkisi açık anlatılmalı. Ölçülmemiş başarı olasılığı vermiyorum.

Mevcut High Capacity varsayılanını yalnız bu değerlendirmeye dayanarak değiştirmeyi önermiyorum. Önce farklı içerik, boyut, profil ve geri dönüş koşullarında karşılaştırılabilir deney gerekir. Tarihsel 6/6 ve 4/4 sonuçlar sınırlı gözlemlerdir; yeni uzun dönem güvenilirlik ölçümü değildir.

## 6. Uygulama sırası ve kabul ölçütleri

| Sıra | İş paketi | Bitti sayılması için |
|---|---|---|
| 1 | A2 yazma kapsamı, B1/A3 kaynak ve hedef koruma, A1 şifreli resume | Sentineller ve kaynak hashleri korunuyor; yanlış şifre/mod ilk yeni yazmadan reddediliyor; doğru resume tam hash veriyor. |
| Aynı aşamada | CI test job'u ve yeni regresyonlar | Bilerek bozulan olumsuz senaryo PR kontrolünü durduruyor; sıfır test başarı sayılmıyor; üretim paketi test hook'larından ayrı kalıyor. |
| 2 | B2/B3 kimlik ve tamlık, B4/A5 bütçeler, B5 Unicode | Eksik/çelişkili veri sessiz başarı vermiyor; tahsisler sınırlı; Türkçe ve Unicode yol matrisi uçtan uca geçiyor. |
| 3 | A4 iş alanı/yayımlama ve B10 hata eşzamanlılığı | Salt okunur kaynak ve farklı disk senaryosu; iptal, disk dolması ve süreç kesintisinden sonra önceki hedef korunuyor/toparlanıyor. |
| 4 | B8/B9/A6 deneysel Sync | Ağ hatası, geç yanıt, parçalı callback ve eksik playlist adımı yerel sahte servisle testli; sonra ayrıca yetkilendirilmiş canlı kabul turu. |
| 5 | CPU/build kanıtı, kurtarma kiti ve katalog | Minimum CPU testli; paket girdileri kayıtlı; eski bir set yeni ortamda belgelenmiş komutla doğrulanabiliyor. |
| 6 | Performans, onarım biçimi ve kullanım özellikleri | Ölçülmüş kazanım, geriye uyumluluk ve tam video kaybı sonrası kaynak hash eşleşmesi. |

Bu sıra, tüm işleri tek büyük yeniden yazıma çevirmeden ilerlemeyi amaçlıyor. Önce hataları gösteren küçük testler kalıcılaştırılmalı; ilgili sınır düzeltilmeli; ardından mevcut regresyon paketi ve üretim paketinden uçtan uca doğrulama birlikte çalıştırılmalı.

## 7. Kanıtlar ve teslim sınırı

- [Yeni Video Set deney kodu](C:/Users/Burhan/VidStoreX/build-astra-review-20261027/videoset_probes.py) ve [makine tarafından okunabilir sonuçlar](C:/Users/Burhan/VidStoreX/build-astra-review-20261027/videoset-results.json).
- [Üretim kütüphaneleriyle çalışan inceleme kodu](C:/Users/Burhan/VidStoreX/build-astra-review-20261027/review_probe.cpp), [derleme komutu](C:/Users/Burhan/VidStoreX/build-astra-review-20261027/build-probe.cmd) ve [sonuçları](C:/Users/Burhan/VidStoreX/build-astra-review-20261027/probe-results.txt).
- [İkili SHA-256 eşleşmeleri](C:/Users/Burhan/VidStoreX/build-astra-review-20261027/runtime-provenance.json).
- [Aynı şifre kontrol günlüğü](C:/Users/Burhan/VidStoreX/build-astra-review-20261027/videoset-cases/same_password_recover.stdout.log), [farklı şifreyle devam günlüğü](C:/Users/Burhan/VidStoreX/build-astra-review-20261027/videoset-cases/changed_password_resume.stdout.log), [kapsam dışına yazma günlüğü](C:/Users/Burhan/VidStoreX/build-astra-review-20261027/videoset-cases/path_escape_resume.stdout.log).
- [Önceki tam test turu: 502/502](C:/Users/Burhan/VidStoreX/build-review-20261027/ctest-normal-temp.log); bu turda yeniden çalıştırılmadı.

İnceleme artefaktları `build-astra-review-20261027` altında ve Git tarafından yok sayılıyor. Deneyler yalnız yeni sentetik dosyaları kullandı; kişisel arşiv veya hesap kullanılmadı. Fixture betiği aynı deney klasörü zaten varsa yeniden çalışmayı reddeder; yeniden koşum için yeni bir çalışma dizini hazırlanmalıdır.

Bu tur tamamlananlar: önceki iddiaların yeniden değerlendirilmesi, üretim ikilisi eşleşmesi, yeni yerel deneyler ve karşılaştırmalı rapor. Yapılmayanlar: uygulama düzeltmesi, yeni tam derleme/tam test koşumu, gerçek YouTube yükleme-indirme, eski CPU, ikinci disk, güç kesintisi, fuzz/sanitizer ve temiz Windows kabul testi. Commit, push veya yayın yapılmadı.
