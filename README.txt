CHESS NX  V4  -  chess.com-style chess for homebrew Switch, by OviC

What's new in V4
  - LEARN tab (next to Play on the home screen, or press L / R):
      * Coach Kai - a coach who talks to you, cheers, gives hints and reacts to mistakes
      * Daily Puzzle - a new puzzle every day (by the console clock) with a day streak
      * Puzzles - 102 puzzles: Mate in 1, Mate in 2, Win material (hint: highlight piece, then arrow)
      * Lessons - 8 guided lessons: rook, bishop, knight, queen, king, pawn, check, checkmate
      * Progress, streak and solved puzzles are saved on the SD card
  - All puzzle solutions are verified by the engine (tools/puzzlegen.cpp); every puzzle and lesson
    was also solved automatically through the real input path as a test.
  - Everything from V3 is still there (12 themes, 13 languages, 2 Players / Tabletop, bots).

Also in V3
  - Home screen: board on the left, bots / settings / themes / languages on the right
  - 12 board themes (default: Classic Green like chess.com): Wood, Black & White, Red, Blue,
    Purple, Orange, Pink, Teal, Gold, Midnight, Stone - changes live on the board
  - 13 languages: English, Romana, Espanol, Francais, Deutsch, Portugues, Italiano, Russian,
    Turkce, Bahasa Indonesia, Chinese, Japanese, Korean  (Hindi/Arabic need special text
    shaping and are not included)
  - 2 Players mode for playing in person on the same Switch (set it on a table):
      Tabletop  - black's pieces, captured-pieces strip and promotion popup face the other player
      Auto-flip - board turns around after every move
      Fixed     - board never turns
    (cycle with the button where Hint normally is, or Y)
  - Theme, language and view mode are saved on the SD card (sdmc:/switch/chessnx/settings.cfg)

Controls
  Touch screen : tap a piece, tap a square (tap a bot card twice to start)
  D-pad + A    : move cursor / select / move / start        B : cancel
  Game:  Y hint (view mode in 2 Players)  X undo  - new game  ZL back to menu  ZR next theme  + quit
  Home:  D-pad choose bot, A play, X switch side, - 2 Players, Y settings, ZR next theme, L/R Play <-> Learn
  Puzzle: tap piece + square (or D-pad + A)   Y hint   X solution   - next   ZL back
  Settings: D-pad (left/right switches Board style <-> Language), A/B back
  Promotion popup: left/right + A, or tap a piece

How to get the .nro without installing anything big on your PC
  1. Free GitHub account -> New repository (private is fine).
  2. "Add file > Upload files" and drag in EVERYTHING from this folder
     (Makefile, source/, .github/ ...).  Commit.
  3. Open the "Actions" tab. The build starts by itself (~3 min).
     When it is green, open the run and download the "chessnx-nro" artifact.
  4. Unzip it and copy chessnx.nro to  SD card:/switch/chessnx/chessnx.nro
  5. Launch from the homebrew menu.

Credits / licenses
  Pieces: Lichess "cburnett" set by Colin M.L. Burnett, GPLv2+ (see licenses/lila-COPYING.md).
  Because of that, this project is distributed as GPLv2+ too (source is included in this folder).
  stb_image.h by Sean Barrett (public domain / MIT).  Font: DejaVu Sans (free license, see licenses/DejaVu-copyright.txt);
  Japanese/Chinese/Korean text uses the Switch's built-in system fonts.  Engine + UI by Claude for OviC.
