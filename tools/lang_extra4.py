# V6 strings: coach reasons, piece themes, coaches screen.
KEYS4 = "R0 R1 R2 R3 R4 PIECES COACHES DIFFICULTY PLAYVS".split()
# {} is replaced by a piece name (R1, R3) or a move (R0) or a coach name (PLAYVS)
T = {
"en": ["Better was {}.", "That leaves your {} hanging.", "It allows checkmate in one!", "You could have won a {}.", "You missed checkmate in one!", "Pieces", "Coaches", "Difficulty", "Play vs {}"],
"ro": ["Mai bine era {}.", "Asta lasă fără apărare: {}.", "Permite mat într-o mutare!", "Puteai câștiga: {}.", "Ai ratat mat într-o mutare!", "Piese", "Antrenori", "Dificultate", "Joacă vs {}"],
"es": ["Era mejor {}.", "Eso deja tu {} sin defensa.", "¡Permite jaque mate en una!", "Podías ganar: {}.", "¡Perdiste un jaque mate en una!", "Piezas", "Entrenadores", "Dificultad", "Jugar vs {}"],
"fr": ["Mieux valait {}.", "Cela laisse votre {} en prise.", "Cela permet un mat en un coup !", "Vous pouviez gagner : {}.", "Vous avez raté un mat en un coup !", "Pièces", "Coachs", "Difficulté", "Jouer vs {}"],
"de": ["Besser war {}.", "Damit steht dein {} ungedeckt.", "Das erlaubt Matt in einem Zug!", "Du konntest gewinnen: {}.", "Du hast Matt in einem Zug verpasst!", "Figuren", "Trainer", "Schwierigkeit", "Spiel vs {}"],
"pt": ["Melhor era {}.", "Isso deixa sua peça {} desprotegida.", "Isso permite xeque-mate em um lance!", "Você podia ganhar: {}.", "Você perdeu um xeque-mate em um lance!", "Peças", "Treinadores", "Dificuldade", "Jogar vs {}"],
"it": ["Meglio era {}.", "Così lasci {} senza difesa.", "Permette matto in una mossa!", "Potevi vincere: {}.", "Hai perso un matto in una mossa!", "Pezzi", "Allenatori", "Difficoltà", "Gioca vs {}"],
"ru": ["Лучше было {}.", "Это оставляет {} без защиты.", "Это позволяет мат в один ход!", "Можно было выиграть: {}.", "Вы упустили мат в один ход!", "Фигуры", "Тренеры", "Сложность", "Играть: {}"],
"tr": ["Daha iyisi {} idi.", "Bu hamle {} taşını korumasız bırakıyor.", "Tek hamlede mata izin veriyor!", "Kazanabilirdin: {}.", "Tek hamlede mat fırsatını kaçırdın!", "Taşlar", "Koçlar", "Zorluk", "{} ile oyna"],
"id": ["Lebih baik {}.", "Itu membiarkan {} tanpa pelindung.", "Itu memungkinkan skakmat dalam satu langkah!", "Kamu bisa menang: {}.", "Kamu melewatkan skakmat satu langkah!", "Bidak", "Pelatih", "Tingkat kesulitan", "Main vs {}"],
"zh": ["更好的是 {}。", "这步让你的{}无人保护。", "这会让对手一步将杀！", "你本可以赢得：{}。", "你错过了一步杀棋！", "棋子", "教练", "难度", "对战 {}"],
"ja": ["{} の方が良かったです。", "この手は{}を守りなしにします。", "1手でチェックメイトされます！", "{}を取れました。", "1手でチェックメイトできました！", "駒", "コーチ", "難易度", "{} と対戦"],
"ko": ["{} 가 더 좋았어요.", "이 수는 {}을(를) 무방비로 둡니다.", "한 수 만에 체크메이트를 허용합니다!", "{}을(를) 잡을 수 있었어요.", "한 수 체크메이트를 놓쳤어요!", "기물", "코치", "난이도", "{} 와 대결"],
}
EXTRA4 = T
for k, v in T.items(): assert len(v) == len(KEYS4), k
