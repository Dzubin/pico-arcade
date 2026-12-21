# Arcade

Twenty-four short, easy games for a seven year old. Author: Thomas Dzubin.

It runs on two machines:

- Pimoroni PicoSystem (RP2040, 240 by 240 screen, D-pad and A, B, X, Y
  buttons, piezo speaker, RGB LED).
- ClockworkPi PicoCalc (RP2040 or RP2350, 320 by 320 screen, keyboard,
  stereo speakers), with the picture stretched to fill the screen.

The first twelve are built round the player's name: letters to pop, catch,
eat and spell, a memory pad and a wall of bricks made of its letters, and the
player's figure as the runner and the maze walker. The second twelve are plain
fun: bat and ball, a flying bird, noughts and crosses, space bugs, road
crossing, car racing, treasure digging, a button reflex test, a sliding
puzzle, a fish that grows, and two number games.

## Screenshots

Frames drawn by the program itself, with NAME standing in for the player's
name.

<table>
<tr><td align="center"><img src="screenshots/00a-splash.png" width="240" alt="Title screen"><br>Title screen</td><td align="center"><img src="screenshots/00b-menu.png" width="240" alt="Game selection"><br>Game selection</td></tr>
<tr><td align="center"><img src="screenshots/00c-scores.png" width="240" alt="High scores of one game"><br>Y on the menu: one game's top three</td><td align="center"><img src="screenshots/00d-clear.png" width="240" alt="Clear high scores question"><br>Y on the title screen: clear the scores?</td><td align="center"><img src="screenshots/00e-result.png" width="240" alt="Result screen"><br>Result screen after a round</td></tr>
</table>

The games, in menu order:

<table>
<tr><td align="center"><img src="screenshots/01-runs.png" width="240" alt="NAME Runs"><br>NAME Runs</td><td align="center"><img src="screenshots/02-bricks.png" width="240" alt="NAME Bricks"><br>NAME Bricks</td><td align="center"><img src="screenshots/03-maze.png" width="240" alt="NAME Maze"><br>NAME Maze</td></tr>
<tr><td align="center"><img src="screenshots/04-pop.png" width="240" alt="Pop NAME"><br>Pop NAME</td><td align="center"><img src="screenshots/05-says.png" width="240" alt="NAME Says"><br>NAME Says</td><td align="center"><img src="screenshots/06-snake.png" width="240" alt="NAME Snake"><br>NAME Snake</td></tr>
<tr><td align="center"><img src="screenshots/07-whack.png" width="240" alt="NAME Whack"><br>NAME Whack</td><td align="center"><img src="screenshots/08-paint.png" width="240" alt="NAME Paint"><br>NAME Paint</td><td align="center"><img src="screenshots/09-catch.png" width="240" alt="NAME Catch"><br>NAME Catch</td></tr>
<tr><td align="center"><img src="screenshots/10-match.png" width="240" alt="NAME Match"><br>NAME Match</td><td align="center"><img src="screenshots/11-blast.png" width="240" alt="NAME Blast"><br>NAME Blast</td><td align="center"><img src="screenshots/12-spell.png" width="240" alt="Spell NAME"><br>Spell NAME</td></tr>
<tr><td align="center"><img src="screenshots/13-ping-pong.png" width="240" alt="Ping Pong"><br>Ping Pong</td><td align="center"><img src="screenshots/14-flap-bird.png" width="240" alt="Flap Bird"><br>Flap Bird</td><td align="center"><img src="screenshots/15-tic-tac-toe.png" width="240" alt="Tic Tac Toe"><br>Tic Tac Toe</td></tr>
<tr><td align="center"><img src="screenshots/16-invaders.png" width="240" alt="Invaders"><br>Invaders</td><td align="center"><img src="screenshots/17-road-hop.png" width="240" alt="Road Hop"><br>Road Hop</td><td align="center"><img src="screenshots/18-racer.png" width="240" alt="Racer"><br>Racer</td></tr>
<tr><td align="center"><img src="screenshots/19-treasure.png" width="240" alt="Treasure"><br>Treasure</td><td align="center"><img src="screenshots/20-button-bash.png" width="240" alt="Button Bash"><br>Button Bash</td><td align="center"><img src="screenshots/21-slide-puzzle.png" width="240" alt="Slide Puzzle"><br>Slide Puzzle</td></tr>
<tr><td align="center"><img src="screenshots/22-big-fish.png" width="240" alt="Big Fish"><br>Big Fish</td><td align="center"><img src="screenshots/23-star-count.png" width="240" alt="Star Count"><br>Star Count</td><td align="center"><img src="screenshots/24-add-up.png" width="240" alt="Add Up"><br>Add Up</td></tr>
</table>

## Choosing the name

The games carry a player's name, written NAME on this page. It is the first
name in the list at power on, and locked so that it is not changed by
accident. On the title screen press Down, Down, Left to unlock it; a chime
sounds and "CHANGE NAME" appears. Then Left and Right step through the list.
It locks again each time the title screen comes back, keeping the name
chosen. The titles, menu names and games then use that name. The choice lasts
until the machine is switched off: the first name in the list is always the
one at power on, because the chosen name is never saved.

To add or change a name, edit `PLAYER_LIST` in `lib/player_consts.h`: capital
letters A to Z, six at most, each with a girl or a boy as the running figure.
Small letters are shown as capitals, other characters are left out and a
longer name is cut short.
The list as shipped holds just the author's name; with one name, Left and Right
have nothing to step to. Add more entries to make a list to choose from. That is
the only file that names anyone, and a built `.uf2` has the names inside it.

## Start-up

A splash screen (title, "written by Thomas Dzubin", "for NAME") shows for
four seconds, or press A to skip it. Every direction press beeps and starts
the four seconds again; once the name is unlocked it waits for A. Then the
menu:

- Left / Right: pick a game. Up / Down: jump to the other row of dots (the
  games 1 to 12 and 13 to 24).
- A: open the help card, then A again to start.
- X on the menu: back to the splash screen.
- B on the menu: sound on or off.
- Y on the menu: the top three scores of the chosen game (Y, A, B or X comes
  back).
- Y in any game: back to the menu.
- Y on the splash screen: asks "CLEAR HIGH SCORES?" (see "Top scores").
- Hold A, B, X and Y together for two seconds: back to the USB loader, so a
  new program can be copied on.

Battery: the menu shows a battery picture and the charge in percent in the
bottom left corner (a lightning bolt on it while charging). Below 25 percent,
when USB power is not connected, a message "CHARGE ME! PLUG ME IN. USB-C"
appears now and then (a box on the menu, a strip along the top in a game). It
goes away at 30 percent or when USB is plugged in.

## On the PicoCalc

| Button in the games | PicoCalc keys |
|---------------------|---------------|
| D-pad | Arrow keys |
| A | A, Enter or Space |
| B | B |
| X | X |
| Y (menu) | Y or Esc |

`~` (Shift and backtick) goes to the USB loader. There is no coloured light.
The battery figure needs keyboard controller firmware 1.6 or later, and the
charge message comes and goes by whether the battery is charging. Idle
standby turns the screen off; any of the keys above wakes it.

## Power

Idle power-off: after ten minutes with no button pressed the screen, speaker
and LED go off and the program waits. Any button wakes it, back at the splash
screen. This is a standby, not a true power-off: the PicoSystem's power
switch is a physical switch that software cannot turn off. Slide it off to
save the battery completely.

## Playing

Rounds last 30 to 90 seconds (the sums and counting games take a little longer). At the end a result screen shows the score and
the game's top three, each with the name it was made under. A score that gets
into the list flashes ("NEW BEST!" for first place, "TOP 3!" for second and
third). A plays again, Y goes to the menu. The help card before a game shows
its best score and whose it is.

### Top scores

The top three of every game, with the names, are saved in the board's flash
memory and are still there after switching off, plugging in or running out
of battery. Only the games' scores are saved, never the name chosen on the
title screen (the first name in the list is always the one at power on).

- A score of 0 is never entered. A score that equals one already in the list
  takes its place and pushes it down, so if one name makes 100 and then
  another makes 100, the second name is the one at the top (and an equal
  score pushes the third place out).
- To see a game's list before playing, press Y on the menu with the game
  chosen. The list also shows on the result screen after each round.
- The scores are tied to the game's menu name, so putting the games in a new
  order, or adding games, does not mix them up. Renaming a game starts its
  list afresh.
- A new `.uf2` copied to the board only rewrites the flash blocks it
  contains, so the scores normally stay. They live 1 MB into the
  flash chip, well clear of the program (`PF_SAVE_OFFSET` in
  `platform/pico_common/pf_save_consts.h`), in two 4 KB areas that take turns,
  each with a check value. If the power fails during a save, the other,
  older copy is used. The worst case is losing the newest score.
- Saving takes about a tenth of a second and happens when a round ends with a
  score in the top three: the picture and sound stand still for that moment.
  The flash is good for about 100,000 erases of each area, and each save
  erases one of the two, so this will outlast the board.
- To clear every list: press Y on the title screen. A screen asks "CLEAR HIGH
  SCORES?"; Y on it clears every list of every game ("SCORES CLEARED" shows
  and the title screen returns), and A, B or X says no and goes back. The
  buttons are ignored for the first half second of that screen, so two quick
  taps of Y on the title screen clear nothing. (Down, Down, Left still unlocks
  the name; Up, Up, Right, Up still opens the second set of games on the
  PicoSystem.)
- Not saved: the second set of games (they keep their own scores until the
  machine is switched off).
- Both machines do this: the PicoSystem and the PicoCalc each write the same
  flash area.

## The games

| Game | What to do | Controls |
|------|-----------|----------|
| NAME Runs | The figure runs without help; jump rocks and cones, grab stars. | A jumps |
| NAME Bricks | Bat and ball; the bricks spell the name. 5 balls, 7 for a name of five or six letters. | Left/Right, A launches |
| NAME Maze | Three new random mazes; reach the flag, collect stars. | D-pad |
| Pop NAME | Pop balloons showing the letters of the name in order. 3 words in 60 s, 2 for a name of five or six letters. | D-pad aims, A pops |
| NAME Says | Watch four pads carrying the first four letters light up, then copy them. 3 hearts. | D-pad: up, right, down, left |
| NAME Snake | Eat the letters in order: as many whole names as fit in 12. Edges wrap; two quick turns are both taken. | D-pad |
| NAME Whack | Moles with letter signs pop up; gold ones count 3. 30 s. | D-pad moves, A whacks |
| NAME Paint | Free painting with a dot brush, stamps of the letters, a star and a heart. | D-pad, A stamp, B colour, X shape, hold B for a new page |
| NAME Catch | Catch stars, apples and the letters in order; dodge rocks. 45 s. | Left/Right |
| NAME Match | Sixteen cards, eight pairs: the different letters of the name and pictures. | D-pad, A turns |
| NAME Blast | Rocket against space bugs; each pop shows a letter of the name. 45 s. | D-pad flies, hold A to fire |
| Spell NAME | Swap shuffled tiles until the word reads right (the name, STAR, FUN, the name). | Left/Right, A picks and swaps |
| Ping Pong | Bat and ball against the computer; first to 5 points wins. | Up/Down |
| Flap Bird | Fly a little bird through the gaps between pipes; 15 pipes, 3 hearts. | A flaps |
| Tic Tac Toe | You are X, the computer is O; win 2 rounds. It sometimes makes mistakes. | D-pad, A places |
| Invaders | Rows of space bugs march from edge to edge and drop a step at each turn; shoot them all before they land. | Left/Right, A fires |
| Road Hop | Hop over two busy roads to the flags; 4 crossings, 3 hearts. | D-pad hops |
| Racer | Steer a car up a three lane road, dodge cars, grab stars. 40 s, 3 hearts. | Left/Right |
| Treasure | Four chests are buried; a dug hole is orange (hot), yellow (warm) or blue (cold). 12 digs. | D-pad, A digs |
| Button Bash | A big picture shows which button to hit before the bar runs out. 20 hits. | The button shown |
| Slide Puzzle | Eight numbered tiles in a box of nine; put them in order. | D-pad slides a tile |
| Big Fish | Eat the smaller fish to grow, keep away from the bigger ones. Reach size 5. | D-pad |
| Star Count | Count the stars and pick the number; 6 right out of 8 wins. | Left/Right, A confirms |
| Add Up | A sum with dots to count; 7 right out of 10 wins. | Left/Right, A confirms |

## A second set of games (PicoSystem only)

On the title screen press **Up, Up, Right, Up** for another menu with four
bigger games. Up and Down choose there, A or X plays, and Y goes back to the
arcade's title screen.

| Game | What it is | Controls |
|------|------------|----------|
| Rats and Ravens | A platformer: collect coins and jewels, jump the gaps and keep away from the rats and ravens. | Left/Right walk, Up or A jump (again in the air for a double jump), Down steps down in fog, X pause, B choose a level, Y quit |
| Tetris | Falling blocks, with music. | Left/Right move, Down soft drop, A and Up rotate, X pause, B music off, Y quit |
| Space Alien Game | Fly a ship and shoot the red aliens; four difficulties and a 15 minute clock. | Left/Right turn, Up thrust, Down reverse, A fire, B shield, X full stop, Y menu (cloak, autopilot, quit) |
| Icy Bubble | Aim and fire bubbles; three of a colour pop. | Left/Right aim, A or Up fire, Down centre, B sound, X or Y pause (Y again quits) |

These games draw, beep and read the buttons themselves, so they differ from the
rest of the arcade:

- They are not in the PicoCalc build or in a build of one game on its own.
- There is no ten minute screen-off and no "CHARGE ME!" message while you are
  in them. Go back to the arcade or switch off when you have finished.
- The arcade's sound off setting does not reach them, and holding A, B, X and Y
  does not go to the USB loader from there.
- Their high scores last until the machine is switched off.

## Building

The Pico SDK 2.3.1 and the Arm toolchain are needed. From PowerShell, with the
toolchain first on the path:

    $env:PATH = "C:\arm-toolchain\bin;" + $env:PATH
    $env:PICOTOOL_FETCH_FROM_GIT_PATH = "C:\picotool-shared"

(Use wherever the toolchain and picotool are installed. The build folders
below are examples too; any folder outside the source folder will do.)

The `.uf2` name always says which machine and which chip it is for.

PicoSystem (result `arcade_picosystem-RP2040.uf2`):

    cmake -G Ninja -DPICO_BOARD=pimoroni_picosystem -S . -B C:\pcb\arcade
    ninja -C C:\pcb\arcade

PicoCalc with a Pico 2 (result `arcade_picocalc-RP2350.uf2`):

    cmake -G Ninja -DPICO_BOARD=pico2 -S . -B C:\pcb\arcade_calc
    ninja -C C:\pcb\arcade_calc

For a Pico (RP2040) use `-DPICO_BOARD=pico`. Add `-DARCADE_TOP_SKIP=29` to keep
the picture below the top 29 rows of a screen with a faulty top edge. The
board is chosen on the command line (the `set(PICO_BOARD` line in
`CMakeLists.txt` is commented out on purpose).

## One game on its own

Add `-DARCADE_GAME=pong` (any file name in `games/`) to either build and you get
just that game, with its splash screen, help card and result screen:

    cmake -G Ninja -DPICO_BOARD=pimoroni_picosystem -DARCADE_GAME=pong -S . -B C:\pcb\arcade_one
    ninja -C C:\pcb\arcade_one

The result is named after the game, for example
`arcade_pong_picosystem-RP2040.uf2`.

To take a game somewhere else, copy `games/NAME.c`, `games/NAME.h` and `lib/`,
add `single/main.c` and supply the functions in `lib/platform.h`. No game
depends on another.

## Installing

Put the machine in USB loader mode, so that it shows up as a drive, and copy
the `.uf2` onto it. It restarts by itself and the splash screen appears. No SD
card is used.

## Source layout

Everything outside `platform/` and `bonus/` is portable ISO C.

| Where | What |
|-------|------|
| `games/NAME.c`, `games/NAME.h` | One game each; the header holds its name, help card, tunables and tables |
| `arcade/` | `main()` and the list of games on the menu |
| `screenshots/` | The title screen, the menu, the scores screens and each game, at double size |
| `bonus/` | The second set of games, with their own screen, sound and button code; the 8 by 10 font is by Blair Leduc (`platform/LICENSE-font`) |
| `single/` | `main()` for one game on its own |
| `lib/game.h` | What a game provides: name, colour, help, start, step, icon |
| `lib/shell.c` | Splash, menu, help card, result screen, input, battery message, standby |
| `lib/gfx.c`, `lib/snd.c`, `lib/ui.c`, `lib/util.c` | Drawing, tunes, shared screen parts, random numbers |
| `lib/player.c`, `lib/player_consts.h` | The names to choose from, and the figure that goes with each |
| `lib/sprites.c`, `lib/*_data.h` | Pictures, font, palette, tunes |
| `lib/scale.c` | Stretching the picture for bigger screens |
| `lib/store.c` | Saved data that survives power off: two slots that take turns, a check value on each |
| `lib/scores.c` | The top three of each game, kept through `store.c` |
| `lib/consts.h`, `lib/shell_consts.h`, `lib/ui_consts.h`, `lib/store_consts.h`, `lib/scores_consts.h` | Shared constants |
| `lib/platform.h` | The hardware interface |
| `platform/pico_common/` | Saved data in the Pico's flash, used by both machines |
| `platform/picosystem/` | PicoSystem: ST7789 LCD, buttons, PWM sound, LED, battery |
| `platform/picocalc/` | PicoCalc: LCD, keyboard, sound, battery |
| `picocalc-text-starter-main/` | PicoCalc drivers, `picocalc-text-starter` by Blair Leduc (see its `LICENSE`), not edited here |

A new machine needs one more folder under `platform/` providing the functions
of `lib/platform.h`, and nothing else has to change.

To add a game: write `games/NAME.c` and `games/NAME.h`, put it in
`arcade/arcade.h` and in the `GAME_LIST` list in `CMakeLists.txt`.

## Notes

- If the PicoSystem picture comes out mirrored or turned, change
  `PF_LCD_MADCTL` in `platform/picosystem/pf_pins.h`.
- The status line along the bottom shows the score, time and hearts.
- Colours are bright and saturated; red is kept for shapes, not for text.

## License

MIT, see `LICENSE` (Copyright (c) 2026 Thomas Dzubin). The vendored
`picocalc-text-starter-main/` and the 8 by 10 font in `bonus/platform/` are by
Blair Leduc and keep their own licenses (their `LICENSE` files).
