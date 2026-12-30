# Tama-Go and Tamagotchi Friends for TamaDroid

This is an experimental Android preview. Import the two revisions listed in android/assets/v7.csv. The ROMs are not part of the source. Tap the shell buttons from left to right to select, confirm or go back. Set an hour during Friends setup before advancing to the birthday, name and egg screens.

Each device has a local save. Leaving play pauses the device. The app stores a separate CPU, EEPROM, timing and sound snapshot for each model on pause and every 30 seconds. The widget, background care, transfers, accessory figures and IR or NFC connections are not supported for these two models.

The core and LCD icon bitmaps come from [mameise’s T7 in Paramix Studio](https://github.com/mameise/Paramix-Studio/tree/8f7c6a61a9eedf2d5f9b7ceba197385dd153255f/t7) under the included GPLv3 license. The upstream project credits [asterick’s tamago](https://github.com/asterick/tamago) and T7Emu. The icons are upstream artist redraws. Shell photographs are from [TamaShell’s green Mametchi Tama-Go](https://www.tamashell.com/tttg) and [pink gem Friends](https://www.tamashell.com/friends). Artwork remains with its owners.

Build bridge.c as a single translation unit using T7_VIDEO_CYCLES and T7_FASTRUN. android/v7jni.c includes the bridge for the Android build. To check the host version from the repository root on Windows, run the following commands with a directory containing both matching BINs.

```
gcc -O3 -shared -DT7_VIDEO_CYCLES -DT7_FASTRUN v7/bridge.c -o V7.dll
python tests/v7_probe.py V7.dll path/to/roms
```
