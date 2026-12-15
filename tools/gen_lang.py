#!/usr/bin/env python3
# Generates source/lang.h from the translation tables below. Keys are listed once (KEYS) so
# every language is guaranteed to have every string in the same order as the C++ enum.
import sys

KEYS = """PLAY_VS PICK TIER0 TIER1 TIER2 YOUPLAY WHITE BLACK TWO SETTINGS PLAY HINT UNDO NEW BOTS MOVES NOMOVES
YOURMOVE YOUWHITE YOUBLACK INCHECK CHECK THINKING HINTWORD FINDING HINTTHINK RATED YOU YOUWIN YOULOSE WINS DRAW
MATE STALE INSUFF FIFTY THREEFOLD PROMOTE QUEEN ROOK BISHOP KNIGHT GAMEOVER_TIP HOMEBREW WHITE_MOVE BLACK_MOVE
WHITE_WINS BLACK_WINS BOARD LANGUAGE BACK QUIT SIDE VIEW_TABLE VIEW_AUTO VIEW_FIXED BOARDSTYLE TWOSUB
TH0 TH1 TH2 TH3 TH4 TH5 TH6 TH7 TH8 TH9 TH10 TH11
BT0 BT1 BT2 BT3 BT4 BT5 BT6 BT7 BT8 BT9 BT10 BT11""".split()

def L(vals):
    v = [x.strip() for x in vals.strip().split("\n")]
    assert len(v) == len(KEYS), (len(v), len(KEYS), v[len(KEYS)-1:] if len(v) > len(KEYS) else v[-1])
    return v

LANGS = []  # (code, native name, font source: 0 latin/cyrillic embedded, 1 japanese(shared std), 2 chinese, 3 korean, strings)

LANGS.append(("en", "English", 0, L("""
Play vs Computer
Pick an opponent. Ratings are approximate.
BEGINNER
CASUAL
SKILLED
You play
White
Black
2 Players
Settings
Play
Hint
Undo
New
Bots
MOVES
Moves will show up here
Your move
You are playing White
You are playing Black
You are in check!
Check!
{} is thinking
Hint
Finding a good move
Hint is thinking...
Rated
You
You win!
You lost
{} wins
Draw
Checkmate
Stalemate
Insufficient material
50-move rule
Threefold repetition
Promote pawn to
Queen
Rook
Bishop
Knight
Tap New or Bots (or press - / ZL)
Made by OviC
White to move
Black to move
White wins
Black wins
Board
Language
Back
Quit
Side
Tabletop
Auto-flip
Fixed
Board style
Play in person on one Switch
Classic Green
Wood
Black & White
Red
Blue
Purple
Orange
Pink
Teal
Gold
Midnight
Stone
Plays totally random
Just found the board
Loves pushing pawns
Still learning the rules
Plays fast, thinks later
Knows a few openings
Casual weekend player
Loves cheap tricks
Spots simple tactics
School club regular
Tough tactician
Calculates deeply
""")))

LANGS.append(("ro", "Română", 0, L("""
Joacă contra calculatorului
Alege un adversar. Ratingurile sunt aproximative.
ÎNCEPĂTOR
AMATOR
EXPERIMENTAT
Joci cu
Albe
Negre
2 jucători
Setări
Joacă
Indiciu
Anulează
Nou
Roboți
MUTĂRI
Mutările vor apărea aici
Rândul tău
Joci cu piesele albe
Joci cu piesele negre
Ești în șah!
Șah!
{} se gândește
Indiciu
Caut o mutare bună
Se calculează indiciul...
Rating
Tu
Ai câștigat!
Ai pierdut
{} câștigă
Remiză
Șah mat
Pat
Material insuficient
Regula celor 50 de mutări
Repetare de trei ori
Promovează pionul în
Regină
Turn
Nebun
Cal
Atinge Nou sau Roboți (sau apasă - / ZL)
Made by OviC
Albul la mutare
Negrul la mutare
Albul câștigă
Negrul câștigă
Tablă
Limbă
Înapoi
Ieșire
Culoare
Pe masă
Auto-rotire
Fix
Stil tablă
Joacă față în față pe un singur Switch
Verde clasic
Lemn
Alb-negru
Roșu
Albastru
Mov
Portocaliu
Roz
Turcoaz
Auriu
Miezul nopții
Piatră
Mută complet la întâmplare
Tocmai a descoperit tabla
Adoră să împingă pioni
Încă învață regulile
Joacă repede, gândește mai târziu
Știe câteva deschideri
Jucător de weekend
Iubește capcanele ieftine
Vede tactici simple
Obișnuit al clubului școlii
Tactician redutabil
Calculează în profunzime
""")))

LANGS.append(("es", "Español", 0, L("""
Jugar contra la máquina
Elige un rival. Las puntuaciones son aproximadas.
PRINCIPIANTE
CASUAL
EXPERTO
Juegas con
Blancas
Negras
2 jugadores
Ajustes
Jugar
Pista
Deshacer
Nueva
Rivales
JUGADAS
Las jugadas aparecerán aquí
Tu turno
Juegas con blancas
Juegas con negras
¡Estás en jaque!
¡Jaque!
{} está pensando
Pista
Buscando una buena jugada
Calculando la pista...
Puntuación
Tú
¡Ganaste!
Perdiste
¡Gana {}!
Tablas
Jaque mate
Rey ahogado
Material insuficiente
Regla de las 50 jugadas
Triple repetición
Coronar peón en
Dama
Torre
Alfil
Caballo
Toca Nueva o Rivales (o pulsa - / ZL)
Made by OviC
Juegan blancas
Juegan negras
Ganan las blancas
Ganan las negras
Tablero
Idioma
Atrás
Salir
Color
Sobre la mesa
Giro auto
Fijo
Estilo de tablero
Juega en persona en una sola Switch
Verde clásico
Madera
Blanco y negro
Rojo
Azul
Morado
Naranja
Rosa
Turquesa
Dorado
Medianoche
Piedra
Juega totalmente al azar
Acaba de descubrir el tablero
Le encanta empujar peones
Aún aprende las reglas
Juega rápido, piensa después
Conoce algunas aperturas
Jugador de fin de semana
Le encantan las trampas
Ve tácticas sencillas
Habitual del club del cole
Táctico temible
Calcula a fondo
""")))

LANGS.append(("fr", "Français", 0, L("""
Jouer contre l'ordinateur
Choisis un adversaire. Les classements sont approximatifs.
DÉBUTANT
OCCASIONNEL
CONFIRMÉ
Tu joues
Blancs
Noirs
2 joueurs
Réglages
Jouer
Indice
Annuler
Nouveau
Bots
COUPS
Les coups apparaîtront ici
À toi de jouer
Tu joues les blancs
Tu joues les noirs
Tu es en échec !
Échec !
{} réfléchit
Indice
Recherche d'un bon coup
Calcul de l'indice...
Classement
Toi
Tu as gagné !
Tu as perdu
{} gagne
Nulle
Échec et mat
Pat
Matériel insuffisant
Règle des 50 coups
Triple répétition
Promouvoir le pion en
Dame
Tour
Fou
Cavalier
Touche Nouveau ou Bots (ou appuie sur - / ZL)
Made by OviC
Aux blancs de jouer
Aux noirs de jouer
Les blancs gagnent
Les noirs gagnent
Échiquier
Langue
Retour
Quitter
Camp
Sur table
Rotation auto
Fixe
Style d'échiquier
Jouez en face à face sur une seule Switch
Vert classique
Bois
Noir et blanc
Rouge
Bleu
Violet
Orange
Rose
Turquoise
Or
Minuit
Pierre
Joue complètement au hasard
Vient de découvrir l'échiquier
Adore pousser les pions
Apprend encore les règles
Joue vite, réfléchit après
Connaît quelques ouvertures
Joueur du dimanche
Adore les pièges faciles
Repère les tactiques simples
Habitué du club scolaire
Tacticien redoutable
Calcule en profondeur
""")))

LANGS.append(("de", "Deutsch", 0, L("""
Gegen den Computer spielen
Wähle einen Gegner. Wertungen sind ungefähr.
ANFÄNGER
FREIZEIT
FORTGESCHRITTEN
Du spielst
Weiß
Schwarz
2 Spieler
Einstellungen
Spielen
Tipp
Rückgängig
Neu
Gegner
ZÜGE
Hier erscheinen die Züge
Du bist dran
Du spielst Weiß
Du spielst Schwarz
Du stehst im Schach!
Schach!
{} denkt nach
Tipp
Suche einen guten Zug
Tipp wird berechnet...
Wertung
Du
Du gewinnst!
Du hast verloren
{} gewinnt
Remis
Schachmatt
Patt
Ungenügendes Material
50-Züge-Regel
Dreifache Stellungswiederholung
Bauer umwandeln in
Dame
Turm
Läufer
Springer
Tippe auf Neu oder Gegner (oder drücke - / ZL)
Made by OviC
Weiß ist am Zug
Schwarz ist am Zug
Weiß gewinnt
Schwarz gewinnt
Brett
Sprache
Zurück
Beenden
Farbe
Tischmodus
Auto-Drehen
Fest
Brettstil
Spielt zu zweit an einer Switch
Klassisches Grün
Holz
Schwarz-Weiß
Rot
Blau
Lila
Orange
Rosa
Türkis
Gold
Mitternacht
Stein
Spielt völlig zufällig
Hat gerade das Brett entdeckt
Liebt Bauernzüge
Lernt noch die Regeln
Spielt schnell, denkt später
Kennt ein paar Eröffnungen
Wochenend-Spieler
Liebt billige Tricks
Erkennt einfache Taktiken
Stammgast im Schulclub
Harter Taktiker
Rechnet tief
""")))

LANGS.append(("pt", "Português", 0, L("""
Jogar contra o computador
Escolha um adversário. As classificações são aproximadas.
INICIANTE
CASUAL
AVANÇADO
Você joga de
Brancas
Pretas
2 jogadores
Config.
Jogar
Dica
Desfazer
Novo
Bots
LANCES
Os lances aparecerão aqui
Sua vez
Você joga de brancas
Você joga de pretas
Você está em xeque!
Xeque!
{} está pensando
Dica
Procurando um bom lance
Calculando a dica...
Rating
Você
Você venceu!
Você perdeu
{} vence
Empate
Xeque-mate
Afogamento
Material insuficiente
Regra dos 50 lances
Repetição tripla
Promover o peão para
Dama
Torre
Bispo
Cavalo
Toque em Novo ou Bots (ou aperte - / ZL)
Made by OviC
Vez das brancas
Vez das pretas
Brancas vencem
Pretas vencem
Tabuleiro
Idioma
Voltar
Sair
Cor
Na mesa
Giro auto
Fixo
Estilo do tabuleiro
Jogue frente a frente em um só Switch
Verde clássico
Madeira
Preto e branco
Vermelho
Azul
Roxo
Laranja
Rosa
Turquesa
Dourado
Meia-noite
Pedra
Joga totalmente ao acaso
Acabou de descobrir o tabuleiro
Adora empurrar peões
Ainda aprende as regras
Joga rápido, pensa depois
Conhece algumas aberturas
Jogador de fim de semana
Adora truques baratos
Enxerga táticas simples
Frequentador do clube da escola
Tático durão
Calcula a fundo
""")))

LANGS.append(("it", "Italiano", 0, L("""
Gioca contro il computer
Scegli un avversario. I punteggi sono approssimativi.
PRINCIPIANTE
OCCASIONALE
ESPERTO
Giochi con
Bianco
Nero
2 giocatori
Impostazioni
Gioca
Aiuto
Annulla
Nuova
Bot
MOSSE
Le mosse appariranno qui
Tocca a te
Giochi con il Bianco
Giochi con il Nero
Sei sotto scacco!
Scacco!
{} sta pensando
Aiuto
Cerco una buona mossa
Calcolo del suggerimento...
Punteggio
Tu
Hai vinto!
Hai perso
Vince {}
Patta
Scacco matto
Stallo
Materiale insufficiente
Regola delle 50 mosse
Triplice ripetizione
Promuovi il pedone a
Donna
Torre
Alfiere
Cavallo
Tocca Nuova o Bot (o premi - / ZL)
Made by OviC
Muove il Bianco
Muove il Nero
Vince il Bianco
Vince il Nero
Scacchiera
Lingua
Indietro
Esci
Colore
Sul tavolo
Rotazione auto
Fisso
Stile scacchiera
Gioca di persona su una sola Switch
Verde classico
Legno
Bianco e nero
Rosso
Blu
Viola
Arancione
Rosa
Turchese
Oro
Mezzanotte
Pietra
Gioca completamente a caso
Ha appena scoperto la scacchiera
Ama spingere i pedoni
Sta ancora imparando le regole
Gioca veloce, pensa dopo
Conosce qualche apertura
Giocatore della domenica
Ama i trucchetti
Vede le tattiche semplici
Habitué del club scolastico
Tattico tosto
Calcola in profondità
""")))

LANGS.append(("ru", "Русский", 0, L("""
Игра с компьютером
Выбери соперника. Рейтинги приблизительные.
НОВИЧОК
ЛЮБИТЕЛЬ
ОПЫТНЫЙ
Ты играешь
Белые
Чёрные
2 игрока
Настройки
Играть
Подсказка
Отмена
Заново
Боты
ХОДЫ
Здесь появятся ходы
Твой ход
Ты играешь белыми
Ты играешь чёрными
Тебе шах!
Шах!
{} думает
Подсказка
Ищу хороший ход
Считаю подсказку...
Рейтинг
Ты
Ты победил!
Ты проиграл
{} побеждает
Ничья
Мат
Пат
Недостаточно материала
Правило 50 ходов
Троекратное повторение
Превратить пешку в
Ферзь
Ладья
Слон
Конь
Нажми «Заново» или «Боты» (или - / ZL)
Made by OviC
Ход белых
Ход чёрных
Белые победили
Чёрные победили
Доска
Язык
Назад
Выход
Цвет
На столе
Автоповорот
Фикс.
Стиль доски
Играйте вдвоём на одной Switch
Классический зелёный
Дерево
Чёрно-белая
Красная
Синяя
Фиолетовая
Оранжевая
Розовая
Бирюзовая
Золотая
Полночь
Камень
Играет совсем наугад
Только что нашёл доску
Обожает двигать пешки
Ещё учит правила
Играет быстро, думает потом
Знает пару дебютов
Игрок выходного дня
Любит дешёвые ловушки
Видит простую тактику
Завсегдатай школьного клуба
Жёсткий тактик
Считает глубоко
""")))

LANGS.append(("tr", "Türkçe", 0, L("""
Bilgisayara karşı oyna
Bir rakip seç. Puanlar yaklaşıktır.
BAŞLANGIÇ
AMATÖR
USTA
Rengin
Beyaz
Siyah
2 Oyuncu
Ayarlar
Oyna
İpucu
Geri al
Yeni
Botlar
HAMLELER
Hamleler burada görünecek
Sıra sende
Beyaz oynuyorsun
Siyah oynuyorsun
Şahtasın!
Şah!
{} düşünüyor
İpucu
İyi bir hamle aranıyor
İpucu hesaplanıyor...
Puan
Sen
Kazandın!
Kaybettin
{} kazandı
Beraberlik
Şah mat
Pat
Yetersiz materyal
50 hamle kuralı
Üç kez tekrar
Piyonu şuna terfi ettir
Vezir
Kale
Fil
At
Yeni veya Botlar'a dokun (ya da - / ZL bas)
Made by OviC
Sıra beyazda
Sıra siyahta
Beyaz kazandı
Siyah kazandı
Tahta
Dil
Geri
Çıkış
Renk
Masa modu
Oto-çevir
Sabit
Tahta stili
Tek Switch'te yüz yüze oynayın
Klasik yeşil
Ahşap
Siyah-Beyaz
Kırmızı
Mavi
Mor
Turuncu
Pembe
Turkuaz
Altın
Gece yarısı
Taş
Tamamen rastgele oynar
Tahtayı yeni keşfetti
Piyon sürmeyi sever
Kuralları hâlâ öğreniyor
Hızlı oynar, sonra düşünür
Birkaç açılış bilir
Hafta sonu oyuncusu
Ucuz numaraları sever
Basit taktikleri görür
Okul kulübünün müdavimi
Sert taktisyen
Derin hesaplar yapar
""")))

LANGS.append(("id", "Bahasa Indonesia", 0, L("""
Main lawan komputer
Pilih lawan. Peringkat hanya perkiraan.
PEMULA
SANTAI
MAHIR
Kamu main
Putih
Hitam
2 Pemain
Pengaturan
Main
Petunjuk
Urungkan
Baru
Bot
LANGKAH
Langkah akan muncul di sini
Giliranmu
Kamu main Putih
Kamu main Hitam
Kamu sedang skak!
Skak!
{} sedang berpikir
Petunjuk
Mencari langkah bagus
Petunjuk dihitung...
Peringkat
Kamu
Kamu menang!
Kamu kalah
{} menang
Seri
Skakmat
Stalemate
Bidak tidak cukup
Aturan 50 langkah
Pengulangan tiga kali
Promosikan pion menjadi
Ratu
Benteng
Gajah
Kuda
Ketuk Baru atau Bot (atau tekan - / ZL)
Made by OviC
Giliran Putih
Giliran Hitam
Putih menang
Hitam menang
Papan
Bahasa
Kembali
Keluar
Warna
Mode meja
Putar otomatis
Tetap
Gaya papan
Main langsung berdua di satu Switch
Hijau klasik
Kayu
Hitam-Putih
Merah
Biru
Ungu
Oranye
Merah muda
Tosca
Emas
Tengah malam
Batu
Main benar-benar acak
Baru menemukan papan catur
Suka mendorong pion
Masih belajar aturan
Main cepat, mikir belakangan
Tahu beberapa pembukaan
Pemain akhir pekan
Suka trik murahan
Melihat taktik sederhana
Langganan klub sekolah
Ahli taktik tangguh
Menghitung dengan dalam
""")))

LANGS.append(("zh", "中文", 2, L("""
人机对战
选择对手（等级分仅供参考）
新手
休闲
高手
你执
白方
黑方
双人对战
设置
开始
提示
悔棋
新局
对手
着法
着法将显示在这里
轮到你了
你执白
你执黑
你被将军了！
将军！
{}正在思考
提示
正在寻找好棋
正在计算提示…
等级分
你
你赢了！
你输了
{}获胜
和棋
将杀
逼和
子力不足
五十回合规则
三次重复局面
兵升变为
后
车
象
马
点击“新局”或“对手”（或按 - / ZL）
Made by OviC
白方走棋
黑方走棋
白方获胜
黑方获胜
棋盘
语言
返回
退出
执子
桌面模式
自动翻转
固定
棋盘样式
在一台Switch上面对面对弈
经典绿
木纹
黑白
红色
蓝色
紫色
橙色
粉色
青色
金色
午夜
石纹
完全乱走
刚认识棋盘
爱推兵
还在学规则
下得快，想得慢
会几个开局
周末棋手
爱耍小聪明
能看出简单战术
学校棋社常客
强悍的战术家
算得很深
""")))

LANGS.append(("ja", "日本語", 1, L("""
コンピュータと対戦
対戦相手を選んでください（レーティングは目安です）
初心者
カジュアル
上級者
あなたの色
白
黒
2人対戦
設定
対局開始
ヒント
待った
新規
相手
棋譜
ここに指し手が表示されます
あなたの番です
あなたは白です
あなたは黒です
チェックされています！
チェック！
{}が考え中
ヒント
良い手を探しています
ヒントを計算中…
レーティング
あなた
あなたの勝ち！
あなたの負け
{}の勝ち
引き分け
チェックメイト
ステイルメイト
駒不足
50手ルール
同一局面3回
ポーンの昇格先
クイーン
ルーク
ビショップ
ナイト
「新規」か「相手」をタップ（または - / ZL）
Made by OviC
白の番
黒の番
白の勝ち
黒の勝ち
盤
言語
戻る
終了
手番
テーブル
自動回転
固定
盤のスタイル
1台のSwitchで向かい合って対戦
クラシックグリーン
ウッド
白黒
レッド
ブルー
パープル
オレンジ
ピンク
ティール
ゴールド
ミッドナイト
ストーン
完全にランダム
盤を見つけたばかり
ポーンを進めるのが好き
まだルールを勉強中
速く指して後で考える
定跡を少し知っている
週末プレイヤー
安っぽい罠が好き
簡単な戦術は見抜く
学校クラブの常連
手強い戦術家
深く読む
""")))

LANGS.append(("ko", "한국어", 3, L("""
컴퓨터와 대국
상대를 고르세요. 레이팅은 대략적인 값입니다.
초보
캐주얼
고수
내 색
백
흑
2인 대국
설정
시작
힌트
무르기
새 게임
상대
기보
여기에 수가 표시됩니다
당신 차례
당신은 백입니다
당신은 흑입니다
체크를 당했습니다!
체크!
{} 생각 중
힌트
좋은 수를 찾는 중
힌트 계산 중…
레이팅
나
승리했습니다!
패배했습니다
{} 승리
무승부
체크메이트
스테일메이트
기물 부족
50수 규칙
3회 반복
폰 승급
퀸
룩
비숍
나이트
새 게임 또는 상대를 누르세요 (또는 - / ZL)
Made by OviC
백 차례
흑 차례
백 승리
흑 승리
보드
언어
뒤로
종료
색
테이블 모드
자동 회전
고정
보드 스타일
Switch 한 대로 마주 보고 대국
클래식 그린
나무
흑백
빨강
파랑
보라
주황
분홍
청록
금색
한밤
돌
완전 무작위로 둡니다
이제 막 보드를 발견했어요
폰 미는 걸 좋아해요
아직 규칙을 배우는 중
빨리 두고 나중에 생각해요
오프닝을 몇 개 알아요
주말 플레이어
얕은 수를 좋아해요
간단한 전술을 찾아내요
학교 동아리 단골
만만치 않은 전술가
깊이 계산해요
""")))

sys.path.insert(0, __import__("os").path.dirname(__import__("os").path.abspath(__file__)))
from lang_extra import KEYS2, EXTRA, KEYS3, EXTRA3
from lang_extra4 import KEYS4, EXTRA4
from lang_extra5 import KEYS5, EXTRA5
KEYS = KEYS + KEYS2 + KEYS3 + KEYS4 + KEYS5
LANGS = [(c, n, f, v + EXTRA[c] + EXTRA3[c] + EXTRA4[c] + EXTRA5[c]) for (c, n, f, v) in LANGS]

def cstr(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'

out = []
out.append("// GENERATED by tools/gen_lang.py - do not edit by hand. Edit the script and re-run it.")
out.append("#pragma once")
out.append("enum Str {")
for i, k in enumerate(KEYS):
    out.append(f"    S_{k}{' = 0' if i == 0 else ''},")
out.append("    S_COUNT")
out.append("};")
out.append("struct LangDef { const char* code; const char* name; int fontSrc; const char* const* s; };")
for code, name, fs, vals in LANGS:
    out.append(f"static const char* const LANG_{code}[S_COUNT] = {{")
    for v in vals:
        out.append("    " + cstr(v) + ",")
    out.append("};")
out.append("static const LangDef LANGS[] = {")
for code, name, fs, vals in LANGS:
    out.append(f'    {{"{code}", {cstr(name)}, {fs}, LANG_{code}}},')
out.append("};")
out.append(f"static const int NLANGS = {len(LANGS)};")
open(sys.argv[1], "w", encoding="utf-8").write("\n".join(out) + "\n")
print("languages:", len(LANGS), "strings each:", len(KEYS))
