CHESS NX  V2  -  chess.com-style chess for homebrew Switch, by OviC

What's new in V2
  - Black & white board (plus Green / Ocean / Walnut styles: ZR or Y in the bot menu)
  - Lichess "cburnett" piece art, piece shadows, smooth move animation
  - Bot menu with 12 bots: 100 / 200 / 300 / 400 / 500 / 600 / 700 / 800 / 900 / 1000 / 1200 / 1600
    (built-in engine, ratings are approximate)
  - Choose what a pawn promotes to (Queen / Rook / Bishop / Knight popup)
  - Captured pieces + material count, eval bar, hint arrow, undo, move list, premium dark UI

Controls
  Touch screen : tap a piece, tap a square (tap a bot card twice to start)
  D-pad + A    : move cursor / select / move / start        B : cancel
  Y : hint   X : undo   - : new game   ZL : back to bot menu   ZR : change board style   + : quit
  Bot menu:  D-pad choose, A play, X switch side (White/Black), Y board style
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
  stb_image.h by Sean Barrett (public domain / MIT).  Engine + UI by Claude for OviC.
