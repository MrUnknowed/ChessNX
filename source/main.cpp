// Chess NX - chess.com-style chess for homebrew Switch (.nro), V1
// libnx + SDL2 + SDL2_ttf. Also builds on PC (for testing) without __SWITCH__.

#include <SDL.h>
#include <SDL_ttf.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <map>
#include <string>
#include <vector>
#include "chess.hpp"
#ifdef __SWITCH__
#include <switch.h>
#endif

static const int W = 1280, H = 720;
static const int SQ = 80, BX = 64, BY = 40;
static const int PX = 736, PW = 504;

static SDL_Renderer* R = nullptr;
static TTF_Font *fBig = nullptr, *fMid = nullptr, *fSml = nullptr, *fTiny = nullptr, *fBtn = nullptr;

static const SDL_Color C_BG    = {38, 36, 33, 255};
static const SDL_Color C_PANEL = {49, 46, 43, 255};
static const SDL_Color C_TEXT  = {240, 240, 238, 255};
static const SDL_Color C_DIM   = {160, 158, 154, 255};
static const SDL_Color C_LIGHT = {238, 238, 210, 255};
static const SDL_Color C_DARK  = {118, 150, 86, 255};
static const SDL_Color C_BTN   = {83, 80, 77, 255};
static const SDL_Color C_GREEN = {129, 182, 76, 255};

// ------------------------------------------------------------------ drawing helpers

static void setC(SDL_Color c, int a = -1) { SDL_SetRenderDrawColor(R, c.r, c.g, c.b, a < 0 ? c.a : a); }

static void fillRect(int x, int y, int w, int h, SDL_Color c, int a = -1) {
    setC(c, a);
    SDL_Rect r = {x, y, w, h};
    SDL_RenderFillRect(R, &r);
}

static void addTri(std::vector<SDL_Vertex>& v, SDL_FPoint a, SDL_FPoint b, SDL_FPoint c, SDL_Color col) {
    SDL_Vertex t[3];
    t[0].position = a; t[1].position = b; t[2].position = c;
    for (int i = 0; i < 3; i++) { t[i].color = col; t[i].tex_coord = {0, 0}; v.push_back(t[i]); }
}

static void flushTris(std::vector<SDL_Vertex>& v) {
    if (!v.empty()) SDL_RenderGeometry(R, nullptr, v.data(), (int)v.size(), nullptr, 0);
    v.clear();
}

static void fillCircle(float cx, float cy, float r, SDL_Color col, int a = -1) {
    if (a >= 0) col.a = (Uint8)a;
    const int N = 40;
    std::vector<SDL_Vertex> v;
    v.reserve(N * 3);
    for (int i = 0; i < N; i++) {
        float a0 = 6.2831853f * i / N, a1 = 6.2831853f * (i + 1) / N;
        addTri(v, {cx, cy}, {cx + r * cosf(a0), cy + r * sinf(a0)}, {cx + r * cosf(a1), cy + r * sinf(a1)}, col);
    }
    flushTris(v);
}

static void ringCircle(float cx, float cy, float r, float th, SDL_Color col, int a = -1) {
    if (a >= 0) col.a = (Uint8)a;
    const int N = 48;
    std::vector<SDL_Vertex> v;
    for (int i = 0; i < N; i++) {
        float a0 = 6.2831853f * i / N, a1 = 6.2831853f * (i + 1) / N;
        SDL_FPoint o0 = {cx + r * cosf(a0), cy + r * sinf(a0)}, o1 = {cx + r * cosf(a1), cy + r * sinf(a1)};
        SDL_FPoint i0 = {cx + (r - th) * cosf(a0), cy + (r - th) * sinf(a0)};
        SDL_FPoint i1 = {cx + (r - th) * cosf(a1), cy + (r - th) * sinf(a1)};
        addTri(v, o0, o1, i0, col);
        addTri(v, o1, i1, i0, col);
    }
    flushTris(v);
}

static void roundRect(int x, int y, int w, int h, int r, SDL_Color c) {
    fillRect(x + r, y, w - 2 * r, h, c);
    fillRect(x, y + r, r, h - 2 * r, c);
    fillRect(x + w - r, y + r, r, h - 2 * r, c);
    fillCircle(x + r, y + r, r, c);
    fillCircle(x + w - r, y + r, r, c);
    fillCircle(x + r, y + h - r, r, c);
    fillCircle(x + w - r, y + h - r, r, c);
}

static void drawArrow(float x0, float y0, float x1, float y1, SDL_Color col) {
    float dx = x1 - x0, dy = y1 - y0, len = sqrtf(dx * dx + dy * dy);
    if (len < 1) return;
    dx /= len; dy /= len;
    float nx = -dy, ny = dx;
    const float sw = 8, hl = 34, hw = 24;
    float bx = x1 - dx * hl, by = y1 - dy * hl;
    std::vector<SDL_Vertex> v;
    SDL_FPoint a = {x0 + nx * sw, y0 + ny * sw}, b = {x0 - nx * sw, y0 - ny * sw};
    SDL_FPoint c = {bx - nx * sw, by - ny * sw}, d = {bx + nx * sw, by + ny * sw};
    addTri(v, a, b, c, col);
    addTri(v, a, c, d, col);
    addTri(v, {bx + nx * hw, by + ny * hw}, {bx - nx * hw, by - ny * hw}, {x1, y1}, col);
    flushTris(v);
}

// ------------------------------------------------------------------ text

struct TexEntry { SDL_Texture* t; int w, h; };
static std::map<std::string, TexEntry> tcache;

static int drawText(TTF_Font* f, const std::string& s, int x, int y, SDL_Color c, int align = 0) {
    if (!f || s.empty()) return 0;
    char key[64];
    snprintf(key, sizeof key, "%p|%02x%02x%02x|", (void*)f, c.r, c.g, c.b);
    std::string k = std::string(key) + s;
    auto it = tcache.find(k);
    if (it == tcache.end()) {
        if (tcache.size() > 300) {
            for (auto& e : tcache) SDL_DestroyTexture(e.second.t);
            tcache.clear();
        }
        SDL_Surface* sf = TTF_RenderUTF8_Blended(f, s.c_str(), c);
        if (!sf) return 0;
        TexEntry e;
        e.t = SDL_CreateTextureFromSurface(R, sf);
        e.w = sf->w; e.h = sf->h;
        SDL_FreeSurface(sf);
        it = tcache.insert({k, e}).first;
    }
    TexEntry& e = it->second;
    SDL_Rect d = {x, y, e.w, e.h};
    if (align == 1) d.x = x - e.w / 2;
    else if (align == 2) d.x = x - e.w;
    SDL_RenderCopy(R, e.t, nullptr, &d);
    return e.w;
}

static int textH(TTF_Font* f) { return f ? TTF_FontHeight(f) : 0; }

// ------------------------------------------------------------------ piece art (drawn with polygons, no assets needed)

struct Shape { std::vector<SDL_FPoint> poly; float cx = 0, cy = 0, r = 0; bool circle = false; };

static Shape sPoly(std::initializer_list<SDL_FPoint> p) { Shape s; s.poly = p; return s; }
static Shape sRect(float x, float y, float w, float h) { return sPoly({{x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}}); }
static Shape sCirc(float x, float y, float r) { Shape s; s.circle = true; s.cx = x; s.cy = y; s.r = r; return s; }

static std::vector<Shape> pieceShapes(int t) {
    std::vector<Shape> s;
    switch (t) {
    case 1: // pawn
        s.push_back(sCirc(.5f, .30f, .115f));
        s.push_back(sPoly({{.44f, .38f}, {.56f, .38f}, {.66f, .70f}, {.34f, .70f}}));
        s.push_back(sRect(.27f, .70f, .46f, .09f));
        break;
    case 2: // knight
        s.push_back(sPoly({{.28f, .70f}, {.34f, .56f}, {.46f, .46f}, {.32f, .50f}, {.22f, .48f}, {.24f, .40f},
                           {.34f, .28f}, {.42f, .15f}, {.50f, .25f}, {.62f, .29f}, {.72f, .48f}, {.74f, .70f}}));
        s.push_back(sRect(.26f, .70f, .48f, .09f));
        break;
    case 3: // bishop
        s.push_back(sCirc(.5f, .16f, .05f));
        s.push_back(sPoly({{.50f, .21f}, {.61f, .34f}, {.62f, .46f}, {.56f, .56f}, {.61f, .70f},
                           {.39f, .70f}, {.44f, .56f}, {.38f, .46f}, {.39f, .34f}}));
        s.push_back(sRect(.27f, .70f, .46f, .09f));
        break;
    case 4: // rook
        s.push_back(sRect(.30f, .17f, .10f, .15f));
        s.push_back(sRect(.45f, .17f, .10f, .15f));
        s.push_back(sRect(.60f, .17f, .10f, .15f));
        s.push_back(sRect(.30f, .28f, .40f, .06f));
        s.push_back(sPoly({{.36f, .33f}, {.64f, .33f}, {.68f, .70f}, {.32f, .70f}}));
        s.push_back(sRect(.26f, .70f, .48f, .09f));
        break;
    case 5: // queen
        s.push_back(sPoly({{.22f, .30f}, {.29f, .54f}, {.36f, .26f}, {.43f, .52f}, {.50f, .22f}, {.57f, .52f},
                           {.64f, .26f}, {.71f, .54f}, {.78f, .30f}, {.72f, .70f}, {.28f, .70f}}));
        s.push_back(sCirc(.22f, .28f, .04f)); s.push_back(sCirc(.36f, .23f, .04f));
        s.push_back(sCirc(.50f, .19f, .04f)); s.push_back(sCirc(.64f, .23f, .04f));
        s.push_back(sCirc(.78f, .28f, .04f));
        s.push_back(sRect(.26f, .70f, .48f, .09f));
        break;
    case 6: // king
        s.push_back(sRect(.465f, .10f, .07f, .26f));
        s.push_back(sRect(.40f, .17f, .20f, .07f));
        s.push_back(sPoly({{.37f, .36f}, {.63f, .36f}, {.71f, .70f}, {.29f, .70f}}));
        s.push_back(sRect(.26f, .70f, .48f, .09f));
        break;
    }
    return s;
}

static float crs(SDL_FPoint a, SDL_FPoint b, SDL_FPoint c) { return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x); }

static void triangulate(const std::vector<SDL_FPoint>& p, std::vector<int>& out) {
    int n = (int)p.size();
    std::vector<int> idx(n);
    for (int i = 0; i < n; i++) idx[i] = i;
    float area = 0;
    for (int i = 0; i < n; i++) { int j = (i + 1) % n; area += p[i].x * p[j].y - p[j].x * p[i].y; }
    float sg = area > 0 ? 1.f : -1.f;
    int guard = 0;
    while (idx.size() > 3 && guard++ < 500) {
        bool clipped = false;
        int m = (int)idx.size();
        for (int i = 0; i < m && !clipped; i++) {
            int a = idx[(i + m - 1) % m], b = idx[i], c = idx[(i + 1) % m];
            if (crs(p[a], p[b], p[c]) * sg <= 0) continue;
            bool ear = true;
            for (int k : idx) {
                if (k == a || k == b || k == c) continue;
                if (crs(p[a], p[b], p[k]) * sg >= 0 && crs(p[b], p[c], p[k]) * sg >= 0 && crs(p[c], p[a], p[k]) * sg >= 0) { ear = false; break; }
            }
            if (!ear) continue;
            out.push_back(a); out.push_back(b); out.push_back(c);
            idx.erase(idx.begin() + i);
            clipped = true;
        }
        if (!clipped) break;
    }
    if (idx.size() == 3) { out.push_back(idx[0]); out.push_back(idx[1]); out.push_back(idx[2]); }
}

static void drawShapes(const std::vector<Shape>& shapes, float T, float ox, float oy, SDL_Color col) {
    for (auto& s : shapes) {
        if (s.circle) { fillCircle(s.cx * T + ox, s.cy * T + oy, s.r * T, col); continue; }
        std::vector<SDL_FPoint> p;
        for (auto& q : s.poly) p.push_back({q.x * T + ox, q.y * T + oy});
        std::vector<int> tr;
        triangulate(p, tr);
        std::vector<SDL_Vertex> v;
        for (size_t i = 0; i + 2 < tr.size(); i += 3) addTri(v, p[tr[i]], p[tr[i + 1]], p[tr[i + 2]], col);
        flushTris(v);
    }
}

static SDL_Texture* pieceTex[2][7]; // [0]=white [1]=black

static void buildPieces() {
    const int T = 160;
    SDL_Color fillC[2] = {{250, 250, 250, 255}, {72, 72, 72, 255}};
    SDL_Color lineC[2] = {{40, 40, 40, 255}, {12, 12, 12, 255}};
    for (int c = 0; c < 2; c++)
        for (int t = 1; t <= 6; t++) {
            SDL_Texture* tex = SDL_CreateTexture(R, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, T, T);
            SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
            SDL_SetRenderTarget(R, tex);
            SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_NONE);
            SDL_SetRenderDrawColor(R, 0, 0, 0, 0);
            SDL_RenderClear(R);
            SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND);
            auto sh = pieceShapes(t);
            for (int k = 0; k < 8; k++) {
                float a = 6.2831853f * k / 8;
                drawShapes(sh, (float)T, 3.2f * cosf(a), 3.2f * sinf(a), lineC[c]);
            }
            drawShapes(sh, (float)T, 0, 0, fillC[c]);
            if (t == 2) fillCircle(.40f * T, .335f * T, .022f * T, lineC[c]); // knight eye
            if (t == 3) { // bishop slit
                std::vector<SDL_Vertex> v;
                addTri(v, {.50f * T, .30f * T}, {.56f * T, .38f * T}, {.52f * T, .40f * T}, lineC[c]);
                addTri(v, {.50f * T, .30f * T}, {.52f * T, .40f * T}, {.46f * T, .33f * T}, lineC[c]);
                flushTris(v);
            }
            SDL_SetRenderTarget(R, nullptr);
            pieceTex[c][t] = tex;
        }
}

// ------------------------------------------------------------------ game state

struct Bot { const char* name; const char* tag; int elo; int depth; int noise; SDL_Color col; };
static const Bot BOTS[] = {
    {"Nelson", "Just learned how the pieces move", 400, 1, 380, {236, 156, 86, 255}},
    {"Emma",   "Casual player, falls for traps",   800, 2, 150, {120, 190, 120, 255}},
    {"Max",    "Plays for the school club",       1200, 3, 45,  {96, 160, 220, 255}},
    {"Ivan",   "Tough tactician",                 1600, 4, 0,   {200, 90, 90, 255}},
};
static const int NBOTS = 4;
static int botIdx = 1;

struct Game {
    std::vector<Pos> hist;
    std::vector<Move> mv;
    std::vector<std::string> san;
    std::vector<int> hm;
    bool humanWhite = true;
    int result = 0; // 0 ongoing, 1 white wins, 2 black wins, 3 draw
    std::string reason;
    int gen = 0;
};
static Game G;

static int selSq = -1;
static std::vector<Move> selMoves;
static bool hintValid = false;
static Move hintMv = {0, 0, 0};
static std::string hintSan;
static int cursorSq = 52;
static bool showCursor = false;
static bool flipped = false;
static bool running = true;

static const Pos& cur() { return G.hist.back(); }

static std::string sqName(int sq) {
    std::string s;
    s += (char)('a' + sq % 8);
    s += (char)('0' + (8 - sq / 8));
    return s;
}

static std::string toSan(const Pos& p, const Move& m) {
    int pc = abs(p.b[m.from]);
    std::string s;
    bool cap = p.b[m.to] != 0 || (pc == 1 && (m.from % 8) != (m.to % 8));
    if (pc == 6 && abs(m.to - m.from) == 2) {
        s = (m.to > m.from) ? "O-O" : "O-O-O";
    } else {
        if (pc == 1) {
            if (cap) { s += (char)('a' + m.from % 8); s += 'x'; }
        } else {
            s += "PNBRQK"[pc - 1];
            std::vector<Move> all;
            legalMoves(p, all);
            bool amb = false, sameFile = false, sameRank = false;
            for (auto& o : all) {
                if (o.to == m.to && o.from != m.from && abs(p.b[o.from]) == pc) {
                    amb = true;
                    if (o.from % 8 == m.from % 8) sameFile = true;
                    if (o.from / 8 == m.from / 8) sameRank = true;
                }
            }
            if (amb) {
                if (!sameFile) s += (char)('a' + m.from % 8);
                else if (!sameRank) s += (char)('0' + (8 - m.from / 8));
                else s += sqName(m.from);
            }
            if (cap) s += 'x';
        }
        s += sqName(m.to);
        if (m.promo) s += "=Q";
    }
    Pos n = makeMove(p, m);
    if (inCheck(n)) {
        std::vector<Move> r;
        legalMoves(n, r);
        s += r.empty() ? '#' : '+';
    }
    return s;
}

static bool insufficient(const Pos& p) {
    int minors = 0;
    for (int i = 0; i < 64; i++) {
        int t = abs(p.b[i]);
        if (t == 1 || t == 4 || t == 5) return false;
        if (t == 2 || t == 3) minors++;
    }
    return minors <= 1;
}

static bool sameRep(const Pos& a, const Pos& b) {
    return a.wtm == b.wtm && memcmp(a.b, b.b, 64) == 0 && memcmp(a.cas, b.cas, 4) == 0;
}

static void updateResult() {
    const Pos& p = cur();
    G.result = 0; G.reason.clear();
    std::vector<Move> ms;
    legalMoves(p, ms);
    if (ms.empty()) {
        if (inCheck(p)) { G.result = p.wtm ? 2 : 1; G.reason = "Checkmate"; }
        else { G.result = 3; G.reason = "Stalemate"; }
        return;
    }
    if (insufficient(p)) { G.result = 3; G.reason = "Insufficient material"; return; }
    if (G.hm.back() >= 100) { G.result = 3; G.reason = "50-move rule"; return; }
    int cnt = 0;
    for (auto& h : G.hist) if (sameRep(h, p)) cnt++;
    if (cnt >= 3) { G.result = 3; G.reason = "Threefold repetition"; }
}

static void clearSel() { selSq = -1; selMoves.clear(); }

static void newGame() {
    G.hist.clear(); G.mv.clear(); G.san.clear(); G.hm.clear();
    G.hist.push_back(startPos());
    G.hm.push_back(0);
    G.gen++;
    flipped = !G.humanWhite;
    clearSel();
    hintValid = false;
    cursorSq = G.humanWhite ? 52 : 12;
    updateResult();
}

static void playMove(const Move& m) {
    const Pos& p = cur();
    bool reset = abs(p.b[m.from]) == 1 || p.b[m.to] != 0;
    std::string s = toSan(p, m);
    Pos n = makeMove(p, m);
    G.san.push_back(s);
    G.mv.push_back(m);
    G.hm.push_back(reset ? 0 : G.hm.back() + 1);
    G.hist.push_back(n);
    G.gen++;
    clearSel();
    hintValid = false;
    updateResult();
}

static bool humanTurn() { return G.result == 0 && cur().wtm == G.humanWhite; }
static bool botTurn() { return G.result == 0 && cur().wtm != G.humanWhite; }

static void undo() {
    int n = (int)G.hist.size();
    int target = -1;
    for (int i = n - 2; i >= 0; i--)
        if (G.hist[i].wtm == G.humanWhite) { target = i; break; }
    if (target < 0) return;
    G.hist.resize(target + 1);
    G.hm.resize(target + 1);
    G.mv.resize(target);
    G.san.resize(target);
    G.gen++;
    clearSel();
    hintValid = false;
    updateResult();
}

// ------------------------------------------------------------------ background thinking (bot + hint)

struct Job {
    bool active = false;
    int kind = 0; // 0 = bot move, 1 = hint
    int gen = 0;
    Pos pos;
    int depth = 1, noise = 0;
    Move res = {0, 0, 0};
    SDL_atomic_t done;
    SDL_Thread* th = nullptr;
    Uint32 start = 0;
};
static Job J;

static int jobMain(void* p) {
    Job* j = (Job*)p;
    j->res = bestMove(j->pos, j->depth, j->noise);
    SDL_AtomicSet(&j->done, 1);
    return 0;
}

static void startJob(int kind, int depth, int noise) {
    J.active = true; J.kind = kind; J.gen = G.gen; J.pos = cur();
    J.depth = depth; J.noise = noise;
    SDL_AtomicSet(&J.done, 0);
    J.start = SDL_GetTicks();
    J.th = SDL_CreateThreadWithStackSize(jobMain, "think", 1 << 20, &J);
    if (!J.th) jobMain(&J); // fallback: think on the main thread
}

static void updateJobs() {
    if (J.active && SDL_AtomicGet(&J.done)) {
        Uint32 minMs = (J.kind == 0) ? 450 : 0;
        if (SDL_GetTicks() - J.start >= minMs) {
            if (J.th) SDL_WaitThread(J.th, nullptr);
            J.th = nullptr;
            J.active = false;
            if (J.gen == G.gen && G.result == 0) {
                if (J.kind == 0) playMove(J.res);
                else { hintMv = J.res; hintValid = true; hintSan = toSan(cur(), hintMv); }
            }
        }
    }
    if (!J.active && botTurn()) startJob(0, BOTS[botIdx].depth, BOTS[botIdx].noise);
}

static void requestHint() {
    if (!humanTurn() || J.active) return;
    clearSel();
    startJob(1, 4, 0);
}

// ------------------------------------------------------------------ input actions

enum Btn { B_NEW, B_HINT, B_UNDO, B_SIDE, B_PREV, B_NEXT, B_COUNT };
static SDL_Rect btnRect[B_COUNT];

static void layoutButtons() {
    int bw = 118, gap = 12, y = 214, h = 54;
    for (int i = 0; i < 4; i++) btnRect[i] = {PX + i * (bw + gap), y, bw, h};
    btnRect[B_PREV] = {PX + PW - 100, 120, 44, 56};
    btnRect[B_NEXT] = {PX + PW - 50, 120, 44, 56};
}

static void pressButton(int b) {
    switch (b) {
    case B_NEW: newGame(); break;
    case B_HINT: requestHint(); break;
    case B_UNDO: undo(); break;
    case B_SIDE: G.humanWhite = !G.humanWhite; newGame(); break;
    case B_PREV: botIdx = (botIdx + NBOTS - 1) % NBOTS; break;
    case B_NEXT: botIdx = (botIdx + 1) % NBOTS; break;
    }
}

static void boardSelect(int sq) {
    if (!humanTurn()) return;
    int s = G.humanWhite ? 1 : -1;
    if (selSq >= 0) {
        for (auto& m : selMoves)
            if (m.to == sq) { playMove(m); return; }
    }
    if (sq >= 0 && cur().b[sq] * s > 0) {
        if (sq == selSq) { clearSel(); return; }
        selSq = sq;
        selMoves.clear();
        std::vector<Move> all;
        legalMoves(cur(), all);
        for (auto& m : all) if (m.from == sq) selMoves.push_back(m);
        if (selMoves.empty()) selSq = -1;
    } else {
        clearSel();
    }
}

static SDL_Rect sqRect(int sq) {
    int r = sq / 8, c = sq % 8;
    if (flipped) { r = 7 - r; c = 7 - c; }
    return {BX + c * SQ, BY + r * SQ, SQ, SQ};
}

static int sqAt(int x, int y) {
    if (x < BX || y < BY || x >= BX + 8 * SQ || y >= BY + 8 * SQ) return -1;
    int c = (x - BX) / SQ, r = (y - BY) / SQ;
    if (flipped) { r = 7 - r; c = 7 - c; }
    return r * 8 + c;
}

static void onTap(int x, int y) {
    showCursor = false;
    for (int i = 0; i < B_COUNT; i++) {
        const SDL_Rect& r = btnRect[i];
        if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h) { pressButton(i); return; }
    }
    int sq = sqAt(x, y);
    if (sq >= 0) boardSelect(sq);
}

enum Act { A_UP, A_DOWN, A_LEFT, A_RIGHT, A_A, A_B, A_X, A_Y, A_L, A_R, A_PLUS, A_MINUS };

static void doAct(int a) {
    if (a <= A_RIGHT) {
        showCursor = true;
        int r = cursorSq / 8, c = cursorSq % 8;
        if (flipped) { r = 7 - r; c = 7 - c; }
        if (a == A_UP) r = std::max(0, r - 1);
        if (a == A_DOWN) r = std::min(7, r + 1);
        if (a == A_LEFT) c = std::max(0, c - 1);
        if (a == A_RIGHT) c = std::min(7, c + 1);
        if (flipped) { r = 7 - r; c = 7 - c; }
        cursorSq = r * 8 + c;
        return;
    }
    switch (a) {
    case A_A: showCursor = true; boardSelect(cursorSq); break;
    case A_B: clearSel(); hintValid = false; break;
    case A_X: undo(); break;
    case A_Y: requestHint(); break;
    case A_L: pressButton(B_PREV); break;
    case A_R: pressButton(B_NEXT); break;
    case A_MINUS: newGame(); break;
    case A_PLUS: running = false; break;
    }
}

// ------------------------------------------------------------------ rendering

static void drawBoard() {
    const Pos& p = cur();
    int kingSq = -1;
    if (inCheck(p)) {
        int s = p.wtm ? 1 : -1;
        for (int i = 0; i < 64; i++) if (p.b[i] == 6 * s) kingSq = i;
    }
    for (int sq = 0; sq < 64; sq++) {
        SDL_Rect r = sqRect(sq);
        bool light = ((sq / 8) + (sq % 8)) % 2 == 0;
        fillRect(r.x, r.y, r.w, r.h, light ? C_LIGHT : C_DARK);
        if (!G.mv.empty() && (sq == G.mv.back().from || sq == G.mv.back().to)) fillRect(r.x, r.y, r.w, r.h, {255, 235, 60, 255}, 105);
        if (sq == selSq) fillRect(r.x, r.y, r.w, r.h, {255, 235, 60, 255}, 140);
        if (sq == kingSq) fillCircle(r.x + SQ / 2.f, r.y + SQ / 2.f, SQ * 0.48f, {230, 40, 40, 255}, 170);
    }
    // coordinates
    SDL_Color lc = C_DARK, dc = C_LIGHT;
    for (int i = 0; i < 8; i++) {
        int sqL = flipped ? (7 - i) * 8 + 7 : i * 8;             // left column visual
        SDL_Rect rl = sqRect(sqL);
        bool light = ((sqL / 8) + (sqL % 8)) % 2 == 0;
        drawText(fTiny, std::string(1, (char)('0' + (8 - sqL / 8))), rl.x + 4, rl.y + 2, light ? lc : dc);
        int sqB = flipped ? i : 56 + i;                           // bottom row visual
        if (flipped) sqB = 7 - i;
        SDL_Rect rb = sqRect(sqB);
        bool light2 = ((sqB / 8) + (sqB % 8)) % 2 == 0;
        drawText(fTiny, std::string(1, (char)('a' + sqB % 8)), rb.x + SQ - 4, rb.y + SQ - 18, light2 ? lc : dc, 2);
    }
    // legal move markers
    for (auto& m : selMoves) {
        SDL_Rect r = sqRect(m.to);
        if (p.b[m.to] != 0) ringCircle(r.x + SQ / 2.f, r.y + SQ / 2.f, SQ * 0.5f, 9, {0, 0, 0, 255}, 55);
        else fillCircle(r.x + SQ / 2.f, r.y + SQ / 2.f, 13, {0, 0, 0, 255}, 55);
    }
    // pieces
    for (int sq = 0; sq < 64; sq++) {
        int v = p.b[sq];
        if (!v) continue;
        SDL_Rect r = sqRect(sq);
        SDL_Rect d = {r.x + 2, r.y + 2, SQ - 4, SQ - 4};
        SDL_RenderCopy(R, pieceTex[v > 0 ? 0 : 1][abs(v)], nullptr, &d);
    }
    // hint arrow
    if (hintValid) {
        SDL_Rect a = sqRect(hintMv.from), b = sqRect(hintMv.to);
        fillRect(a.x, a.y, SQ, SQ, {60, 150, 255, 255}, 80);
        drawArrow(a.x + SQ / 2.f, a.y + SQ / 2.f, b.x + SQ / 2.f, b.y + SQ / 2.f, {60, 150, 255, 215});
    }
    // controller cursor
    if (showCursor) {
        SDL_Rect r = sqRect(cursorSq);
        setC({60, 150, 255, 255});
        for (int i = 0; i < 4; i++) { SDL_Rect q = {r.x + i, r.y + i, r.w - 2 * i, r.h - 2 * i}; SDL_RenderDrawRect(R, &q); }
    }
}

static void drawEvalBar() {
    int x = BX - 30, w = 16, y = BY, h = 8 * SQ;
    int e = evalWhite(cur());
    double frac = 0.5 + 0.5 * tanh(e / 450.0);
    fillRect(x, y, w, h, {70, 67, 63, 255});
    int wh = (int)(h * frac);
    if (flipped) fillRect(x, y, w, wh, {240, 240, 240, 255});
    else fillRect(x, y + h - wh, w, wh, {240, 240, 240, 255});
    char buf[16];
    snprintf(buf, sizeof buf, "%+.1f", e / 100.0);
    drawText(fTiny, buf, x + w / 2, y - 22, C_DIM, 1);
}

static std::string statusText() {
    const Bot& b = BOTS[botIdx];
    if (G.result != 0) {
        std::string who;
        if (G.result == 3) return "Draw - " + G.reason;
        bool humanWon = (G.result == 1) == G.humanWhite;
        return G.reason + " - " + (humanWon ? std::string("You win!") : std::string(b.name) + " wins");
    }
    if (J.active && J.kind == 1) return "Looking for a good move...";
    if (botTurn()) {
        int dots = (SDL_GetTicks() / 300) % 4;
        return std::string(b.name) + " is thinking" + std::string(dots, '.');
    }
    if (hintValid) return "Hint: " + hintSan;
    if (inCheck(cur())) return "Your move - you are in check!";
    return "Your move";
}

static void drawButton(int i, const char* label, bool enabled, bool primary = false) {
    const SDL_Rect& r = btnRect[i];
    SDL_Color c = primary ? C_GREEN : C_BTN;
    if (!enabled) c = {62, 60, 57, 255};
    roundRect(r.x, r.y, r.w, r.h, 8, c);
    drawText(fBtn, label, r.x + r.w / 2, r.y + (r.h - textH(fBtn)) / 2, enabled ? C_TEXT : SDL_Color{120, 118, 114, 255}, 1);
}

static void drawPanel() {
    fillRect(PX - 20, 0, W - PX + 20, H, C_PANEL);
    drawText(fBig, "CHESS NX", PX, 28, C_TEXT);
    drawText(fTiny, "homebrew edition  -  by OviC", PX + 210, 48, C_DIM);

    // bot card
    const Bot& b = BOTS[botIdx];
    roundRect(PX, 100, PW, 100, 10, {38, 36, 33, 255});
    fillCircle(PX + 56, 150, 36, b.col);
    drawText(fBig, std::string(1, b.name[0]), PX + 56, 150 - textH(fBig) / 2, {30, 30, 30, 255}, 1);
    drawText(fMid, std::string(b.name) + "  (" + std::to_string(b.elo) + ")", PX + 108, 118, C_TEXT);
    drawText(fTiny, b.tag, PX + 108, 154, C_DIM);
    drawText(fTiny, std::string("You play ") + (G.humanWhite ? "White" : "Black"), PX + 108, 174, C_DIM);
    for (int i : {B_PREV, B_NEXT}) {
        const SDL_Rect& r = btnRect[i];
        roundRect(r.x, r.y, r.w, r.h, 8, C_BTN);
        drawText(fMid, i == B_PREV ? "<" : ">", r.x + r.w / 2, r.y + (r.h - textH(fMid)) / 2, C_TEXT, 1);
    }

    drawButton(B_NEW, "New game", true);
    drawButton(B_HINT, "Hint", humanTurn() && !J.active, true);
    drawButton(B_UNDO, "Undo", G.hist.size() > 1 && !(J.active && J.kind == 1));
    drawButton(B_SIDE, G.humanWhite ? "Play Black" : "Play White", true);

    // status
    drawText(fMid, statusText(), PX, 288, G.result ? C_GREEN : C_TEXT);

    // move list
    roundRect(PX, 336, PW, 290, 10, {38, 36, 33, 255});
    int plies = (int)G.san.size();
    int rows = (plies + 1) / 2;
    int maxRows = 9, first = std::max(0, rows - maxRows);
    for (int r = first; r < rows; r++) {
        int y = 346 + (r - first) * 30;
        if ((r & 1) == 0) fillRect(PX + 8, y - 2, PW - 16, 30, {44, 42, 39, 255});
        drawText(fSml, std::to_string(r + 1) + ".", PX + 18, y, C_DIM);
        drawText(fSml, G.san[r * 2], PX + 80, y, C_TEXT);
        if (r * 2 + 1 < plies) drawText(fSml, G.san[r * 2 + 1], PX + 260, y, C_TEXT);
    }
    if (plies == 0) drawText(fSml, "Moves will show up here", PX + PW / 2, 470, C_DIM, 1);

    drawText(fTiny, "D-pad: move cursor    A: select / move    B: cancel", PX, 644, C_DIM);
    drawText(fTiny, "Y: hint    X: undo    L / R: change bot    -: new game    +: quit", PX, 668, C_DIM);
    drawText(fTiny, "Tap the screen to play. Bot levels are approximate.", PX, 692, {110, 108, 104, 255});
}

static void render() {
    setC(C_BG);
    SDL_RenderClear(R);
    drawEvalBar();
    drawBoard();
    drawPanel();
    if (G.result != 0) {
        int bx = BX, by = BY + 8 * SQ / 2 - 52, bw = 8 * SQ, bh = 104;
        fillRect(bx, by, bw, bh, {20, 20, 20, 255}, 215);
        drawText(fBig, statusText(), bx + bw / 2, by + 14, C_TEXT, 1);
        drawText(fSml, "Tap New game  (or press -) to play again", bx + bw / 2, by + 66, C_DIM, 1);
    }
}

// ------------------------------------------------------------------ main

static TTF_Font* openFont(int pt) {
#ifdef __SWITCH__
    static PlFontData font;
    static bool got = false;
    if (!got) {
        if (R_FAILED(plGetSharedFontByType(&font, PlSharedFontType_Standard))) return nullptr;
        got = true;
    }
    return TTF_OpenFontRW(SDL_RWFromMem(font.address, font.size), 1, pt);
#else
    const char* paths[] = {"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", "C:/Windows/Fonts/segoeui.ttf",
                           "/System/Library/Fonts/Supplemental/Arial.ttf", "/usr/share/fonts/TTF/DejaVuSans.ttf"};
    for (auto p : paths) { TTF_Font* f = TTF_OpenFont(p, pt); if (f) return f; }
    return nullptr;
#endif
}

#ifndef __SWITCH__
static void applyUci(const std::string& u) {
    int f = (8 - (u[1] - '0')) * 8 + (u[0] - 'a'), t = (8 - (u[3] - '0')) * 8 + (u[2] - 'a');
    boardSelect(f);
    boardSelect(t);
}
static void saveShot(const char* path) {
    SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_RenderReadPixels(R, nullptr, SDL_PIXELFORMAT_ARGB8888, s->pixels, s->pitch);
    SDL_SaveBMP(s, path);
    SDL_FreeSurface(s);
}
#endif

int main(int argc, char** argv) {
    const char* shotPath = nullptr;
    std::vector<std::string> playList, forceList;
    int shotBot = -1;
    bool shotBlack = false;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) shotPath = argv[++i];
        else if (!strcmp(argv[i], "--bot") && i + 1 < argc) shotBot = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--play")) { while (i + 1 < argc && argv[i + 1][0] != '-') playList.push_back(argv[++i]); }
        else if (!strcmp(argv[i], "--force")) { while (i + 1 < argc && argv[i + 1][0] != '-') forceList.push_back(argv[++i]); }
        else if (!strcmp(argv[i], "--black")) shotBlack = true;
    }
    (void)shotPath; (void)playList; (void)shotBot; (void)forceList; (void)shotBlack;

    srand((unsigned)time(nullptr));
#ifdef __SWITCH__
    plInitialize(PlServiceType_User);
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    PadState pad;
    padInitializeDefault(&pad);
#endif
    if (SDL_Init(SDL_INIT_VIDEO) < 0) { SDL_Log("SDL_Init: %s", SDL_GetError()); return 1; }
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    SDL_Window* win = SDL_CreateWindow("Chess NX", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, W, H, 0);
    if (!win) { SDL_Log("SDL_CreateWindow: %s", SDL_GetError()); return 1; }
    Uint32 rflags = SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC;
#ifndef __SWITCH__
    if (shotPath) rflags = SDL_RENDERER_SOFTWARE;
#endif
    R = SDL_CreateRenderer(win, -1, rflags);
    if (!R) { SDL_Log("SDL_CreateRenderer: %s", SDL_GetError()); return 1; }
    SDL_RenderSetLogicalSize(R, W, H);
    SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND);
    TTF_Init();
    fBig = openFont(38); fMid = openFont(27); fSml = openFont(22); fTiny = openFont(15); fBtn = openFont(19);
    buildPieces();
    layoutButtons();
    newGame();

#ifndef __SWITCH__
    if (shotBot >= 0) botIdx = shotBot;
    if (shotPath) {
        if (shotBlack) { G.humanWhite = false; newGame(); }
        for (auto& u : forceList) { // apply moves directly for both sides (testing only)
            int f = (8 - (u[1] - '0')) * 8 + (u[0] - 'a'), t = (8 - (u[3] - '0')) * 8 + (u[2] - 'a');
            std::vector<Move> all; legalMoves(cur(), all);
            for (auto& m : all) if (m.from == f && m.to == t) { playMove(m); break; }
        }
        if (shotBlack && forceList.empty()) { while (G.san.empty()) { updateJobs(); SDL_Delay(5); } }
        for (auto& u : playList) {
            applyUci(u);
            Uint32 t0 = SDL_GetTicks();
            while ((botTurn() || J.active) && SDL_GetTicks() - t0 < 120000) { updateJobs(); SDL_Delay(5); }
            printf("after %s: bot replied %s (%u ms)\n", u.c_str(), G.san.empty() ? "-" : G.san.back().c_str(), SDL_GetTicks() - t0);
        }
        if (playList.empty() && forceList.empty() && !shotBlack) { requestHint(); while (J.active) { updateJobs(); SDL_Delay(5); } }
        render();
        saveShot(shotPath);
        printf("saved %s, plies=%d result=%d %s\n", shotPath, (int)G.san.size(), G.result, G.reason.c_str());
        return 0;
    }
#endif

    while (running
#ifdef __SWITCH__
           && appletMainLoop()
#endif
    ) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            else if (e.type == SDL_FINGERDOWN) onTap((int)(e.tfinger.x * W), (int)(e.tfinger.y * H));
            else if (e.type == SDL_MOUSEBUTTONDOWN && e.button.which != SDL_TOUCH_MOUSEID) {
                int lx, ly;
                float fx, fy;
                SDL_RenderWindowToLogical(R, e.button.x, e.button.y, &fx, &fy);
                lx = (int)fx; ly = (int)fy;
                onTap(lx, ly);
            }
#ifndef __SWITCH__
            else if (e.type == SDL_KEYDOWN) {
                switch (e.key.keysym.sym) {
                case SDLK_UP: doAct(A_UP); break;
                case SDLK_DOWN: doAct(A_DOWN); break;
                case SDLK_LEFT: doAct(A_LEFT); break;
                case SDLK_RIGHT: doAct(A_RIGHT); break;
                case SDLK_RETURN: case SDLK_SPACE: doAct(A_A); break;
                case SDLK_ESCAPE: case SDLK_BACKSPACE: doAct(A_B); break;
                case SDLK_h: doAct(A_Y); break;
                case SDLK_u: doAct(A_X); break;
                case SDLK_n: doAct(A_MINUS); break;
                case SDLK_q: doAct(A_PLUS); break;
                case SDLK_LEFTBRACKET: doAct(A_L); break;
                case SDLK_RIGHTBRACKET: doAct(A_R); break;
                }
            }
#endif
        }
#ifdef __SWITCH__
        padUpdate(&pad);
        u64 d = padGetButtonsDown(&pad);
        if (d & HidNpadButton_Up) doAct(A_UP);
        if (d & HidNpadButton_Down) doAct(A_DOWN);
        if (d & HidNpadButton_Left) doAct(A_LEFT);
        if (d & HidNpadButton_Right) doAct(A_RIGHT);
        if (d & HidNpadButton_A) doAct(A_A);
        if (d & HidNpadButton_B) doAct(A_B);
        if (d & HidNpadButton_X) doAct(A_X);
        if (d & HidNpadButton_Y) doAct(A_Y);
        if (d & HidNpadButton_L) doAct(A_L);
        if (d & HidNpadButton_R) doAct(A_R);
        if (d & HidNpadButton_Minus) doAct(A_MINUS);
        if (d & HidNpadButton_Plus) doAct(A_PLUS);
#endif
        updateJobs();
        render();
        SDL_RenderPresent(R);
#ifndef __SWITCH__
        SDL_Delay(8);
#endif
    }

    if (J.active && J.th) SDL_WaitThread(J.th, nullptr);
    for (auto& t : tcache) SDL_DestroyTexture(t.second.t);
    TTF_Quit();
    SDL_DestroyRenderer(R);
    SDL_DestroyWindow(win);
    SDL_Quit();
#ifdef __SWITCH__
    plExit();
#endif
    return 0;
}
