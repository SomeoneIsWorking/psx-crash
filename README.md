# Crash Bandicoot Revamped Collection

Play *Crash Bandicoot*, *Crash Bandicoot 2: Cortex Strikes Back* and *Crash Bandicoot: Warped* on your PC, from your
own PlayStation discs. One program holds all three and asks which one to play.

[![Watch the trailer](docs/media/trailer.jpg)](https://youtu.be/LqkRXKrxLqY)
*[Watch the trailer](https://youtu.be/LqkRXKrxLqY) (37 seconds), or its [upright version](https://youtube.com/shorts/DKMPpuLJAVc) for phones.*

![Crash runs along N. Sanity Beach past the wreck of a ship](docs/media/crash1-beach.jpg)

## What the port adds

- **Widescreen.** The view is wider and shows more of the level. Nothing is stretched. The
  counters and boss health bars stand at the sides.
- **Straight textures.** Walls and floors do not bend or swim as they do on the console.
- **60 fps.** The originals run at 30; the frames in between are drawn from the game's own movement.
- **Sharper picture.** 3D is drawn at up to 8 times the original resolution.
- **No waiting for the disc.** The game's own loading waits are cut short.
- **Autosave and Continue.** The game saves by itself after each level, and Continue at the top of the menu picks up
  from there. The saves you make yourself are kept separately.
- **Controls for a PC.** Keyboard and mouse, controller and touch screen each have a layout made for the game, and you can
  change every key.
- **Quick save and quick load.** Keep any moment of play and go back to it. The last two are held, apart from the game's own
  saves.
- **Speed up.** The game runs two, three or four times as fast while you hold a key.
- **Infinite lives.** An option in the port's menu: you never see a game over.
- **Boxes out of the total.** Options: Crash 1 gets a box counter, and Crash 2's also shows how many boxes the level has.
- **The mouse aims** the fruit bazooka in Warped.
- **Steady 3D.** Textures stay straight and edges still; one switch in the menu brings the console's look back.
- **Updates itself.** The menu says when a newer version is out, and installs it when you ask. On Windows and Linux.

## What you need

A disc image of each game you want to play; one is enough to start. No game files come with the download.

| Game | Version | Disc | CRC32 |
|---|---|---|---|
| Crash Bandicoot | USA | `SCUS_949.00` | `41B5F211` |
| Crash Bandicoot 2: Cortex Strikes Back | USA | `SCUS_941.54` | `395C0916` |
| Crash Bandicoot: Warped | USA | `SCUS_942.44` | `05E3012B` |

Other regions, revisions and changed copies are refused; the first screen then says why and lets you choose another. The image can be a `.chd` or a `.bin`/`.cue`. The CRC32 is that of the disc's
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

Play with keyboard and mouse, a controller, or a touch screen. Esc pauses, and Options in the pause menu opens the port's own menu
(Crash 1's pause has no menu, so there Esc opens it), with the picture settings and
the options above; F11 switches full screen. Every key and button can be changed there, under Controls, for each game by
itself, and the games' texts show the one you set.

| Action | Keyboard and mouse | Controller |
|---|---|---|
| Move | W A S D or arrow keys | Left stick or d-pad |
| Jump; accelerate | Space | A |
| Spin; brake | Left mouse button | X |
| Crouch, slide, body slam (Crash 2 and Warped) | Left Ctrl or C | B |
| Fly the jetpack forward, back (Crash 2) | Space, Left Ctrl | RT, LT |
| Run with the speed shoes (Warped) | Left Shift | RT |
| Aim the fruit bazooka (Warped), then fire | Right mouse button and mouse, left button | LT and stick, RT |
| Show the counters | Tab | Y |
| Confirm | Enter or Space | A |
| Pause | Esc, P (the first game: P) | Menu |
| Leave the level (Crash 2 and Warped: while paused) | Q | View |
| Speed the game up | the key left of 1, held | - |
| Quick save, quick load | F5, F9 | - |

On Warped's motorcycle and jet ski W accelerates too. [docs/controls.md](docs/controls.md) has every key, and what each
does on the animals and machines.

## Screenshots

Pictures in widescreen with the resolution raised.

| Crash Bandicoot | Crash Bandicoot 2 | Crash Bandicoot: Warped |
|---|---|---|
| ![Crash faces Ripper Roo by a waterfall](docs/media/crash1-ripper-roo.jpg) | ![Crash runs through a sewer towards a lab worker](docs/media/crash2-sewer.jpg) | ![Coco on the Great Wall](docs/media/crash3-great-wall.jpg) |
| ![Crash at a rope bridge by a Danger sign](docs/media/crash1-bridge.jpg) | ![Crash in an ice canyon with TNT and Nitro crates](docs/media/crash2-ice.jpg) | ![Crash meets a two-headed giant in a medieval village](docs/media/crash3-medieval.jpg) |

## Known problems

In v0.5.1, the current release:

- **None of the three games has been played through to the end in this port.** Levels in all three load and play.
- In widescreen, a few spots at the sides are still wrong: the sky shows beside the walls in one level of Crash Bandicoot, and
  the lava stops short beside the start of one level of Warped. Where a level has nothing past the original picture's edge, its
  mirror image fills the side. Setting the picture to 4:3 avoids all of it.
- Crash Bandicoot can drop frames.
- On a Mac, only the first game has been played, briefly, on an Apple silicon model. The other two are untried there.

Something wrong? Press B in the game, or choose Report a problem in the menu. Write what is wrong and press Save. Then open the folder it
shows and attach `bug-report.zip` to a [new issue](https://github.com/SomeoneIsWorking/psx-crash/issues/new). After a crash, the port
packs such a report by itself at the next start, in the same `bug-reports` folder. Nothing is sent on its own. The zip holds
pictures of the game, the buttons pressed since the start and the memory card, and no copy of the game.

## Thanks

To the players who report problems through RecompLauncher: their logs led to the fix for Crash 3 closing as a level loaded.
To Pao-8000 on GitHub, who found that choosing another game closed the program and that the left stick was hard to steer with, and showed the gaps in Crash 2's bonus stages.
To aaronp1talit-source on GitHub, for a careful list of what goes wrong in Crash 2.

## For developers

The port is C++ on [psxport](https://github.com/SomeoneIsWorking/psxport). [docs/development.md](docs/development.md)
says how to build it, how it works and where everything is.

## Credits

Button pictures by Kenney (www.kenney.nl). Button Icons and Controls by Zacksly (CC BY 3.0, https://zacksly.itch.io), made into a font.

## Legal

The code's licence is in [LICENSE](LICENSE). The menus' lettering is [Skranji](https://github.com/google/fonts/tree/main/ofl/skranji)
by Font Diner, under the SIL Open Font License 1.1 (`assets/menu/Skranji-OFL.txt`).

This is a fan project, not affiliated with or endorsed by the owners of the games, who hold all rights to them.

Built with AI assistance (Claude and other LLMs).
