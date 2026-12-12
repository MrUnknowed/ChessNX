CHESS NX  -  V5  (homebrew Nintendo Switch, libnx + SDL2)

BUILD: upload all files into your GitHub repo (same as before). GitHub Actions
builds chessnx.nro -> download it from the Actions artifact, put it in sd:/switch/.

NEW IN V5
- Chess clocks: Off / 1 / 3 / 5 / 10 min (button on menu, or ZL). Works in 2-player too.
- Coach review after each of your moves vs bots: Best / Great / Good / Inaccuracy /
  Mistake / Blunder, with a badge on the board. Opening names shown live.
- XP, levels, 10 achievements, Profile tab with stats (L/R switches Play/Learn/Profile).
- Puzzle Rush: 3 minutes, 3 lives, gets harder as you score.
- Synthesised sound effects (toggle in Settings > Options), particles, confetti,
  animated background, toasts.
- Settings now has 3 tabs: Board style / Language / Options.

Languages: 13 (translations written by the author of this build, not native-checked).
Hindi/Arabic not supported. Pieces: Lichess cburnett set (GPLv2+), see licenses/.
Progress is saved to sd:/switch/chessnx/settings.cfg
