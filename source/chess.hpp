#pragma once
#include <vector>
#include <algorithm>
#include <cstdint>
#include <cstdlib>

// Pieces: 1 P, 2 N, 3 B, 4 R, 5 Q, 6 K. Positive = white, negative = black.
// Square index = row*8 + col, row 0 = rank 8 (top of the screen).

struct Move { int from, to, promo; };
struct Pos  { int8_t b[64]; bool wtm; bool cas[4]; int ep; }; // cas: wK, wQ, bK, bQ

static const int KN[8][2] = {{-2,-1},{-2,1},{-1,-2},{-1,2},{1,-2},{1,2},{2,-1},{2,1}};
static const int KG[8][2] = {{-1,-1},{-1,0},{-1,1},{0,-1},{0,1},{1,-1},{1,0},{1,1}};
static const int VAL[7]   = {0, 100, 320, 330, 500, 900, 0};

static inline Pos startPos() {
    Pos p;
    for (int i = 0; i < 64; i++) p.b[i] = 0;
    const int back[8] = {4, 2, 3, 5, 6, 3, 2, 4};
    for (int c = 0; c < 8; c++) {
        p.b[c] = -back[c];
        p.b[8 + c] = -1;
        p.b[48 + c] = 1;
        p.b[56 + c] = back[c];
    }
    p.wtm = true;
    for (int i = 0; i < 4; i++) p.cas[i] = true;
    p.ep = -1;
    return p;
}

static inline bool attacked(const Pos& p, int sq, bool byWhite) {
    int r = sq / 8, c = sq % 8;
    int s = byWhite ? 1 : -1;
    int pr = r + (byWhite ? 1 : -1);
    for (int dc = -1; dc <= 1; dc += 2) {
        int pc = c + dc;
        if (pr >= 0 && pr < 8 && pc >= 0 && pc < 8 && p.b[pr * 8 + pc] == s) return true;
    }
    for (int k = 0; k < 8; k++) {
        int rr = r + KN[k][0], cc = c + KN[k][1];
        if (rr >= 0 && rr < 8 && cc >= 0 && cc < 8 && p.b[rr * 8 + cc] == s * 2) return true;
    }
    for (int k = 0; k < 8; k++) {
        int rr = r + KG[k][0], cc = c + KG[k][1];
        if (rr >= 0 && rr < 8 && cc >= 0 && cc < 8 && p.b[rr * 8 + cc] == s * 6) return true;
    }
    for (int k = 0; k < 8; k++) {
        int dr = KG[k][0], dc = KG[k][1];
        bool diag = dr && dc;
        int rr = r + dr, cc = c + dc;
        while (rr >= 0 && rr < 8 && cc >= 0 && cc < 8) {
            int v = p.b[rr * 8 + cc];
            if (v) {
                if (v * s > 0) {
                    int t = abs(v);
                    if (t == 5 || (diag && t == 3) || (!diag && t == 4)) return true;
                }
                break;
            }
            rr += dr; cc += dc;
        }
    }
    return false;
}

static inline void genPseudo(const Pos& p, std::vector<Move>& out) {
    int s = p.wtm ? 1 : -1;
    for (int sq = 0; sq < 64; sq++) {
        int v = p.b[sq];
        if (v * s <= 0) continue;
        int t = abs(v), r = sq / 8, c = sq % 8;
        if (t == 1) {
            int dir = -s, nr = r + dir;
            if (nr < 0 || nr > 7) continue;
            bool pr = (nr == 0 || nr == 7);
            auto addP = [&](int to) {
                if (pr) { out.push_back({sq, to, 5}); out.push_back({sq, to, 4}); out.push_back({sq, to, 3}); out.push_back({sq, to, 2}); }
                else out.push_back({sq, to, 0});
            };
            if (!p.b[nr * 8 + c]) {
                addP(nr * 8 + c);
                int sr = p.wtm ? 6 : 1;
                if (r == sr && !p.b[(r + 2 * dir) * 8 + c]) out.push_back({sq, (r + 2 * dir) * 8 + c, 0});
            }
            for (int dc = -1; dc <= 1; dc += 2) {
                int nc = c + dc;
                if (nc < 0 || nc > 7) continue;
                int to = nr * 8 + nc;
                if (p.b[to] * s < 0 || (to == p.ep && p.b[to] == 0)) addP(to);
            }
        } else if (t == 2 || t == 6) {
            const int (*D)[2] = (t == 2) ? KN : KG;
            for (int k = 0; k < 8; k++) {
                int rr = r + D[k][0], cc = c + D[k][1];
                if (rr < 0 || rr > 7 || cc < 0 || cc > 7) continue;
                if (p.b[rr * 8 + cc] * s <= 0) out.push_back({sq, rr * 8 + cc, 0});
            }
        } else {
            for (int k = 0; k < 8; k++) {
                int dr = KG[k][0], dc = KG[k][1];
                bool diag = dr && dc;
                if (t == 3 && !diag) continue;
                if (t == 4 && diag) continue;
                int rr = r + dr, cc = c + dc;
                while (rr >= 0 && rr < 8 && cc >= 0 && cc < 8) {
                    int tv = p.b[rr * 8 + cc];
                    if (tv * s > 0) break;
                    out.push_back({sq, rr * 8 + cc, 0});
                    if (tv) break;
                    rr += dr; cc += dc;
                }
            }
        }
    }
    // castling
    bool w = p.wtm;
    int kr = w ? 60 : 4;
    if (p.b[kr] == 6 * s && !attacked(p, kr, !w)) {
        if (p.cas[w ? 0 : 2] && !p.b[kr + 1] && !p.b[kr + 2] && p.b[kr + 3] == 4 * s &&
            !attacked(p, kr + 1, !w) && !attacked(p, kr + 2, !w))
            out.push_back({kr, kr + 2, 0});
        if (p.cas[w ? 1 : 3] && !p.b[kr - 1] && !p.b[kr - 2] && !p.b[kr - 3] && p.b[kr - 4] == 4 * s &&
            !attacked(p, kr - 1, !w) && !attacked(p, kr - 2, !w))
            out.push_back({kr, kr - 2, 0});
    }
}

static inline Pos makeMove(const Pos& p, const Move& m) {
    Pos n = p;
    int pc = n.b[m.from];
    int s = pc > 0 ? 1 : -1;
    int t = abs(pc);
    if (t == 1 && m.to == p.ep && p.b[m.to] == 0 && (m.from % 8) != (m.to % 8))
        n.b[m.to + (s > 0 ? 8 : -8)] = 0; // en passant capture
    if (t == 6 && abs(m.to - m.from) == 2) { // castling: move the rook
        if (m.to > m.from) { n.b[m.to - 1] = n.b[m.to + 1]; n.b[m.to + 1] = 0; }
        else               { n.b[m.to + 1] = n.b[m.to - 2]; n.b[m.to - 2] = 0; }
    }
    n.b[m.to] = m.promo ? s * m.promo : pc;
    n.b[m.from] = 0;
    n.ep = -1;
    if (t == 1 && abs(m.to - m.from) == 16) n.ep = (m.from + m.to) / 2;
    if (m.from == 60 || m.to == 60) { n.cas[0] = false; n.cas[1] = false; }
    if (m.from == 4  || m.to == 4)  { n.cas[2] = false; n.cas[3] = false; }
    if (m.from == 63 || m.to == 63) n.cas[0] = false;
    if (m.from == 56 || m.to == 56) n.cas[1] = false;
    if (m.from == 7  || m.to == 7)  n.cas[2] = false;
    if (m.from == 0  || m.to == 0)  n.cas[3] = false;
    n.wtm = !p.wtm;
    return n;
}

static inline bool inCheck(const Pos& p) {
    int s = p.wtm ? 1 : -1;
    for (int i = 0; i < 64; i++)
        if (p.b[i] == 6 * s) return attacked(p, i, !p.wtm);
    return false;
}

static inline void legalMoves(const Pos& p, std::vector<Move>& out) {
    std::vector<Move> ps;
    genPseudo(p, ps);
    int s = p.wtm ? 1 : -1;
    for (auto& m : ps) {
        Pos n = makeMove(p, m);
        int k = -1;
        for (int i = 0; i < 64; i++) if (n.b[i] == 6 * s) { k = i; break; }
        if (k >= 0 && !attacked(n, k, !p.wtm)) out.push_back(m);
    }
}

// ---- bot / hint ----

static inline int evalWhite(const Pos& p) {
    int sc = 0;
    for (int i = 0; i < 64; i++) {
        int v = p.b[i];
        if (!v) continue;
        int t = abs(v), s = v > 0 ? 1 : -1, r = i / 8, c = i % 8;
        int x = VAL[t];
        int cen = (7 - abs(2 * c - 7)) + (7 - abs(2 * r - 7)); // 0..14
        if (t == 2 || t == 3) x += cen * 3;
        else if (t == 5) x += cen;
        else if (t == 1) { int adv = s > 0 ? 6 - r : r - 1; x += adv * 6 + cen / 2; }
        sc += s * x;
    }
    return sc;
}

static inline int qsearch(const Pos& p, int a, int b, int ply) {
    int e = evalWhite(p);
    if (!p.wtm) e = -e;
    if (e >= b) return b;
    if (e > a) a = e;
    if (ply > 14) return a;
    std::vector<Move> ms, caps;
    legalMoves(p, ms);
    for (auto& m : ms)
        if (p.b[m.to] || m.promo == 5 || (abs(p.b[m.from]) == 1 && m.to == p.ep)) caps.push_back(m);
    auto key = [&](const Move& m) {
        int v = abs(p.b[m.to]), at = abs(p.b[m.from]);
        return VAL[v] * 10 - VAL[at] / 10 + (m.promo ? 5000 : 0);
    };
    std::sort(caps.begin(), caps.end(), [&](const Move& x, const Move& y) { return key(x) > key(y); });
    for (auto& m : caps) {
        int sc = -qsearch(makeMove(p, m), -b, -a, ply + 1);
        if (sc >= b) return b;
        if (sc > a) a = sc;
    }
    return a;
}

static inline int nega(const Pos& p, int d, int a, int b, int ply) {
    if (d == 0) return qsearch(p, a, b, ply);
    std::vector<Move> ms;
    legalMoves(p, ms);
    if (ms.empty()) return inCheck(p) ? -30000 + ply : 0;
    auto key = [&](const Move& m) {
        int v = abs(p.b[m.to]), at = abs(p.b[m.from]);
        return (v ? VAL[v] * 10 - VAL[at] / 10 + 10000 : 0) + (m.promo ? VAL[m.promo] * 5 : 0);
    };
    std::sort(ms.begin(), ms.end(), [&](const Move& x, const Move& y) { return key(x) > key(y); });
    for (auto& m : ms) {
        int sc = -nega(makeMove(p, m), d - 1, -b, -a, ply + 1);
        if (sc >= b) return b;
        if (sc > a) a = sc;
    }
    return a;
}

// small thread-safe random generator (xorshift)
static inline uint32_t& rngGlobal() { static uint32_t g = 0x9E3779B9u; return g; }
static inline void rngSeed(uint32_t v) { uint32_t& g = rngGlobal(); g ^= v * 2654435761u; if (!g) g = 1; }
// only one search thread runs at a time in the app, so a plain global state is enough (no thread_local needed)
static inline uint32_t rngNext() {
    uint32_t& g = rngGlobal();
    g ^= g << 13; g ^= g >> 17; g ^= g << 5;
    return g;
}

// depth: search depth; noise: random centipawns added per root move (weaker bots);
// rndPct: percent chance to just play a random legal move (very weak bots)
static inline Move bestMove(const Pos& p, int depth, int noise, int rndPct = 0) {
    std::vector<Move> ms;
    legalMoves(p, ms);
    if (rndPct > 0 && (int)(rngNext() % 100) < rndPct) return ms[rngNext() % ms.size()];
    Move best = ms[0];
    int bs = -1000000;
    for (auto& m : ms) {
        int sc = -nega(makeMove(p, m), depth - 1, -100000, 100000, 1);
        if (noise) sc += (int)(rngNext() % (uint32_t)(noise + 1));
        if (sc > bs) { bs = sc; best = m; }
    }
    return best;
}
