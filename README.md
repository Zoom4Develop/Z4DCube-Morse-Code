# Z4DCube MorseCode  V 2.5
Morse keyer / decoder / player / Koch trainer. Same project layout, boards and build style as Z4DCube Player.

## Build (Windows)
Double-click `BUILD_WINDOWS.bat` and press 1-5:

    [1] ESP32 2.4 inch touch board (ESP32-2432S024R)
    [2] M5Stack Tab5
    [3] M5Stack Cardputer Adv
    [4] M5Stack StickS3
    [5] All boards

From cmd: `BUILD_WINDOWS.bat 3` builds one, `BUILD_WINDOWS.bat 3 upload` builds and flashes.
(Linux/macOS: `./build.sh [cyd24|tab5|cardputer|sticks3]`.)

Output, per board, in `build\Z4DCubeMorse_<device>\`:
`*_factory.bin` flash at 0x0 | `*_app.bin` flash at 0x10000 | bootloader.bin | partitions.bin
Merged copy: `dist\Z4DCubeMorse_<device>.bin` and `flasher\firmware\` (for the web flasher).

## Web flasher
After building run `FLASHER.bat` (Chrome / Edge). Edit `flasher/devices.js` for shop links and photos.

## Boot logo / sound
`assets/splash.gif` plays 2 times, `assets/splash.mp3` (`splash.wav`, 16 kHz mono) plays once with the first frame.

## Controls
**Cardputer Adv**: dit `z`/`x`, dah `.` `/`, straight key `Space`/`,`; menus `;` up `.` down `Enter` OK `` ` `` back; keyer `-` `=` WPM, `[` `]` tone, `Del` clear. Grove G1/G2 = external paddles (Settings > GPIO paddles).
**StickS3**: A = dit, B = dah (hold both 1.5 s = leave keyer). Menus: B next, A select, hold A back, hold B previous.
**Touch (2.4" and Tab5)**: DIT / KEY / DAH pads (Tab5 multi-touch = squeeze), `<` = back. 2.4" board: first boot runs touch calibration.

USB serial 115200: `HELP STATUS CALL WPM FARN TONE VOL MODE SWAP LESSON M1..M4 SEND SAVE RESET`

V 2.5 2027 Developed By Zoom4Develop · z4dlabs@gmail.com · youtube @zoom4develop · www.zoom4develop.blogspot.com

About screen: V 2.5 2027, Developed By Zoom4Develop, blog www.zoom4develop.blogspot.com, page 2 = donate QR (paypal.me/zoom4display).
