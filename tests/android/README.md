# Android background test

Use a disposable Android 15 emulator. This instrumentation replaces the test app's firmware and save files. Never run it against personal saves.

Build 3ds/lid_test.c on a little-endian host with V3_IRQ_CLD defined and pass the Connection V3 firmware path and an output path named hungry.sav. The fixture comes from simulated button presses. Copy that save and your own ConnectionV3EN.bin, MeetsSanrioEN.bin, P1.bin and 4UEN.bin to /data/local/tmp/ on the test emulator.

Compile Probe.java with SDK 36 and D8 (min API 26). In the test manifest set the instrumentation name to qa.meets.Probe and target org.pocketv3.local or org.pocketv3.community. Sign the test APK with the app's test key. Install both APKs in the emulator, allow notifications and start the instrumentation with am instrument -w.

The test starts a V3 session, switches the display off, checks elapsed emulation time and the hunger notification, wakes the device, switches pets, and verifies background save and reload for three more models. A real device and a long idle period are needed to exercise manufacturer battery policies.
