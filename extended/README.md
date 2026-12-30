# Additional emulator cores

The source under mix/ and pix/ comes from [maragotchi/tamacube](https://github.com/maragotchi/tamacube/tree/2655328fbaf7051c5f3be75f00ebddfeb2a4ee47), GPL-3.0. See LICENSE and the upstream NOTICE.md. The build uses firmware/tama/src/core for the S1C33L27 and tools/pix/pc_core for the Sonix Pix. The adapters use local flash changes and local state only. Android optionally feeds a rear camera to the Pix sensor. The m!x network transport is unavailable. No game firmware is included.

## Android preview 3.6.3

The Android library adds seven experimental revisions to the 51 portable ones. Each has a separate local checkpoint. Menu → Background play keeps one selected pet running at 1× with the screen off. Tama-Go, Friends and Uratama report a sustained attention icon. Mini and Smart use sound detection and can report other game sounds. Wave 1 has no care alerts yet. Widgets, save transfer, wireless links and physical accessories are unavailable on these seven. Existing model IDs and files stay unchanged.

* Tama-Go and Tamagotchi Friends use T7. See [the T7 notes](../v7/README.md).
* Smart EN and Smart JP use the [TamaCube Smart core](https://github.com/maragotchi/tamacube/tree/2655328fbaf7051c5f3be75f00ebddfeb2a4ee47/tools/smart/pc_core) under the included GPL-3.0 license. The bridge runs Japanese firmware without the English-specific instruction shortcuts. The display responds to four touch areas. Use the center button to wake it and Shake for motion input. There is no microphone input. Firmware dumps can contain prior toy data. The original image stays unchanged. The English and Japanese editions use the same [Bandai Mintblue photograph](https://bandai-a.akamaihd.net/bc/img/model/xl/1000160059_2.jpg).
* Uratama JP uses a separate SPLB32 instance with its own LCD routing and buzzer. Shell and printed icons are from [TamaShell, Ura Splash](https://www.tamashell.com/uratama).
* Mini 2017 reuses the CC0 BrickEmuPy-derived instruction handlers and adds a separate memory map, timer events and wake behavior. CPU timing and buzzer pitch are estimates. The shell is [TamaShell, Pink with Swirls](https://www.tamashell.com/20mini). Press the center button on the egg to enter clock setup.

Use android/s1.ps1 to build both Android ABIs. Each host probe takes its DLL as the first argument. The second argument is the matching firmware directory for T7 and Smart or a single BIN for Uratama and Mini. On Windows with GCC, use these commands from the project root.

```
gcc -O3 -shared extended/smart_bridge.c extended/smart/unsp_core.c -o watch.dll
gcc -O3 -shared ura.c v3cpu.c -o uragame.dll
gcc -O3 -shared -DMINI_DIAGNOSTICS mini.c -o minigame.dll
python tests/smart_probe.py watch.dll path/to/roms
python tests/ura_probe.py uragame.dll path/to/UratamaJP.bin
python tests/mini_probe.py minigame.dll path/to/TamagotchiMini2017.bin
```

The probes check input, display changes, sound data, corrupted saves and deterministic replay. The Mini probe also verifies that 3,600 simulated seconds advance the ROM clock by an hour. These are host tests. Physical device performance and complete lifespans are unverified.


### Pix Wave 1 on Android

Slot 57 is an experimental ARM implementation. It runs the unmodified Wave 1 firmware with [Unicorn 2.1.4](https://github.com/unicorn-engine/unicorn/tree/2.1.4) (GPL-2.0 or later). The separate Sonix Pix core continues to handle Wave 2 and Party. The preview reuses the Wave 2 shell. Select the language on the device with short A and B taps. Long touches are gestures on the original Pix. Camera, speaker, IR, rotated sprites, some palette modes and precise hardware timing are unfinished. The original ROM is read-only. The local checkpoint stores RAM and processor state separately from other models. This is a test core, so keep a backup of any important progress.

The Android native build uses the NDK, SDK CMake 3.22.1, Ninja, tar and an MSYS2 sh. Set ANDROID_CMAKE_HOME if your CMake is installed elsewhere. The first build downloads and verifies the upstream archive and builds the ARM target for both ABIs. The native archives are kept outside the checkout.
