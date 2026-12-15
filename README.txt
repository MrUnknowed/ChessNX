CHESSSWITCH V8 (formerly Chess NX)
- 21 new lessons (29 total): tactics, checkmate patterns, openings, endgame. List scrolls (arrows / D-pad).
- Combo popup removed.
- No live move ratings or coach face in bot games. Coach appears only in games vs a coach (no ratings live).
- After a game vs bot/coach: "Review with <coach>" button (or Y). Steps through your moves with
  rating, coach comment, reason, played-move arrow and best-move arrow (blue).
- New lessons/coach lines are English + Romanian; other languages fall back to English for those.

CHESS NX  -  V7  (maximum cool pass)
- Animated intro splash (skip with A / touch), page-turn light streak between screens.
- Twinkling stars + shooting stars in the background, light sweep across the board.
- Pieces now slide with a bounce + motion trail; landing rings, spark bursts on captures,
  screen shake on captures / checks / checkmate, red flash on check, white flash on mate.
- COMBO popup for 3+ good moves in a row (vs bots / coaches).
- Dramatic victory / defeat banner with rotating light rays and both portraits reacting.
- Selected piece glows, legal-move dots pulse.

CHESS NX  -  V6  (homebrew Nintendo Switch, libnx + SDL2)

BUILD: upload all files into your GitHub repo (same as before). GitHub Actions
builds chessswitch.nro -> download it from the Actions artifact, put it in sd:/switch/.

NEW IN V6
- UI font is now Inter (free lookalike of Apple's SF Pro; SF Pro itself can't be redistributed).
- All bot faces + coaches are new illustrated, human-style portraits with moods.
- 7 coaches with personalities (Viktor, Nora, Jayden, Sam, Mei, Rafa, Leo). Pick one in
  the Coaches screen (menu button, or B on the controller). They comment on your moves,
  say WHY ("that leaves your Queen hanging", "better was Nf3"), and react to their own slips.
  Coach personality lines: English + Romanian. Other languages get the translated generic
  coach text + translated reasons.
- Play VS your coach with difficulty 100 / 300 / 500 / 700 / 900 / 1200 / 1600.
- Drag & drop pieces (touchscreen). Tapping still works, and so do the buttons.
- 7 piece themes (Classic, Neon, Gold, Ice & Fire, Wood, Candy, Glass): Settings > Board style
  (touch the chips, or X on the controller).
- "Made by OviC" replaces the old corner text. Typing effect on coach speech, glowing ring while
  a bot thinks, glassy panel.

Earlier: clocks, coach review badges, XP/levels/achievements, Puzzle Rush, sounds, 13 languages.
All coach characters are original inventions, not real people.
Pieces: Lichess cburnett (GPLv2+). Font: Inter (SIL OFL 1.1), see licenses/.
Progress is saved to sd:/switch/chessnx/settings.cfg
