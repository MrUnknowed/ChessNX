# V8 lessons: (category, piece, title en/ro, fen, solution UCI, intro en/ro, done en/ro)
# piece = icon on the tile (1 P, 2 N, 3 B, 4 R, 5 Q, 6 K)
START = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq -"
E4 = "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq -"
L = [
# ---- tactics
("Tactics", 2, ("Knight fork", "Furculița calului"), "r3k3/8/8/3N4/8/8/8/4K3 w - -", "d5c7 e8d8 c7a8",
 ("A fork attacks two pieces at once. Jump the knight to a square where it checks the king AND hits the rook.", "Furculița atacă două piese deodată. Mută calul unde dă șah regelui ȘI atacă turnul."),
 ("Fork! The king has to move, then the rook falls.", "Furculiță! Regele trebuie să se mute, apoi cade turnul.")),
("Tactics", 1, ("Pawn fork", "Furculița pionului"), "4k3/8/3r1r2/8/4P3/8/8/4K3 w - -", "e4e5 d6a6 e5f6",
 ("Even a pawn can fork! Push it forward so it attacks both rooks.", "Și un pion poate face furculiță! Împinge-l să atace ambele turnuri."),
 ("One pawn, two rooks attacked - you win a rook!", "Un pion atacă două turnuri - câștigi un turn!")),
("Tactics", 3, ("The pin", "Clovirea"), "4k3/4n3/8/8/1B6/8/4R3/4K3 w - -", "b4e7",
 ("The black knight is pinned to its king, so it can't move or recapture. Capture it with the piece that is protected.", "Calul negru e clouat de rege: nu se poate mișca și nici recaptura. Ia-l cu piesa care e apărată."),
 ("Bxe7 wins a piece - the pinned knight cannot take back.", "Nxe7 câștigă o piesă - calul clouat nu poate lua înapoi.")),
("Tactics", 4, ("The skewer", "Frigarea"), "3r4/8/8/3k4/8/8/8/R3K3 w - -", "a1d1 d5e5 d1d8",
 ("A skewer is a pin in reverse: check the king so it must step aside, then capture the piece behind it.", "Frigarea e o clovire inversă: dă șah regelui ca să se mute, apoi capturează piesa din spatele lui."),
 ("Rd1+ forced the king away and the rook on d8 was free!", "Td1+ a mutat regele și turnul de pe d8 a rămas liber!")),
("Tactics", 3, ("Discovered attack", "Atac descoperit"), "4k2q/8/8/4B3/8/8/8/4R1K1 w - -", "e5h8",
 ("Move one piece and unleash the one behind it. Capture with the bishop - the rook gives check at the same time!", "Mută o piesă și eliberezi atacul celei din spate. Ia cu nebunul - turnul dă șah în același timp!"),
 ("Bxh8+ with a discovered check: the queen is gone and Black can't save it.", "Nxh8+ cu șah descoperit: dama a dispărut și negrul nu o poate salva.")),
("Tactics", 4, ("Back-rank sacrifice", "Sacrificiu pe prima linie"), "3r2k1/5ppp/8/8/8/8/4R3/4R1K1 w - -", "e2e8 d8e8 e1e8",
 ("Black's king is boxed in by its own pawns. Sacrifice a rook on the back rank, then deliver mate with the other one.", "Regele negru e blocat de propriii pioni. Sacrifică un turn pe ultima linie, apoi dă mat cu celălalt."),
 ("Re8+! Rxe8 Rxe8# - back-rank mate.", "Te8+! Txe8 Txe8# - mat pe ultima linie.")),
("Tactics", 5, ("Queen double attack", "Dublu atac cu dama"), "n3k3/8/8/8/8/8/8/3QK3 w - -", "d1a4 e8e7 a4a8",
 ("Queens fork too. Find a check that also attacks the knight.", "Și dama face furculiță. Caută un șah care atacă și calul."),
 ("Qa4+ checks the king and hits the knight - you win it.", "Da4+ dă șah regelui și atacă calul - îl câștigi.")),
# ---- checkmates
("Checkmates", 5, ("Smothered mate", "Mat înecat"), "5r1k/6pp/8/3Q2N1/2B5/8/8/6K1 w - -", "d5g8 f8g8 g5f7",
 ("The king is smothered by its own pieces. Sacrifice the queen on g8, then the knight finishes it.", "Regele e sufocat de propriile piese. Sacrifică dama pe g8, apoi calul dă mat."),
 ("Qg8+! Rxg8 Nf7# - the famous smothered mate.", "Dg8+! Txg8 Cf7# - celebrul mat înecat.")),
("Checkmates", 4, ("Ladder mate", "Matul scării"), "6k1/8/8/8/8/8/R7/1R4K1 w - -", "a2a7 g8h8 b1b8",
 ("Two rooks can chase the king to the edge like climbing a ladder. First cut off the 7th rank.", "Două turnuri împing regele spre margine ca pe o scară. Mai întâi taie linia a 7-a."),
 ("Ra7 then Rb8# - two rooks mate on the edge.", "Ta7 apoi Tb8# - mat cu două turnuri.")),
("Checkmates", 5, ("Queen and king", "Dama și regele"), "7k/8/5K2/8/8/8/8/6Q1 w - -", "g1g7",
 ("The queen is strongest when protected by her king. Find the mate in one.", "Dama e cea mai puternică apărată de rege. Găsește matul într-o mutare."),
 ("Qg7# - the king protects the queen, so the king can't capture her.", "Dg7# - regele apără dama, deci regele negru n-o poate lua.")),
("Checkmates", 2, ("Arabian mate", "Matul arab"), "7k/8/5N2/8/8/8/8/K6R w - -", "h1h7",
 ("A rook and a knight team up in the corner. The knight guards the rook AND the escape square.", "Un turn și un cal colaborează în colț. Calul apără turnul ȘI pătratul de fugă."),
 ("Rh7# - the Arabian mate.", "Th7# - matul arab.")),
("Checkmates", 4, ("Rook and king mate", "Mat cu turn și rege"), "7k/8/6K1/8/8/8/8/R7 w - -", "a1a8",
 ("Use your king too! It covers the squares the rook can't. Find the mate in one.", "Folosește și regele! El acoperă pătratele pe care turnul nu le poate. Găsește matul."),
 ("Ra8# - the king covers g7 and h7, the rook does the rest.", "Ta8# - regele acoperă g7 și h7, turnul face restul.")),
# ---- openings
("Openings", 3, ("Italian Game", "Jocul italian"), START, "e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d4",
 ("Italian Game: control the centre with e4, develop Nf3 and Bc4 aiming at f7, then strike with c3 and d4. Play along!", "Jocul italian: controlează centrul cu e4, dezvoltă Cf3 și Nc4 spre f7, apoi lovește cu c3 și d4. Joacă pe rând!"),
 ("Nice! You know the main ideas of the Italian Game.", "Bravo! Cunoști ideile principale ale jocului italian.")),
("Openings", 3, ("Ruy Lopez", "Ruy Lopez"), START, "e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1",
 ("Ruy Lopez: Bb5 pressures the knight that defends e5. Develop quickly and castle to protect your king.", "Ruy Lopez: Nb5 apasă calul care apără e5. Dezvoltă repede și fă rocadă."),
 ("Castled and ready - that is the Ruy Lopez.", "Rocadă făcută - asta e Ruy Lopez.")),
("Openings", 1, ("Queen's Gambit", "Gambitul damei"), START, "d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5",
 ("Queen's Gambit: offer the c-pawn to fight for the centre. Develop with Nc3 and pin the knight with Bg5.", "Gambitul damei: oferi pionul c ca să lupți pentru centru. Dezvoltă Cc3 și cloveste calul cu Ng5."),
 ("Solid and classical - well played!", "Solid și clasic - bine jucat!")),
("Openings", 3, ("London System", "Sistemul Londra"), START, "d2d4 d7d5 c1f4 g8f6 e2e3 e7e6 g1f3 c7c5 c2c3",
 ("London System: the same setup against almost everything: d4, Bf4, e3, Nf3 and c3.", "Sistemul Londra: aceeași construcție aproape împotriva oricui: d4, Nf4, e3, Cf3 și c3."),
 ("Easy to learn and very solid. You built the London!", "Ușor de învățat și foarte solid. Ai construit Londra!")),
("Openings", 1, ("Sicilian Defence", "Apărarea siciliană"), E4, "c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6",
 ("You are Black! Answer 1.e4 with c5 and fight for the centre from the side. This is the Najdorf: ...a6.", "Joci cu negrele! Răspunde la 1.e4 cu c5 și luptă pentru centru din lateral. Aceasta e Najdorf: ...a6."),
 ("The Najdorf Sicilian - Black's sharpest weapon.", "Siciliana Najdorf - cea mai ascuțită armă a negrului.")),
("Openings", 1, ("French Defence", "Apărarea franceză"), E4, "e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8e7 e4e5 f6d7",
 ("You are Black! ...e6 and ...d5 build a solid pawn chain. When White pushes e5, step the knight back to d7.", "Joci cu negrele! ...e6 și ...d5 formează un lanț solid de pioni. Când albul joacă e5, retrage calul pe d7."),
 ("Solid as a rock - the French Defence.", "Solid ca piatra - Apărarea franceză.")),
("Openings", 1, ("Caro-Kann Defence", "Apărarea Caro-Kann"), E4, "c7c6 d2d4 d7d5 b1c3 d5e4 c3e4 c8f5 e4g3 f5g6",
 ("You are Black! ...c6 supports ...d5. After the exchange, develop the bishop outside the pawn chain with ...Bf5.", "Joci cu negrele! ...c6 sprijină ...d5. După schimb, dezvoltă nebunul în afara lanțului cu ...Nf5."),
 ("Safe and sound - the Caro-Kann.", "Sigur și solid - Caro-Kann.")),
("Openings", 5, ("Scholar's Mate", "Matul scolarului"), START, "e2e4 e7e5 d1h5 b8c6 f1c4 g8f6 h5f7",
 ("Queen and bishop both aim at f7, the weakest square. Beginners fall for this - Black just played a blunder. Finish it!", "Dama și nebunul țintesc f7, cel mai slab punct. Începătorii cad în capcană - negrul a greșit. Termină!"),
 ("Qxf7# - Scholar's Mate! Be careful when YOU are defending.", "Dxf7# - Matul scolarului! Fii atent când TU aperi.")),
# ---- endgames
("Endgames", 5, ("Avoid stalemate", "Evită pat-ul"), "7k/5K2/8/8/8/8/8/6Q1 w - -", "g1g7",
 ("Careful! Many queen moves here leave Black with no legal move and no check - that's a stalemate (a draw). Find the checkmate.", "Atenție! Multe mutări de damă lasă negrul fără mutări legale și fără șah - asta e pat (remiză). Găsește matul."),
 ("Qg7# - mate, not stalemate!", "Dg7# - mat, nu pat!")),
]
if __name__ == "__main__":
    import chess
    bad = 0
    def mat(b, side):
        v = {1:1,2:3,3:3,4:5,5:9,6:0}
        return sum(v[p.piece_type]*(1 if p.color==side else -1) for p in b.piece_map().values())
    def search(b, d, side):
        if b.is_checkmate(): return -9999
        if b.is_stalemate() or d == 0: return mat(b, b.turn)
        best = -99999
        for m in b.legal_moves:
            b.push(m); s = -search(b, d-1, not b.turn); b.pop(); best = max(best, s)
        return best
    for i,(cat,pc,ti,fen,sol,intro,done) in enumerate(L):
        b = chess.Board(fen); user = b.turn; mvs = sol.split(); ok = True
        for k,u in enumerate(mvs):
            m = chess.Move.from_uci(u)
            if m not in b.legal_moves: print("ILLEGAL", i, ti[0], u); ok = False; break
            b.push(m)
        if not ok: bad += 1; continue
        base = chess.Board(fen)
        if cat in ("Checkmates",) or "Scholar" in ti[0] or "stalemate" in ti[0]:
            if not b.is_checkmate(): print("NOT MATE", i, ti[0]); bad += 1
        elif cat == "Tactics":
            gain = mat(b, user) - mat(base, user)
            # compare first move with best alternative at depth 3
            first = chess.Move.from_uci(mvs[0]); scores = {}
            for m in base.legal_moves:
                base.push(m); scores[m.uci()] = -search(base, 2, not base.turn); base.pop()
            top = max(scores.values())
            print("tactic", i, ti[0], "gain", gain, "first-move score", scores[mvs[0]], "best", top)
            if scores[mvs[0]] < top: bad += 1; print("  !! not best", [k for k,v in scores.items() if v==top][:4])
        else:
            pass
        # checkmate lessons: first move must be unique mate-ish? skip
    print("lessons", len(L), "bad", bad)
