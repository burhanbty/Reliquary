<p align="center">
  <img src="assets/readme/reliquary-hero-en.png" alt="Reliquary: store files inside video frames, upload to YouTube, recover them bit-exact" width="100%">
</p>

<p align="center">
  <a href="README.md">Türkçe</a> | English
</p>

<p align="center">
  <a href="https://github.com/burhanbty/Reliquary/releases/latest"><img src="https://img.shields.io/github/v/release/burhanbty/Reliquary?label=download&color=56c9cf" alt="Latest release"></a>
  <img src="https://img.shields.io/badge/platform-Windows%20x64-56c9cf" alt="Platform: Windows x64">
  <img src="https://img.shields.io/badge/C%2B%2B-23-56c9cf" alt="C++23">
  <a href="LICENSE.txt"><img src="https://img.shields.io/badge/license-GPL--3.0-56c9cf" alt="License: GPL-3.0"></a>
</p>

# Reliquary

**Reliquary stores files inside video frames. Upload the videos to YouTube, download them again, and Reliquary recovers the original file bit-exact.**

<!-- When the demo video is ready, edit this file on GitHub and drag the MP4 here (under 10 MB). -->

| | |
|---|---|
| **What does it do?** | Splits a file into parts and turns each part into its own video. After the videos go through YouTube and come back, it reassembles the original file. |
| **Does it actually work?** | A 32 MiB file was uploaded to YouTube as 4 videos. YouTube's re-encoded 1080p versions were downloaded again, and the recovered file's SHA-256 matched the original exactly. A single-video stress test scored 6/6. |
| **How?** | Every 4×4 pixel block carries 1 bit. About 5% repair data covers small losses. Parts find each other even if their file names or order change. |
| **The only criterion** | If the recovered file's SHA-256 does not match the original, the job is not done. |

```mermaid
flowchart LR
    A["File"] --> B["Split into parts<br/>+ 5% repair data"]
    B --> C["Video frames<br/>4×4 pixels = 1 bit"]
    C --> D[("YouTube<br/>re-encodes the video")]
    D --> E["Download"]
    E --> F["Reassemble and verify"]
    F --> G["Same file<br/>SHA-256 match"]
```

> **Experimental:** YouTube re-encodes uploads and does not document how. Reliquary is an engineering experiment, not a replacement for a real backup. Keep a separate copy of anything important.

## Download

Windows x64 installer and portable ZIP are on the [Releases](https://github.com/burhanbty/Reliquary/releases/latest) page: `Reliquary-Setup-v1.5.2-x64.exe` and `Reliquary-v1.5.2-portable-x64.zip`. Verify them with `SHA256SUMS.txt`:

```powershell
Get-FileHash .\Reliquary-Setup-v1.5.2-x64.exe -Algorithm SHA256
```

The packages are currently unsigned, so Windows SmartScreen may show a warning. After checking that the hash matches `SHA256SUMS.txt`, choose **More info → Run anyway**. Details: [code signing policy](#code-signing-policy).

## Why?

Video platforms let you upload practically unlimited amounts of video. The real question was whether arbitrary data can survive YouTube's lossy re-encoding and come back bit-for-bit. Reliquary was built to measure exactly that.

## How it works

The default **High Capacity** profile represents every data bit as a 4×4 pixel block in a 1920×1080, 30 FPS frame. Smaller blocks fit more data per frame but break more easily under compression and rescaling, so the profile was chosen for the balance between density and readability, not for raw capacity. The **Resilient** profile uses 8×8 blocks for harsher conditions and remains the CLI/API default for compatibility.

Before any video is produced, the file is split into independent parts. Each part carries a set ID, its position and integrity data, plus about 5% repair data. Recovery therefore answers two questions: can the frames be read, and how much missing or damaged data can be tolerated?

Many combinations were tried: 4×4 and 8×8 blocks, 1-bit and 2-bit density, different signal levels and repair rates. Some settings that looked perfect locally failed after a YouTube roundtrip, so every number here comes from real upload-and-download runs, not estimates.

## Video Sets

A large file is split into parts, and each part becomes a separately verified video. The set ID and each part's position are embedded inside the video, so renaming or reordering the files does not matter. If a part is missing, no output file is created. If a part is damaged, recovery stops.

## Using it with YouTube

No Google Cloud or OAuth setup is needed:

1. Create the videos with Reliquary.
2. Upload them to YouTube by hand, preferably as **Unlisted**.
3. Put them in one playlist and wait for YouTube to finish 1080p processing.
4. When you need the file back, give Reliquary the playlist link, download the parts and start **Recover**.
5. Check the final SHA-256 result.

If you download the videos yourself instead, prefer the **H.264 (avc1)** format: every measured YouTube roundtrip used it, and Reliquary's own download asks for it first. If YouTube offers a video only as AV1, Reliquary decodes that too (dav1d) and verifies the result with the usual part and SHA-256 checks.

Anyone with the link to an unlisted video can recover an unencrypted file. To prevent that, choose **Encrypt the videos with a password** in step 1 of Create, and enter the same password on the Recover page. Reliquary never stores the password; if it is lost, the file cannot be recovered.

An OAuth-based Experimental YouTube Sync exists under `Advanced → Experimental`, but it needs a Google Cloud/API setup and is not part of the standard flow.

## Build from source

Requires Visual Studio Build Tools 2022 (MSVC v143), CMake 3.22+, Git and vcpkg. The project is C++23 and needs FFmpeg and libsodium, plus Qt 6 for the GUI.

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

With `VCPKG_ROOT` set, the same settings are available as presets: `cmake --preset windows-dev`, `cmake --build --preset windows-dev`, `ctest --preset windows-dev`. There are also `windows-release` (distribution build), `windows-asan` (tests under AddressSanitizer) and `windows-fuzz` (fuzz targets).

CLI example:

```
build\Release\media_storage.exe encode input.rar output.mkv --reliability-profile high-capacity
build\Release\media_storage.exe decode output.mkv restored.rar
```

Add `--encrypt --password-stdin` to encode (and `--password-stdin` to decode) for XChaCha20-Poly1305 + Argon2id encryption via libsodium. The password is prompted without echo in a console, or read from the first line of standard input. `--password "passphrase"` still works, but exposes the password to other processes and to shell history. Resuming a Video Set (`set-encode --resume`) requires the password used for the parts already encoded; a different one is rejected.

> **Security note:** Versions prior to the random file-ID fix reused a
> constant 16-byte file ID as both the Argon2id salt and the XChaCha20-Poly1305
> nonce prefix. Archives encrypted before that fix with the same password
> (including multi-part encrypted Video Sets) reused keystreams across matching
> chunk indices and should be treated as weakened; sensitive archives should be
> re-encoded with the fixed version. Existing archives encrypted with older
> versions remain decodable.

## Limitations

YouTube is not a guaranteed storage service. It re-encodes videos and its behavior can change at any time, so no profile is guaranteed against future platform changes. Resilient videos can be much larger than the source file, Video Set v1 has no cross-part parity, and the project is currently Windows-focused. Keep a separate backup of important files and always check the SHA-256 after recovery.

## Technical reference

Encoding modes, the Fast Local format, YouTube Test Lab and Capacity Lab, benchmarks, all CLI options, the C API and the test suite are documented in the [technical reference](docs/TECHNICAL_EN.md).

## Code signing policy

Windows releases are currently **unsigned**. In December 2026 we applied to the free [SignPath Foundation](https://signpath.org) open-source signing program. The program waits for projects to gain wider community adoption and visibility before issuing a certificate, so the application was not accepted for now. We will reapply as the project grows. The signing setup (GitHub Actions workflow and SignPath configuration) is ready in this repository.

In the meantime, release files are submitted to Microsoft for analysis of the SmartScreen warning. If Microsoft finds a file clean, the warning for that file can go away. This does not replace a signature.

Once signing starts, these rules will apply:

- Only Reliquary's own files, built by GitHub Actions from this repository, are signed: `Reliquary.exe`, `media_storage.exe`, `media_storage.dll` and the installer. Third-party files such as Qt, FFmpeg and yt-dlp keep their publishers' signature status.
- Committers and reviewers / Approvers: [Burhan Talha Yazıcı (@burhanbty)](https://github.com/burhanbty). Every signing request is approved manually.
- Privacy: This program will not transfer any information to other networked systems unless specifically requested by the user or the person installing or operating it. YouTube sign-in, uploads and downloads happen only when the user starts them.

How signatures are produced and verified: [docs/CODE_SIGNING.md](docs/CODE_SIGNING.md).

## Credits and license

Reliquary is built on Brandon Li's (PulseBeat02) open-source [yt-media-storage](https://github.com/PulseBeat02/yt-media-storage), which provided the core encoder/decoder, Wirehair repair codes, encryption and the first Qt interface. Reliquary adds Video Sets, a YouTube-verified High Capacity profile, YouTube Test Lab, the Fast Local format, safe recovery, a redesigned English/Turkish interface and Windows packaging. The original copyright notices are preserved. Reliquary is distributed under GPL-3.0-or-later; see [LICENSE.txt](LICENSE.txt).

## Author

**Burhan Talha Yazıcı (BTY)** · [LinkedIn](https://www.linkedin.com/in/burhanbty)
