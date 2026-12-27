# The controls of the three games

What the player does in each game, and why each action sits where it does on keyboard and mouse, controller and touch screen. The
tables are `titles/crash1/input/controls.cpp`, `titles/crash2/input/controls.cpp` and `titles/crash3/input/controls.cpp`; every key and
button can be changed in the port's menu (Options, Controls), for each game by itself. Sources: the published button lists
(psxdatacenter: [Crash 1](https://psxdatacenter.com/games/U/C/SCUS-94900.html), [Crash 2](https://psxdatacenter.com/games/U/C/SCUS-94154.html),
[Crash 3](https://psxdatacenter.com/games/U/C/SCUS-94244.html)) and the games' own object code, read from the discs (the buttons each state
of Crash and of each machine tests; Crash 3's are in crash3-decomp `docs/notes/controls.md`).

## What the three share

Crash runs along a path and the camera follows it by itself; nothing in the game turns it, so the mouse is not a camera. Running,
jumping and spinning go on all the time and together. That puts them on three different fingers: W A S D under the left hand, the
jump under the thumb, the spin under the mouse's left button.

- **Enter** and Space confirm in every menu. **Esc** pauses and closes the pause menu, and goes back
  one step in the port's menu, which OPTIONS opens. Crash 1's pause has no menu, so there Esc opens the port's menu, which holds the game;
  **P** pauses in all three. Esc, Enter and Space skip a movie or a logo. **Backspace** goes back where a screen can.
- **The key left of 1** speeds the game up while it is held, because Tab shows the counters here. **F5** keeps a quick save and **F9** goes
  back to it, as in PC games; the port's menu has both under Saves, with the one before and an undo. How fast, and whether the speed key
  is held or switched, is on the Controls page. None has a controller button until the player sets one.
- **Q** leaves a level. It is out of the way of the keys held in play, and the later games take it only on the pause menu.
- J spins too, for play without a mouse. No other key is there because of where its button sits on the pad.
- The controller keeps the original's places: A jumps, X spins, B crouches, Y shows the counters. Where a game leaves the triggers
  free, or uses them, they take an action that is held together with A or X.
- On a touch screen a stick stands where the left thumb lands. Jump is the largest button, under the right thumb, and spin beside it.
  Pause is small, in the top right corner. Nothing else has a button all the time: one that means something only now and then shows
  only then (`touchButtonsShown`), and what the pause menu does has none. While Crash 2 or Warped is paused only the stick, Jump and
  Pause stay: its menu takes no other. Crash Bandicoot's pause has no menu, so a button for the port's own shows there.
- The touch buttons stand beside the 4:3 picture where they can. No control stands in the top left corner, so the counter there
  keeps the picture's corner. The others stay at their 4:3 place instead of moving to the sides, and one at the lower right (the blimps left, on Warped's plane) moves clear of Spin.
- No game asks for a second player.

A picture of a button in the game's texts shows the key or the button that is set (`crash::PromptIcons`).

## Crash Bandicoot

The player runs, jumps and spins, and nothing else; on the hog he steers and jumps. He looks at the counters now and then. On the save
screens one button chooses, one picks another place, one goes back.

| action | PlayStation button | keys | controller | touch | why there |
|---|---|---|---|---|---|
| Move | d-pad | W A S D, arrows | left stick, d-pad | stick | |
| Jump | Cross | Space | A | large, corner | the thumb is free of everything else |
| Spin | Square | left button, J, Left Shift | X | beside Jump | pressed while running and jumping |
| Spin, Pick Save Slot | Circle | E, right button | B | | the same spin; the save screen names this key, which is why it is not "Spin" alone |
| Back, Show Counters | Triangle | Backspace, Tab | Y | small, under Pause, on the title's screens | the save screen names this key for going back, so Backspace is first |
| Confirm | Cross | Enter | | | A and Jump do too |
| Pause | Start | P | Menu | small, top | Esc opens the port's menu |
| Leave Level | Select | Q | View | small, top, in a level that lets him leave | taken only where the game lets him leave |

The password screen types with the four face buttons. Its pictures stay the PlayStation's: a password is made of them.

## Crash Bandicoot 2: Cortex Strikes Back

He crouches and slides too: slide, then jump, or slide, then spin, are moves of their own, so crouch needs a finger that is on neither
of the other two. On the jetpack two buttons, held, fly forward and back while the directions steer.

| action | PlayStation button | keys | controller | touch | why there |
|---|---|---|---|---|---|
| Jump, Fly Forward | Cross | Space | A | large, corner | |
| Spin | Square | left button, J, E | X | beside Jump | |
| Crouch, Slide, Fly Back | Circle | Left Ctrl, C | B | above Jump | the little finger, so slide then jump or spin needs no finger to move |
| Fly Forward, Crouch | R1 | Left Shift | RB, RT | | held with the directions; a trigger flies more naturally than A |
| Fly Back | L1 | X | LB, LT | | its opposite, on the other side |
| Show Counters | Triangle | Tab | Y | the player can add it | fruit and lives show by themselves when they change |
| Confirm | Cross | Enter | | | |
| Back | Circle | Backspace | | | the port's menu only; the game's own menus have a row for it |
| Pause | Start | Esc, P | Menu | small, top | |
| Leave Level (Paused) | Select | Q | View | | the pause menu holds the same choice as a row, so touch needs no button |

| riding | jump button | spin button | crouch button |
|---|---|---|---|
| the bear | jump | dash | dash |
| the jet board | speed up | speed up | speed up |
| the jetpack | forward | spin | back |

**Jetpack steering** (Controls page) only turns up and down round. It swaps no buttons, so it cannot disagree with the names above.

## Crash Bandicoot: Warped

Crash 2's moves, two powers of the bosses with buttons of their own, and a machine or an animal in a third of the levels.

| action | PlayStation button | keys | controller | touch | why there |
|---|---|---|---|---|---|
| Jump, Accelerate | Cross | Space | A | large, corner | |
| Spin, Fire, Brake | Square | left button, J, E | X | beside Jump | |
| Crouch, Slide, Body Slam | Circle | Left Ctrl, C | B, RB | above Jump | |
| Run (Speed Shoes) | R2 | Left Shift | RT | latched, once he has the shoes | held with a direction while he jumps |
| Aim (Fruit Bazooka) | L2 | right button, V | LT | latched, above the stick, once he has the bazooka and in a level that takes it | held, as in any shooter; the fire is the left button and RT |
| Counters, Skip Talk | Triangle | Tab | Y | small, top, while someone talks or a boss's reward page is up | fruit and lives show by themselves when they change |
| Confirm | Cross | Enter | | | |
| Back | Circle | Backspace | | | the port's menu only; the game's own menus have a row for it |
| Pause | Start | Esc, P | Menu | small, top | |
| Leave Level (Paused) | Select | Q | View | | the pause menu holds it as a row |

**The fruit bazooka is the one free aim in the three games.** While it is up the mouse moves the sight (a drag on a touch screen), and
spin fires as well as the original's Circle; the directions and the stick still move the sight, and up lowers it, as in the original,
while the mouse goes where it is moved. Run and Aim stay on after a tap on a
touch screen, so the thumb is free to jump, aim and fire.

The machines, where a key differs from the action's name (`crash3::playControls`):

| riding | keys | controller, as the original |
|---|---|---|
| motorcycle | W or Space accelerates, S or left button brakes, A and D steer | A accelerates; X, B or RB brakes |
| jet ski | W or Space accelerates, A and D steer; the directions flip it in the air | A accelerates |
| plane | left button fires, Left Ctrl rolls, W A S D steer, Space slows down | B or RB fires, X rolls, A slows down |
| under water | Space kicks, left button or Left Ctrl spins forward; on the sub they are the torpedo and the burst | A, X, B |
| tiger | Space jumps, left button or Left Ctrl runs faster | A; X, B or RB |
| baby dinosaur | Space jumps, Left Ctrl gets off | A; B or RB |

The original's motorcycle uses only left and right, and its jet ski has no use for up on the water, so W is free to be the
accelerator there. On the plane the left button is the gun because it fires in every game with one.
