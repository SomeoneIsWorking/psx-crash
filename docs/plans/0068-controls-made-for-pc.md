---
id: 0068
title: Controls made for keyboard and mouse, controller and touch screen
status: done
created: 2026-12-24
---

# 0068 — Controls made for keyboard and mouse, controller and touch screen

psxport plan 0282 for Crash 1, 2 and 3. What the player does and why each action has its place is `docs/controls.md`.

- Each game has a table of actions and a touch layout of its own (`titles/<title>/input/controls.cpp`). The ids carry the game,
  because one settings file holds the keys of all three.
- `crash::PromptIcons` draws the key or button that is set where a game's text has a picture of a PlayStation button (Crash 1 and 3;
  no text Crash 2 can reach has one).
- `crash3::playControls` gives the machines their keys and the bazooka's sight to the mouse. `crash3::nameButtons` names L2 and R2, which
  the game writes as words.
- Crash 1's boot logos leave on Cross as well as Start, because Enter and Space confirm and are no longer Start.
- A touch layout has Jump, Spin, Crouch where the game has it, and Pause. `touchButtonsShown` adds a button while it means something: Crash
  1's Leave Level in a level and Back on the title's screens; Warped's Run and Aim once he has the power, on foot, and Skip Talk while a
  head talks or a boss's reward page is up. Crash 2's counters are the player's to add.
- Paused, Crash 2 and Warped keep the stick, Jump and Pause, the only controls their menu reads (`DispC` state 14), so nothing covers the
  percentage. Crash 1's pause has no rows, so a button for the port's menu shows while its pause object lives.
- `HudPlacement` keeps the counters clear of the touch buttons (psxport `hudMargins`): the one at the top left stays in the corner, the
  others stay at their 4:3 place, and the blimps left on Warped's plane move clear of Spin.

## Progress

Played hidden, each run with settings and a card of its own:

- Crash 1: Enter alone goes from boot past the logos to the main menu. Space jumps, the left button spins. The save screen shows
  Backspace and Space, and Y and A once an Xbox pad is used.
- Crash 2: W, Space, the left button and Left Ctrl move, jump, spin and crouch; P pauses. On the jetpack (scene 0x07) Left Shift and
  Space fly forward and X back.
- Crash 3: Space and Left Ctrl jump and crouch. Left Shift runs, 28.6 against 22.5 thousand units a
  frame. With the powers set by the debug channel, the mouse moved the bazooka's
  sight the way it was moved and the left button fired. W drives the jet ski (scene 0x0D) and the motorcycle (0x14); on the plane
  (0x13) the left button fires, Left Ctrl rolls and Space slows it. Button pictures and "L2 BUTTON", put into the pause menu's rows
  by the debug channel, showed Space, Tab, LMB and RIGHT MOUSE, and A, Y, X and LT with an Xbox pad.
- Each game: the Controls page lists its actions, and at 2400x1080 a touch brings its layout up. Jump on it jumped in Crash 1 and 3,
  measured in the air.
- Touch layouts at 2400x1080 in the Auto shape, counters shown: levels, three bosses, Warped's plane and motorcycle, Crash 1's title
  menu. No button covers a counter. With the powers set by the debug channel Run and Aim appear on foot, and neither does on the plane or
  the motorcycle; Aim raises the bazooka. Skip Talk was not seen up.
- By touch at 2400x1080: Crash 1's options button shows with the pause and not in play, opens the port's menu, and Esc or Resume comes back
  to the pause; Pause again goes on. In Crash 2 and Warped the stick and Jump pick OPTIONS on the pause menu, and closing the port's menu
  comes back to it.
- On the Controls page Jump was set to U in each game: U jumps then and Space no longer does. The key left of 1, held, runs each game at
  89.7 frames a second against 29.9.

Not played: Crash 3's boss reward pages themselves, the tiger, the baby dinosaur and the water levels; Crash 2's bear and jet board; a
drag of the bazooka's sight; a real touch screen or controller. psxport holds the mouse for the whole of Crash 3 (`mouseLook` is
fixed for a title), though only the bazooka uses it.
