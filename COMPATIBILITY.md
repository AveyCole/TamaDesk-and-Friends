# Firmware and controls

| Platform | Recognized revisions | Scope |
|---|---:|---|
| Android Local and Link | 75 | Includes a Pix Wave 1 setup preview. No camera, sound or full play for Wave 1. |
| Windows, Apple Silicon and Intel Mac | 74 | Adds Smart EN and JP to the 72 console revisions. |
| Wii and Nintendo 3DS | 72 | The original 51, 17 additional Classic editions, Tama-Go, Friends, Uratama and Mini 2017. |
| iPhone and iPad | 51 | Unsigned IPA. The 74-revision source is separate and unbuilt. |

These counts describe firmware recognition. The newer cores are experimental. Tests do not cover every device or a complete pet lifespan. Back up saves before updating. The new editions use local saves. No ROMs or personal server settings are included.

Use **Import** on Android, Mac or iOS. On Windows, choose a model and select the file when prompted. On Wii and 3DS, put firmware in `/TamaROMs/` on the SD card. A loose image, one-file ZIP, partial set or complete ZIP works. Matching uses file contents. Leave your originals in place until the first scan finishes. Use regular ZIPs with stored or deflated entries. Extract nested ZIPs first. A patch alone cannot be used.

[Console checksums](console-models.csv) · [Desktop checksums](desktop-models.csv) · [iOS IPA checksums](models.csv) · [Android Wave 1](android/assets/wave1.csv)

| Family | Available firmware | Revisions |
| --- | --- | ---: |
| Connection V3 | English | 1 |
| ON | Fairy, Magic and Wonder Garden in English | 3 |
| Meets | Fairy, Magic, Fantasy, Pastel, Sanrio and Sweets in English and Japanese | 12 |
| Classic | P1 in English and Japanese. P2, Angel, Mothra, Morino, Umino, Genjintch, TamaOtch and Yasashii in Japanese | 10 |
| Color | P’s, 4U+, 4U, iD, iD L and Plus Color in English and Japanese. Hexagon in English. Princess Spacy, 15th and Lovely Melody in Japanese | 16 |
| m!x | 20th, Dream V1, Dream V2, Gift, Melody, Sanrio and Spacy in Japanese | 7 |
| Pix | Wave 2 and Party. Use the language menu in the firmware | 2 |

Use a complete dump matching a [SHA-256 entry](models.csv). A language button selects a different ROM and save. It cannot translate another revision or apply a patch file. Contact the maintainer with the model, byte count and SHA-256 if your patch differs. Keep your firmware private.

## How to choose a version

English is first for models with both editions. An explicit language preference is remembered on Windows and Android. On consoles, menu order changes only the display, leaving the original save filenames intact.

* **Windows** — Choose a loose BIN or ROM or a firmware ZIP, including a ZIP with only one file. Click the language next to Meets. **More color models** opens a second page. Use A, B and C or the buttons on the shell.
* **Android** — Choose **＋ Import** and select a BIN or ZIP. Tap English or Japanese above the Meets shells. Scroll down for the other color models. Tap the shell buttons to play.
* **Mac** — Select **＋ Import** and choose the files. Scroll to the section for your language. Use A, B and C or the shell buttons.
* **3DS** — Install the v1.4.0 CIA or run its 3DSX. Put a ZIP or loose firmware files in `/TamaROMs/` on the card. TamaDS checks the contents on launch and creates correctly named copies in `/3ds/PocketV3/`. Press X in the library to scan again, L/R to move between pages, and tap a title. Y / B / A operate the three buttons.
* **Wii** — Keep models.csv beside boot.dol. The automatic scan runs on launch. Scroll with the D-pad and play with 1 / A / 2.

## Background play and care alerts

### Android Local and Link

1. Finish setting up the pet and tap **☰ → Background play → Start background play**. Allow notifications. Use **Notification settings** to adjust the alerts.
2. Lock the screen, switch apps or open another pet. One pet keeps running at normal speed. It can get hungry or sick. Choosing **Switch from** saves the previous pet and selects the new one.
3. Tap a care alert to return. To end the session, expand the ongoing notification and tap **Stop**, or use the game’s **Background play** menu. Stop before Pi transfers. Background play and alerts work locally without a server.

| Pet | Alerts |
| --- | --- |
| Connection V3 | Attention, hunger, illness and hatch or growth from firmware signals. Repeat alerts are limited. |
| P1, P1 JP and P2 JP | Attention icon and buzzer. |
| ON, Meets, other Classic, earlier color and m!x | Buzzer activity when supported. Other sounds can trigger a notification and silent calls can be missed. |
| Pix Wave 2 and Party | Background play only. No care detection. |

Continuous play uses more battery. For long sessions, review **Background play → Battery settings**. [Android Doze](https://developer.android.com/training/monitoring-device-state/doze-standby) and manufacturer battery restrictions can suspend play or delay alerts. Check for the ongoing notification after a restart. Force stopping or rebooting ends the session.

For ON and Meets, **☰ → Real time** is a separate clock option. With background play off, it advances the firmware clock upon reopening without sending alerts. It uses the time since the last local save. With both options off, leaving the game pauses it.

### Connection V3 on other systems

- **Windows** — Right-click the shell and enable **Care alerts**. Leave the game minimized or unfocused. Click its tray icon to return.
- **Apple Silicon Mac** — Enable **Care alerts** in the game menu, allow notifications and minimize the game. Keep the computer awake. Closing the app ends play on either desktop.
- **Nintendo 3DS** — Press **Start → Lid and lights**, select **Pocket** and close the lid during play. The notification light signals attention, hunger, illness and growth. Pocket requires adequate battery and system support. Sleep catches up on waking. Pause freezes the game.
- **Wii** — Press **− → Care alerts** for in-game banners. Leave WiiTama running and unpaused. Alerts cannot appear in another channel or while the console is off.

## Limits

- m!x and Pix now keep button or frame timing when saving. Windows, Apple Silicon and Android write their periodic m!x and Pix snapshots on a worker thread. Closing a game waits for the save. Older saves still open. After recovery from a damaged save, the rejected file is retained with a .bad suffix.
- Classic, m!x and Pix are experimental. Tests cover boot and saves. They do not cover a full lifespan, every mini-game or every console. The later Classic models have limited icons and controls. Some editions share a shell photo within a family.
- The additional editions and the 25 Color, m!x and Pix entries use device-local saves. Pi and LAN transfers are unavailable for them. Wireless pet connections are limited to Connection V3.
- Pix supports the two Sonix dumps. Use A and C together for the shutter input. Wave 2 and Party can play their own audio. On Android, open the Pix menu, choose **Turn on Pix camera**, grant permission, then enter the camera in the game. Tap **Camera on • Shutter** to take a picture. The rear camera stays active until you turn it off or leave the game. Images go to the emulated sensor. Pictures taken by the game can be stored in the local save. No camera input on other platforms yet. QR exchange is unverified. Pix Wave 1 uses a different image format and did not boot in this core.
- Smart, Paradise, Uratama, Tama-Go, Friends and Mini 2017 are outside this release. Other firmware hashes require individual testing.

The m!x and Pix integrations use [TamaCube](extended/README.md). Shell photography comes from [TamaShell m!x](https://www.tamashell.com/mix) and [TamaShell Pix](https://www.tamashell.com/pix). Run `python tests/catalog.py` to check the platform manifests, or add the path of a private ZIP to check every revision locally.
