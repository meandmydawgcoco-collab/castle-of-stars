# Castle of Stars

**Super Mario 64, playable inside Super Mario Odyssey on PC.**

This is a fan project and an early beta. It is free, and it is not made or approved by Nintendo. **Expect bugs, and please [report them](https://github.com/meandmydawgcoco-collab/castle-of-stars/issues). Feature requests are welcome too.**

## What you need

You bring both games yourself. Nothing from either game is in this download.

- **Super Mario 64**, the US version, as a ROM you made from your own cartridge
- **Super Mario Odyssey 1.4.1**, from your own copy, already set up in [Super Odyssey PC Recomp](https://github.com/Simon3Sarkis/super-odyssey-pc-recomp) 1.6.0 and started at least once
- Windows 10 or 11, 6 GB of free space, and an internet connection for the first build

## How to install

**With RecompLauncher:** install Castle of Stars there, choose your two games, and it builds the rest by itself.

**On your own:**

1. Download `Castle-of-Stars-Setup.exe` and put it in a folder of its own.
2. Double-click it.
3. Pick your Mario 64 ROM, then the folder that holds `SuperOdysseyRecomp.exe`.
4. Press **Build** and wait. It takes 15 to 45 minutes, depending on the PC, and a little longer with the Render96 textures. The window shows how far it is.
5. Start **Play Castle of Stars**.

To update from an older beta, put the new setup into the same folder, start it and press **Build** again. Your save and your choices stay.

Your own Odyssey and its saves stay as they are. The game gets a copy of its own.

Windows may warn you because the program is new and not signed. The source is here on this page if you want to check or build it yourself.

## What is in this beta

The whole game, from the castle grounds to the third Bowser fight and the ending:

- The castle with all its floors, the courtyard, and doors that count your stars
- All 15 courses, their second parts (slides, the sunken ship, the volcano, the pyramid, the igloo) and Bowser's three levels
- The secret courses and the three caps
- All three fights with Bowser, and the ending
- 120 stars, with the ones for 100 coins, the Toads' and the rabbit's
- Mario 64's own moves and rules: eight health, coins, lives, red coins, races, bosses
- Mario 64's music and sound effects
- Lava, water, wind and quicksand that work as in Mario 64

**How far it is tested:** every star was taken in a test and counted. In most of those tests Mario started close to the star, so the ways there are only partly tried. Expect rough spots, above all with Odyssey's moves, and please report them.

## Controls

With Mario 64's moves. Buttons are named as on a Switch pad; on an Xbox pad they go by position, so jump is the two buttons at the right and bottom.

| | Pad | Keyboard |
|---|---|---|
| Walk and run | Left stick | W A S D |
| Turn the camera | Right stick | Mouse |
| Jump | A or B | K or J |
| Punch, dive, pick up, read a sign | X or Y | L or I |
| Crouch; in the air: ground pound | ZL or ZR | 1 or 3 |
| Pause menu | + | Enter |

Long jump: run, crouch, then jump. Backflip: stand still, crouch, then jump. You can change every key under Options > PC Settings > Controls.

## Your choice

Where both games have their own version of something, you can pick. So far:

- Sky, trees, coins and shadows
- The camera: Mario 64's or Odyssey's
- The star select page before a course, and the page after a star
- The star pickup: Mario 64's dance or Odyssey's
- Cappy's remarks
- Mario's moves
- How swimming looks
- The health display
- Speech on screen or skipped
- Sound effects from Mario 64, Odyssey or both
- The star's name when a course starts
- Textures: Mario 64's, or the [Render96 HD texture pack](https://github.com/pokeheadroom/RENDER96-HD-TEXTURE-PACK) if you download it yourself and pick its ZIP file in the setup

A window asks you before the first start. Open `Choices.exe` to change your mind later, also while you play. Everything starts out Mario 64's way.

## What is still missing

- A choice of Mario's look, and pictures in the choices window.

Known problems:

- The very first start can take a few minutes on a slower PC. A small window tells you when that happens.
- With Odyssey's moves, the camera got stuck under the ground once after a star. We could not make it happen again; leaving the level helps.
- The map (the - button) shows Odyssey's own Mushroom Kingdom.

## Something is wrong?

- **"This is not the USA version"**: the ROM has to be the US release, unchanged. The European, Japanese and Shindou versions and ROM hacks don't work.
- **A file could not be written, or files go missing during the build**: your antivirus may have removed one. Look in its history, and please tell us which file it was.
- **It runs slowly**: lower the resolution under Options > PC Settings.

Anything else? Open an issue and say what you did and what happened. If the build stopped, add `build-log.txt` from the `Castle of Stars` folder.

How it works inside: [for-nerds.md](for-nerds.md)
