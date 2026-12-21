# Kod imzalama (SignPath Foundation)

Bu belge, Reliquary'nin Windows sürümlerini [SignPath Foundation](https://signpath.org) ücretsiz açık kaynak programıyla imzalamak için bakımcının yapması gerekenleri anlatır. Depodaki hazırlık:

| Dosya | Görevi |
|---|---|
| `.github/workflows/release.yml` | `v*` etiketinde (veya elle) Windows x64 sürümünü derler, kendi dosyalarımızı ve kurulum programını SignPath'e imzalatır, **taslak** GitHub sürümü oluşturur. |
| `packaging/windows/signpath/binaries.xml` | SignPath "binaries" artifact configuration: `Reliquary.exe`, `media_storage.exe`, `media_storage.dll`. |
| `packaging/windows/signpath/installer.xml` | SignPath "installer" artifact configuration: `Reliquary-Setup-v<sürüm>-x64.exe`. |
| `packaging/windows/version.rc.in` | `media_storage.exe` ve `media_storage.dll` için sürüm bilgisi (SignPath, imzalanan her dosyada `ProductName`/`ProductVersion` ister). |
| `README.md`, `README_EN.md` | SignPath'in istediği "Code signing policy" bölümü. |

SignPath hesabı yokken iş akışı yine çalışır ve **imzasız** dosyalar üretir.

## Durum (Aralık 2026)

SignPath Foundation başvurusu 17 Aralık 2026'da yapıldı ve 18 Aralık'ta **kabul edilmedi**. Gerekçe kodla ilgili değil: Foundation, sertifikayı kendi adına verdiği için projede dışarıdan görülebilen güven işaretleri arıyor. Bunlar GitHub yıldızı, fork ve katkıcı sayısı, projeden bahseden dış yazılar ya da tartışmalar (Reddit, Stack Overflow, YouTube vb.), kurumsal destek ve süreklilik gösteren aktivite. Proje bu işaretleri kazandığında yeniden başvurulabilir (Adım 1). SignPath'in ücretli aboneliği de bir seçenek.

O zamana kadar:

- Sürümler imzasız çıkar. Bu iş akışı imza ayarları olmadan da sorunsuz çalışır.
- Her sürümün kurulum dosyası Microsoft'a gönderilir (aşağıdaki "İmzasız sürümler: Microsoft'a dosya gönderme" bölümü).
- Onay gelirse README'lerdeki "Code signing policy" bölümünde durum paragrafı değiştirilir ve şu satır geri eklenir: `Free code signing provided by [SignPath.io](https://about.signpath.io), certificate by [SignPath Foundation](https://signpath.org).`

## İmzasız sürümler: Microsoft'a dosya gönderme

Ücretsizdir ve imza yerine geçmez. Microsoft dosyayı inceleyip temiz bulursa o dosyanın SmartScreen uyarısı kaldırılabilir. Karar dosyanın hash'ine bağlı olduğu için **her yeni sürümde tekrarlanır**.

1. Sürümün `Reliquary-Setup-v<sürüm>-x64.exe` dosyasını Releases sayfasından indirin ve hash'ini `SHA256SUMS.txt` ile karşılaştırın.
2. <https://www.microsoft.com/en-us/wdsi/filesubmission> adresinde **Software developer** seçeneğini seçin ve Microsoft hesabıyla oturum açın. İlk girişte "Windows Defender Security Intelligence" uygulamasına profil ve e-posta izni verilir.
3. Formu doldurun:
   - Ürün: **Microsoft Defender Smartscreen**
   - Company Name: `Reliquary (open-source project, individual maintainer)`
   - Microsoft destek vakası numarası: **No**
   - Dosya: kurulum dosyası (en fazla 500 MB)
   - Dosya ne: **Incorrectly detected as malware/malicious**
   - Detection name: `SmartScreen: unrecognized app warning (Windows protected your PC)`
   - Additional information (İngilizce): projenin ne yaptığı, sürüm sayfası ve kaynak kod bağlantısı, dosyanın SHA-256'sı, imzasız olduğu için SmartScreen uyarısı çıktığı ve programın kullanıcı istemedikçe ağa bağlanmadığı.
4. Gönderdikten sonra sonuç e-postayla gelir. Durum, aynı sitedeki **View submission history** sayfasından da izlenebilir.

## Sertifika ne değiştirir?

- İmzalı dosyalarda yayıncı **"SignPath Foundation"** görünür, kişisel adınız değil. "Bilinmeyen yayıncı" uyarısı kalkar.
- SmartScreen itibarı sertifika ve indirme sayısıyla zamanla oluşur; ilk imzalı sürümlerde SmartScreen yine "tanınmayan uygulama" diyebilir.
- Üçüncü taraf DLL'ler (Qt, FFmpeg, libsodium vb.) ve `yt-dlp.exe` imzalanmaz; SignPath kuralları başkasının derlediği dosyayı imzalamayı yasaklar.
- Inno Setup kaldırıcısı (`unins000.exe`) imzasız kalır: Inno onu kurulum anında üretir; imzalamak için derleme sırasında yerel bir SignTool gerekir.

## Başvurmadan önce bilinmesi gerekenler (riskler)

SignPath Foundation koşulları: <https://signpath.org/terms>. Reliquary için dikkat gerektiren maddeler:

1. **İtibar.** Doğrudan indirilip çalıştırılan programlar için "doğrulanabilir bir itibar" isteniyor; ölçüt açıklanmıyor ve kabul tamamen onların kararı. Depo yeni ve az yıldızlı olduğu için ret ihtimali gerçek.
2. **Türetilmiş proje.** Reliquary, [yt-media-storage](https://github.com/PulseBeat02/yt-media-storage) üzerine kurulu (GitHub fork'u değil). Koşullar, upstream'den türetilmiş sürümlerin imzalanmasını upstream'in imzalı sürüm yayımlaması gibi şartlara bağlıyor ve ekibin tüm kaynak dosyaların bakımcısı olmasını istiyor. Başvuruda bunu açıkça yazın: kod bu depoda bakılıyor, upstream imzalı sürüm yayımlamıyor, Reliquary ayrı bir ürün.
3. **Diğer şartlar** (karşılanıyor görünüyor): OSI lisansı (GPL-3.0-or-later), tescilli bileşen yok, aktif bakım, daha önce yayımlanmış sürümler (v1.5.0–v1.5.2), işlevin indirme sayfasında anlatılması, kaldırma desteği, gizlilik beyanı.
4. **Ekip kuralları:** Her imza isteği elle onaylanır. SignPath ve GitHub hesaplarında **çok faktörlü doğrulama (MFA) zorunlu.** Dışarıdan gelen her değişiklik (PR) incelenmeli.

## Adım 1: Başvuru

1. GitHub ve (hesabı açınca) SignPath için MFA'yı etkinleştirin.
2. <https://signpath.org/apply> formunu doldurun. Depo: `https://github.com/burhanbty/Reliquary`. Derleme sistemi: GitHub Actions (`.github/workflows/release.yml`). İmzalanacak dosyalar: yukarıdaki dört dosya. Code signing policy: README'deki "Code signing policy" bölümü.
3. Onay gelince SignPath organizasyonunuz ve "Open Source Code Signing" aboneliğiniz açılır.

## Adım 2: SignPath tarafındaki ayarlar

SignPath arayüzünde ([docs](https://docs.signpath.io/trusted-build-systems/github)):

1. **Trusted build system:** Önceden tanımlı **GitHub.com** sistemini organizasyona ekleyin ve projeye bağlayın (origin verification bunu ister; iş akışı GitHub'ın kendi runner'larında çalışır).
2. **Proje:** slug `Reliquary` (başka bir ad seçerseniz `SIGNPATH_PROJECT_SLUG` değişkenini ayarlayın). Depo URL'si: `https://github.com/burhanbty/Reliquary`.
3. **Artifact configurations:** İki yapılandırma oluşturun, içeriklerini depodaki dosyalardan yapıştırın:
   - slug `binaries` ← `packaging/windows/signpath/binaries.xml`
   - slug `installer` ← `packaging/windows/signpath/installer.xml`
4. **Signing policy:** slug `release-signing`, SignPath Foundation sertifikasıyla; **approver** olarak kendinizi ekleyin (her istek elle onaylanır).
5. **CI kullanıcısı ve API token:** Bu politikada *submitter* yetkisi olan bir kullanıcı (tercihen ayrı bir CI kullanıcısı) için API token üretin.
6. Organization ID'yi not edin (SignPath'te organizasyon ayarlarında).

## Adım 3: GitHub'da gizli anahtar ve değişkenler

Depo → Settings → Secrets and variables → Actions:

| Tür | Ad | Değer |
|---|---|---|
| Secret | `SIGNPATH_API_TOKEN` | Adım 2.5'teki token |
| Variable | `SIGNPATH_ORGANIZATION_ID` | Organization ID |
| Variable (isteğe bağlı) | `SIGNPATH_PROJECT_SLUG` | Varsayılan `Reliquary` |
| Variable (isteğe bağlı) | `SIGNPATH_SIGNING_POLICY_SLUG` | Varsayılan `release-signing` |
| Variable (isteğe bağlı) | `SIGNPATH_BINARIES_CONFIGURATION_SLUG` | Varsayılan `binaries` |
| Variable (isteğe bağlı) | `SIGNPATH_INSTALLER_CONFIGURATION_SLUG` | Varsayılan `installer` |

İş akışı imzalamayı yalnızca `SIGNPATH_API_TOKEN` ve `SIGNPATH_ORGANIZATION_ID` ikisi de tanımlıysa açar.

## Adım 4: İmzalı sürüm çıkarmak

1. Sürümü `CMakeLists.txt` (`project(media_storage VERSION …)`) ve `vcpkg.json` (`version-string`) içinde birlikte artırın. İş akışı etiketle sürümün eşleşmediği durumda durur. v1.5.2 zaten yayımlandığı için ilk imzalı sürüm v1.5.3 gibi yeni bir sürüm olmalı: yayımlanmış bir sürüme iş akışı dokunmaz.
   `packaging/windows/package.ps1` ve `audit-licenses.ps1` içindeki "1.5.2" sabitleri yerel paketleme ve bildirim metni içindir. Yeni sürümde bunları da güncelleyin.
2. Aynı commit'te **Build** iş akışının (testler) yeşil olduğundan emin olun.
3. Etiketi gönderin:

   ```powershell
   git tag v1.5.3
   ```

   ```powershell
   git push origin v1.5.3
   ```

4. **Release** iş akışı derler ve SignPath'e iki imza isteği gönderir: önce kendi dosyalarımız, sonra kurulum programı. Her biri için SignPath'te isteği **onaylayın**. İş akışı her istek için en fazla 60 dakika bekler.
5. İş bitince GitHub'da **taslak** sürüm oluşur (installer, portable ZIP, `SHA256SUMS.txt`). Notları kontrol edip elle yayımlayın.

Etiket göndermeden deneme: Actions → Release → *Run workflow* (`sign` kutusunu kapatırsanız imzasız deneme derlemesi yapar; taslak sürüm yalnızca etiketlerde oluşur).

## Adım 5: İmzayı doğrulamak

İndirilen dosyalarda (veya portable ZIP'i açtıktan sonra):

```powershell
Get-AuthenticodeSignature .\Reliquary-Setup-v1.5.3-x64.exe | Format-List Status, StatusMessage, SignerCertificate
```

```powershell
Get-ChildItem .\Reliquary\Reliquary.exe, .\Reliquary\media_storage.exe, .\Reliquary\media_storage.dll | Get-AuthenticodeSignature | Format-Table Status, Path, @{n='Signer';e={$_.SignerCertificate.Subject}}
```

Beklenen: `Status` = `Valid`, imzalayan sertifika konusu `SignPath Foundation`. Dosya özelliklerinde (sağ tık → Özellikler → Dijital İmzalar) de aynı yayıncı görünür.

## Sorun giderme

- **İmza adımı atlandı:** Secret/variable adlarını kontrol edin; iş akışı özetinde "building UNSIGNED artifacts" uyarısı görünür.
- **Origin verification hatası:** GitHub.com trusted build system projeye bağlı olmalı ve iş GitHub'ın kendi runner'larında çalışmalı. SignPath'te "yeniden çalıştırmaya izin verme" politikası açıksa başarısız işi *re-run* yerine yeni bir çalıştırmayla tekrarlayın.
- **Metadata hatası:** SignPath, dosyaların `ProductName` = `Reliquary` ve `ProductVersion` = sürüm olmasını bekler. Kontrol: `(Get-Item .\Reliquary.exe).VersionInfo | Format-List ProductName, ProductVersion`.
