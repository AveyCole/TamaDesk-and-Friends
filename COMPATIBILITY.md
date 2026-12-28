# Firmware and controls

The current Windows, Apple Silicon, Android Local and Link, Wii and Nintendo 3DS libraries recognize the same 51 revisions. Each revision has a separate save. Back up your saves before updating.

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

* **Windows** — Choose a firmware ZIP, including a ZIP with only one file. Click the language next to Meets. **More color models** opens a second page. Use A, B and C or the buttons on the shell.
* **Android** — Choose **＋ Import** and select a BIN or ZIP. Tap English or Japanese above the Meets shells. Scroll down for the other color models. Tap the shell buttons to play.
* **Mac** — Extract BIN files first. Select **＋ Import** and choose the files. Scroll to the section for your language. Use A, B and C or the shell buttons.
* **3DS** — Install the v1.3.2 CIA or run its 3DSX. Put a ZIP or loose firmware files in `/TamaROMs/` on the card. TamaDS checks the contents on launch and creates correctly named copies in `/3ds/PocketV3/`. Press X in the library to scan again, L/R to move between pages, and tap a title. Y / B / A operate the three buttons.
* **Wii** — Use the filenames in the table of hashes. The Windows Prepare-SD.ps1 helper can name files from a ZIP. Scroll with the D-pad and play with 1 / A / 2.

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
- The 25 additional Color, m!x and Pix entries use device-local saves. Pi and LAN transfers are unavailable for them. Wireless pet connections are limited to Connection V3.
- Pix supports the two Sonix dumps. Use A and C together for the shutter input. Wave 2 and Party can play their own audio. On Android, open the Pix menu, choose **Turn on Pix camera**, grant permission, then enter the camera in the game. Tap **Camera on • Shutter** to take a picture. The rear camera stays active until you turn it off or leave the game. Images go to the emulated sensor. Pictures taken by the game can be stored in the local save. No camera input on other platforms yet. QR exchange is unverified. Pix Wave 1 uses a different image format and did not boot in this core.
- Smart, Paradise, Uratama, Tama-Go, Friends and Mini 2017 are outside this release. Other firmware hashes require individual testing.

The m!x and Pix integrations use [TamaCube](extended/README.md). Shell photography comes from [TamaShell m!x](https://www.tamashell.com/mix) and [TamaShell Pix](https://www.tamashell.com/pix). Run `python tests/catalog.py` to check the platform manifests, or add the path of a private ZIP to check every revision locally.
