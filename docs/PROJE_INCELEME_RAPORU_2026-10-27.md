# Reliquary / VidStoreX — ayrıntılı proje incelemesi

**Tarih:** 27 Ekim 2026 · **İncelenen HEAD:** `f40ddb5952f376aeaf89ca1109960b0de45a2b4b` · **Sürüm:** 1.5.0

## 1. Genel değerlendirme

Reliquary, dosyayı videoya dönüştüren bir prototipin ötesine geçmiş. Video Set planlama, gömülü kimlik bilgileri, yerel geri çözme, SHA-256 doğrulaması, devam ettirilebilir kurtarma, Qt arayüzü, CLI, C API ve Windows paketleme altyapısı birlikte bulunuyor. En güçlü tarafı, özellikle Video Set akışında doğruluğu kullanıcıya gösterilen bir durumdan çıkarıp ölçülebilir bir sonuca bağlaması.

**Önerim: Bir sonraki geliştirme döneminin ana hedefi güvenilir kurtarmayı bütün çalışma yollarında aynı seviyeye getirmek olmalı.** Daha yüksek kapasite ve yeni otomasyonlardan önce, mevcut dosyayı koruma, eksik çıktıyı reddetme, dosya kimliği doğrulaması ve Windows dosya yolu desteği tamamlanmalı.

Bu önerinin somut gerekçesi var: Mevcut 502 testin tamamı uygun ortamda geçti; buna rağmen inceleme için hazırlanan sentetik kontroller eski tek-video yolunda veri kaybı ve yanlış başarı durumları üretti. Test sayısı yüksek, ancak önemli olumsuz senaryolar hâlâ kapsam dışında.

### Kısa öncelik listesi

| Sıra | İş | Öncelik | Kanıt durumu |
|---|---|---|---|
| 1 | Başarısız kurtarmada mevcut hedef dosyayı korumak | P1 | C API üzerinden yeniden üretildi |
| 2 | Son-parça işareti olmayan eski videoyu başarılı saymamak; tam hash güvencesini açıkça ayırmak | P1 | C API üzerinden yeniden üretildi |
| 3 | Çözücüde farklı dosya kimliklerinin karışmasını engellemek | P1 | Çekirdek çözücüde yeniden üretildi |
| 4 | Paket alanlarına ve bellek kullanımına üst sınır koymak | P1 | Kaynak kodda doğrulandı; bellek tüketme testi yapılmadı |
| 5 | Windows UTF-8 / Unicode dosya yollarını düzeltmek | P1 | Sentetik Türkçe dosya adıyla yeniden üretildi |
| 6 | PR ve ana dal CI akışında testleri çalıştırmak | P1 | Workflow dosyasında doğrulandı |
| 7 | Dağıtımda CPU uyumluluğunu açık ve denetlenebilir yapmak | P1 | Derleme bayraklarında doğrulandı; eski CPU testi yapılmadı |
| 8 | Deneysel YouTube Sync ağ hatalarını ve istek eşleştirmesini düzeltmek | P2 | Kaynak kodda doğrulandı; gerçek hesapla denenmedi |
| 9 | OAuth callback ayrıştırmasını dayanıklı yapmak | P2 | Ayrıştırıcının exception üretmesi yeniden üretildi; GUI çökmesi denenmedi |
| 10 | OpenMP hata bayraklarındaki veri yarışlarını kaldırmak | P2 | Kaynak kodda doğrulandı; yarış algılayıcısı çalıştırılmadı |
| 11 | Test/paket kanıtlarını bütün girdilere bağlamak | P2 | Paketleme betiklerinde doğrulandı |
| 12 | Büyük arayüz dosyasını iş akışlarına göre ayırmak | P2 | Kaynak envanteriyle doğrulandı |

P1: veri doğruluğu, veri güvenliği veya temel kullanılabilirlik için öncelikli. P2: dayanıklılık ve sürdürülebilirlik için önemli. Bu sıralama geliştirme önerisidir; güvenlik sertifikası veya tam tehdit analizi değildir.

## 2. İncelemenin kapsamı ve doğrulama sınırları

İnceleme; proje belgelerini, CMake hedeflerini, kodlama/kurtarma çekirdeğini, kriptografiyi, Video Set ve Instant Recovery akışlarını, deneysel OAuth/yükleme kodunu, arayüz ile backend sınırlarını, test tanımlarını, CI ve Windows paketleme betiklerini kapsadı. Büyük dosyalarda özellikle kritik iş akışları ve hata yolları incelendi; bütün satırlar için eksiksiz denetim iddiası yok.

- Başlangıçta çalışma ağacı temizdi. Uygulama kaynakları ve ayarları değiştirilmedi.
- Üçüncü taraf `src/libs` hariç, `src` kökündeki 75 C++ kaynak/başlık dosyasında toplam **44.030 satır** var. `tests/test_*.cpp` envanteri **25 dosya** içeriyor.
- Hazır `build-package-final-x64` test derlemesi kullanıldı; bütün proje yeniden derlenmedi. Mevcut kaynak özeti eski test kaynak damgasıyla eşleşiyor: `AC304EF67DD0EBCFC1CCDCD52AD760835081B19D9099164FC9CCBA60F7E231BB`.
- Bu eşleşme kaynak sürekliliğine ilişkin kanıttır; bütün derleyici/dependency girdilerinin yeniden üretildiği anlamına gelmez.
- İlk kısıtlı ortam turu: **436 geçti / 66 başarısız**, 223,51 saniye. Geçici klasör erişimi, yerel sahte HTTP, pano ve bir zaman eşiği sorunu görüldü. Bu tur tek başına 66 ürün hatası olarak yorumlanmamalı.
- Çalışma alanında ayrılmış TEMP/TMP ve gerekli yerel erişimle yapılan ikinci tam tur: **502/502 geçti**, 125,20 saniye. Test kodu değiştirilmedi. İlk turun günlüğü de korundu.
- Sentetik inceleme programı mevcut çekirdek ve C API kütüphanelerine bağlanarak ayrıca derlendi. Yalnız bu inceleme için oluşturulmuş dosyaları kullandı.
- Gerçek YouTube yükleme/indirme turu, kişisel OAuth hesabı, yeni kurulum/kaldırma, temiz Windows makinesi veya eski işlemci testi yapılmadı. GitHub CI/release durumu canlı sorgulanmadı. Push, commit, tag veya yayın yapılmadı.

Kanıtlar: [ilk test turu](C:/Users/Burhan/VidStoreX/build-review-20261027/ctest.log), [ikinci test turu](C:/Users/Burhan/VidStoreX/build-review-20261027/ctest-normal-temp.log), [sentetik kontrol kaynak kodu](C:/Users/Burhan/VidStoreX/build-review-20261027/review_probe.cpp), [sentetik kontrol sonuçları](C:/Users/Burhan/VidStoreX/build-review-20261027/probe-results.txt). `build-review-20261027` derleme dizini Git tarafından yok sayılır; bu kanıtların kalıcı paylaşımı için ayrıca seçilmesi gerekir.

## 3. Sistemin mimarisi ve güçlü tarafları

| Katman | Mevcut sorumluluk | Değerlendirme |
|---|---|---|
| Çekirdek | Parçalama, FEC, DCT/blok kodlama, video, şifreleme | İşlevsel ve farklı modları destekliyor; eski çözücü sertleştirilmeli |
| C API / CLI | Dış çağrı sınırı, seçenekler, planlama ve işlemler | Ortak altyapı iyi; hata ve dosya yolu sözleşmesi netleşmeli |
| Video Set | Büyük kaynağı bağımsız videolara bölme, gömülü kimlik, toplama | Projenin en olgun güvenilirlik katmanı |
| Qt arayüz | Sihirbaz, ilerleme, son işler, sonuç kartı | Süreç ayrımı ve dürüst ilerleme iyi; sorumluluklar fazla merkezî |
| YouTube Sync | OAuth, playlist, resumable upload, processing | Deneysel kalması doğru; ağ durum makinesinde açıklar var |
| Paketleme | Runtime, lisans, PE/icon, kurulum, hash ve kanıt | Ayrıntılı; sürüme ve sabit test sayısına fazla bağlı |

Korunması gereken tasarım kararları:

1. **Video Set kimliği dosya adına veya playlist sırasına bağlı değil.** Gömülü envelope; set/parça kimliği, aralık ve hash taşıyor. Yeniden adlandırma ve karışık sıralama için doğru temel.
2. **Video Set'te nihai dosya hash kontrolünden sonra yayımlanıyor.** Parça hashleri, devam edilen aralıkların yeniden doğrulanması ve bütün dosyanın SHA-256 kontrolü birbirini tamamlıyor. [Kurtarma yolu](C:/Users/Burhan/VidStoreX/src/video_set_cli.cpp:1023).
3. **Fast Local kendi dosya hashini doğruluyor ve geçici çıktı kullanıyor.** Bu davranış eski çözücü için de örnek alınabilir. [Hash kontrolü](C:/Users/Burhan/VidStoreX/src/fast_local_codec.cpp:447).
4. **Kriptografide hazır libsodium kullanılıyor.** Argon2id ve XChaCha20-Poly1305 seçilmiş; yeni bir şifreleme algoritması tasarlamaya gerek yok. Windows OAuth bilgileri DPAPI ile korunuyor. Bu, bütün bellek kopyalarının güvenli silindiği veya biçimin bağımsız güvenlik denetiminden geçtiği anlamına gelmez.
5. **GUI uzun işleri çocuk süreçlerle yürütebiliyor.** Video Set'in işlem kimlikli JSONL ilerleme kanalı ve eski olayları reddetmesi değerli. Bilinmeyen toplam için sahte yüzde üretilmemesi korunmalı.
6. **Normal playlist akışı OAuth'a bağımlı değil.** Elle yükleme ve kullanıcı tarafından başlatılan indirme, deneysel entegrasyon bozulsa da temel ürünü kullanılabilir tutuyor.
7. **Testler yalnız birim testlerinden oluşmuyor.** CLI, GUI, farklı DPI, manifest, bozuk veri ve kurtarma akışları da var. Eksik olan, aşağıdaki özel hata senaryolarının regresyon kapsamına alınması.

## 4. Öncelikli teknik bulgular

### B1 — Yanlış şifre mevcut hedef dosyayı sıfırlayabiliyor

**P1 · Yeniden üretildi.** Eski `Decoder::write_assembled_file`, şifre çözme doğrulamasından önce hedefi doğrudan `std::ofstream` ile açıyor. Bu açılış mevcut içeriği kesiyor. Daha sonra şifre çözme başarısız olsa bile önceki veri geri gelmiyor. [Dosya açılışı](C:/Users/Burhan/VidStoreX/src/decoder.cpp:557), [API çağrısı](C:/Users/Burhan/VidStoreX/src/media_storage_api.cpp:994).

Sentetik C API sonucu: doğru şifreyle kodlama `MS_OK=0`; yanlış şifreyle çözme `MS_ERR_DECODE_FAILED=5`; önceden 18 bayt olan hedef **0 bayta düştü**. Düşük seviyeli çözücü kontrolünde de aynı sonuç alındı. Bu bulgu eski tek-video yolu içindir; Video Set ve Fast Local'deki güvenli yayımlama davranışını genellemez.

**Öneri:** Hedef dizinde geçici dosyaya yaz; şifre çözme, bütünlük, yazma/flush/close ve iptal kontrollerini tamamla; yalnız başarıda atomik olarak yayımla. Mevcut hedefin değiştirilmesi ayrıca açık overwrite politikasına bağlı olsun.

**Kabul testi:** Yanlış şifre, bozuk veri, iptal, disk dolması ve yazma hatasında mevcut hedefin baytları aynı kalmalı. Başarısız iş yeni bir final dosyası bırakmamalı.

### B2 — Eski tek-video yolunda tamamlanmamış veri başarılı sayılabiliyor

**P1 · Yeniden üretildi.** `LastChunk` görülmezse beklenen parça sayısı `max_chunk_index + 1` üzerinden tahmin ediliyor. Böylece videoda görülen ilk parçalar kendi içinde tamamsa, devamının eksik olduğu anlaşılmadan başarı dönülebiliyor. [Beklenen sayı hesabı](C:/Users/Burhan/VidStoreX/src/media_storage_api.cpp:971).

Kontrolde son-parça bayrağı olmayan, yalnız sıfırıncı parçayı içeren sentetik video üretildi. `ms_decode` **MS_OK** döndürdü ve 1.024 bayt çıktı yazdı. Bu, sonu eksik bir arşivi reddetme garantisinin bulunmadığını gösteriyor.

Bu yol ayrıca gömülü kaynak tam-dosya SHA-256 değeriyle karşılaştırma yapmıyor. Parça CRC'sinin geçmesi veya kurtarılan dosyanın hashinin hesaplanabilmesi, beklenen kaynak hashine eşitliğin kanıtı değildir. Fast Local ve Video Set'teki hash güvencesiyle aynı başarı ifadesi kullanılmamalı.

**Öneri:** Yeni biçimde toplam boyut, toplam parça sayısı ve kaynak hashini zorunlu kıl. Mevcut biçimde son işaret yoksa açık bir eksiklik sonucu dön. Eski, kaynak hashi içermeyen videolar için ayrı bir “çözüldü, kaynak hash doğrulaması mevcut değil” durumu tanımla. Kullanıcı elindeki güvenilir kaynak hashini verebilsin. Format değişiklikleri sürümlenmeli ve eski okuyucu uyumluluğu açıkça test edilmeli.

**Kabul testi:** İlk/orta/son bölüm kesilmesi ve terminal işaret eksikliğinde sessiz başarı olmamalı. “Exact” yalnız beklenen hashle eşleşmede kullanılmalı.

### B3 — Farklı dosyalara ait paketler aynı çözücüde birleşebiliyor

**P1 · Yeniden üretildi.** İlk paketin `file_id` değeri kaydediliyor; sonraki paketlerin aynı kimliğe ait olması iki `process_packet` yolunda da zorunlu tutulmuyor. [Span yolu](C:/Users/Burhan/VidStoreX/src/decoder.cpp:327), [DecodedPacket yolu](C:/Users/Burhan/VidStoreX/src/decoder.cpp:373).

Kontrolde A kimlikli dosyanın sıfırıncı parçası ve B kimlikli dosyanın birinci parçası tek çözücüye verildi. `assemble_file(2)` **2.048 bayt birleşik çıktı kabul etti**. CRC'si doğru bir paketin doğru dosyaya ait olması ayrıca kontrol edilmeli.

**Öneri:** Dosya kimliğini sabitle; farklı kimliği reddet veya açıkça ayrı bir çözücüye yönlendir. Her parça için `chunk_size`, `original_size`, `symbol_size`, `k`, sürüm ve ilgili bayrakların tutarlılığını da doğrula.

**Kabul testi:** Karışık kimlik, aynı indekste farklı geometri ve çelişen son-parça bildirimleri iki overload'da da reddedilmeli.

### B4 — Güvenilmeyen paket alanları doğrudan bellek boyutunu etkiliyor

**P1 · Statik bulgu.** CRC kontrolünden sonra `chunk_index`, `active_decoders.resize(chunk_index + 1)` ve `completed_chunks` boyutlandırmasını yönlendiriyor. Mantıklı indeks, parça boyutu, FEC parametresi ve toplam bellek sınırları bu sınırda görünmüyor. [Ayrıştırma](C:/Users/Burhan/VidStoreX/src/decoder.cpp:270), [boyutlandırma](C:/Users/Burhan/VidStoreX/src/decoder.cpp:337).

Çok büyük indeks bellek tüketimine yol açabilir; en büyük 32-bit değerde `+1` taşması da ayrıca ele alınmalı. Video Set envelope kontrolleri, envelope okunmadan önce çalışan düşük seviyeli çözücünün bu sınırını kapatmıyor. Gerçek bir dış dosyayla çökme veya istismar testi yapılmadı.

**Öneri:** Ayrıştırmadan sonra tek merkezî semantik doğrulama uygula. Taşma kontrolü, desteklenen sembol/parça boyutları, `k` ilişkisi, payload uzunluğu, toplam parça ve bellek bütçesi zorunlu olsun. İndekse göre sınırsız vektör büyütmek yerine doğrulanmış sınır veya bütçeli bir yapı kullan. Ardından paket/envelope/manifest okuyucuları için fuzz testleri ve uygun derleyicide sanitizer çalışmaları ekle.

### B5 — Windows Türkçe dosya yollarında gerçek kullanım hatası var

**P1 · Yeniden üretildi.** Sentetik `şifreli-çalışma.bin` dosyası Windows'un Unicode yoluyla oluşturuldu ve mevcut olduğu doğrulandı. Aynı yol UTF-8 olarak C API'ye verildiğinde `ms_encode` **MS_ERR_FILE_NOT_FOUND=2** döndürdü. GUI de bazı API çağrılarında `QString::toStdString()` kullanıyor. [GUI sınırı](C:/Users/Burhan/VidStoreX/src/drive_manager_ui.cpp:346).

Dosya okuyucusunda dar karakterli `ifstream` ve `CreateFileA` bulunuyor. Sorun yalnız görünen dosya adını temizlemekle çözülemez; metadata Unicode desteği ile gerçek disk erişimi ayrı konular. [Okuyucu](C:/Users/Burhan/VidStoreX/src/chunker.cpp:83).

**Öneri:** C API'nin UTF-8 sözleşmesini tanımla; girişte açık dönüşüm yap; Windows dosya erişiminde `std::filesystem::path` ve wide API kullan. FFmpeg sınırındaki yol aktarımını da uçtan uca kontrol et. CLI argümanlarının Windows'tan alınışı ayrıca incelenmeli.

**Kabul testi:** Türkçe karakterli klasör/kullanıcı/dosya adı, boşluk, emoji, uzun yol ve ASCII dosya adıyla encode → scan → recover denenmeli. Yerel kod sayfasına bağımlı başarı yeterli sayılmamalı.

### B6 — Mevcut geniş test paketi ana CI tarafından çalıştırılmıyor

**P1 · Workflow'da doğrulandı.** Ana Windows akışı `BUILD_TESTS=OFF` ile yapılandırılıyor. Derleme ve GUI smoke var; `ctest` adımı yok. Deneysel platform akışında da testler kapalı. [Ana workflow](C:/Users/Burhan/VidStoreX/.github/workflows/build.yml:99).

**Öneri:** Üretim paketini test hook'ları kapalı tutarak ayrı bir test build/job ekle. PR'da çekirdek, kripto, bozuk girdi ve CLI testleri; ana dalda tam GUI dahil paket çalışsın. Test sonuçları ve hata günlükleri saklansın. Başlangıç aşamasında tek güvenilir Windows test job'u yeterli; bütün platformları birden genişletmek zorunlu değil.

**Kabul testi:** Bilerek bozulan bir kurtarma regresyon testi PR kontrolünü başarısız yapmalı. Test sayısı dinamik olarak raporlanmalı, sıfır test çalışması başarı sayılmamalı.

### B7 — “Windows x64” dağıtımında gizli AVX2 gereksinimi var

**P1 · Derleme ayarında doğrulandı.** MSVC x86/x64 hedeflerinde çekirdek ve GUI'ye `/arch:AVX2` veriliyor. Diğer derleyicide çekirdek `-march=native` ile derleniyor. Bu, dağıtım ikilisini derleme makinesinin/ISA seçiminin özelliklerine bağlayabilir. [Bayraklar](C:/Users/Burhan/VidStoreX/CMakeLists.txt:148).

Microsoft, ISA uzantıları kullanan koddan önce işlemci desteğinin kontrol edilmesini öneriyor. Bu projede incelenen uygulama katmanında buna karşılık gelen runtime seçim yolu görünmüyor. Eski bir CPU'da hata yeniden üretilmedi; önceki başka-PC sorununu buna bağlamak için kanıt yok. [MSVC /arch belgesi](https://learn.microsoft.com/en-us/cpp/build/reference/arch-x64?view=msvc-170).

**Öneri:** Dağıtım hedefi için taşınabilir taban ISA; hızlandırılmış fonksiyonlar için ayrı derleme ve runtime dispatch kullan. Daha küçük bir ilk adım olarak taşınabilir ve AVX2 sürümleri açıkça ayırmak mümkün. Minimum CPU gereksinimi preflight ve belgelerde görünür olmalı. Kurulumun açılması kadar gerçek kodlama/kurtarma yolları da test edilmeli.

### B8 — YouTube Sync ağ durumları eksik bağlanmış

**P2 · Statik bulgular.** [Ağ servisi](C:/Users/Burhan/VidStoreX/src/youtube_network_service.cpp:11), [GUI yanıt yönlendirmesi](C:/Users/Burhan/VidStoreX/src/drive_manager_ui.cpp:2550).

- HTTP durum kodu oluşmadan gelen ağ hatası `networkFailed` yayıyor; uygulama kodunda bu sinyalin GUI'ye bağlantısı görünmüyor. Bu durumda aktif iş ve kontroller beklemede kalabilir.
- Kanal bilgisi, playlist ve yükleme yanıtları ortak `responseReady` sinyalinden geçiyor. Yanıtta istek/işlem kimliği yok; GUI o andaki `youtubeSyncOperation` değerine göre yorumluyor. Token yenileme sonrasında kanal sorgusu ile yeni sync işinin örtüşmesi yanlış yanıt yorumlamaya açık.
- `QNetworkRequest` / manager için açık transfer timeout'u ve uygulama işi için toplam süre bütçesi tanımlanmıyor. Qt timeout API sunuyor; davranış kullanılan Qt sürümü ve bağlantı koşullarıyla birlikte belirlenmeli. [Qt ağ belgesi](https://doc.qt.io/qt-6/qnetworkaccessmanager.html).
- Sidecar'dan okunan session URI ve video yolu için set dizini/izinli hedef kontrolü güçlendirilmeli. Mevcut set-ID kontrolü tek başına sidecar'ın bütün alanlarını güvenilir yapmaz.

**Öneri:** Her isteğe operation/request ID ver; yanıtı gönderildiği bağlamla eşleştir; iptal edilmiş işten gelen yanıtı yok say. Ağ hatasını durum makinesinde tanımlı bir sonuç yap. Timeout, iptal, 401, 403, 429, 5xx ve yeniden başlama senaryolarını yerel fake HTTP ile test et. Gerçek OAuth hesabı bu düzeltmelerin ilk testi için gerekli değil.

### B9 — OAuth callback hatası Qt slot'undan dışarı taşabiliyor

**P2 · Ayrıştırıcı davranışı yeniden üretildi.** `%GG` gibi hatalı yüzde kodlaması `parse_oauth_callback` içinde exception üretiyor. `acceptCallback` içindeki `readyRead` lambda'sı bunu yakalamıyor. [Callback](C:/Users/Burhan/VidStoreX/src/youtube_network_service.cpp:58), [ayrıştırıcı](C:/Users/Burhan/VidStoreX/src/youtube_auth.cpp:29).

Qt, signal-slot mekanizmasıyla çağrılan slot'tan yakalanmadan exception çıkmasını tanımsız davranış olarak belgeliyor. Bu incelemede GUI'ye hatalı HTTP göndererek çökme denenmedi. [Qt exception belgesi](https://doc.qt.io/qt-6/exceptionsafety.html).

Ayrıca tek `readAll()` çağrısında HTTP istek satırının tamamının gelmesi varsayılıyor; geçersiz ilk istekte listener kapanıyor. Parçalı TCP, boş istek, yanlış state ve tekrar callback için daha sağlam bir sınır gerekli.

**Öneri:** Boyut ve süre sınırlı HTTP istek tamponu; tam başlık/istek satırı gelmeden ayrıştırmama; slot içinde exception yakalama; geçersiz isteği reddederken geçerli yetkilendirme denemesini gereksiz kapatmama; socket yaşam döngüsünü açık yönetme.

### B10 — OpenMP hata yollarında ortak `bool` veri yarışı var

**P2 · Statik bulgu.** `batch_error` ve `decrypt_error`, paralel döngülerde atomik olmayan ortak `bool` olarak okunup yazılıyor. [Encode](C:/Users/Burhan/VidStoreX/src/media_storage_api.cpp:711), [stream encode](C:/Users/Burhan/VidStoreX/src/media_storage_api.cpp:1090), [decrypt](C:/Users/Burhan/VidStoreX/src/decoder.cpp:583).

Normal başarı yolunun testten geçmesi, hata sırasında eşzamanlı erişimi güvenli kılmaz. Atomik bayrak, OpenMP reduction veya iş parçacığına özel hata toplama kullanılmalı. Hata enjeksiyonu ile birden fazla worker'ın aynı anda başarısız olduğu yol test edilmeli. `assemble_file` içindeki paralel şifre çözmede exception davranışı da aynı çalışma kapsamında düzenlenmeli.

### B11 — Paketleme kanıtı güçlü, ancak girdileri eksik kapsıyor

**P2 · Betiklerde doğrulandı.** Kaynak özeti `CMakeLists.txt`, `src`, `include`, `tests`, ikon ve RC şablonunu kapsıyor. `vcpkg.json`, çeviri katalogları ve diğer paketleme betikleri özete dahil değil. Bu girdilerin değişmesi test kanıtını otomatik olarak geçersiz kılmıyor. [Özet betiği](C:/Users/Burhan/VidStoreX/packaging/windows/source-digest.ps1:3).

Paketleme ayrıca sürüm 1.5.0 ve **502/502** metnine sabit bağlı. Yeni test eklendiğinde ürün daha iyi test edilse bile paketleme kapısı güncelleme gerektiriyor. [Paketleme kapısı](C:/Users/Burhan/VidStoreX/packaging/windows/package.ps1:23).

**Öneri:** Kaynak/dependency/çeviri/paketleme girdileri, derleyici, toolchain ve build seçenekleri için kapsamlı bir build manifesti tut. Test sonuçlarını CTest'in makine tarafından okunabilir çıktısından al; tüm keşfedilen testlerin geçtiğini ve sayı > 0 olduğunu kontrol et. Test build'i, üretim build'i ve final ikili hashleri arasındaki ilişkiyi ayrıca kaydet.

### B12 — Arayüz sınıfı bakım ve test maliyetini artıracak ölçüde büyümüş

**P2 · Envanter bulgusu.** `drive_manager_ui.cpp` **9.612**, `youtube_capacity_lab.cpp` **6.747**, `youtube_test_lab.cpp` **4.065**, `main_gui.cpp` **3.130** satır. Satır sayısı tek başına hata değildir; ancak UI oluşturma, süreç yönetimi, protokol, OAuth ve yükleme durumunun aynı sınıfta bulunması değişiklik etkisini büyütüyor.

**Öneri:** Önce `YouTubeSyncCoordinator`, `VideoSetProcessRunner` ve işlem sonucu/ilerleme modellerini ayır. Ardından Create/Recover/Recent/Settings sayfalarını bağımsız widget'lara çıkar. Bazı GUI smoke senaryolarını uygulama giriş dosyasından test hedeflerine taşı. Her aşamada mevcut E2E testleri davranışı sabitlesin. İlk adım büyük bir yeniden yazım olmamalı.

## 5. Windows dağıtımı ve bağımlılık yönetimi

Yerelde bulunan `Reliquary.exe`, `Qt6Gui.dll` ve kurulum EXE'sinin Authenticode durumu bu incelemede **NotSigned** olarak doğrulandı. Bu, dosyaların bozuk veya zararlı olduğunu göstermez; dağıtım güveni ve bazı Windows güvenlik yapılandırmaları açısından ayrı bir eksikliktir.

Bir sonraki dağıtım için güvenilir sağlayıcı üzerinden imzalama; EXE, DLL, kurulum, kaldırıcı ve ilgili scriptleri kapsayan doğrulama öneriyorum. Microsoft da tüm uygulama kodunun imzalanmasını ve Smart App Control ile bütün kod yollarının test edilmesini öneriyor. [Windows uygulama denetimi](https://learn.microsoft.com/en-us/windows/security/book/application-security-application-and-driver-control), [imzalama](https://learn.microsoft.com/en-us/windows/apps/develop/smart-app-control/code-signing-for-smart-app-control), [test yaklaşımı](https://learn.microsoft.com/en-us/windows/apps/develop/smart-app-control/test-your-app-with-smart-app-control).

Ek işler:

- Temiz Windows 11 makinesinde installer ve portable için encode/recover/yt-dlp yollarını test et; yalnız açılış smoke'u yeterli olmasın.
- Kullanıcı isteğiyle çalışan, token/kişisel yol içermeyen tanılama paketi oluştur: sürüm, runtime dosya hashleri, mimari, CPU özellikleri ve yükleme hatası özeti.
- Sabit dependency sürümlerini kontrollü güncelle; lisans envanteri ve paket hashlerini yeniden üret. Mevcut yt-dlp pin'i için “eski olduğu için güvensiz” sonucu çıkarılmadı; uyumluluk ve güvenlik güncellemeleri ayrı değerlendirilmelidir.
- SBOM ve bağımlılık güvenlik taramasını sürüm hazırlığına ekle. Bu incelemede CVE taraması yapılmadı.
- Haricî aracı sessizce değiştiren güncelleyici yerine, kullanıcıya sürüm ve doğrulama bilgisini gösteren kontrollü güncelleme yolu tasarla.
- GitHub Actions referanslarını gözden geçirilmiş commit SHA'larına bağlamak ve otomatik dependency PR'ları kullanmak tedarik zinciri denetimini güçlendirebilir.

Önceki başka bilgisayarda yaşanan açılış sorununun kök nedeni bu çalışmada yeniden doğrulanmadı. İmza veya AVX2 bulgusunu o olayın kesin açıklaması olarak sunmak doğru olmaz.

## 6. Performans ve ölçeklenebilirlik fırsatları

Bu bölüm öneridir; yeni performans benchmark'ı yapılmadı. Test paketinin çalışma süresi ürün throughput ölçümü değildir.

1. **Önce ölçüm sözleşmesi:** Kaynak boyutu, profil, toplam video boyutu/süresi, encode/decode MiB/s, tepe RAM, geçici disk, CPU thread sayısı ve sürümleri aynı benchmark kaydında tut. Sıkıştırılabilir metin, sıkıştırılmış arşiv ve rastgele veri ayrı örnekler olsun.
2. **İş parçacığı bütçesi:** OpenMP worker'ları, `std::async` ve FFmpeg thread'leri birlikte çalışıyor. Katmanların toplam kaynak kullanımı ölçülüp tek bir uygulama bütçesine bağlanmalı. Aşırı thread kullanımının varlığı bu incelemede ölçülmedi.
3. **Çözücü RAM'i:** Eski çözücü tamamlanan parçaları bellekte tutuyor; şifreli yazma ayrıca çözülmüş parçaları biriktiriyor. Disk üzerinde sıralı/indeksli staging ve sınırlı buffer ile tepe RAM düşürülebilir. Hash ve atomik yayımlama garantisi korunmalı.
4. **Scan/recover tekrarı:** Video Set taraması payload'ları çözüyor; kurtarma tekrar çözebiliyor. Kaynak videonun tam hashine bağlı, güvenli ve boyutu sınırlı bir doğrulanmış parça önbelleği değerlendirilebilir. Hız için yalnız dosya adı/boyutu üzerinden güven kurulmasın; özel verinin plaintext diskte kalma süresi de tasarlansın.
5. **Gerçek disk bütçesi:** Kaynak + üretilen videolar + geri indirilenler + çözülen payload'lar + final dosya aynı anda bulunabiliyor. Kullanıcıya adım bazlı tepe alan tahmini, iş klasörünün yeri ve güvenli temizleme seçeneği gösterilmeli.
6. **GPU denemeleri:** Ancak profil ölçümleri DCT/video aşamasının baskın olduğunu gösterirse değerlendirilmeli. Önce doğruluk, taşınabilirlik ve CPU tabanı korunmalı; GPU'nun otomatik olarak uçtan uca hız kazandırdığı varsayılmamalı.

## 7. Ürüne eklenebilecek anlamlı özellikler

| Özellik | Kullanıcıya faydası | Öncelik / tasarım koşulu |
|---|---|---|
| Birleşik doğrulama durumu | “Yerelde exact”, “geri dönenlerden exact”, “kaynak hashi yok” farkını anlaşılır kılar | İlk dönem; eski başarı ifadeleri düzeltilmeli |
| Kurtarılabilirlik kontrolü | Arşivlerin mevcut videolardan gerçekten kurtarılıp kurtarılamadığını denetler | Yüksek; yerel kontrol ve kullanıcı başlatmalı uzak kontrol ayrı |
| Video Set v2 çapraz-video onarım | Tek bir videonun kaybında bütün dosyanın erişilemez kalması riskini azaltır | Yüksek değer, orta/yüksek efor; yeni biçim ve bağımsız silme testleri |
| Taşınabilir kurtarma kiti | Yıllar sonra hangi sürüm/profil/komutla kurtarılacağını açıklar | Yüksek; format belgesi, hash, sürüm ve offline CLI yönergesi |
| İş kuyruğu ve kaynak bütçesi | Birden fazla arşivi yönetmeyi kolaylaştırır | Orta; devam ettirilebilir duraklatma ile iptal ayrı davranışlar |
| Klasör / çoklu dosya arşivi | Klasörü elle ZIP hazırlamadan paketler | Orta; path traversal, symlink, boyut ve metadata politikası gerekli |
| Kodlama öncesi isteğe bağlı sıkıştırma | Uygun dosyalarda video ihtiyacını düşürebilir | Orta; sıkıştırılmış/şifreli veride kazanç varsayılmamalı |
| Yerel arşiv kataloğu | Set kimliği, kaynak hash, kopya konumu ve son doğrulamayı bir arada gösterir | Orta; kişisel yolların paylaşım çıktılarından ayrılması gerekli |
| Gizlilik odaklı tanılama dışa aktarma | Hata bildirimini daha hızlı ve tekrarlanabilir yapar | Yüksek fayda, düşük/orta efor; kullanıcı önizlemesi ve redaksiyon |
| Kontrollü tool/sürüm güncelleme | yt-dlp ve runtime uyumluluğunu yönetir | Dağıtım iyileştirmelerinden sonra; imza/hash ve geri dönüş yolu |

**En değerli yeni özellik adayı çapraz-video onarım.** Mevcut per-video onarım, bir videonun içindeki paket kayıplarını hedefliyor; Video Set v1 ortak parity içermiyor. v2'de “N veri videosu + M onarım videosu” tasarımı değerlendirilebilir. Kullanıcıya açık ek süre/alan maliyeti gösterilmeli; kabul ölçütü bütün bir videonun silinmesiyle tam kaynak SHA eşleşmesi olmalı. Algoritma ve M/N politikası, kapasite deneyi sonrası seçilmeli.

Kurtarma kiti de ürünün amacına çok uygun: yalnız bugünkü GUI'nin çalışmasına bağlı olmayan, sürümlenmiş biçim belgesi, örnek test vektörleri, uyumlu okuyucu ve açık komutlar. Şifre ve anahtarlar kite otomatik eklenmemeli.

README'deki **6/6 tek-video** ve **4/4 Video Set** sonuçları gözlenen tarihsel deneyler olarak korunmalı. Bu çalışma bunları yeni bir gerçek YouTube turuyla tekrarlamadı; gelecekteki bütün videolar veya uzun süreli saklama için başarı oranı olarak yorumlamadı.

## 8. Önerilen uygulama sırası ve kabul kapıları

### Aşama 1 — Kurtarma güvenliği

B1, B2 ve B3; ardından B4 ve OpenMP hata yolları. Mevcut davranışı gösteren sentetik kontroller kalıcı regresyon testine dönüştürülsün. Eski formatların kurtarma durumu dürüstçe etiketlensin.

**Çıkış ölçütü:** Yanlış şifre/iptal/yazma hatası mevcut hedefi değiştirmiyor; eksik terminal bilgi ve karışık dosya kimliği sessiz başarı üretmiyor; hatalı paket alanları sınırlı kaynakla reddediliyor. Mevcut format testleri de geçiyor.

### Aşama 2 — Windows uyumluluğu ve sürekli doğrulama

B5–B7, CI test job'u, build kanıt manifesti ve paketleme kapılarının dinamikleştirilmesi. İmzalama ve temiz-makine kabul testi bu aşamanın dağıtım tarafı olsun.

**Çıkış ölçütü:** Türkçe/Unicode yol matrisi geçiyor; minimum CPU açık ve testli; PR test başarısızlığında engelleniyor; final üretim ikilisi test hook'u taşımıyor ve kaynağı/girdileri kayıtlı.

### Aşama 3 — İş akışı ve mimari

YouTube Sync coordinator'ı, istek kimliği/timeout/hata akışı, callback sertleştirme; ardından GUI sayfalarının ayrılması. Ortak sonuç modeliyle “exact” kavramı bütün arayüzlerde tutarlı olsun.

**Çıkış ölçütü:** Ağ kesintisi, token yenileme, iptal sonrası geç yanıt ve parçalı callback yerel sahte sunucuyla testli; kontroller kilitli kalmıyor; normal elle yükleme/kurtarma E2E akışı geçiyor.

### Aşama 4 — Ölçüme dayalı büyüme

Benchmark matrisi, RAM/disk sınırları, doğrulanmış önbellek deneyi; sonra Video Set v2 çapraz-video onarım ve klasör desteği.

**Çıkış ölçütü:** Hız/RAM/alan kazanımı karşılaştırılabilir ölçümle gösteriliyor; bütün video kaybı ve kesilmiş işlem senaryoları hash eşleşmesiyle doğrulanıyor; eski format okuyucuları çalışıyor.

Süre tahmini verilmedi: aşama eforu özellikle format uyumluluğu, CPU hedefleri ve temiz Windows test ortamına bağlı. İlk üç güvenilirlik düzeltmesi tamamlanmadan yeni yoğunluk profillerini varsayılan yapmayı önermiyorum.

## 9. Bu incelemenin teslim durumu

| Alan | Durum |
|---|---|
| Kaynak / mimari / CI / paketleme incelemesi | Tamamlandı; kapsam ve sınırlar yukarıda |
| Hazır test derlemesinde mevcut tam paket | 502/502 geçti; ilk kısıtlı tur ayrıca korundu |
| Sentetik hata kontrolleri | Veri kaybı, eksik terminal kabulü, kimlik karışması, Unicode ve callback exception davranışı doğrulandı |
| Uygulama düzeltmeleri | Bu istekte uygulanmadı; çalışma inceleme ve raporlama kapsamındaydı |
| Yeni gerçek YouTube / temiz makine / eski CPU / fuzz / sanitizer | Yapılmadı; sonuç iddiası yok |
| Yayın / commit / push | Yapılmadı |

Öncelikli karar: önce eski kurtarma yolunun veri güvenliği açıklarını kapat; ardından Windows uyumluluğu ve testleri CI'a taşı; bundan sonra çapraz-video onarım ile arşivin kayba dayanıklılığını büyüt.
