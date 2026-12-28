The Unholy War for Windows
==========================

A native Windows build of The Unholy War (PlayStation, 1998), made from a
decompilation of the game: https://github.com/itsgaryk/unholy-war-decomp

The game's data is NOT included. You need a disc image of your own copy of the
American version (SLUS-00676), as a .cue file with its .bin file.
This is an unofficial project, not connected with the game's owners.


Starting
--------

1. Unpack all the files into a folder that you may write to, such as one in
   Documents. Not into "Program Files".
2. Start unholy-war.exe. The first time it asks for your disc image: choose the
   .cue file. The game remembers it.
   (You can also drag the .cue file onto unholy-war.exe.)
3. The program isn't signed, so Windows may show a blue warning: "More info",
   then "Run anyway".

You need Windows 10 or newer and a graphics card with OpenGL 3.3. A text window
opens beside the game and shows its messages. Closing either one ends the game.


Controls
--------

The keyboard is player 1:

    Directions                Arrow keys
    Cross, Circle             Z, X
    Square, Triangle          A, S
    L1, R1, L2, R2            Q, W, 1, 2
    Start                     Enter
    Select                    Backspace or right Shift
    Full screen               F11 or Alt+Enter

Keys go by their place on a US keyboard. Enter or Z skips the intro, and each of
the two company logos after five seconds.

Gamepads work too. The first one is player 1, together with the keyboard, so a
game for two players needs two gamepads.


Settings
--------

unholy-war.ini, next to the program, appears at the first start. Open it with
Notepad to change the keys, the volume, the window's size, full screen or the
disc image. Delete it to get the defaults back.

The game shows 60 pictures a second. "frame_rate = 30" shows only its own, as
on the console. The speed of the game is the same.


Saved games
-----------

memcard1.mcd, next to the program, is a memory card image in the form that
PlayStation emulators use. Copy it to keep your saved games.


Not included
------------

The demo of Legacy of Kain: Soul Reaver on the disc. Choosing it in the title
menu starts the title again.


If something is wrong
---------------------

- "This is not a disc image of The Unholy War": only the American version
  (SLUS-00676) works. To choose another file, delete unholy-war.ini.
- No music or movies: use the .cue or .bin file. An .iso doesn't have them.
- ".zip", ".rar", ".7z" or ".chd" files: unpack or convert them to .cue and .bin.
- "Another program's code is where the game needs its memory": close overlays,
  screen recorders or the antivirus program and try again.
- "Can't open a window with OpenGL 3.3": update the graphics driver.
- SDL3.dll is missing: keep it in the same folder as unholy-war.exe.

Licences of the parts that others wrote are in LICENSES.txt.
