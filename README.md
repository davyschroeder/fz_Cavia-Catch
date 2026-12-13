# Cavia Catch

A 1-bit game for the Flipper Zero. You are a guinea pig: catch the falling vegetables, dodge the stones and popcorn over danger.

![Cavia Catch on the 128x64 screen](screenshots/cavia-catch.png)

**Play it in your browser:** [davyschroeder.nl/cavia-catch.html](https://davyschroeder.nl/cavia-catch.html)

## How to play

- Catch carrots, lettuce and cucumber: each piece is 1 point.
- The golden dandelion is 5 points and gives you a heart back.
- Stones cost a heart. After three hearts you're out.
- Press OK for a popcorn jump. Bounce a stone away while in the air and you get 2 points. The POP bar then charges again.

| | Flipper | Browser |
|---|---|---|
| Walk | Left / Right | ← → |
| Popcorn jump | OK or Up | Space, Enter or ↑ |
| Pause | Back | Esc |
| Quit | Back on the title screen, or hold Back | |

## On your real Flipper

### Download (easiest)

1. Download [`cavia_catch.fap`](https://github.com/davyschroeder/fz_Cavia-Catch/releases/latest/download/cavia_catch.fap). It is built automatically from the newest code on `main` for the official firmware.
2. Open [qFlipper](https://flipper.net/downloads) and connect your Flipper with USB.
3. In the file manager, drag the file to `SD Card/apps/Games`.
4. Start it on your Flipper with **Apps → Games**.

Does the Flipper say the API doesn't match? Update the firmware in qFlipper first.

### Build it yourself

1. Download this repository (Code → Download ZIP) or clone it. The app needs `application.fam`, `cavia_catch.c` and `cavia_catch.png` together in one folder.
2. Install [ufbt](https://github.com/flipperdevices/flipperzero-ufbt) and connect your Flipper with USB.
3. Build and start the game in that folder:

```
pip install --upgrade ufbt
cd fz_Cavia-Catch
ufbt launch
```

After that the game is also listed under Apps → Games. The high score is kept on the SD card (`apps_data/cavia_catch/best.bin`).

## Status

The game logic and the drawing of the C version have been run on a PC against a small stand-in for the Flipper API, with the warning flags of the Flipper app build and with address and undefined-behaviour checks on. It has **not** been built with ufbt or played on a real Flipper yet. If `ufbt launch` reports an error, please open an issue with the message.

## Files

| File | What it is |
|---|---|
| `cavia_catch.c` | The game for the Flipper |
| `application.fam` | App manifest for ufbt |
| `cavia_catch.png` | Icon in the app menu (10x10) |
| `web/index.html` | The browser version, one file that also works from disk |

The browser version is made from the game's page on [davyschroeder.nl](https://davyschroeder.nl/cavia-catch.html); both versions have the same rules and the same sprites.

Invict Game Studio · [davyschroeder.nl](https://davyschroeder.nl)
