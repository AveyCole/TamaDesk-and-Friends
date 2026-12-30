# TamaDesk and Friends

[Choose a device and download](https://aveycole.github.io/TamaDesk-and-Friends/)

| Platform | Recognized revisions | Scope |
|---|---:|---|
| Android Local and Link | 75 | Includes a Pix Wave 1 setup preview. No camera, sound or full play for Wave 1. |
| Windows, Apple Silicon and Intel Mac | 74 | Adds Smart EN and JP to the 72 console revisions. |
| Wii and Nintendo 3DS | 72 | The original 51, 17 additional Classic editions, Tama-Go, Friends, Uratama and Mini 2017. |
| iPhone and iPad | 51 | Unsigned IPA. The 74-revision source is separate and unbuilt. |

These counts describe firmware recognition. The newer cores are experimental. Tests do not cover every device or a complete pet lifespan. Back up saves before updating. The new editions use local saves. No ROMs or personal server settings are included.

Use **Import** on Android, Mac or iOS. On Windows, choose a model and select the file when prompted. On Wii and 3DS, put firmware in `/TamaROMs/` on the SD card. A loose image, one-file ZIP, partial set or complete ZIP works. Matching uses file contents. Leave your originals in place until the first scan finishes. Use regular ZIPs with stored or deflated entries. Extract nested ZIPs first. A patch alone cannot be used.

**[Download TamaDesk 1.4.0 for Windows](https://github.com/AveyCole/TamaDesk-and-Friends/releases/download/v1.4.0/TamaDesk.exe)** · [Link apps and server](https://github.com/AveyCole/TamaDesk-and-Friends/releases/tag/v1.1.0)

**[Platform coverage and limitations](COMPATIBILITY.md)** · [Mac, iOS, Wii and 3DS downloads](https://github.com/AveyCole/TamaDesk-and-Friends/releases/tag/v1.4.0)

**Android 3.6.7** · [TamaDroid Local](https://github.com/AveyCole/TamaDesk-and-Friends/releases/download/v1.4.1/TamaDroid.apk) · [TamaDroid Link](https://github.com/AveyCole/TamaDesk-and-Friends/releases/download/v1.4.1/TamaDroid-Link.apk)

Update the same edition you have installed. Tap **＋ Import**, choose the complete patched BIN or a ZIP containing it, and choose **English** above the Meets shells. Both editions recognize six [English firmware revisions](android/assets/meets-en.csv) by SHA-256, including renamed files in subfolders. Other revisions and patch files alone will not match. Changing languages selects a separate save and requires the corresponding firmware.

To keep a pet active on Android, tap **☰ → Background play → Start background play** and allow notifications. One pet keeps playing when you lock the phone or open another pet. Connection V3 sends hunger, illness, attention and growth alerts. Expand the ongoing notification and tap **Stop** to save and end the session. [Battery settings, model limits and console controls](COMPATIBILITY.md#background-play-and-care-alerts).

Meets opens in English by default on Windows. Click the language next to Meets to switch to Japanese. The six English versions require matching firmware and have separate saves. Fantasy uses `MeetsFantasyEnglish.bin`.

**[Get the Pi image and join a household](https://aveycole.github.io/TamaDesk-and-Friends/host.html)**

**[Choose your system and download](https://aveycole.github.io/TamaDesk-and-Friends/)** · [Shell gallery](https://aveycole.github.io/TamaDesk-and-Friends/#shells) · [All releases](https://github.com/AveyCole/TamaDesk-and-Friends/releases)

[Read the eight-page manual](TamaDesk-Guide.pdf) · [Download PDF](https://github.com/AveyCole/TamaDesk-and-Friends/releases/download/v1.0.0/TamaDesk-Guide.pdf) · [Offline HTML](https://github.com/AveyCole/TamaDesk-and-Friends/releases/download/v1.0.0/TamaDesk-Guide.html)

## Screenshots

<table>
<tr><th>TamaDesk · Windows</th><th>TamaDesk · Apple Silicon</th></tr>
<tr><td align="center"><a href="assets/guide/windows.png"><img src="assets/guide/windows.png" width="420" alt="Windows library with 20 models and Friends"></a></td>
<td align="center"><a href="assets/guide/mac.png"><img src="assets/guide/mac.png" width="420" alt="Mac library before importing firmware"></a></td></tr>
</table>
<table>
<tr><th>TamaDroid · Android</th><th>WiiTama · Wii</th><th>TamaDS · 3DS</th></tr>
<tr><td align="center"><a href="assets/guide/android.png"><img src="assets/guide/android.png" width="173" alt="Android library showing the Meets language selector"></a></td>
<td align="center"><a href="assets/guide/wii.png"><img src="assets/guide/wii.png" width="340" alt="Wii Connection V3 with the pink bezel"></a></td>
<td align="center"><a href="assets/guide/3ds.png"><img src="assets/guide/3ds.png" width="320" alt="TamaDS lower-screen settings menu"></a></td></tr>
</table>

Select an image to view it at full size. Windows shows the release launcher. The Mac preview renders the packaged interface in a browser without the native window. Android, Wii and 3DS show earlier builds. Menu choices can differ in this release.

## Installation

Independent virtual pet emulators. Supply your own firmware. Shell artwork is included. No ROMs, saves, accounts or hosted service are bundled. See models.csv for expected filenames and SHA-256 checksums. Back up existing saves before changing versions.

| Download | Getting started |
| --- | --- |
| TamaDesk.exe | Open the single EXE and select your own loose BIN, ROM or ZIP. A partial ZIP is fine, even just ConnectionV3EN.bin. Renamed BIN files and subfolders work. The launcher caches each matching image when you open that model. |
| TamaDroid.apk | Install on Android and import a BIN or ZIP from the library. This community build uses its own signing key. A previous install with a different key cannot update in place. |
| TamaDesk-Mac-Link.zip | Extract and open TamaDesk.app on an Apple Silicon Mac. Import BIN, ROM or ZIP files. The build is ad hoc signed and has no Apple notarization. |
| TamaDesk-Intel-Mac.zip | Use this version on an Intel Mac running macOS 11 or later. |
| Tama-iOS-unsigned.ipa | Sign the app before installing it on an iPhone or iPad running iOS 15 or later. Use Import to open a ZIP or loose file in Files. |
| WiiTama-Link.zip | Copy apps to the SD root. Place ZIPs or loose BIN files in /TamaROMs/. Launch from Homebrew Channel. |
| TamaDS-Link.zip | Copy the 3ds, cias and TamaROMs folders to the SD root. Put your own BINs or ZIP in TamaROMs and launch the updated CIA or 3DSX. |

### 3DS automatic import

1. Extract [TamaDS-Link.zip](https://github.com/AveyCole/TamaDesk-and-Friends/releases/download/v1.4.0/TamaDS-Link.zip). Copy the folders to your SD card as described above and keep your existing saves.
2. Place your own firmware ZIP or loose ROM files directly inside `/TamaROMs/`. Leave their names alone. A ZIP may contain subfolders. One supported game is enough.
3. Install the **new** `cias/TamaDS.cia` on your homebrew-enabled 3DS, or launch the new `3ds/PocketV3/PocketV3.3dsx` in Homebrew Launcher. Copying a CIA onto the SD card alone leaves your old HOME Menu version installed.
4. Open TamaDS. It checks for new files, copies recognized games into `/3ds/PocketV3/` and keeps the originals. Press A to go to the library and L/R to change pages. Press **X** in the library for a full rescan.

TamaDS also checks loose BIN, ROM and ZIP files in `/3ds/PocketV3/`. If a name conflicts, move the conflicting BIN into `/TamaROMs/` and press X again. Keep your saves in place. Skipped files can include unrelated ZIP contents, unsupported revisions or standalone patches. Use a complete supported ROM, including any translation already applied. Use regular unencrypted ZIPs with stored or deflated files. Allow room for the originals and installed copies. For large collections, split them into smaller batches and move already imported ZIPs off the card. The scan limit is 512 MiB of candidate firmware per pass, including existing copies. The Windows helper is optional.

For either console you can also extract the download on Windows and run `./Prepare-SD.ps1 -Archive path/to/your.zip` in PowerShell before copying. It checks hashes and skips missing files. Each build skips revisions it cannot run. Classic support is experimental.

Local play needs no server. For optional internet play use the [TamaLink setup guide and Link downloads](https://aveycole.github.io/TamaDesk-and-Friends/host.html). One Raspberry Pi can host Windows, Android, Wii, 3DS and Apple Silicon clients. Keep separate profiles or [link your own devices](https://aveycole.github.io/TamaDesk-and-Friends/host.html#sync). Use Save to Pi and Resume from Pi manually. The original v1.0.0 Android, Apple Silicon and console downloads remain local-only.

On Android, open Pix Wave 2 or Party, then choose **☰ → Turn on Pix camera**. Allow camera access and use the camera feature inside the game. Tap **Camera on • Shutter** to press the shutter. Switching apps or locking your phone turns the camera off.

Choose **More color models** on Windows for P’s, 4U, iD, Plus Color, m!x and Pix. m!x and Pix are experimental. See [TamaCube credits](extended/README.md) and [shell photo sources](shell-sources.txt).

## Source

Windows starts at suite.ps1, Android at android/build.ps1 (pass -Local for the local-only edition), and console and Mac ports have their own directories. These are development scripts with machine-specific toolchain paths. Adjust paths before building. Android requires a JDK, Android SDK, NDK 27.2.12479018 and separate APK signing. Console ports use devkitPro. The 3DS importer links the 3DS portlibs minizip and zlib libraries and uses the existing Mbed TLS SHA-256 implementation. Some native libraries and generated artwork require separate build steps. See LICENSE, LICENSE-tamaemu.txt and the component licenses. Artwork credits are in the source lists. Unofficial project, unaffiliated with Bandai.

[Host your own TamaLink for friends over Wi-Fi](server/README.md)

<p align="center">
  <img src="assets/cheddar-butt.jpg" width="260" alt="Gray and white cat yawning among dry oak leaves"><br>
  <em>Cheddar Butt</em><br>
  <a href="https://buymeacoffee.com/aveycole">Buy Me a Coffee</a>
</p>

## WiiTama development disclosure

**AI-assisted.** OpenAI Codex wrote and revised substantial parts of WiiTama under AveyCole’s direction. This included adapting existing emulator cores for Wii, implementing the model picker, Wii Remote controls, audio and save handling, and adding automatic ZIP and loose firmware import. Codex also wrote and ran host-side tests, cross-compiled the Wii app, prepared the release and drafted this submission. This build has not been tested on a physical Wii. The project credits upstream emulator authors and artwork sources separately.
