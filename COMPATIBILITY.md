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
* **Wii and 3DS** — Use the canonical filenames in the table of hashes on the SD card. The Windows Prepare-SD.ps1 helper can identify and rename files from a ZIP. On Wii scroll through installed firmware with the D-pad. On 3DS press L and R to move between pages, then tap a title. Use 1 / A / 2 on Wii and Y / B / A on 3DS.

## Real time on Android

In an ON or Meets game, tap **☰** and select **Real time**. Turn it on separately for each pet. When the pet reopens, the emulator advances the firmware clock by the seconds since the last local save. Switching apps, locking the phone and closing the app all work. Enable this after setting the pet’s date and time. Leave it off to pause when you leave.

The clock catches up on return. The app does not run continuously, replay every missed animation or send care alerts while closed. The firmware determines how care needs change. Manual phone clock changes can affect the interval. A transferred save starts a new local interval.

## Limits

- Classic, m!x and Pix are experimental. Tests cover boot and saves. They do not cover a full lifespan, every mini-game or every console. The later Classic models have limited icons and controls. Some editions share a shell photo within a family.
- The 25 additional Color, m!x and Pix entries use device-local saves. Pi and LAN transfers are unavailable for them. Wireless pet connections are limited to Connection V3.
- Pix supports the two Sonix dumps. Use A and C together for the shutter input. Camera feed, QR exchange and Pix audio are unavailable. Pix Wave 1 uses a different image format and did not boot in this core.
- Smart, Paradise, Uratama, Tama-Go, Friends and Mini 2017 are outside this release. Other firmware hashes require individual testing.

The m!x and Pix integrations use [TamaCube](extended/README.md). Shell photography comes from [TamaShell m!x](https://www.tamashell.com/mix) and [TamaShell Pix](https://www.tamashell.com/pix). Run `python tests/catalog.py` to check the platform manifests, or add the path of a private ZIP to check every revision locally.
