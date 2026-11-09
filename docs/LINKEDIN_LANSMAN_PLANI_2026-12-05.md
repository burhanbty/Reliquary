# Reliquary — LinkedIn lansman planı

**Tarih:** 5 Aralık 2026 · **Durum:** v1.5.1 yayında, GitHub'da 2 yıldız, son 14 günde 15 görüntülenme (2 tekil ziyaretçi)

## 0. Kısa cevap

Projenin teknik tarafı paylaşmaya zaten hazır. Eksik olan şey vitrin: insanların 3 saniyede "vay" diyeceği **gerçek bir kanıt videosu**, linke tıklayanların karşılaştığı **README'nin ilk ekranı** ve **LinkedIn profili**. Hedef **en geç Çarşamba 9 Aralık'ta tek bir lansman postu**, sonraki postlar acelesiz (gün gün takvim: bölüm 8).

- **En büyük koz:** "YouTube'a 4 video yükledim, geri indirdim, 32 MB'lık dosyanın SHA-256 özeti birebir tuttu." Bu tahmin değil, ölçülmüş bir sonuç. LinkedIn'de somut sayıyla açılan postlar daha çok erişim alıyor.
- **En büyük risk:** İlk yorumlar büyük ihtimalle "bu zaten var" (yt-media-storage, Infinite Storage Glitch) ve "YouTube buna izin veriyor mu?" olacak. Bu ikisinin cevabı posta baştan yazılmalı.
- **Çerçeve:** "Bedava sınırsız bulut hilesi" değil, **"Veri YouTube'un sıkıştırmasından sağ çıkabilir mi? Ölçtüm."** Merak uyandıran kanca aynı kalıyor, işe alımcıların gözünde de mühendislik deneyi olarak duruyor.

---

## 1. Elimizde ne var, ne eksik

### Güçlü taraflar (postta kullanılacak)

| Ne | Kanıt |
|---|---|
| Gerçek YouTube gidiş-dönüşü | 32 MiB, 4 parça, 1080p'den geri indirildi, SHA-256 `C3EEFBBC…1F8277` birebir |
| Stres testi | Tek video 6/6, Video Set 4/4 tam eşleşme |
| Test kültürü | 500+ otomatik test (son tam turda 502/502) |
| Ciddi teknoloji | C++23, Qt 6, FFmpeg, libsodium (XChaCha20-Poly1305 + Argon2id), FEC, CMake/vcpkg |
| Kullanılabilir ürün | Masaüstü uygulaması, CLI, Windows installer + portable ZIP (v1.5.1) |
| Paylaşılabilir sonuç kartı | "Your file was recovered exactly" kartı, LinkedIn görseli olarak birebir uygun |
| Hazır tanıtım materyali | 3 adet 16:9 film (32-40 sn), koddan üretilmiş müzik, Remotion stüdyosu |
| Senin katkın | Git geçmişine göre `src` + `tests` altında yaklaşık 52 bin satır ekleme senin commit'lerinden, yaklaşık 30 bini upstream'den. Upstream'de kodlama/çözme, Wirehair onarım kodları, şifreleme, CLI ve basit bir Qt arayüzü zaten vardı (8 test dosyası). Senin eklediklerin: Video Set, YouTube'da ölçülmüş High Capacity profili, YouTube Test Lab, Fast Local formatı, güvenli kurtarma, baştan tasarlanmış yönlendirmeli arayüz (TR/EN), Windows paketleme ve test paketinin 26 dosyaya / 500+ teste büyümesi. **Postta katkını bu kesinlikte yaz.** |

### Eksikler (LinkedIn'den gelen ziyaretçi gözüyle)

| Eksik | Neden önemli |
|---|---|
| **Gerçek ekran kaydı yok.** Üç film de animasyon/motion graphic. | İnsanlar "çalışıyor mu?" sorusunun cevabını görmek istiyor. Animasyon reklam gibi, ekran kaydı kanıt gibi duruyor. |
| **README'nin ilk ekranında görsel yok.** TR README düz metinle başlıyor, EN README 62 KB. | LinkedIn'den gelen ziyaretçi ~10 saniye kalıyor. GIF, tek cümle ve sonuç tablosu görmezse çıkıyor. |
| **GitHub vitrini boş.** Topic yok, özel sosyal önizleme görseli yok, "Website" alanı boş, açıklama genel. | Linki LinkedIn'e yapıştırınca çıkan kart bu önizleme görselinden geliyor. Şu an GitHub'ın otomatik gri kartı çıkar. |
| **Upstream kredisi sadece README'nin en altında.** Repo GitHub'da fork olarak görünmüyor ama geçmişte Brandon Li'nin 67 commit'i var. | Biri fark edip "bu başkasının projesi" yazarsa post zarar görür. Krediyi postta önden vermek seni güçlü gösterir. |
| **Temiz makinede kurulum testi yapılmadı** (27 Ekim inceleme raporunda da kapsam dışı). | Lansmanda insanlar indirecek. İlk yorum "açılmıyor" olursa çok kötü olur. |
| **Bekleyen `.gitignore` değişikliği** iki MP4'ü (73 MB) repoya almaya hazırlanıyor. | Git geçmişine giren 73 MB sonsuza kadar kalır, klonlamayı yavaşlatır. Videolar Releases'e veya README'ye sürükle-bırak eki olarak konmalı. |
| Ekran görüntülerinde ana sayfa boş ("Henüz Video Set oluşturmadınız"). | Görsel için dolu, "yaşayan" bir durum lazım. |

---

## 2. Araştırma: 2026 sonunda LinkedIn'de ne çalışıyor

En kapsamlı veri Richard van der Blom'un 16 Kasım 2026'da yayınlanan Algorithm Insights Report güncellemesi (800 bin+ post, 25 bin kişisel profil). Rakamlar gözleme dayalı, neden-sonuç kanıtı değil. Pazarlama bloglarının rakamları birbirini sık sık tutmuyor, aşağıda çelişkiler de not edildi.

| Bulgu | Rakam | Bizim için anlamı |
|---|---|---|
| Erişimin büyük kısmını **profilin geçmişi** belirliyor | Bir analizde postlar arası erişim farkının %51'ini yazarın yakın geçmişi açıklıyor | Lansman postundan önce 2-3 hafta düzenli paylaşım yap ("ısınma"). Uzun sessizlikten sonra tek bir dev post atma. |
| **İlk satır** | Kişisel ilk satır 1,27x · sonuç/sayı ile açılış 1,18x · soru ile açılış 0,93x | "Sizce YouTube'a dosya saklanabilir mi?" diye açma. "YouTube'a 32 MB'lık dosya yükledim, geri indirdiğimde tek bit değişmemişti" diye aç. |
| Mobilde "devamını gör" kesimi | Yaklaşık 140 karakter (masaüstü ~210) | Kanca ilk 1-2 satırda bitmeli. |
| **Tamamen yapay zekâyla yazılmış postlar** | %25-35 daha az erişim. Yapay zekâ destekli ~%10 düşük. Somut detay + yaşanmış deneyim içeren postlar %14 yukarıda. | Aşağıdaki taslakları kendi sesinle yeniden yaz. Hata hikâyeleri ve gerçek rakamlar ekle. |
| **"Yorum yap / paylaş" çağrıları** | Erişim kaybettiriyor | "Yorumlara yazın" deme. Yorumu doğal olarak tetikleyen içerik kur (bkz. meydan okuma postu). |
| **Kaydetme** | Kaydetmeyi isteyen postlar 1,16x erişim. Başka bir özete göre 1 kaydetme ≈ 14-16 beğeni etkisi. | Teknik carousel "sonra bakmak için kaydet" türünde içerik. Kaydetme isteği burada doğal duruyor. |
| **Dış link** | Gövdedeki tek link medyan erişimi %18,8 düşürüyor. Linkli yorumların görünürlüğü %80'e kadar düşüyor, link yorumda gövdeye göre 3,4 kat kötü dönüşüyor, sabitlenmiş yorumu okuyucuların sadece %12'si görüyor. | "Linki yoruma koy" taktiği artık işe yaramıyor. **Gövdenin sonuna tek bir GitHub linki koy**, aynı linki profildeki Öne Çıkanlar'a ekle. |
| **Video yönü** | van der Blom (Kasım 2026): yatay video 1,22x, dikey 0,85x (dikeyin izlenme süresi daha uzun). Pazarlama blogları ise dikeyi öneriyor. | Elindeki 16:9 filmler sorun değil. Ana kanıt videosunu 16:9 çek. İstersen 4:5 kırpılmış ikinci versiyon hazırla. |
| **Altyazı** | Kaynaklar hemfikir: çoğu kişi sessiz izliyor | Altyazıyı videoya göm. İlk 3 saniyede hareket ya da yüz olsun. |
| **Görsel/belge formatları** | 5+ görselli postlar tek görselin 1,44 katı. 6-10 sayfalık belge (PDF carousel) 5 sayfa ve altına göre %27 daha ileri gidiyor, ama sonuna kadar okunma oranı %9 (2-3 sayfada %58). Ortalama tamamlanması %35'in altında kalan carousel'ler görünürlüğün %80'ine kadarını kaybedebiliyor. | Carousel 7-8 sayfa olsun ve her sayfa bir sonrakini merak ettirsin. |
| **İlk 2 saat** | Erişimin %85'i ilk 120 dakikadan sonra geliyor. Ama ilk 2 saatte etkileşim almayan postların sadece %8'i sonradan yazarın normal erişimini geçiyor. "Sihirli saat" yok. | Paylaştıktan sonra 2 saat başında ol, her yoruma içerikli cevap ver. Sonucu 24. saatte ve 7. günde ölç. |
| **Kendi postunu yeniden paylaşma** | 4-6 saat sonra yeni bağlamla 1 kez: +%15-25 erişim, eklenen erişimin %80'i yeni kişilere. İkinci tekrar zarar veriyor. | Lansman gününün akşamı en çok sorulan soruya cevap vererek bir kez repost et. |
| **Kişisel hikâye** | Yazarın ortalamasının 1,39 katı, ağ dışından %20'ye kadar daha fazla görüntülenme | "Neden bununla uğraştım, nerede tıkandım" kısmı postun kalbi olmalı. |
| **Paylaşım sıklığı** | Haftada 2-3 post, haftada 1'e göre 2,55 kat haftalık gösterim. Postlar arasında en az 12 saat. | Lansmanı tek post değil, 2-3 haftalık seri olarak planla. |
| **Hashtag** | Hashtagsiz postlar %5-10 daha iyi (tek kaynak). 10+ hashtag ciddi ceza. | 0-3 hashtag. |
| **Etkileşim grupları (pod)** | LinkedIn 2026'da resmi olarak pod'ların ve otomatik yorumların erişimini kıstığını açıkladı | Arkadaşlarına "yorum atın" grubu kurma. Gerçekten ilgilenecek 5-10 kişiye özelden "çıktı, bakarsan sevinirim" demek yeterli. |
| **Dil** | Başka dillerdeki postlar İngilizce postların ortalama 1,09 katı erişim alıyor. Dil değiştirildikten sonraki 1-2 ay 0,78x, 4. ayda toparlanıyor. | Hangi dilde paylaşıyorsan onda kal. Ağın Türkçe ise ana post Türkçe olsun. İngilizce versiyonu ikinci dalgaya (HN/Reddit) bırak. |
| **Zamanlama** | Genel veriler Salı-Perşembe, Türkiye saatiyle kabaca 10:00-15:00 diyor. van der Blom'a göre belirgin bir sihirli saat yok. | Hafta içi öğleden önce, **2 saat boyunca cevap verebileceğin** bir zaman seç. |

### Bu konu daha önce nasıl yayıldı?

- **Infinite Storage Glitch (2023):** TechRadar, Gizmodo, PC Gamer, Hackaday gibi yerlerde "YouTube'u sınırsız bulut olarak kullanmak" başlığıyla yayıldı. Yazarı bile bunun bir "parti numarası" olduğunu ve kullanım şartlarını zorlayabileceğini kabul etti.
- **yt-media-storage (Brandon Li, Şubat 2026):** Senin üzerine kurduğun proje. Hacker News'te "Show HN" olarak paylaşıldı, haberlere çıktı, şu an 927 yıldızı var. Tartışma hep aynı dört konuda döndü: verimlilik, YouTube sıkıştırmasının veriyi bozması, kullanım şartları ve hesap kapatılma riski, pratik olmaması.
- **Sonuç:** Konu kanıtlanmış biçimde ilgi çekiyor, ama "ilk ben yaptım" diyemezsin. Fark yaratacak şey senin eklediklerin: **ölçülmüş gerçek YouTube sonucu, Video Set, adım adım yönlendiren yeni arayüz, 500+ test, güvenli kurtarma.** Upstream'in kendi README'si Hacker News tartışmasına link veriyor ve zaten bir Qt arayüzü vardı. "Arayüzü ben yaptım" deme, "baştan tasarladım" de.

### YouTube kullanım şartları ne diyor?

YouTube'un şartlarında "dosya depolama" kullanımını açıkça yasaklayan bir madde yok. Ama hizmetin "sunulduğu şekliyle" kullanılması gerektiği yazıyor, otomatik araçlarla erişim kısıtlanıyor ve YouTube zarar verici bulduğu içeriği kaldırabiliyor. Yani **gri alan**. Post bunu saklamamalı. "Gerçek bir yedekleme servisi değil, bir mühendislik deneyi" cümlesi hem dürüst hem de yorumlardaki tartışmayı baştan kesiyor.

---

## 3. Hikâye ve konumlandırma

**Tek cümlelik tanım:**
> Reliquary, dosyaları video karelerine gömen, YouTube'a yükleyip geri indirdikten sonra aynı dosyayı bit-bit geri çıkaran deneysel bir C++ uygulaması.

**Postta mutlaka olması gereken 5 şey:**

1. **Somut sonuç:** 32 MB → 4 video → YouTube → geri indir → SHA-256 birebir.
2. **Nasıl:** Her 4×4 piksellik blok 1 bit taşıyor. %5 onarım verisi var. Dosya parçalara bölünüyor ve parçalar sırası karışsa bile kendini buluyor.
3. **Başarısızlık:** Yerelde kusursuz görünen ayarlar YouTube'dan dönünce bozuldu, o yüzden her rakamı gerçek yükleme-indirme turundan aldın. Bir de kendi kodunda yanlış parolanın mevcut dosyayı sıfırladığını bulup düzelttin. Bunlar "yaşanmış deneyim" sinyali.
4. **Dürüst kredi:** "Brandon Li'nin açık kaynak yt-media-storage projesini temel aldım; üzerine şunları ekledim…" Bu cümle, "bu zaten var" yorumunu övgüye çevirir.
5. **Sınır:** "Gerçek bir yedekleme servisi yerine geçmez; YouTube'un davranışı değişebilir."

**Kaçınılacak çerçeve:** "Google'ı hackledim", "sınırsız bedava bulut", "Drive'a para vermeye son". Bu çerçeve tıklama getirir ama işe alımcı ve kıdemli mühendis gözünde ters teper. Yorumlar da ToS tartışmasına boğulur.

---

## 4. Lansmandan önce yapılacaklar

### P0: Olmazsa olmaz (yaklaşık 1 hafta)

#### 4.1 Kanıt videosu (30-60 sn, gerçek ekran kaydı)

Bu, en önemli tek iş. Senaryo:

| Süre | Görüntü | Ekrandaki yazı (gömülü altyazı) |
|---|---|---|
| 0-3 sn | YouTube'da oynayan gri gürültü videosu, tam ekran. İstersen 2 saniye kendi yüzün. | **"Bu bir video değil. Bu bir dosya."** |
| 3-10 sn | Herkesin tanıyacağı bir dosyayı (kendi fotoğrafın, bir PDF, küçük bir oyun) Reliquary'ye sürükle. Video Set oluşuyor. | "32 MB'lık dosya → 4 video" |
| 10-18 sn | YouTube Studio'da 4 video ve playlist (hızlandırılmış) | "YouTube hepsini yeniden sıkıştırdı" |
| 18-30 sn | Playlist linkini yapıştır → indir → Recover → parçalara tek tek ✓ | "Geri indir, birleştir" |
| 30-40 sn | Sonuç kartı: SHA-256 MATCH. Dosyayı aç, fotoğraf görünüyor. | **"Tek bir bit bile değişmedi."** |
| 40-45 sn | Logo + `github.com/burhanbty/Reliquary` | "Açık kaynak · C++ · Windows" |

- Bekleme anlarını "⏩ 2 saat sonra" yazısıyla kes, video hızlı aksın.
- Ses olmadan da anlaşılmalı. Altyazı gömülü olsun, ayrıca SRT dosyası yükle.
- LinkedIn'e **doğrudan yükle**, YouTube linki paylaşma. Özel kapak görseli (thumbnail) seç: gürültü karesi + "Bu bir dosya" yazısı.
- Mevcut Promo-TR filminden 2-3 saniyelik geçişler eklenebilir, ama ana gövde gerçek ekran kaydı olmalı.

#### 4.2 README'nin ilk ekranı

LinkedIn'den gelen ziyaretçi kaydırmadan şunları görmeli:

1. Logo + tek cümlelik tanım
2. **GIF veya kısa MP4** (README'yi GitHub web editöründe düzenlerken dosyayı sürükleyip bırak: repoya commit edilmez. Ücretsiz planda video sınırı 10 MB.)
3. "Nasıl çalışıyor" şeması, 3 adım: Dosya → Video karesi (4×4 blok = 1 bit) → YouTube → Geri al + SHA-256
4. Sonuç tablosu: 4/4, 6/6, 500+ test
5. **İndir** rozeti/butonu (Releases), "SmartScreen uyarı verebilir" notu
6. Kredi satırı + "deneysel proje" uyarısı

Ek öneriler:

- Çarşamba lansmanı Türkçe olacağı için varsayılan README şimdilik Türkçe kalsın. **İngilizce ikinci dalgadan (HN/Reddit) önce** varsayılanı İngilizceye çevir (`README.md` → İngilizce, `README_TR.md` → Türkçe).
- 62 KB'lık İngilizce README'nin başına aynı kısa vitrini koy. Test Lab, Fast Local formatı, C API gibi detayların `docs/` altına taşınması da ikinci dalgaya kalabilir.
- Türkçe metindeki küçük yazım hatalarını düzelt ("Bizde" → "Biz de", "projesi.Youtube" → "projesi. YouTube").

#### 4.3 GitHub vitrini (GitHub web arayüzünden, 15 dakika)

- **Description:** örn. *"Store files inside video frames, upload to YouTube, recover them bit-exact. Verified SHA-256 roundtrip. C++23 · Qt 6 · FFmpeg"*
- **Topics:** `cpp`, `qt6`, `ffmpeg`, `video-encoding`, `error-correction`, `data-storage`, `youtube`, `sha256`, `libsodium`, `desktop-app`
- **Social preview (Settings → Social preview, 1280×640):** LinkedIn'de link kartı olarak çıkacak görsel bu. Önerilen: gürültü karesi + "4/4 parça · SHA-256 birebir" + logo.
- **Website alanı:** Kanıt videosunun linki veya ileride bir GitHub Pages sayfası
- Repoyu GitHub profilinde **sabitle (pin)**. Profil README'si yoksa kısa bir tane ekle.
- Release sayfasına (v1.5.1) ekran görüntüsü ve kısa video ekle.

#### 4.4 LinkedIn profili (işe alımcının indiği yer)

- **Başlık (headline):** Ne yaptığını söylesin, örn. "C++ / Qt geliştirici · Dosyaları YouTube videolarına saklayan Reliquary'nin geliştiricisi"
- **Öne Çıkanlar (Featured):** Kanıt videosu + GitHub reposu + (sonra) carousel
- **Projeler bölümü:** Reliquary, açıklama, medya, kullanılan teknolojiler
- **Hakkında:** 3-4 cümle, Reliquary'ye bir cümle ayır
- **Kapak görseli (banner):** Reliquary görsel dilinden (gürültü dokusu + logo)

#### 4.5 Temiz makinede deneme

Lansmandan önce installer'ı ve portable ZIP'i **hiç geliştirme aracı kurulmamış** bir Windows'ta dene (Windows Sandbox veya bir arkadaşın bilgisayarı). En az bir oluşturma + bir kurtarma yap. Lansmanda gelecek ilk "açılmıyor" yorumu bütün postu gölgeler.

#### 4.6 Medya dosyalarını repoya koyma

Bekleyen `.gitignore` değişikliği `Reliquary-Duyuru-TR.mp4` (45 MB) ve `Reliquary-Fragman-TR.mp4` (28 MB) dosyalarını commit edilebilir hale getiriyor. Bunları git'e alma. Release eki, README eki ya da YouTube/LinkedIn yüklemesi yeterli.

### P1: Etkiyi büyütür

#### 4.7 "Bu video bir dosya" meydan okuması

LinkedIn "yorum yap" çağrılarını cezalandırıyor, ama insanların kendiliğinden yorum yazmak isteyeceği bir şey kurmak serbest.

- YouTube'a (liste dışı ya da herkese açık) **içinde sürpriz bir dosya olan** tek bir video yükle. Örnek: küçük bir tarayıcı oyunu, gizli bir mesaj, bir görsel.
- Post: *"Bu YouTube videosunun içinde bir dosya saklı. Reliquary'yi indirip videoyu çözen ilk kişi ne bulduğunu yazsın."* Yorumlar kendiliğinden gelir, üstelik insanlar uygulamayı gerçekten dener.
- Ön koşul: Portable ZIP + 3 adımlık çözme talimatı, ve 4.5'teki temiz makine testi.

#### 4.8 Teknik carousel (PDF, 7-8 sayfa)

Başlık önerisi: **"Bir dosya YouTube'un sıkıştırmasından nasıl sağ çıkar?"**

1. Kapak: gürültü karesi + "Bu karede yaklaşık 16 KB veri var"
2. Problem: YouTube her videoyu yeniden sıkıştırıyor, pikseller değişiyor
3. Çözüm 1: Her 4×4 blok = 1 bit (yakınlaştırılmış kare)
4. 4×4 mü 8×8 mi? Kapasite ve dayanıklılık arasındaki denge
5. Çözüm 2: %5 onarım verisi (FEC). Kayıp parçalar nasıl geri geliyor?
6. Çözüm 3: Video Set. Parçalar sırası karışsa bile kendini buluyor.
7. Sonuç: 4/4 parça, SHA-256 birebir (sonuç kartı)
8. Ne öğrendim, ne başarısız oldu + GitHub

Mevcut marka dilini (koyu zemin, turkuaz/amber vurgu) ve Remotion altyapısını kullanarak üretilebilir.

#### 4.9 "Tanıtım filmini de kodla yaptım" postu

Ayrı bir "perde arkası" postu: Remotion + Python + OpenGL, 16.800 parçacık, koddan sentezlenmiş 120 BPM müzik. Geliştiriciler bu tür içerikleri seviyor. Proje hakkında ikinci, farklı bir giriş kapısı açar.

#### 4.10 İkinci dalga (İngilizce)

LinkedIn'den 1 hafta sonra: r/DataHoarder, r/cpp, r/programming ve Hacker News. HN topluluğu upstream projeyi zaten gördüğü için başlık senin farkına odaklanmalı, örn. *"Show HN: I measured whether files survive YouTube re-encoding – 4/4 parts bit-exact"*. Oradan gelen ilgi ("HN'de ana sayfaya çıktı, en sert 3 eleştiri ve öğrendiklerim") LinkedIn'de yeni bir postun konusu olur.

### P2: Sonraya kalabilir

- Kod imzalama sertifikası (SmartScreen uyarısını kaldırır, ücretli)
- GitHub Pages tanıtım sayfası
- Tarayıcıda çalışan çözücü (WebAssembly). Büyük etki yaratır ama büyük iş.
- Yeni içerik fikri: "Peki LinkedIn'in video sıkıştırmasından sağ çıkar mı?" deneyi

---

## 5. Post taslakları

> **Önemli:** Bunlar iskelet. Tamamen yapay zekâyla yazılmış postlar %25-35 daha az erişim alıyor. Cümleleri kendi konuşma dilinle yeniden yaz, kendi anılarını ve detaylarını ekle. Emoji dolu madde listelerinden (🚀✅🔥) kaçın.

### 5.1 Lansman postu (kanıt videosuyla)

Kanca seçenekleri (ilk ~140 karakter):

- **A, sonuçla açılış:** "YouTube'a 4 video yükledim. İçlerinde 32 MB'lık bir dosya vardı. Geri indirdiğimde tek bir bit bile değişmemişti."
- **B, kişisel:** "Birkaç aydır YouTube'u bir hard diske çevirmeye çalışıyorum. Sonunda işe yaradı."
- **C, merak:** "Videodaki gri gürültü aslında bir dosya."

Gövde iskeleti:

```
[Kanca: 2 satır]

YouTube, saatlerce uzunlukta video yüklememize izin veriyor. Şunu merak ettim:
bir dosyayı videonun piksellerine gömsem, YouTube'un sıkıştırmasından sağ çıkar mı?

Bunun için Reliquary'yi geliştirdim:
→ Dosyayı parçalara bölüyor, her 4×4 piksellik blok 1 bit taşıyor
→ %5 onarım verisi ekliyor, bozulan parçaları kurtarabiliyor
→ Videoların sırası ya da adı değişse bile parçaları kendisi buluyor
→ Geri çıkan dosyanın SHA-256 özeti tutmuyorsa "başarılı" demiyor

[Başarısızlık/ders: 2-3 satır. Örn: yerelde kusursuz görünen ayarlar YouTube'dan
dönünce bozuldu, o yüzden her rakamı gerçek yükleme-indirme turundan aldım.]

Sonuç: 32 MB → 4 video → YouTube → geri indir → SHA-256 birebir aynı.

Brandon Li'nin açık kaynak yt-media-storage projesini temel aldım; üzerine
Video Set, YouTube'da ölçtüğüm yüksek kapasite profili, güvenli kurtarma
ve baştan tasarlanmış bir arayüz ekledim.

Not: Bu bir mühendislik deneyi, yedekleme servisi değil. YouTube'un
davranışı her an değişebilir.

C++23 · Qt 6 · FFmpeg · libsodium · Açık kaynak (GPL-3.0)
github.com/burhanbty/Reliquary
```

- Uzunluk: 1.200-1.600 karakter
- 0-3 hashtag (örn. `#açıkkaynak #cpp`)
- Sonda "yorum yazın" deme. İstersen samimi bir soru sor: "Sizce YouTube bunu ne zaman fark eder?"

### 5.2 Carousel postu

```
Bir dosya YouTube'un sıkıştırmasından nasıl sağ çıkar?

Geçen hafta paylaştığım Reliquary'nin içini 8 sayfada anlattım:
piksel blokları, onarım verisi ve en çok zorlandığım kısım.

[2-3 satır: en ilginç teknik detay, örn. 4×4 ile 8×8 arasındaki seçim]

Sonradan bakmak isteyenler kaydedebilir.
```

### 5.3 Meydan okuma postu

```
Bu YouTube videosunun içinde bir dosya saklı.

[Video linki ya da videodan kısa bir kesit]

Reliquary ile çözmek 3 adım sürüyor:
1. Portable sürümü indir
2. "Kurtar"a video linkini yapıştır
3. Ne çıktığına bak

Bakalım ilk kim bulacak.
```

---

## 6. Yayın günü kontrol listesi

- [ ] Salı, Çarşamba veya Perşembe, saat 10:00-13:00 arası. Ondan sonraki **2 saat boyunca müsait** ol.
- [ ] Video LinkedIn'e doğrudan yüklendi. Özel kapak görseli ve altyazı (gömülü + SRT) var.
- [ ] İlk ~140 karakter kancayı taşıyor. Önizlemede "devamını gör"ün nereden kestiğine bak.
- [ ] Gövdenin sonunda tek GitHub linki var. Repo sosyal önizleme görseli ayarlandı.
- [ ] 0-3 hashtag. Toplu etiketleme yok. Sadece gerçekten katkısı olanları etiketle.
- [ ] İlk 2 saatte her yoruma **içerikli** cevap ver (rakam, detay, teşekkür). Tek kelimelik "teşekkürler" yerine soruyu genişlet.
- [ ] 4-6 saat sonra **bir kez** kendi postunu yeni bağlamla paylaş (örn. "En çok sorulan soru YouTube'un buna izin verip vermediğiydi, cevabım şu…"). İkinci kez yapma.
- [ ] 24 saat boyunca başka post atma (en az 12 saat ara).
- [ ] Sonucu 24. saatte ve 7. günde ölç (gösterim, ağ dışı oran, kaydetme, profil ziyareti, GitHub trafiği ve yıldız).
- [ ] Etkileşim grubu ya da otomatik yorum kullanma. 5-10 yakın kişiye özelden haber vermek yeterli.

---

## 7. Gelecek yorumlara hazır cevaplar

| Muhtemel yorum | Cevabın özü |
|---|---|
| "YouTube buna izin veriyor mu?" | Şartlarda depolamayı açıkça yasaklayan bir madde yok, ama YouTube videoyu kaldırabilir, davranışı değişebilir. Bu yüzden bir yedekleme servisi değil, bir deney. Yüklemeler elle yapılıyor, liste dışı öneriyorum. |
| "Bu zaten var (Infinite Storage Glitch / yt-media-storage)" | Evet, yt-media-storage'ı temel aldım ve kredisini verdim. Benim eklediğim: Video Set, gerçek YouTube'da ölçülmüş High Capacity profili, güvenli kurtarma, baştan tasarlanmış arayüz, test paketinin 500+ teste büyümesi. |
| "Çok verimsiz değil mi?" | Evet. 1080p bir kare 4×4 blokla ham olarak yaklaşık 16 KB taşıyor. 32 MB yaklaşık 1,5 dakikalık video ediyor *(gerçek süreyi kendi Video Set'inden ölçüp yaz)*. Amaç verim değil, verinin kayıplı sıkıştırmadan bit-bit sağ çıkıp çıkamayacağını ölçmekti. |
| "Neden Google Drive / S3 değil?" | Gerçek yedek için onları kullanın, README de bunu söylüyor. Bu proje hata düzeltme ve kayıplı kanallar üzerine bir deney. |
| "Şifreleme var mı?" | Opsiyonel: libsodium, XChaCha20-Poly1305 + Argon2id. |
| "Mac/Linux?" | Şimdilik Windows. Çekirdek C++ ve CMake, port edilebilir. |
| "Kaç GB yükledin?" | Gerçek YouTube testi 32 MiB, 4 parça. Daha büyüğünü test etmeden iddia etme. |

---

## 8. Hızlı takvim: Çarşamba 9 Aralık lansmanı

Hedef: **en geç Çarşamba tek bir lansman postu.** Carousel, meydan okuma ve perde arkası postları lansmandan sonraya kaldı. 2-3 haftalık "ısınma" dönemine vakit yok. Bu erişimi biraz düşürebilir, ama içerik güçlü olduğu için kabul edilebilir.

| Gün | Claude | Sen | Senin süren |
|---|---|---|---|
| **Cumartesi-Pazar** | README ilk ekranı (TR + EN), GitHub sosyal önizleme görseli, LinkedIn kapak görseli, video kapak görseli, post taslağı, video kurgu betiği | Tanınır bir dosya seç (kendi fotoğrafın, 1-5 MB). Reliquary ile Video Set oluştur, bunu yaparken ekranı kaydet (Win + Alt + R). Videoları YouTube'a **liste dışı** yükle, tek playlist'e koy. Pazartesiye kadar 1080p işlenmiş olur. | ~20 dk |
| **Pazartesi** (ana gün) | Ham kayıtları kurgula: kes, hızlandır, altyazıyı göm, bitiş kartı ekle. README'yi onayınla commit + push. GitHub açıklaması ve topic'ler. Windows Sandbox'ta temiz kurulum testi. | Kurtarma kısmını kaydet: playlist linki → indir → kurtar → SHA eşleşti → dosyayı aç. README'ye göz at. Sosyal önizlemeyi GitHub Settings'ten yükle. LinkedIn başlığını ve Öne Çıkanlar'ı güncelle. | ~1,5 saat |
| **Salı** | Post metnine ve videoya son kontrol | Post metnini kendi sesinle yeniden yaz. Videoyu izle, düzeltme iste. *Her şey Pazartesi akşamı hazırsa lansmanı Salı 10:00'a çekebilirsin.* | ~45 dk |
| **Çarşamba** | — | **10:00 lansman.** 10:00-12:00 arası çevrimiçi ol, her yoruma cevap ver. 15:00-16:00 arası bir kez yeni bağlamla repost et. | 2,5 saat |

### Hazırlanan dosyalar (yerelde, hiçbiri yüklenmedi)

| Dosya | Ne için |
|---|---|
| `assets/readme/reliquary-hero-tr.png`, `-en.png` | README'lerin en üstündeki görsel. README'de görünmesi için commit edilmeleri gerekiyor. |
| `media/linkedin/github-social-preview-1280x640.png` | GitHub → Settings → Social preview |
| `media/linkedin/linkedin-banner-tr-1584x396.png` (ve `-en`) | LinkedIn profil kapak görseli |
| `media/linkedin/video-kapak-tr-1920x1080.png` | LinkedIn videosunun özel kapak görseli (thumbnail) |
| `media/linkedin/video-bitis-karti-tr-1920x1080.png` | Videonun son 4 saniyesi |
| `tools/linkedin/make_visuals.py` | Yukarıdaki görselleri yeniden üretir |
| `tools/linkedin/edit_video.py` + `kurgu.ornek.json` | Ham kayıtlardan kanıt videosunu kurgular: gürültü karesi açılışı, hızlandırma, gömülü altyazı, bitiş kartı, müzik ve LinkedIn için `.srt` |

**Ham kayıtlar:** `media/linkedin/ham/` klasörüne şu adlarla koy (Win + Alt + R kaydı `Videolar\Yakalamalar` altına düşer):

1. `1-olustur.mp4`: Fotoğrafı Reliquary'ye ver, Video Set oluşsun
2. `2-youtube.mp4`: YouTube Studio'da yüklenen videolar ve playlist
3. `3-kurtar.mp4`: Playlist linkini yapıştır → indir → kurtar → SHA-256 eşleşti ekranı
4. `4-ac.mp4`: Kurtarılan fotoğrafı aç

Kesme noktaları ve altyazılar `kurgu.ornek.json` içinde. Kayıtları izledikten sonra süreleri güncelleyip şunu çalıştırmak yeterli:

```powershell
python tools/linkedin/edit_video.py tools/linkedin/kurgu.ornek.json
```

### Lansmandan sonra (acele yok)

| Ne zaman | Post |
|---|---|
| Lansmandan 2-3 gün sonra | Carousel: "Bir dosya YouTube'un sıkıştırmasından nasıl sağ çıkar?" |
| Sonraki hafta | Meydan okuma: "Bu YouTube videosunun içinde bir dosya saklı" |
| Sonraki hafta | Perde arkası: "Tanıtım filmini de kodla yaptım" |
| 2-3 hafta sonra | İngilizce ikinci dalga (HN/Reddit), ardından "öğrendiklerim" postu |

---

## 9. Yapılmayacaklar

- "Google'ı hackledim", "sınırsız bedava bulut" gibi tık tuzağı çerçeveler
- Upstream projeyi gizlemek veya küçümsemek
- Test etmediğin büyüklükleri iddia etmek
- Linki yoruma koymak, "yorum yazın / paylaşın" demek, 10+ hashtag
- Yapay zekânın yazdığı metni olduğu gibi yapıştırmak
- MP4'leri git geçmişine eklemek
- Lansmandan hemen önce uzun süre sessiz kalıp tek bir dev post atmak

---

## Kaynaklar

- [Pettauer: van der Blom Algorithm Insights Report, Kasım 2026 güncellemesi (kişisel profiller)](https://pettauer.net/en/linkedins-2026-algorithm-update-what-the-november-report-means-for-personal-profiles/)
- [Melanie Goodman: LinkedIn Algorithm 2026, reach ve topic authority](https://melaniegoodmanlinkedinconsultant.substack.com/p/linkedin-algorithm-2026-reach-topic-authority)
- [Forbes: 1,3 milyon post üzerinden 7 LinkedIn algoritma bulgusu (26 Kasım 2026)](https://www.forbes.com/sites/jodiecook/2026/11/26/7-linkedin-algorithm-secrets-uncovered-by-studying-13-million-posts/) — erişim engelli, ikincil özetlerden alıntılandı
- [Leoni Consulting: LinkedIn's Algorithm in 2026](https://www.leoniconsultinggroup.com/blog/linkedin-algorithm-2026-what-drives-reach-now)
- [LinkedIn: Supporting Authentic Content and Conversations (2026)](https://news.linkedin.com/2026/authentic-content-and-conversations)
- [Dataslayer: LinkedIn Algorithm 2026, Documents/Video](https://www.dataslayer.ai/blog/linkedin-algorithm-february-2026-whats-working-now)
- [Tryordinal: LinkedIn link penalty study](https://www.tryordinal.com/blog/linkedin-link-penalty-study)
- [ContentIn: Should you put links in LinkedIn posts?](https://contentin.io/blog/should-you-put-links-in-linkedin-posts/)
- [Ligo Social: LinkedIn video post best practices 2026](https://ligosocial.com/en/blog/linkedin-video-post-best-practices)
- [Opus: LinkedIn video caption best practices 2026](https://www.opus.pro/blog/linkedin-video-caption-subtitle-best-practices)
- [AuthoredUp: LinkedIn video posts](https://authoredup.com/blog/linkedin-video-posts)
- [Medium: LinkedIn "see more" cutoff](https://medium.com/@artyom.shimanski/the-linkedin-see-more-cutoff-why-210-characters-decide-your-posts-fate-bc05bf211e0f)
- [Sprout Social: Best times to post on LinkedIn 2026](https://sproutsocial.com/insights/best-times-to-post-on-linkedin/)
- [SlateGit: Project launch on LinkedIn for recruiters](https://slategit.com/blog/how-to-post-a-project-launch-on-linkedin-for-recruiters)
- [DEV: Debugging LinkedIn, 300 to 30k](https://dev.to/linards_liepenieks/debugging-linkedin-300-to-30k-4j7c)
- [PC Gamer: YouTube as infinite cloud storage (ISG)](https://www.pcgamer.com/this-hack-lets-you-use-youtube-as-infinite-cloud-storage)
- [Hackaday: YouTube as infinite file storage](https://hackaday.com/2023/02/21/youtube-as-infinite-file-storage/)
- [WinBuzzer: GitHub tool turns files into video (Şubat 2026)](https://winbuzzer.com/2026/02/16/github-tool-turns-files-video-youtube-storage-xcxwbn/)
- [PulseBeat02/yt-media-storage](https://github.com/PulseBeat02/yt-media-storage)
- [YouTube Hizmet Şartları](https://www.youtube.com/t/terms)
