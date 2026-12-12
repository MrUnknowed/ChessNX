#pragma once
#include <string>
#include "chess.hpp"

// FEN <-> Pos. Row 0 = rank 8, so FEN ranks map straight onto rows.
static inline bool fenToPos(const char* fen, Pos& p) {
    for (int i = 0; i < 64; i++) p.b[i] = 0;
    p.wtm = true; p.ep = -1;
    for (int i = 0; i < 4; i++) p.cas[i] = false;
    int sq = 0;
    const char* c = fen;
    for (; *c && *c != ' '; c++) {
        if (*c == '/') continue;
        if (*c >= '1' && *c <= '8') { sq += *c - '0'; continue; }
        int t = 0;
        switch (*c | 32) { case 'p': t = 1; break; case 'n': t = 2; break; case 'b': t = 3; break; case 'r': t = 4; break; case 'q': t = 5; break; case 'k': t = 6; break; default: return false; }
        if (sq > 63) return false;
        p.b[sq++] = (*c >= 'a') ? -t : t;
    }
    if (sq != 64 || *c != ' ') return false;
    c++;
    p.wtm = (*c != 'b');
    while (*c && *c != ' ') c++;
    if (*c) c++;
    for (; *c && *c != ' '; c++) { if (*c == 'K') p.cas[0] = true; if (*c == 'Q') p.cas[1] = true; if (*c == 'k') p.cas[2] = true; if (*c == 'q') p.cas[3] = true; }
    if (*c) c++;
    if (*c >= 'a' && *c <= 'h' && c[1] >= '1' && c[1] <= '8') p.ep = (8 - (c[1] - '0')) * 8 + (c[0] - 'a');
    return true;
}

static inline std::string posToFen(const Pos& p) {
    std::string s;
    const char* pc = " pnbrqk";
    for (int r = 0; r < 8; r++) {
        int e = 0;
        for (int c = 0; c < 8; c++) {
            int v = p.b[r * 8 + c];
            if (!v) { e++; continue; }
            if (e) { s += (char)('0' + e); e = 0; }
            char ch = pc[abs(v)];
            s += v > 0 ? (char)(ch - 32) : ch;
        }
        if (e) s += (char)('0' + e);
        if (r < 7) s += '/';
    }
    s += p.wtm ? " w " : " b ";
    std::string cs;
    if (p.cas[0]) cs += 'K';
    if (p.cas[1]) cs += 'Q';
    if (p.cas[2]) cs += 'k';
    if (p.cas[3]) cs += 'q';
    s += cs.empty() ? "-" : cs;
    s += ' ';
    if (p.ep >= 0) { s += (char)('a' + p.ep % 8); s += (char)('0' + (8 - p.ep / 8)); } else s += '-';
    return s;
}

static inline std::string uciOf(const Move& m) {
    std::string s;
    s += (char)('a' + m.from % 8); s += (char)('0' + (8 - m.from / 8));
    s += (char)('a' + m.to % 8);   s += (char)('0' + (8 - m.to / 8));
    if (m.promo) s += (m.promo == 5 ? 'q' : m.promo == 4 ? 'r' : m.promo == 3 ? 'b' : 'n');
    return s;
}
