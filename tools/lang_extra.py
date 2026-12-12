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
