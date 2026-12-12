# Cavia Catch

Een 1-bit spelletje voor de Flipper Zero. Speel het hier, of zet het op je eigen Flipper.

![Cavia Catch op het 128×64-scherm](screenshots/cavia-catch.webp)

**Speel het in je browser:** [davyschroeder.nl/flipper.html](https://davyschroeder.nl/flipper.html)

## Zo speel je

- Vang wortels, sla en komkommer: elk stuk is 1 punt.
- De gouden paardenbloem is 5 punten en geeft een hartje terug.
- Stenen kosten een hartje. Na drie hartjes ben je af.
- Druk OK voor een popcorn-sprong. Kaats je in de lucht tegen een steen, dan krijg je 2 punten. De POP-balk laadt daarna weer op.

← → lopen · OK / Spatie / ↑ popcorn-sprong · Esc pauze

## Op je echte Flipper

1. Zet `application.fam` en `cavia_catch.c` samen in een map `cavia_catch`.
2. Installeer ufbt en sluit je Flipper met USB aan.
3. Bouw en start het spel in die map:

```
pip install --upgrade ufbt
cd cavia_catch
ufbt launch
```

Het spel komt daarna ook onder Apps → Games te staan. Met Back verlaat je het vanaf het titelscherm, en lang Back drukken sluit het altijd af.

---

## English

A 1-bit game for the Flipper Zero. Play it here, or put it on your own Flipper.

**How to play**

- Catch carrots, lettuce and cucumber: each piece is 1 point.
- The golden dandelion is 5 points and gives you a heart back.
- Stones cost a heart. After three hearts you're out.
- Press OK for a popcorn jump. Bounce a stone away while in the air and you get 2 points. The POP bar then charges again.

← → walk · OK / Space / ↑ popcorn jump · Esc pause

**On your real Flipper**

1. Put `application.fam` and `cavia_catch.c` together in a folder `cavia_catch`.
2. Install ufbt and connect your Flipper with USB.
3. Build and start the game in that folder: `pip install --upgrade ufbt`, `cd cavia_catch`, `ufbt launch`.

After that the game is also listed under Apps → Games. Back leaves it from the title screen, and holding Back always closes it.

## Bestanden / Files

| | |
|---|---|
| `cavia_catch.c` | Het spel voor de Flipper (C) / the Flipper app |
| `application.fam` | App-manifest voor ufbt / app manifest for ufbt |
| `cavia_catch.png` | Pictogram in het appmenu (10×10) / menu icon |
| `web/index.html` | De speelbare browserversie, één HTML-bestand / the playable browser version |

De highscore wordt op de SD-kaart bewaard (`apps_data/cavia_catch/best.bin`).

Invict Game Studio · [davyschroeder.nl](https://davyschroeder.nl)
