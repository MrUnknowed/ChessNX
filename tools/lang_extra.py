# Extra strings for the Learn tab (coach, puzzles, lessons). Appended after the base KEYS by gen_lang.py.
KEYS2 = """LEARN DAILY DAILYSUB PUZZLES LESSONS STREAK SOLVEDTODAY NOTYET PK0 PK1 PK2
C_HELLO C_START C_M1 C_M2 C_GOOD C_WRONG C_SOLVED C_HINT1 C_HINT2 C_SOL SOLUTION NEXT PROGRESS LESSON KING PAWN
L0 L1 L2 L3 L4 L5 L6 L7 C_LDONE""".split()

def L2(vals):
    v = [x.strip() for x in vals.strip().split("\n")]
    assert len(v) == len(KEYS2), (len(v), len(KEYS2))
    return v

EXTRA = {}

EXTRA["en"] = L2("""
Learn
Daily Puzzle
A fresh puzzle every day
Puzzles
Lessons
Day streak: {}
Solved today!
Not solved yet
Mate in 1
Mate in 2
Win material
Hi, I'm Coach Kai! What shall we learn today?
Your move! Find the best move.
Your move! Find checkmate in one.
Your move! Find checkmate in two.
Nice move! Keep going.
Not quite. Try again!
Brilliant! Puzzle solved!
Look at the highlighted piece.
Now move it where the arrow points.
Here is the solution.
Solution
Next
{} solved
Lesson {}
King
Pawn
The rook moves in straight lines. Move it to the star!
The bishop moves diagonally. Move it to the star!
The knight jumps in an L shape. Move it to the star!
The queen moves like a rook and a bishop. Take the star!
The king moves one square in any direction. Reach the star!
Pawns capture diagonally. Capture the star piece!
Your king is in check! Capture the attacker.
Trap the enemy king: deliver checkmate!
Well done! Lesson complete.
""")

EXTRA["ro"] = L2("""
Învață
Puzzle zilnic
Un puzzle nou în fiecare zi
Puzzle-uri
Lecții
Serie de zile: {}
Rezolvat azi!
Încă nerezolvat
Mat în 1
Mat în 2
Câștigă material
Salut, sunt Antrenorul Kai! Ce învățăm azi?
Mutarea ta! Găsește cea mai bună mutare.
Mutarea ta! Găsește matul într-o mutare.
Mutarea ta! Găsește matul în două mutări.
Frumoasă mutare! Continuă tot așa.
Nu chiar. Mai încearcă!
Genial! Puzzle rezolvat!
Uită-te la piesa evidențiată.
Acum mut-o unde arată săgeata.
Iată soluția.
Soluție
Următorul
{} rezolvate
Lecția {}
Rege
Pion
Tura se mișcă în linie dreaptă. Mut-o la stea!
Nebunul se mișcă pe diagonală. Mută-l la stea!
Calul sare în formă de L. Mută-l la stea!
Regina se mișcă precum tura și nebunul. Ia steaua!
Regele se mută un pătrat în orice direcție. Ajunge la stea!
Pionii capturează pe diagonală. Capturează piesa cu stea!
Regele tău e în șah! Capturează atacatorul.
Prinde regele advers: dă șah mat!
Bravo! Lecție terminată.
""")

EXTRA["es"] = L2("""
Aprender
Problema diario
Un problema nuevo cada día
Problemas
Lecciones
Racha de días: {}
¡Resuelto hoy!
Aún sin resolver
Mate en 1
Mate en 2
Gana material
¡Hola, soy el entrenador Kai! ¿Qué aprendemos hoy?
¡Te toca! Encuentra la mejor jugada.
¡Te toca! Encuentra el mate en una.
¡Te toca! Encuentra el mate en dos.
¡Buena jugada! Sigue así.
No exactamente. ¡Inténtalo otra vez!
¡Brillante! ¡Problema resuelto!
Mira la pieza resaltada.
Ahora muévela adonde señala la flecha.
Aquí está la solución.
Solución
Siguiente
{} resueltos
Lección {}
Rey
Peón
La torre se mueve en línea recta. ¡Llévala a la estrella!
El alfil se mueve en diagonal. ¡Llévalo a la estrella!
El caballo salta en forma de L. ¡Llévalo a la estrella!
La dama se mueve como torre y alfil. ¡Toma la estrella!
El rey se mueve una casilla en cualquier dirección. ¡Llega a la estrella!
Los peones capturan en diagonal. ¡Captura la pieza de la estrella!
¡Tu rey está en jaque! Captura al atacante.
Atrapa al rey rival: ¡da jaque mate!
¡Bien hecho! Lección completada.
""")

EXTRA["fr"] = L2("""
Apprendre
Problème du jour
Un nouveau problème chaque jour
Problèmes
Leçons
Série de jours : {}
Résolu aujourd'hui !
Pas encore résolu
Mat en 1
Mat en 2
Gagner du matériel
Salut, je suis le coach Kai ! Qu'apprend-on aujourd'hui ?
À vous de jouer ! Trouvez le meilleur coup.
À vous de jouer ! Trouvez le mat en un coup.
À vous de jouer ! Trouvez le mat en deux coups.
Beau coup ! Continuez.
Pas tout à fait. Réessayez !
Brillant ! Problème résolu !
Regardez la pièce en surbrillance.
Déplacez-la maintenant où pointe la flèche.
Voici la solution.
Solution
Suivant
{} résolus
Leçon {}
Roi
Pion
La tour se déplace en ligne droite. Amenez-la sur l'étoile !
Le fou se déplace en diagonale. Amenez-le sur l'étoile !
Le cavalier saute en L. Amenez-le sur l'étoile !
La dame se déplace comme une tour et un fou. Prenez l'étoile !
Le roi se déplace d'une case dans toutes les directions. Atteignez l'étoile !
Les pions prennent en diagonale. Prenez la pièce à l'étoile !
Votre roi est en échec ! Prenez l'attaquant.
Piégez le roi adverse : faites échec et mat !
Bravo ! Leçon terminée.
""")

EXTRA["de"] = L2("""
Lernen
Tagesaufgabe
Jeden Tag eine neue Aufgabe
Aufgaben
Lektionen
Tage in Folge: {}
Heute gelöst!
Noch nicht gelöst
Matt in 1
Matt in 2
Material gewinnen
Hallo, ich bin Coach Kai! Was lernen wir heute?
Du bist dran! Finde den besten Zug.
Du bist dran! Finde das Matt in einem Zug.
Du bist dran! Finde das Matt in zwei Zügen.
Schöner Zug! Weiter so.
Nicht ganz. Versuch es nochmal!
Brillant! Aufgabe gelöst!
Sieh dir die markierte Figur an.
Zieh sie jetzt dorthin, wohin der Pfeil zeigt.
Hier ist die Lösung.
Lösung
Weiter
{} gelöst
Lektion {}
König
Bauer
Der Turm zieht geradeaus. Zieh ihn auf den Stern!
Der Läufer zieht diagonal. Zieh ihn auf den Stern!
Der Springer springt in L-Form. Zieh ihn auf den Stern!
Die Dame zieht wie Turm und Läufer. Nimm den Stern!
Der König zieht ein Feld in jede Richtung. Erreiche den Stern!
Bauern schlagen diagonal. Schlage die Figur auf dem Stern!
Dein König steht im Schach! Schlage den Angreifer.
Fange den feindlichen König: Setze matt!
Gut gemacht! Lektion abgeschlossen.
""")

EXTRA["pt"] = L2("""
Aprender
Desafio diário
Um desafio novo todo dia
Desafios
Lições
Sequência de dias: {}
Resolvido hoje!
Ainda não resolvido
Mate em 1
Mate em 2
Ganhe material
Oi, eu sou o treinador Kai! O que vamos aprender hoje?
Sua vez! Encontre o melhor lance.
Sua vez! Encontre o mate em um lance.
Sua vez! Encontre o mate em dois lances.
Bom lance! Continue assim.
Quase. Tente de novo!
Brilhante! Desafio resolvido!
Olhe para a peça destacada.
Agora mova-a para onde a seta aponta.
Aqui está a solução.
Solução
Próximo
{} resolvidos
Lição {}
Rei
Peão
A torre se move em linha reta. Leve-a até a estrela!
O bispo se move na diagonal. Leve-o até a estrela!
O cavalo salta em forma de L. Leve-o até a estrela!
A dama se move como torre e bispo. Pegue a estrela!
O rei se move uma casa em qualquer direção. Chegue à estrela!
Peões capturam na diagonal. Capture a peça da estrela!
Seu rei está em xeque! Capture o atacante.
Prenda o rei inimigo: dê xeque-mate!
Muito bem! Lição concluída.
""")

EXTRA["it"] = L2("""
Impara
Problema del giorno
Un nuovo problema ogni giorno
Problemi
Lezioni
Giorni di fila: {}
Risolto oggi!
Non ancora risolto
Matto in 1
Matto in 2
Guadagna materiale
Ciao, sono il coach Kai! Cosa impariamo oggi?
Tocca a te! Trova la mossa migliore.
Tocca a te! Trova lo scacco matto in una mossa.
Tocca a te! Trova lo scacco matto in due mosse.
Bella mossa! Continua così.
Non proprio. Riprova!
Brillante! Problema risolto!
Guarda il pezzo evidenziato.
Ora spostalo dove punta la freccia.
Ecco la soluzione.
Soluzione
Avanti
{} risolti
Lezione {}
Re
Pedone
La torre si muove in linea retta. Portala sulla stella!
L'alfiere si muove in diagonale. Portalo sulla stella!
Il cavallo salta a forma di L. Portalo sulla stella!
La donna si muove come torre e alfiere. Prendi la stella!
Il re si muove di una casa in ogni direzione. Raggiungi la stella!
I pedoni catturano in diagonale. Cattura il pezzo sulla stella!
Il tuo re è sotto scacco! Cattura l'attaccante.
Intrappola il re avversario: dai scacco matto!
Ben fatto! Lezione completata.
""")

EXTRA["ru"] = L2("""
Учиться
Задача дня
Новая задача каждый день
Задачи
Уроки
Дней подряд: {}
Решено сегодня!
Ещё не решено
Мат в 1 ход
Мат в 2 хода
Выиграй материал
Привет, я тренер Кай! Чему научимся сегодня?
Твой ход! Найди лучший ход.
Твой ход! Найди мат в один ход.
Твой ход! Найди мат в два хода.
Отличный ход! Так держать.
Не совсем. Попробуй ещё!
Блестяще! Задача решена!
Посмотри на выделенную фигуру.
Теперь сходи ею туда, куда указывает стрелка.
Вот решение.
Решение
Далее
Решено: {}
Урок {}
Король
Пешка
Ладья ходит по прямой. Поставь её на звезду!
Слон ходит по диагонали. Поставь его на звезду!
Конь ходит буквой «Г». Поставь его на звезду!
Ферзь ходит как ладья и слон. Возьми звезду!
Король ходит на одну клетку в любую сторону. Дойди до звезды!
Пешка бьёт по диагонали. Возьми фигуру на звезде!
Твоему королю шах! Побей атакующую фигуру.
Загони вражеского короля: поставь мат!
Молодец! Урок пройден.
""")

EXTRA["tr"] = L2("""
Öğren
Günün Bulmacası
Her gün yeni bir bulmaca
Bulmacalar
Dersler
Gün serisi: {}
Bugün çözüldü!
Henüz çözülmedi
1 hamlede mat
2 hamlede mat
Malzeme kazan
Merhaba, ben Koç Kai! Bugün ne öğrenelim?
Sıra sende! En iyi hamleyi bul.
Sıra sende! Tek hamlede matı bul.
Sıra sende! İki hamlede matı bul.
Güzel hamle! Devam et.
Tam değil. Tekrar dene!
Harika! Bulmaca çözüldü!
Vurgulanan taşa bak.
Şimdi onu okun gösterdiği yere oyna.
İşte çözüm.
Çözüm
Sonraki
{} çözüldü
Ders {}
Şah
Piyon
Kale düz çizgide gider. Onu yıldıza götür!
Fil çapraz gider. Onu yıldıza götür!
At L şeklinde zıplar. Onu yıldıza götür!
Vezir kale ve fil gibi gider. Yıldızı al!
Şah her yöne bir kare gider. Yıldıza ulaş!
Piyonlar çapraz alır. Yıldızdaki taşı al!
Şahın şahta! Saldıran taşı al.
Rakip şahı sıkıştır: şah mat yap!
Aferin! Ders tamamlandı.
""")

EXTRA["id"] = L2("""
Belajar
Teka-teki Harian
Teka-teki baru setiap hari
Teka-teki
Pelajaran
Rangkaian hari: {}
Selesai hari ini!
Belum selesai
Skakmat dalam 1
Skakmat dalam 2
Menangkan materi
Hai, aku Pelatih Kai! Mau belajar apa hari ini?
Giliranmu! Temukan langkah terbaik.
Giliranmu! Temukan skakmat dalam satu langkah.
Giliranmu! Temukan skakmat dalam dua langkah.
Langkah bagus! Teruskan.
Belum tepat. Coba lagi!
Hebat! Teka-teki terpecahkan!
Lihat bidak yang disorot.
Sekarang gerakkan ke tempat panah menunjuk.
Ini solusinya.
Solusi
Berikutnya
{} selesai
Pelajaran {}
Raja
Pion
Benteng bergerak lurus. Gerakkan ke bintang!
Gajah bergerak diagonal. Gerakkan ke bintang!
Kuda melompat berbentuk L. Gerakkan ke bintang!
Menteri bergerak seperti benteng dan gajah. Ambil bintangnya!
Raja bergerak satu petak ke segala arah. Capai bintangnya!
Pion menangkap secara diagonal. Tangkap bidak di bintang!
Rajamu sedang skak! Tangkap penyerangnya.
Jebak raja lawan: berikan skakmat!
Bagus! Pelajaran selesai.
""")

EXTRA["zh"] = L2("""
学习
每日一题
每天一道新题
习题
课程
连续天数：{}
今日已完成！
尚未完成
一步杀
两步杀
赢子
你好，我是教练小凯！今天学点什么？
轮到你了！找出最佳着法。
轮到你了！找出一步杀。
轮到你了！找出两步杀。
好棋！继续。
不太对，再试一次！
太棒了！题目完成！
看看高亮的棋子。
现在把它走到箭头所指的位置。
这是答案。
答案
下一题
已完成 {}
第 {} 课
王
兵
车沿直线移动。把它走到星星处！
象沿斜线移动。把它走到星星处！
马走“日”字。把它走到星星处！
后可以像车和象一样移动。吃掉星星！
王可以向任意方向走一格。走到星星处！
兵斜着吃子。吃掉星星处的棋子！
你的王被将军了！吃掉攻击的棋子。
困住对方的王：将杀！
做得好！课程完成。
""")

EXTRA["ja"] = L2("""
学ぶ
今日のパズル
毎日新しいパズル
パズル
レッスン
連続日数：{}
今日は解決済み！
まだ解いていません
1手詰め
2手詰め
駒得
こんにちは、コーチのカイです！今日は何を学びましょう？
あなたの番です！最善手を見つけよう。
あなたの番です！1手でチェックメイト。
あなたの番です！2手でチェックメイト。
いい手です！その調子。
惜しい！もう一度やってみよう。
お見事！パズル完了！
光っている駒を見てください。
矢印の先へ動かしましょう。
答えはこちらです。
答え
次へ
{} 問クリア
レッスン {}
キング
ポーン
ルークは直線に動きます。星まで動かそう！
ビショップは斜めに動きます。星まで動かそう！
ナイトはL字にジャンプします。星まで動かそう！
クイーンはルークとビショップの動きができます。星を取ろう！
キングはどの方向にも1マス動けます。星まで進もう！
ポーンは斜めに取ります。星の駒を取ろう！
キングがチェックされています！攻撃している駒を取ろう。
敵のキングを追い詰めて、チェックメイト！
よくできました！レッスン完了。
""")

EXTRA["ko"] = L2("""
배우기
오늘의 퍼즐
매일 새로운 퍼즐
퍼즐
레슨
연속 일수: {}
오늘 해결!
아직 풀지 않음
1수 메이트
2수 메이트
기물 얻기
안녕, 코치 카이예요! 오늘은 뭘 배울까요?
당신 차례예요! 최선의 수를 찾아보세요.
당신 차례예요! 1수 체크메이트를 찾아보세요.
당신 차례예요! 2수 체크메이트를 찾아보세요.
좋은 수예요! 계속 가요.
아쉬워요. 다시 해보세요!
훌륭해요! 퍼즐 해결!
강조된 기물을 보세요.
이제 화살표가 가리키는 곳으로 옮기세요.
정답은 이거예요.
정답
다음
{}개 해결
레슨 {}
킹
폰
룩은 직선으로 움직여요. 별까지 옮겨 보세요!
비숍은 대각선으로 움직여요. 별까지 옮겨 보세요!
나이트는 L자로 뛰어요. 별까지 옮겨 보세요!
퀸은 룩과 비숍처럼 움직여요. 별을 차지하세요!
킹은 어느 방향으로든 한 칸 움직여요. 별에 도착하세요!
폰은 대각선으로 잡아요. 별 위의 기물을 잡으세요!
킹이 체크 상태예요! 공격하는 기물을 잡으세요.
상대 킹을 몰아넣어 체크메이트!
잘했어요! 레슨 완료.
""")

# ---------------------------------------------------------------- V5 strings (clock, coach review, profile, rush, options)
KEYS3 = """OPTIONS SOUND COACHFB ON OFF NOCLOCK MINF TIMEOUT
Q0 Q0T Q1 Q1T Q2 Q2T Q3 Q3T Q4 Q4T Q5 Q5T
PROFILE LEVEL XPF PLAYED WON LOST DRAWN ACHS LEVELUP ACHUNLOCK XPGAIN
A0 A1 A2 A3 A4 A5 A6 A7 A8 A9
RUSH RUSHSUB BEST SCORE RUSHTIME RUSHLIVES RUSHINTRO""".split()

def L3(vals):
    v = [x.strip() for x in vals.strip().split("\n")]
    assert len(v) == len(KEYS3), (len(v), len(KEYS3))
    return v

EXTRA3 = {}
EXTRA3["en"] = L3("""
Options
Sound
Coach feedback
On
Off
No clock
{} min
Time out
Best move!
That's the engine's top choice.
Great move!
Almost as good as the best.
Good move
A solid choice. Keep it up.
Inaccuracy
There was a slightly better move.
Mistake
That gave away some advantage.
Blunder!
Careful! That loses a lot.
Profile
Level {}
{} XP
Played
Won
Lost
Drawn
Achievements
Level up!
Achievement unlocked!
+{} XP
First Win|Win a game against a bot
Giant Slayer|Beat a bot rated 1200 or higher
Checkmate!|Win a game by checkmate
Puzzle Solver|Solve 10 puzzles
Puzzle Master|Solve 50 puzzles
On Fire|Reach a 3-day streak
Rush Hero|Score 10 in Puzzle Rush
Graduate|Finish all lessons
Table Time|Finish a 2-player game
Speed Demon|Win a game with a clock
Puzzle Rush
Solve fast! Three strikes and you're out.
Best: {}
Score: {}
Time's up!
No lives left!
Go go go! Solve as many as you can.
""")
EXTRA3["ro"] = L3("""
Opțiuni
Sunet
Feedback antrenor
Pornit
Oprit
Fără ceas
{} min
Timp expirat
Cea mai bună mutare!
Aceasta e prima alegere a motorului.
Mutare grozavă!
Aproape la fel de bună ca cea mai bună.
Mutare bună
O alegere solidă. Continuă așa.
Imprecizie
Exista o mutare puțin mai bună.
Greșeală
Ai pierdut din avantaj.
Gafă!
Atenție! Pierzi mult.
Profil
Nivel {}
{} XP
Jucate
Câștigate
Pierdute
Remize
Realizări
Nivel nou!
Realizare deblocată!
+{} XP
Prima victorie|Câștigă o partidă împotriva unui bot
Vânător de uriași|Învinge un bot cu rating 1200 sau mai mare
Șah mat!|Câștigă o partidă prin șah mat
Rezolvitor|Rezolvă 10 puzzle-uri
Maestru de puzzle|Rezolvă 50 de puzzle-uri
În flăcări|Atinge o serie de 3 zile
Erou Rush|Obține 10 în Puzzle Rush
Absolvent|Termină toate lecțiile
Ora de masă|Termină o partidă în doi
Demon al vitezei|Câștigă o partidă cu ceas
Puzzle Rush
Rezolvă repede! Trei greșeli și ești out.
Record: {}
Scor: {}
Timpul a expirat!
Nu mai ai vieți!
Hai, hai! Rezolvă cât mai multe.
""")
EXTRA3["es"] = L3("""
Opciones
Sonido
Comentarios del entrenador
Sí
No
Sin reloj
{} min
Tiempo agotado
¡Mejor jugada!
Es la primera opción del motor.
¡Gran jugada!
Casi tan buena como la mejor.
Buena jugada
Una opción sólida. Sigue así.
Imprecisión
Había una jugada algo mejor.
Error
Perdiste parte de la ventaja.
¡Error grave!
¡Cuidado! Pierdes mucho.
Perfil
Nivel {}
{} XP
Jugadas
Ganadas
Perdidas
Tablas
Logros
¡Subes de nivel!
¡Logro desbloqueado!
+{} XP
Primera victoria|Gana una partida contra un bot
Cazagigantes|Vence a un bot de 1200 o más
¡Jaque mate!|Gana una partida por jaque mate
Resolutor|Resuelve 10 problemas
Maestro de problemas|Resuelve 50 problemas
En racha|Consigue una racha de 3 días
Héroe del Rush|Consigue 10 en Puzzle Rush
Graduado|Termina todas las lecciones
Hora de mesa|Termina una partida de 2 jugadores
Rayo veloz|Gana una partida con reloj
Puzzle Rush
¡Rápido! Tres fallos y estás fuera.
Mejor: {}
Puntos: {}
¡Se acabó el tiempo!
¡Sin vidas!
¡Vamos! Resuelve todos los que puedas.
""")
EXTRA3["fr"] = L3("""
Options
Son
Commentaires du coach
Activé
Désactivé
Sans pendule
{} min
Temps écoulé
Meilleur coup !
C'est le premier choix du moteur.
Super coup !
Presque aussi bon que le meilleur.
Bon coup
Un choix solide. Continuez.
Imprécision
Il y avait un coup un peu meilleur.
Erreur
Vous avez perdu une partie de l'avantage.
Gaffe !
Attention ! Vous perdez beaucoup.
Profil
Niveau {}
{} XP
Parties
Gagnées
Perdues
Nulles
Succès
Niveau supérieur !
Succès débloqué !
+{} XP
Première victoire|Gagnez une partie contre un bot
Tueur de géants|Battez un bot classé 1200 ou plus
Échec et mat !|Gagnez une partie par échec et mat
Résolveur|Résolvez 10 problèmes
Maître des problèmes|Résolvez 50 problèmes
En feu|Atteignez une série de 3 jours
Héros du Rush|Marquez 10 au Puzzle Rush
Diplômé|Terminez toutes les leçons
Heure de table|Terminez une partie à 2 joueurs
Éclair|Gagnez une partie avec pendule
Puzzle Rush
Vite ! Trois erreurs et c'est fini.
Record : {}
Score : {}
Temps écoulé !
Plus de vies !
Allez ! Résolvez-en un maximum.
""")
EXTRA3["de"] = L3("""
Optionen
Ton
Coach-Feedback
An
Aus
Keine Uhr
{} Min.
Zeit abgelaufen
Bester Zug!
Das ist die erste Wahl der Engine.
Toller Zug!
Fast so gut wie der beste.
Guter Zug
Eine solide Wahl. Weiter so.
Ungenauigkeit
Es gab einen etwas besseren Zug.
Fehler
Das hat etwas Vorteil gekostet.
Patzer!
Vorsicht! Das kostet viel.
Profil
Level {}
{} XP
Gespielt
Gewonnen
Verloren
Remis
Erfolge
Level aufgestiegen!
Erfolg freigeschaltet!
+{} XP
Erster Sieg|Gewinne eine Partie gegen einen Bot
Riesentöter|Besiege einen Bot ab 1200
Schachmatt!|Gewinne eine Partie durch Matt
Rätsellöser|Löse 10 Aufgaben
Rätselmeister|Löse 50 Aufgaben
In Fahrt|Erreiche eine 3-Tage-Serie
Rush-Held|Erreiche 10 im Puzzle Rush
Absolvent|Schließe alle Lektionen ab
Tischzeit|Beende eine Partie zu zweit
Blitzmeister|Gewinne eine Partie mit Uhr
Puzzle Rush
Schnell! Drei Fehler und du bist raus.
Bestwert: {}
Punkte: {}
Zeit ist um!
Keine Leben mehr!
Los, los! Löse so viele du kannst.
""")
EXTRA3["pt"] = L3("""
Opções
Som
Comentários do treinador
Ligado
Desligado
Sem relógio
{} min
Tempo esgotado
Melhor lance!
É a primeira escolha do motor.
Ótimo lance!
Quase tão bom quanto o melhor.
Bom lance
Uma escolha sólida. Continue assim.
Imprecisão
Havia um lance um pouco melhor.
Erro
Isso desperdiçou parte da vantagem.
Gafe!
Cuidado! Isso perde muito.
Perfil
Nível {}
{} XP
Jogadas
Vitórias
Derrotas
Empates
Conquistas
Subiu de nível!
Conquista desbloqueada!
+{} XP
Primeira vitória|Vença uma partida contra um bot
Caça-gigantes|Vença um bot de 1200 ou mais
Xeque-mate!|Vença uma partida por xeque-mate
Resolvedor|Resolva 10 desafios
Mestre dos desafios|Resolva 50 desafios
Em chamas|Alcance uma sequência de 3 dias
Herói do Rush|Faça 10 no Puzzle Rush
Formado|Conclua todas as lições
Hora da mesa|Termine uma partida de 2 jogadores
Relâmpago|Vença uma partida com relógio
Puzzle Rush
Rápido! Três erros e você está fora.
Recorde: {}
Pontos: {}
Acabou o tempo!
Sem vidas!
Vai, vai! Resolva o máximo que puder.
""")
EXTRA3["it"] = L3("""
Opzioni
Suono
Commenti del coach
Attivo
Disattivo
Senza orologio
{} min
Tempo scaduto
Mossa migliore!
È la prima scelta del motore.
Ottima mossa!
Quasi come la migliore.
Buona mossa
Una scelta solida. Continua così.
Imprecisione
C'era una mossa leggermente migliore.
Errore
Hai perso parte del vantaggio.
Svista!
Attenzione! Perdi molto.
Profilo
Livello {}
{} XP
Giocate
Vinte
Perse
Patte
Obiettivi
Livello superiore!
Obiettivo sbloccato!
+{} XP
Prima vittoria|Vinci una partita contro un bot
Ammazzagiganti|Batti un bot da 1200 o più
Scacco matto!|Vinci una partita per scacco matto
Risolutore|Risolvi 10 problemi
Maestro dei problemi|Risolvi 50 problemi
In fiamme|Raggiungi una serie di 3 giorni
Eroe del Rush|Fai 10 nel Puzzle Rush
Diplomato|Completa tutte le lezioni
Ora del tavolo|Finisci una partita a 2 giocatori
Fulmine|Vinci una partita con l'orologio
Puzzle Rush
Veloce! Tre errori e sei fuori.
Record: {}
Punti: {}
Tempo scaduto!
Vite esaurite!
Dai, dai! Risolvi più che puoi.
""")
EXTRA3["ru"] = L3("""
Опции
Звук
Комментарии тренера
Вкл
Выкл
Без часов
{} мин
Время вышло
Лучший ход!
Это первый выбор движка.
Отличный ход!
Почти так же хорош, как лучший.
Хороший ход
Надёжный выбор. Так держать.
Неточность
Был ход чуть лучше.
Ошибка
Ты упустил часть преимущества.
Зевок!
Осторожно! Это сильно проигрывает.
Профиль
Уровень {}
{} XP
Сыграно
Победы
Поражения
Ничьи
Достижения
Новый уровень!
Достижение получено!
+{} XP
Первая победа|Выиграй партию у бота
Убийца гигантов|Победи бота с рейтингом 1200+
Мат!|Выиграй партию матом
Решатель|Реши 10 задач
Мастер задач|Реши 50 задач
В огне|Серия из 3 дней
Герой Rush|Набери 10 в Puzzle Rush
Выпускник|Пройди все уроки
Время за столом|Закончи партию вдвоём
Молния|Выиграй партию с часами
Puzzle Rush
Быстрее! Три ошибки — и ты выбываешь.
Рекорд: {}
Счёт: {}
Время вышло!
Жизни закончились!
Вперёд! Реши как можно больше.
""")
EXTRA3["tr"] = L3("""
Seçenekler
Ses
Koç yorumları
Açık
Kapalı
Saat yok
{} dk
Süre doldu
En iyi hamle!
Motorun ilk tercihi bu.
Harika hamle!
En iyisine çok yakın.
İyi hamle
Sağlam bir seçim. Böyle devam.
Hatalı hamle
Biraz daha iyi bir hamle vardı.
Hata
Avantajın bir kısmını kaybettin.
Büyük hata!
Dikkat! Bu çok şey kaybettirir.
Profil
Seviye {}
{} XP
Oynanan
Kazanılan
Kaybedilen
Berabere
Başarımlar
Seviye atladın!
Başarım kilidi açıldı!
+{} XP
İlk Galibiyet|Bir botu yen
Dev Avcısı|1200 ve üstü bir botu yen
Şah mat!|Bir oyunu şah matla kazan
Bulmaca Çözücü|10 bulmaca çöz
Bulmaca Ustası|50 bulmaca çöz
Ateşli|3 günlük seriye ulaş
Rush Kahramanı|Puzzle Rush'ta 10 yap
Mezun|Tüm dersleri bitir
Masa Başı|2 kişilik bir oyunu bitir
Şimşek|Saatli bir oyunu kazan
Puzzle Rush
Hızlı çöz! Üç hata ve elendin.
En iyi: {}
Skor: {}
Süre doldu!
Hakkın kalmadı!
Hadi hadi! Olabildiğince çok çöz.
""")
EXTRA3["id"] = L3("""
Opsi
Suara
Komentar pelatih
Nyala
Mati
Tanpa jam
{} mnt
Waktu habis
Langkah terbaik!
Ini pilihan utama mesin.
Langkah hebat!
Hampir sebaik yang terbaik.
Langkah bagus
Pilihan solid. Pertahankan.
Ketidaktepatan
Ada langkah yang sedikit lebih baik.
Kesalahan
Itu menghilangkan sebagian keunggulan.
Blunder!
Hati-hati! Itu rugi besar.
Profil
Level {}
{} XP
Dimainkan
Menang
Kalah
Seri
Pencapaian
Naik level!
Pencapaian terbuka!
+{} XP
Menang Pertama|Menangkan satu game melawan bot
Pembunuh Raksasa|Kalahkan bot rating 1200 atau lebih
Skakmat!|Menang dengan skakmat
Penyelesai|Selesaikan 10 teka-teki
Master Teka-teki|Selesaikan 50 teka-teki
Membara|Capai rangkaian 3 hari
Pahlawan Rush|Skor 10 di Puzzle Rush
Lulusan|Selesaikan semua pelajaran
Waktu Meja|Selesaikan game 2 pemain
Kilat|Menang game dengan jam
Puzzle Rush
Cepat! Tiga kesalahan dan kamu keluar.
Terbaik: {}
Skor: {}
Waktu habis!
Nyawa habis!
Ayo ayo! Selesaikan sebanyak mungkin.
""")
EXTRA3["zh"] = L3("""
选项
声音
教练点评
开
关
无计时
{} 分钟
超时
最佳着法！
这是引擎的首选。
好棋！
几乎和最佳着法一样好。
不错的着法
稳健的选择，继续保持。
不精确
本来有更好的着法。
失误
这步让出了一些优势。
大漏着！
小心！这步损失很大。
个人资料
等级 {}
{} 经验
已下
胜
负
和
成就
升级了！
解锁成就！
+{} 经验
首胜|战胜一个电脑对手
巨人杀手|战胜1200分以上的电脑
将杀！|以将杀获胜
解题者|解决10道习题
解题大师|解决50道习题
火力全开|达成连续3天
冲刺英雄|在解题冲刺中得10分
毕业|完成所有课程
对坐|完成一局双人对局
闪电|在计时对局中获胜
解题冲刺
快点解！三次失误就出局。
最佳：{}
得分：{}
时间到！
没有生命了！
加油！尽可能多地解题。
""")
EXTRA3["ja"] = L3("""
オプション
サウンド
コーチのコメント
オン
オフ
時計なし
{}分
時間切れ
最善手！
エンジンの第一候補です。
好手！
最善手にほぼ並ぶ手です。
いい手
堅実な選択。その調子。
不正確
もう少し良い手がありました。
ミス
有利を少し手放しました。
大悪手！
注意！大きく損をします。
プロフィール
レベル {}
{} XP
対局数
勝ち
負け
引き分け
実績
レベルアップ！
実績を解除！
+{} XP
初勝利|ボットに勝つ
ジャイアントキラー|レート1200以上のボットに勝つ
チェックメイト！|チェックメイトで勝つ
パズルソルバー|パズルを10問解く
パズルマスター|パズルを50問解く
絶好調|3日連続を達成
ラッシュヒーロー|パズルラッシュで10点
卒業|全レッスンを終える
テーブルタイム|2人対戦を最後まで遊ぶ
スピードデーモン|時計ありの対局に勝つ
パズルラッシュ
急いで解こう！3回ミスで終了。
ベスト：{}
スコア：{}
時間切れ！
ライフがなくなりました！
いけいけ！できるだけ多く解こう。
""")
EXTRA3["ko"] = L3("""
옵션
소리
코치 피드백
켜짐
꺼짐
시계 없음
{}분
시간 초과
최고의 수!
엔진이 첫손에 꼽는 수예요.
훌륭한 수!
최선과 거의 비슷해요.
좋은 수
탄탄한 선택이에요. 계속해요.
부정확한 수
조금 더 좋은 수가 있었어요.
실수
유리함을 조금 잃었어요.
블런더!
조심! 크게 손해예요.
프로필
레벨 {}
{} XP
대국
승리
패배
무승부
업적
레벨 업!
업적 달성!
+{} XP
첫 승리|봇을 상대로 승리하기
거인 사냥꾼|레이팅 1200 이상 봇 이기기
체크메이트!|체크메이트로 이기기
퍼즐 해결사|퍼즐 10개 풀기
퍼즐 마스터|퍼즐 50개 풀기
불타는 중|3일 연속 달성
러시 영웅|퍼즐 러시에서 10점
졸업|모든 레슨 끝내기
테이블 타임|2인 대국 끝까지 하기
스피드 악마|시계 대국에서 이기기
퍼즐 러시
빠르게 풀어요! 세 번 틀리면 끝.
최고: {}
점수: {}
시간 종료!
목숨이 없어요!
가자 가자! 최대한 많이 풀어요.
""")
