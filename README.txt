CHESS NX  (V1)  -  chess for homebrew Switch, by OviC

Controls
  Touch screen : tap a piece, tap a square
  D-pad + A    : move cursor / select / move       B : cancel
  Y : hint      X : undo      L / R : change bot      - : new game      + : quit

Bots: Nelson ~400, Emma ~800, Max ~1200, Ivan ~1600 (approximate, built-in engine, no Stockfish yet)
Pawns auto-promote to a queen in V1.

How to get the .nro without installing anything big on your PC
  1. Make a free GitHub account, create a new repository (private is fine).
  2. "Add file > Upload files" and drag in EVERYTHING from this folder
     (Makefile, source/, .github/ ...).  Commit.
  3. Open the "Actions" tab. The build starts by itself (~3 min).
     When it is green, open the run and download the "chessnx-nro" artifact.
  4. Unzip it and copy chessnx.nro to  SD card:/switch/chessnx/chessnx.nro
  5. Launch from the homebrew menu (hold R on a game, or use the album applet).
