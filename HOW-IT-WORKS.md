# How the Arcade works

A walk through the code for someone who is learning C. Read it with the
source open beside it. Every file also carries its own comments, so this
page explains how the pieces fit together and the source explains each
line.

Author: Thomas Dzubin.

## 1. What it is

The Arcade is a collection of 24 short games for a young child, behind one
menu. It is plain C and runs on two machines:

- the Pimoroni PicoSystem (RP2040 chip, 240 by 240 screen, a D-pad and four
  buttons A, B, X and Y, a piezo speaker and a colour LED);
- the ClockworkPi PicoCalc (RP2040 or RP2350 chip, 320 by 320 screen, a
  keyboard, stereo speakers, no LED).

The same game code runs on both. That works because the code is split into
layers, and only the lowest layer knows about the hardware:

    games/       24 games, one .c and one .h each
       |
    lib/         drawing, sound, text, random numbers, the menu and result
       |         screens (the "shell"); all portable C
       |
    platform.h   a short list of functions (the pf_ functions)
       |
    platform/picosystem/   or   platform/picocalc/     the only hardware code

A game never touches a pin, a port or a screen chip. It asks lib/ to draw
into a picture held in memory, and at the end of the frame the platform layer
sends that picture to whichever screen is fitted.

## 2. The folders

| Folder or file | What is in it |
|---|---|
| `arcade/main.c`, `arcade/arcade.h` | `main()` and the list of games in menu order |
| `single/main.c` | `main()` for a build of one game on its own |
| `games/` | one `name.c` and one `name.h` for each game |
| `lib/` | the common library (see section 6) |
| `platform/picosystem/` | PicoSystem hardware code and its pin table |
| `platform/picocalc/` | PicoCalc hardware code and its key table |
| `bonus/` | a second set of four bigger games, PicoSystem only (section 12) |
| `picocalc-text-starter-main/` | the screen, keyboard and sound drivers the PicoCalc build uses |
| `CMakeLists.txt` | the build description (section 11) |
| `README.md`, `CHANGELOG.md` | how to play and what changed |

## 3. How a program starts

Every C program begins at `main()`. In this one `main()` is tiny (see
`arcade/main.c`). It builds an array with one pointer for each game and calls
`shell_run(games, count)`. That function runs the whole program and never
returns.

`ARCADE_GAMES` in `arcade/arcade.h` is the list of pointers, in the order the
menu shows them. To change the order of the games, change that list.

## 4. The shell: the program around the games

`lib/shell.c` is a state machine. At any moment the program is in one of seven
modes:

| Mode | What the player sees |
|---|---|
| `MODE_SPLASH` | the title screen, with the name of the player |
| `MODE_MENU` | the picture and name of the selected game, with a row of dots |
| `MODE_HELP` | the help card: three short lines on how to play |
| `MODE_PLAY` | a game is running |
| `MODE_RESULT` | the round is over: score, the game's top three, confetti |
| `MODE_CLEAR` | "CLEAR HIGH SCORES?": Y clears every list, A, B or X says no |
| `MODE_SCORES` | the top three of the game chosen on the menu |

Each pass round the main loop in `shell_run()` does the same few jobs:

1. Read the buttons (`read_input()`), and work out three masks, described in
   section 5.
2. Look for the four-button hold that returns to the USB loader.
3. Run one frame of whichever mode is current. That function draws the
   picture, and may change `mode`.
4. Step the sound (`snd_update()`).
5. Send the finished picture to the screen (`gfx_present()`).
6. Wait until 1/30 of a second has gone since the last frame, so the speed
   does not depend on how fast the chip is.
7. Now and then read the battery and, if it is low, show a message.

The game speed is fixed at 30 frames a second (`FPS` in `lib/consts.h`). All
timers in the games count frames, not seconds: "45 frames" is one and a half
seconds.

Other things the shell looks after:

- **The name.** The games carry the name of the child they are for. It is
  chosen on the title screen: Down, Down, Left unlocks it, then Left and Right
  step through the list. Section 8 explains how the name gets into the games.
- **Top scores.** The three best of each game, with the names, kept in flash
  through power off (see Scores below). Y on the menu shows a game's list
  (`MODE_SCORES`); Y on the title screen asks whether to clear them all, and
  Y on that question does (`MODE_CLEAR`, which ignores buttons for half a
  second so a double tap clears nothing).
- **Idle standby.** After ten minutes with no button pressed the screen and
  speaker go off (`pf_standby()`), and any button wakes it.
- **The low battery message.** Under 25 percent, when USB power is not
  connected, a message appears now and then.
- **The secret code.** Up, Up, Right, Up on the title screen starts the
  second set of games, if the build has one (`shell_set_secret()`).
- **The loader.** Holding A, B, X and Y together for two seconds calls
  `pf_loader()`, which restarts the chip in USB boot mode so a new program
  can be copied on. It works on every screen.

All the numbers in `shell.c` (positions, times, strings) live in
`lib/shell_consts.h`, so the code file holds only code.

## 5. What a game looks like

A game is a `Game` record, declared in `lib/game.h`:

    typedef struct {
        const char *name;               /* the name on the menu */
        unsigned short colour;          /* frame colour on the menu */
        const char *help[3];            /* three lines for the help card */
        void (*start)(void);            /* begin a new round */
        int (*step)(void);              /* one frame; returns GAME_RUN,
                                           GAME_WIN or GAME_OVER */
        void (*icon)(int x, int y);     /* draw a 96 by 96 menu picture */
    } Game;

The last three are **function pointers**: variables that hold the address of
a function. The shell calls `game->step()` without knowing which game it is.
That one idea is what lets 24 different games sit behind one menu.

A game file follows the same pattern every time. Look at `games/pong.c` or
`games/count.c` and you will find, in this order:

1. The includes, and forward declarations of its three functions.
2. The `Game` record, which fills in the table above.
3. The game's state, kept in `static` variables (private to the file, and
   they keep their values between frames).
4. `start()`, which sets the state for a new round.
5. Helper functions.
6. `step()`, which runs once a frame: read input, move things, check for
   collisions, draw, and return `GAME_RUN` while the round goes on.
7. `icon()`, which draws the small picture on the menu.

The numbers that describe the game (speeds, sizes, scores, the help text)
are in the game's own header, for example `games/pong.h`. Tables such as a
list of colours are written there as brace lists
(`#define PG_COURT RGB565(0, 60, 40)`), and the .c file declares its own
array from them.

### Input

Before each call to `step()` the shell sets three variables. Each is a number
used as a set of switches, one bit for each button (`BTN_UP`, `BTN_DOWN`,
`BTN_LEFT`, `BTN_RIGHT`, `BTN_A`, `BTN_B`, `BTN_X`, `BTN_Y`):

| Variable | Meaning |
|---|---|
| `inp_held` | the buttons that are down now |
| `inp_pressed` | the buttons that went down this frame (once per press) |
| `inp_rep` | like `inp_pressed`, but a held direction repeats |

A game tests a button with the `&` operator:

    if (inp_held & BTN_LEFT) { x -= 3; }          /* while held */
    if (inp_pressed & BTN_A) { fire(); }          /* once per press */
    if (inp_rep & BTN_RIGHT) { cursor++; }        /* press, then repeats */

Y always leaves a game; the shell handles it, so no game needs to.

### Scores

Before returning `GAME_WIN` or `GAME_OVER` a game stores its score in
`game_score`. The shell offers it to `scores_add()` (`lib/scores.c`), which
enters it in the game's top three under the chosen name if it is good enough
(a score of 0 never is; a score equal to one in the list takes its place and
pushes it down), and the result screen lists the three.

The lists are saved so that they survive power off, in layers:

- `lib/scores.c` keeps one record for each game in RAM, found by a number
  made from the game's menu name (so a new menu order cannot mix them up),
  and turns all of them into one block of bytes when something changes.
- `lib/store.c` saves that block in one of two slots that take turns. Each
  copy has a marker, a count of saves, a length and a CRC-32 check value; at
  start up the newest copy that passes its check is used. A save that is cut
  short by a power failure only damages the older slot.
- `pf_save_read()` and `pf_save_write()` (`platform/pico_common/pf_save.c`)
  are the only hardware part: they read and erase and write two 4 KB sectors
  of the Pico's flash, 1 MB from its start. Writing flash needs the chip to
  itself, so the SDK's `flash_safe_execute()` stops interrupts and, on the
  PicoCalc, the second core as well (that core calls
  `flash_safe_execute_core_init()` when it starts). It takes about 0.1 s.

A new machine with no flash (a Windows or Linux version) would keep the two
slots in a file instead and change nothing above `platform.h`.

### Common patterns in the games

You will meet these over and over, so they are worth knowing:

- **Slots in a fixed array.** Bullets, bugs and falling things live in small
  arrays. An `on` flag says whether a slot is in use. To create one, find the
  first slot with `on == 0` (see `spawn()` in `games/catch.c`). Nothing is
  ever allocated, so memory use is fixed.
- **Frame counters.** `invincible` counts down the frames of safety after a
  hit; the sprite flickers while it is above zero.
- **Fixed point.** The ball in Ping Pong keeps its position in sixteenths of a
  pixel (`long bx`), so it can move at shallow angles. Divide by 16 to get a
  screen pixel. Blast and Runner use quarter pixels. No game uses floating
  point, which small chips handle slowly.
- **Integer square root.** `util_isqrt()` gives a ball the same speed at
  every angle: `vx` is the square root of speed squared minus `vy` squared.
- **Overlap test.** Two rectangles overlap when each starts before the other
  ends, both across and down (`overlap()` in several games).
- **Percent chances.** `rnd(100) < 25` is true one time in four.
- **Flashing.** `(tick / 6) & 1` is 0 for six frames, then 1 for six, and so
  on. It is used to flash frames and banners.
- **Grids.** A cell number `n` in a grid `cols` wide is in column
  `n % cols` and row `n / cols` (Whack, Match, Tic Tac Toe, Treasure, Slide
  Puzzle and Maze all use this).

## 6. The library in `lib/`

| Files | Job |
|---|---|
| `consts.h` | screen size, `FPS`, the colours, the button bits, the sound numbers |
| `game.h`, `game.c` | the `Game` record and the input variables |
| `platform.h` | the functions the platform layer must provide (section 9) |
| `gfx.h`, `gfx.c` | drawing into the picture in memory |
| `sprites.h`, `sprites.c`, `sprite_data.h` | the small pictures |
| `font_data.h` | the 8 by 8 letter shapes |
| `snd.h`, `snd.c`, `tune_data.h` | sound effects and jingles |
| `ui.h`, `ui.c`, `ui_consts.h` | the status line, tiles, hearts, particles, battery picture |
| `util.h`, `util.c` | random numbers, `util_clamp`, `util_isqrt` |
| `player.h`, `player.c`, `player_consts.h` | the name |
| `scale.h`, `scale.c` | stretching the picture for a bigger screen |
| `shell.c`, `shell.h`, `shell_consts.h` | the menu, splash, help and result screens |
| `palette_data.h` | the letters used to colour a sprite |

### Drawing (`gfx.c`)

The picture is an array of 240 by 240 numbers, each a 16 bit colour. Nothing
shows until `gfx_present()` is called at the end of the frame, which hands
the whole array to the platform layer. A game redraws everything from scratch
every frame: it clears, draws the background, draws the things on it, and
returns. This is called immediate mode drawing and keeps the games simple.

The 16 bit colour is laid out as `RRRRRGGGGGGBBBBB`: five bits of red, six of
green and five of blue. `RGB565(r, g, b)` in `consts.h` builds one from the
usual 0 to 255 amounts. The functions are `gfx_clear`, `gfx_pixel`,
`gfx_rect`, `gfx_frame` (an outline), `gfx_line`, `gfx_disc`, `gfx_ring`,
`gfx_ellipse`, `gfx_char`, `gfx_text` and friends, and `gfx_sprite`.

A **clip box** (`gfx_clip`) makes anything drawn outside a rectangle
disappear. Whack uses it so a mole seems to rise out of its hole.

### Sprites and text

A sprite is a small picture written as rows of text. Each letter stands for a
colour from `palette_data.h`, and a space is see-through:

    "..YY..",
    ".YYYY.",
    "..YY..",

`gfx_sprite(sprite, x, y, scale, flip)` draws it, `scale` times bigger, and
`flip` mirrors it left to right. `gfx_sprite_ex` swaps one palette letter for
another colour, which is how the gold mole and the coloured invaders are made
from one picture.

Text is drawn from `font_data.h`, where each letter is eight bytes and each
byte is one row of eight dots. A bit that is 1 is a dot of ink.
`gfx_glyph_row(ch, row)` returns one row, and Paint uses it to turn a letter
into a stamp.

### Sound (`snd.c`)

A sound effect is a short list of notes in `tune_data.h`: a pitch in hertz
and a length in frames for each. `snd_play(SND_POP)` selects a tune and
returns at once. Every frame the shell calls `snd_update()`, which moves on
to the next note when the time for the present one has run out and tells the
platform layer what pitch to play (`pf_tone`). Each tune also has an LED
colour (`pf_led`), so on the PicoSystem the light flashes with the sound. The
B button on the menu mutes the speaker; a muted tune still runs, so the LED
still works.

### Other pieces of the library

- **`ui.c`** draws the status line at the bottom (`ui_strip_*`), letter and
  number tiles (`ui_tile`), rows of hearts, the clouds, the battery picture,
  the answer boxes of the number games (`ui_choices`), and small bursts of
  coloured squares (`fx_burst`, `fx_step`) that make hits and catches feel
  alive.
- **`util.c`** has a small random number generator (xorshift, which only
  uses shifts and exclusive or, so it needs no library). `rnd(n)` gives 0 to
  `n - 1` and `rnd_range(lo, hi)` gives `lo` to `hi`. The generator is
  seeded from `pf_seed()` so no two runs are alike.

## 7. The play area

The picture is 240 wide by 240 high. The top 216 rows are the play area
(`PLAY_W` by `PLAY_H`); the bottom 24 rows are the status line (score, time,
hearts), drawn by `ui_strip_begin()` and its friends. Games position
everything inside the play area and never need to know the real size of the
screen.

## 8. The name system

The games are written for a particular child, and many are built round the
letters of the name: pop the balloons in order, catch the letters, spell it,
a wall of bricks that spells it. But the name must not be written into the
game files. Only `lib/player_consts.h` holds names (a list, with a girl or a
boy figure for each). Everywhere else the code says `@` or calls the
functions in `lib/player.h`:

| Function | What it gives |
|---|---|
| `player_name()` | the chosen name |
| `player_length()` | its number of letters |
| `player_letter(i)` | letter `i`, wrapping round |
| `player_letters(out)` | each different letter once (for Match and Paint) |
| `player_text(out, s)` | a copy of `s` with every `@` replaced by the name |
| `player_sprite(frame)` | the running figure, frame 0 or 1 |

A game's menu name and help lines may contain an `@`, for example
`"@ SNAKE"`. The shell passes those through `player_text()` before showing
them.

## 9. The platform layer

`lib/platform.h` is a list of promises, and each machine keeps them in its
own way:

| Function | Job |
|---|---|
| `pf_init()` | set up screen, buttons, speaker, LED, clock |
| `pf_millis()`, `pf_sleep_ms()` | time |
| `pf_buttons()` | a mask of the `BTN_` bits held down |
| `pf_show(pixels)` | send the 240 by 240 picture to the screen |
| `pf_tone(hz)` | a square wave on the speaker, 0 for silence |
| `pf_led(r, g, b)` | the colour light |
| `pf_seed()` | a random starting number |
| `pf_loader()` | restart into USB boot mode |
| `pf_battery_percent()` | 0 to 100, or -1 if unknown |
| `pf_usb_power()`, `pf_charging()` | power state |
| `pf_standby()` | screen off until a button is pressed |
| `pf_save_read()`, `pf_save_write()` | two slots of saved data that survive power off |

Nothing above this layer knows about pins or chips. To put the Arcade on a
new machine, write one new file that provides these functions.

The two implementations are described in section 10.

## 10. Differences between the PicoSystem and the PicoCalc

The 24 games, the menu, the sounds, the name system and the scores are
**identical** on both machines: the same source files are compiled for each.
Everything that differs is in the platform layer, the build, and the
hardware itself.

### At a glance

| | PicoSystem | PicoCalc |
|---|---|---|
| Chip | RP2040 | RP2040 (Pico) or RP2350 (Pico 2) |
| Screen | 240 by 240, ST7789 | 320 by 320 |
| Picture sent | as drawn, 240 by 240 | stretched to the screen height |
| Controls | D-pad and A, B, X, Y buttons | keyboard (table below) |
| Sound | one piezo speaker, PWM | stereo speakers, starter audio driver |
| LED | RGB LED flashes with sounds | none, `pf_led()` does nothing |
| Battery level | ADC pin through a voltage divider | asked of the keyboard controller |
| USB power | its own input pin | taken to mean "charging" |
| Cores used | one | two (the second reads the keyboard) |
| Saved top scores | flash, same code | flash, same code; the second core is stopped for the write |
| Second set of games | yes (Up, Up, Right, Up) | no |
| Blank rows at the top | not applicable | `ARCADE_TOP_SKIP` option |
| Build board | `pimoroni_picosystem` | `pico2` or `pico` |
| `.uf2` name | `arcade_picosystem-RP2040.uf2` | `arcade_picocalc-RP2350.uf2` (or `-RP2040`) |

### Buttons and keys

The PicoSystem reads eight pins directly (`pf_pins.h`): each button joins
its pin to ground, so a pin reading low means pressed.

On the PicoCalc the keyboard has a controller of its own that is reached over
a slow serial bus (I2C). The mapping (`pf_picocalc.h`) is:

| Button in the games | PicoCalc keys |
|---|---|
| D-pad | arrow keys |
| A | `A`, Enter or Space |
| B | `B` |
| X | `X` |
| Y (back to the menu) | `Y` or Esc |
| USB loader | `~` (Shift and backtick) |

Capital letters are treated as small ones, so Caps Lock and Shift do not
leave a key stuck.

A keyboard only reports "pressed", "held" and "released" events, and a very
quick tap could begin and end between two frames. The PicoCalc layer
therefore keeps two things: the buttons held now, and a list of the buttons
tapped since the last time it was asked (`pf_buttons()` returns both
together). No quick tap is lost.

### The second core on the PicoCalc

Asking the keyboard controller something takes several milliseconds, which
would make frames stutter if the game did it. So the PicoCalc build starts the
chip's second processor core (`multicore_launch_core1`). That core does
nothing but loop: it reads key events, reads the battery now and then, and
sets the backlight. It hands its results to the first core, which runs the
games, through a few shared variables guarded by a lock (a
`critical_section`) so a value is never read halfway through being written.
The PicoSystem has no such need: reading a pin is instant, so one core does
everything.

### The picture

The PicoSystem screen takes the 240 by 240 picture as it is. `pf_show()`
waits for the screen's tearing effect (TE) pin, which marks the gap between
the screen's own refreshes, so the picture is not torn, then sends all
57,600 pixels over a fast SPI link by DMA, which copies memory to the port
without the processor's help.

The PicoCalc screen is 320 by 320, so `pf_show()` stretches the picture
(`lib/scale.c`, nearest pixel: some rows and columns are repeated). It works
in bands of 8 rows with two buffers: while one band is on its way to the
screen by DMA, the next is being stretched. The picture is square, so it
fills the screen height. `ARCADE_TOP_SKIP` (default 0) keeps the picture
clear of that many rows at the top, for a screen whose top edge is faulty;
the picture is then smaller and centred below the blank rows. For example,
`-DARCADE_TOP_SKIP=29` is used on the author's own unit (its first 29 rows
do not show).

The PicoSystem's backlight stays off until the first finished picture is on
the screen, so the noise in the screen's memory at power on is never seen.
The PicoCalc backlight is looked after by the keyboard controller and the
second core.

### Sound and light

On the PicoSystem `pf_tone(hz)` sets up PWM on the speaker pin. The pitch is
set by how long each PWM period is, worked out from the system clock; the
loudness by the duty cycle (`PF_AUDIO_DUTY_PCT`, where 50 is loudest). Sound
below 120 Hz is treated as silence. The RGB LED is driven by three more PWM
outputs and is lit when its pin is low, so the levels are inverted.

On the PicoCalc `pf_tone()` hands the pitch to the starter's audio driver,
which plays the same note on both speakers. There is no coloured light, so
`pf_led()` is an empty function and the games do not mind.

### Battery and power

The PicoSystem reads the battery with its ADC: sixteen readings are averaged
and multiplied back up by the voltage divider on the board (the divider is
taken to be 3). 3.3 volts counts as 0 percent and 4.1 volts as 100 percent
(`PF_BAT_EMPTY_MV` and `PF_BAT_FULL_MV`). A reading outside 2.5 to 4.7 volts
is not believed and gives -1. Two more pins say whether USB power is present
and whether the charger is working.

The PicoCalc asks its keyboard controller, which answers with the charge and
a charging flag. Only controller firmware 1.6 or later answers, and older
firmware can be upset by the question, so the second core first reads the
controller's version and asks about the battery only if that works. It asks
every five seconds and stops after three failures in a row. Because there is
no pin for USB power, `pf_usb_power()` returns the charging flag; the "charge
me" message therefore goes away when charging starts.

### Standby

After ten minutes without a button the shell calls `pf_standby()`. On the
PicoSystem it turns off the speaker, the LED and the backlight, puts the
screen controller to sleep, and polls the buttons every 50 ms. On the
PicoCalc it turns the display off, and the second core switches the
backlight off (it remembers the brightness to put back). In both cases a
button wakes it, and the shell waits for the button to be let go so the press
does not also act on the menu.

### The second set of games

Pressing Up, Up, Right, Up on the PicoSystem title screen opens a second
menu of four bigger games (Rats and Ravens, Tetris, a space game and Icy
Bubble). They were written for the PicoSystem and drive its screen, speaker
and buttons themselves, so they are built in only for the PicoSystem's whole
arcade: not for the PicoCalc, and not for a build of one game. While they
run, the arcade's mute setting, idle standby, battery message and four-button
loader hold do not apply.

### Build

`CMakeLists.txt` picks the platform from the board name. The board is given
on the command line (`-DPICO_BOARD=...`) and the line that sets it in the file
is commented out on purpose.

- `pimoroni_picosystem` builds `platform/picosystem/platform_picosystem.c`,
  links the SPI, DMA, PWM and ADC libraries, and adds the second set of games.
- Any other board (`pico2`, `pico`) builds `platform/picocalc/platform_picocalc.c`,
  adds the drivers from the starter folder, links the multicore, I2C, PIO and
  random libraries, and passes `ARCADE_TOP_SKIP` to the compiler as `PF_TOP_SKIP`.

Both file names end in the machine and the chip, so a `.uf2` can never be
mistaken for another.

## 11. Building

The Pico SDK and the Arm compiler are needed. The commands are in
`README.md`; in short:

    cmake -G Ninja -DPICO_BOARD=pimoroni_picosystem -S . -B <build folder>
    ninja -C <build folder>

Adding `-DARCADE_GAME=pong` (any game's file name) builds that game on its
own: `single/main.c` is used in place of `arcade/main.c`, and two compiler
definitions, `ONE_GAME` and `ONE_GAME_HEADER`, tell it which game to
include.

## 12. Adding a game

1. Write `games/name.h` with the `extern const Game game_name;` line, the
   menu name, three help lines, and the tunables, and `games/name.c` with
   `start`, `step`, `icon` and the `Game` record. Copy a small game such as
   `games/count.c` as a starting point.
2. Add `#include "games/name.h"` and `&game_name` to `arcade/arcade.h`.
3. Add `name` to `GAME_LIST` in `CMakeLists.txt`.
4. Keep to the rules the other games follow: draw into the 240 by 240
   picture only, use `inp_*` for input, call `snd_play()` for sound, put
   numbers in the header, and write the name as `@` or with the `player_`
   functions.

## 13. Why the code looks the way it does

- **Plain C, no C++.** Every file is C. There is no dynamic memory and no
  floating point in the games.
- **Constants in headers.** Numbers, strings and tables live in a `.h` file
  next to the code that uses them, so the `.c` file holds code and a change
  to a speed or a position never means hunting through logic.
- **One idea per statement.** Where a short `a ? b : c` would hide a decision,
  the code writes the `if` and `else` out in full.
- **Few dependencies.** A game includes the library and its own header only,
  never another game. A game can be copied to another project with `lib/`
  and `single/main.c`.
- **Colours chosen to be read.** Dim greys and red text are avoided because
  they are hard to see on the small screens.
