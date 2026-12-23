# Crash Bandicoot Revamped Collection

Play *Crash Bandicoot*, *Crash Bandicoot 2: Cortex Strikes Back* and *Crash Bandicoot: Warped* on your PC, from your
own PlayStation discs. One program holds all three and asks which one to play.

![Crash runs a jungle path beside a warthog](docs/media/crash1-jungle.png)

## What the port adds

- **Widescreen.** The view is wider and shows more of the level. Nothing is stretched.
- **60 fps.** The originals run at 30; the frames in between are drawn from the game's own movement.
- **Sharper picture.** 3D is drawn at up to 8 times the original resolution.
- **No waiting for the disc.** The game's own loading waits are cut short.

## What you need

A disc image of each game you want to play; one is enough to start. No game files come with the download.

| Game | Version | Disc | CRC32 |
|---|---|---|---|
| Crash Bandicoot | USA | `SCUS_949.00` | `41B5F211` |
| Crash Bandicoot 2: Cortex Strikes Back | USA | `SCUS_941.54` | `395C0916` |
| Crash Bandicoot: Warped | USA | `SCUS_942.44` | `05E3012B` |

Other regions and revisions are refused. The image can be a `.chd` or a `.bin`/`.cue`. The CRC32 is that of the disc's
raw data track, the `.bin` file; a `.chd` file has a different one.

## Play

1. Download the file for your system from the [latest release](https://github.com/SomeoneIsWorking/psx-crash/releases/latest):

   | System | File |
   |---|---|
   | Windows 10 or 11, 64-bit | `-windows-x86_64.zip`: unpack it and open the `.exe` |
   | Linux, 64-bit, Steam Deck included | `.AppImage`: make it executable and open it |
   | macOS 13.3 or later | `-macos-arm64.zip` for Apple silicon, `-macos-x86_64.zip` for Intel: unpack it and open the app; macOS asks you to allow it the first time |

2. The first screen asks for your disc image. Choose it once; the program remembers it.

   It needs a graphics card with Vulkan support.

Play with a controller or the keyboard. Esc opens the port's own menu, with the picture settings and the options
above; F11 switches full screen.

| PlayStation button | Key |
|---|---|
| D-pad | Arrow keys or W A S D |
| Cross, Circle, Square, Triangle | K, L, J, I |
| L1, R1, L2, R2 | Q, E, 1, 3 |
| Start, Select | Enter, Right Shift or Tab |

## Screenshots

Pictures at 4:3 with the resolution raised.

| Crash Bandicoot | Crash Bandicoot 2 | Crash Bandicoot: Warped |
|---|---|---|
| ![Crash at a rope bridge by a Danger sign](docs/media/crash1-bridge.png) | ![Crash faces Tiny on the boss arena's platforms](docs/media/crash2-tiny.png) | ![Coco on the Great Wall at night](docs/media/crash3-great-wall.png) |
| ![Crash fights Papu Papu in his hut](docs/media/crash1-papu-papu.png) | ![Crash rides the jet board down a jungle river](docs/media/crash2-river.png) | ![Crash on his motorbike at a night race start](docs/media/crash3-motorbike.png) |
| | ![Crash in a warp room](docs/media/crash2-warp-room.png) | ![The N. Gin mech battle on the moon](docs/media/crash3-n-gin.png) |

## Known problems

In v0.3.0, the current release:

- **None of the three games has been played through to the end in this port.** Levels in all three load and play.
- Saving in Crash Bandicoot: Warped has not been tried in this version.
- In widescreen, scenery at the left and right edges can be missing or end in jagged edges: on the first beach in
  Crash Bandicoot, and at N. Gin in Warped. Setting the picture to 4:3 avoids it.
- Crash Bandicoot can drop frames.
- On a Mac, only the first game has been played, briefly, on an Apple silicon model. The other two are untried there.

Press B in the game to save a report of what went wrong, or [open an
issue](https://github.com/SomeoneIsWorking/psx-crash/issues).

## For developers

The port is C++ on [psxport](https://github.com/SomeoneIsWorking/psxport). [docs/development.md](docs/development.md)
says how to build it, how it works and where everything is.

## Legal

The code's licence is in [LICENSE](LICENSE).

This is a fan project, not affiliated with or endorsed by the owners of the games, who hold all rights to them.

Built with AI assistance (Claude and other LLMs).
