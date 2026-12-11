// Chess NX V2 - chess.com-style chess for homebrew Switch (.nro)
// libnx + SDL2 + SDL2_ttf. Also builds on PC (without __SWITCH__) for testing.
// Piece art: Lichess "cburnett" set by Colin M.L. Burnett (GPLv2+).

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
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "stb_image.h"
#include "pieces_data.h"
#ifdef __SWITCH__
#include <switch.h>
#endif

static const int W = 1280, H = 720;
static const int SQ = 72, BX = 96, BY = 72;      // board: 8*72 = 576 px
static const int PX = 712, PW = 536;             // right panel

static SDL_Renderer* R = nullptr;
static TTF_Font *fTitle = nullptr, *fBig = nullptr, *fMid = nullptr, *fSml = nullptr, *fTiny = nullptr, *fBtn = nullptr;

typedef SDL_Color Col;
static const Col C_TEXT   = {245, 245, 243, 255};
static const Col C_DIM    = {152, 150, 146, 255};
static const Col C_CARD   = {38, 36, 33, 255};
static const Col C_CARD2  = {49, 46, 43, 255};
static const Col C_LINE   = {64, 61, 57, 255};
static const Col C_GREEN  = {129, 182, 76, 255};
static const Col C_GREEND = {84, 124, 48, 255};
static const Col C_AMBER  = {246, 190, 70, 255};
static const Col C_RED    = {226, 88, 80, 255};
static const Col C_BLUE   = {70, 160, 255, 255};

// ------------------------------------------------------------------ drawing helpers

static void setC(Col c, int a = -1) { SDL_SetRenderDrawColor(R, c.r, c.g, c.b, a < 0 ? c.a : a); }

static void fillRect(float x, float y, float w, float h, Col c, int a = -1) {
    setC(c, a);
    SDL_FRect r = {x, y, w, h};
    SDL_RenderFillRectF(R, &r);
}

static void addTri(std::vector<SDL_Vertex>& v, SDL_FPoint a, SDL_FPoint b, SDL_FPoint c, Col col) {
    SDL_Vertex t[3];
    t[0].position = a; t[1].position = b; t[2].position = c;
    for (int i = 0; i < 3; i++) { t[i].color = col; t[i].tex_coord = {0, 0}; v.push_back(t[i]); }
}

static void flushTris(std::vector<SDL_Vertex>& v) {
    if (!v.empty()) SDL_RenderGeometry(R, nullptr, v.data(), (int)v.size(), nullptr, 0);
    v.clear();
}

static void fillCircle(float cx, float cy, float r, Col col, int a = -1) {
    if (a >= 0) col.a = (Uint8)a;
    const int N = 36;
    std::vector<SDL_Vertex> v;
    v.reserve(N * 3);
    for (int i = 0; i < N; i++) {
        float a0 = 6.2831853f * i / N, a1 = 6.2831853f * (i + 1) / N;
        addTri(v, {cx, cy}, {cx + r * cosf(a0), cy + r * sinf(a0)}, {cx + r * cosf(a1), cy + r * sinf(a1)}, col);
    }
    flushTris(v);
}

static void arcStroke(float cx, float cy, float r, float a0, float a1, float th, Col col, int a = -1) {
    if (a >= 0) col.a = (Uint8)a;
    const int N = 40;
    std::vector<SDL_Vertex> v;
    for (int i = 0; i < N; i++) {
        float t0 = a0 + (a1 - a0) * i / N, t1 = a0 + (a1 - a0) * (i + 1) / N;
        SDL_FPoint o0 = {cx + r * cosf(t0), cy + r * sinf(t0)}, o1 = {cx + r * cosf(t1), cy + r * sinf(t1)};
        SDL_FPoint i0 = {cx + (r - th) * cosf(t0), cy + (r - th) * sinf(t0)};
        SDL_FPoint i1 = {cx + (r - th) * cosf(t1), cy + (r - th) * sinf(t1)};
        addTri(v, o0, o1, i0, col);
        addTri(v, o1, i1, i0, col);
    }
    flushTris(v);
}

static void ringCircle(float cx, float cy, float r, float th, Col col, int a = -1) {
    arcStroke(cx, cy, r, 0, 6.2831853f, th, col, a);
}

// rounded rectangle drawn as one convex fan (safe with translucent colours)
static void roundRect(float x, float y, float w, float h, float r, Col c, int a = -1) {
    if (a >= 0) c.a = (Uint8)a;
    r = std::min(r, std::min(w, h) / 2);
    std::vector<SDL_FPoint> pts;
    const int N = 8;
    auto corner = [&](float cx, float cy, float a0) {
        for (int i = 0; i <= N; i++) { float t = a0 + 1.5707963f * i / N; pts.push_back({cx + r * cosf(t), cy + r * sinf(t)}); }
    };
    corner(x + w - r, y + r, -1.5707963f);
    corner(x + w - r, y + h - r, 0);
    corner(x + r, y + h - r, 1.5707963f);
    corner(x + r, y + r, 3.1415926f);
    SDL_FPoint ctr = {x + w / 2, y + h / 2};
    std::vector<SDL_Vertex> v;
    for (size_t i = 0; i < pts.size(); i++) addTri(v, ctr, pts[i], pts[(i + 1) % pts.size()], c);
    flushTris(v);
}

static void softShadow(float x, float y, float w, float h, float r, int layers = 6) {
    for (int i = layers; i >= 1; i--) roundRect(x - i * 2, y - i * 2 + 4, w + i * 4, h + i * 4, r + i * 2, {0, 0, 0, 255}, 10);
}

static void gradRect(float x, float y, float w, float h, Col top, Col bot) {
    SDL_Vertex v[6];
    SDL_FPoint p[4] = {{x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}};
    Col cc[4] = {top, top, bot, bot};
    int idx[6] = {0, 1, 2, 0, 2, 3};
    for (int i = 0; i < 6; i++) { v[i].position = p[idx[i]]; v[i].color = cc[idx[i]]; v[i].tex_coord = {0, 0}; }
    SDL_RenderGeometry(R, nullptr, v, 6, nullptr, 0);
}

static void drawArrow(float x0, float y0, float x1, float y1, Col col) {
    float dx = x1 - x0, dy = y1 - y0, len = sqrtf(dx * dx + dy * dy);
    if (len < 1) return;
    dx /= len; dy /= len;
    float nx = -dy, ny = dx;
    const float sw = 7, hl = 30, hw = 21;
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

static int drawText(TTF_Font* f, const std::string& s, int x, int y, Col c, int align = 0) {
    if (!f || s.empty()) return 0;
    char key[64];
    snprintf(key, sizeof key, "%p|%02x%02x%02x|", (void*)f, c.r, c.g, c.b);
    std::string k = std::string(key) + s;
    auto it = tcache.find(k);
    if (it == tcache.end()) {
        if (tcache.size() > 400) {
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
static int textW(TTF_Font* f, const std::string& s) {
    int w = 0, h = 0;
    if (f && !s.empty()) TTF_SizeUTF8(f, s.c_str(), &w, &h);
    return w;
}

// ------------------------------------------------------------------ pieces (Lichess cburnett art, embedded PNGs)

static SDL_Texture* pieceTex[2][7]; // [0]=white [1]=black, index 1..6 = P N B R Q K

static void buildPieces() {
    for (int c = 0; c < 2; c++)
        for (int t = 1; t <= 6; t++) {
            const PieceBlob& pb = PIECE_BLOBS[c * 6 + (t - 1)];
            int w = 0, h = 0, n = 0;
            unsigned char* px = stbi_load_from_memory(pb.d, (int)pb.n, &w, &h, &n, 4);
            if (!px) { pieceTex[c][t] = nullptr; continue; }
            SDL_Texture* tex = SDL_CreateTexture(R, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, w, h);
            SDL_UpdateTexture(tex, nullptr, px, w * 4);
            SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
            stbi_image_free(px);
            pieceTex[c][t] = tex;
        }
}

static void drawPiece(int color, int type, float x, float y, float size, int alpha = 255, bool shadow = true) {
    SDL_Texture* t = pieceTex[color][type];
    if (!t) return;
    SDL_FRect d = {x, y, size, size};
    if (shadow) {
        SDL_SetTextureColorMod(t, 0, 0, 0);
        SDL_SetTextureAlphaMod(t, (Uint8)(alpha * 70 / 255));
        SDL_FRect s = {x + size * 0.02f, y + size * 0.05f, size, size};
        SDL_RenderCopyF(R, t, nullptr, &s);
    }
    SDL_SetTextureColorMod(t, 255, 255, 255);
    SDL_SetTextureAlphaMod(t, (Uint8)alpha);
    SDL_RenderCopyF(R, t, nullptr, &d);
    SDL_SetTextureAlphaMod(t, 255);
}

// ------------------------------------------------------------------ bots

struct Bot { const char* name; const char* tag; int elo; int depth, noise, rnd; Col col; };
static const Bot BOTS[] = {
    {"Bubbles", "Plays totally random",       100, 1, 900, 100, {255, 143, 171, 255}},
    {"Pip",     "Just found the board",       200, 1, 800, 75,  {255, 183, 94, 255}},
    {"Toby",    "Loves pushing pawns",        300, 1, 600, 50,  {246, 222, 96, 255}},
    {"Nelson",  "Still learning the rules",   400, 1, 450, 30,  {170, 217, 112, 255}},
    {"Lily",    "Plays fast, thinks later",   500, 1, 320, 15,  {104, 214, 170, 255}},
    {"Omar",    "Knows a few openings",       600, 1, 200, 5,   {96, 200, 226, 255}},
    {"Emma",    "Casual weekend player",      700, 2, 320, 0,   {110, 168, 255, 255}},
    {"Diego",   "Loves cheap tricks",         800, 2, 220, 0,   {156, 140, 255, 255}},
    {"Sofia",   "Spots simple tactics",       900, 2, 140, 0,   {205, 132, 245, 255}},
    {"Max",     "School club regular",       1000, 3, 130, 0,   {255, 128, 204, 255}},
    {"Ivan",    "Tough tactician",           1200, 3, 25,  0,   {255, 118, 108, 255}},
    {"Vera",    "Calculates deeply",         1600, 4, 0,   0,   {233, 84, 84, 255}},
};
static const int NBOTS = 12;
static const char* TIERS[3] = {"BEGINNER", "CASUAL", "SKILLED"};

static void drawFace(float cx, float cy, float r, Col skin, int lvl) {
    Col dark = {40, 38, 36, 255}, white = {255, 255, 255, 255};
    fillCircle(cx, cy + r * 0.06f, r + 1.5f, {0, 0, 0, 255}, 70);
    fillCircle(cx, cy, r, skin);
    fillCircle(cx - r * 0.22f, cy - r * 0.34f, r * 0.58f, {255, 255, 255, 255}, 30);
    float ex = r * 0.34f, ey = -r * 0.12f, er = r * 0.21f;
    fillCircle(cx - ex, cy + ey, er, white);
    fillCircle(cx + ex, cy + ey, er, white);
    float lookL = 0, lookR = 0;
    if (lvl < 3) { lookL = -er * 0.5f; lookR = er * 0.5f; }       // derpy eyes
    else if (lvl < 6) { lookL = lookR = er * 0.3f; }
    fillCircle(cx - ex + lookL, cy + ey, er * 0.52f, dark);
    fillCircle(cx + ex + lookR, cy + ey, er * 0.52f, dark);
    if (lvl >= 7) { // determined brows
        float by = cy + ey - er * 1.5f;
        std::vector<SDL_Vertex> v;
        float s = (lvl >= 10) ? 0.4f : 0.2f;
        addTri(v, {cx - ex - er * 1.1f, by - er * s}, {cx - ex + er * 1.1f, by + er * s * 0.2f}, {cx - ex - er * 1.1f, by + er * 0.35f}, dark);
        addTri(v, {cx - ex + er * 1.1f, by + er * s * 0.2f}, {cx - ex + er * 1.1f, by + er * 0.5f}, {cx - ex - er * 1.1f, by + er * 0.35f}, dark);
        addTri(v, {cx + ex + er * 1.1f, by - er * s}, {cx + ex - er * 1.1f, by + er * s * 0.2f}, {cx + ex + er * 1.1f, by + er * 0.35f}, dark);
        addTri(v, {cx + ex - er * 1.1f, by + er * s * 0.2f}, {cx + ex - er * 1.1f, by + er * 0.5f}, {cx + ex + er * 1.1f, by + er * 0.35f}, dark);
        flushTris(v);
    }
    float my = cy + r * 0.30f;
    if (lvl <= 1) { fillCircle(cx, my + r * 0.08f, r * 0.17f, dark); fillCircle(cx, my + r * 0.12f, r * 0.10f, {232, 90, 100, 255}); }
    else if (lvl <= 5) arcStroke(cx, my - r * 0.12f, r * 0.34f, 0.2f * 3.14159f, 0.8f * 3.14159f, r * 0.10f, dark);
    else if (lvl <= 8) arcStroke(cx, my - r * 0.02f, r * 0.26f, 0.22f * 3.14159f, 0.7f * 3.14159f, r * 0.09f, dark);
    else fillRect(cx - r * 0.2f, my + r * 0.02f, r * 0.4f, r * 0.09f, dark);
    if (lvl >= 10) { // glasses
        ringCircle(cx - ex, cy + ey, er * 1.55f, 2.2f, dark);
        ringCircle(cx + ex, cy + ey, er * 1.55f, 2.2f, dark);
        fillRect(cx - ex + er * 1.5f, cy + ey - 1.2f, 2 * ex - er * 3.0f, 2.4f, dark);
    }
}

static void drawAvatar(float cx, float cy, float r, int bi) { drawFace(cx, cy, r, BOTS[bi].col, bi); }

// ------------------------------------------------------------------ themes

struct Theme { const char* name; Col light, dark; };
static const Theme THEMES[] = {
    {"Classic",  {240, 240, 240, 255}, {96, 96, 100, 255}},
    {"Green",    {238, 238, 210, 255}, {118, 150, 86, 255}},
    {"Ocean",    {222, 227, 230, 255}, {140, 162, 173, 255}},
    {"Walnut",   {240, 217, 181, 255}, {181, 136, 99, 255}},
};
static const int NTHEMES = 4;
static int themeIdx = 0;

// ------------------------------------------------------------------ game state

enum Screen { S_MENU, S_GAME };
static Screen screen = S_MENU;
static int menuSel = 6;
static int botIdx = 6;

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

// promotion popup
static bool promoOpen = false;
static std::vector<Move> promoMoves; // ordered Q R B N
static int promoSel = 0;

// move animation
struct Anim { bool on = false; int from = 0, to = 0; Uint32 t0 = 0; };
static Anim anim;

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
        if (m.promo) { s += '='; s += "PNBRQK"[m.promo - 1]; }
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

static void clearSel() { selSq = -1; selMoves.clear(); promoOpen = false; promoMoves.clear(); }

static void newGame() {
    G.hist.clear(); G.mv.clear(); G.san.clear(); G.hm.clear();
    G.hist.push_back(startPos());
    G.hm.push_back(0);
    G.gen++;
    flipped = !G.humanWhite;
    clearSel();
    hintValid = false;
    anim.on = false;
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
    anim.on = true; anim.from = m.from; anim.to = m.to; anim.t0 = SDL_GetTicks();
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
    anim.on = false;
    updateResult();
}

// ------------------------------------------------------------------ background thinking (bot + hint)

struct Job {
    bool active = false;
    int kind = 0; // 0 = bot move, 1 = hint
    int gen = 0;
    Pos pos;
    int depth = 1, noise = 0, rnd = 0;
    Move res = {0, 0, 0};
    SDL_atomic_t done;
    SDL_Thread* th = nullptr;
    Uint32 start = 0;
};
static Job J;

static int jobMain(void* p) {
    Job* j = (Job*)p;
    j->res = bestMove(j->pos, j->depth, j->noise, j->rnd);
    SDL_AtomicSet(&j->done, 1);
    return 0;
}

static void startJob(int kind, int depth, int noise, int rnd) {
    J.active = true; J.kind = kind; J.gen = G.gen; J.pos = cur();
    J.depth = depth; J.noise = noise; J.rnd = rnd;
    SDL_AtomicSet(&J.done, 0);
    J.start = SDL_GetTicks();
    J.th = SDL_CreateThreadWithStackSize(jobMain, "think", 1 << 20, &J);
    if (!J.th) jobMain(&J); // fallback: think on the main thread
}

static void updateJobs() {
    if (J.active && SDL_AtomicGet(&J.done)) {
        Uint32 minMs = (J.kind == 0) ? 550 : 0;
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
    if (screen == S_GAME && !J.active && botTurn()) {
        const Bot& b = BOTS[botIdx];
        startJob(0, b.depth, b.noise, b.rnd);
    }
}

static void requestHint() {
    if (screen != S_GAME || !humanTurn() || J.active || promoOpen) return;
    clearSel();
    startJob(1, 4, 0, 0);
}

// ------------------------------------------------------------------ layout & buttons

enum Btn { B_HINT, B_UNDO, B_NEW, B_MENU, M_WHITE, M_BLACK, M_THEME, M_PLAY, B_COUNT };
static SDL_Rect btnRect[B_COUNT];

static void layoutButtons() {
    int bw = (PW - 48 - 36) / 4;
    for (int i = 0; i < 4; i++) btnRect[i] = {PX + 24 + i * (bw + 12), 604, bw, 60};
    btnRect[M_WHITE] = {196, 618, 118, 52};
    btnRect[M_BLACK] = {322, 618, 118, 52};
    btnRect[M_THEME] = {470, 618, 250, 52};
    btnRect[M_PLAY]  = {930, 616, 290, 56};
}

static SDL_Rect cardRect(int i) {
    int r = i / 4, c = i % 4;
    const int cw = 276, ch = 120, gx = 18;
    return {60 + c * (cw + gx), 126 + r * (ch + 50), cw, ch};
}

static SDL_Rect promoPanel() { return {BX + 56, BY + 192, 464, 192}; }
static SDL_Rect promoBtn(int i) { SDL_Rect p = promoPanel(); return {p.x + 16 + i * 112, p.y + 56, 96, 96}; }

static bool hit(const SDL_Rect& r, int x, int y) { return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h; }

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

static void startGame() {
    botIdx = menuSel;
    newGame();
    screen = S_GAME;
}

static void toggleSide(bool white) { G.humanWhite = white; }

static void pressButton(int b) {
    switch (b) {
    case B_HINT: requestHint(); break;
    case B_UNDO: if (!J.active || J.kind != 1) undo(); break;
    case B_NEW: newGame(); break;
    case B_MENU: clearSel(); screen = S_MENU; menuSel = botIdx; break;
    case M_WHITE: toggleSide(true); break;
    case M_BLACK: toggleSide(false); break;
    case M_THEME: themeIdx = (themeIdx + 1) % NTHEMES; break;
    case M_PLAY: startGame(); break;
    }
}

static void boardSelect(int sq) {
    if (!humanTurn() || promoOpen) return;
    int s = G.humanWhite ? 1 : -1;
    if (selSq >= 0) {
        std::vector<Move> hitMoves;
        for (auto& m : selMoves) if (m.to == sq) hitMoves.push_back(m);
        if (!hitMoves.empty()) {
            if (hitMoves[0].promo) { // pawn reached the last rank: ask what to promote to
                promoMoves.clear();
                for (int pt : {5, 4, 3, 2})
                    for (auto& m : hitMoves) if (m.promo == pt) promoMoves.push_back(m);
                promoOpen = true; promoSel = 0;
            } else playMove(hitMoves[0]);
            return;
        }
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

static void onTap(int x, int y) {
    showCursor = false;
    if (screen == S_MENU) {
        for (int i = 0; i < NBOTS; i++)
            if (hit(cardRect(i), x, y)) { if (menuSel == i) startGame(); else menuSel = i; return; }
        for (int b : {M_WHITE, M_BLACK, M_THEME, M_PLAY}) if (hit(btnRect[b], x, y)) { pressButton(b); return; }
        return;
    }
    if (promoOpen) {
        for (int i = 0; i < (int)promoMoves.size(); i++)
            if (hit(promoBtn(i), x, y)) { Move m = promoMoves[i]; playMove(m); return; }
        if (!hit(promoPanel(), x, y)) { promoOpen = false; promoMoves.clear(); }
        return;
    }
    for (int b : {B_HINT, B_UNDO, B_NEW, B_MENU}) if (hit(btnRect[b], x, y)) { pressButton(b); return; }
    int sq = sqAt(x, y);
    if (sq >= 0) boardSelect(sq);
}

enum Act { A_UP, A_DOWN, A_LEFT, A_RIGHT, A_A, A_B, A_X, A_Y, A_L, A_R, A_ZL, A_ZR, A_PLUS, A_MINUS };

static void doAct(int a) {
    if (a == A_PLUS) { running = false; return; }
    if (a == A_ZR) { themeIdx = (themeIdx + 1) % NTHEMES; return; }
    if (screen == S_MENU) {
        int r = menuSel / 4, c = menuSel % 4;
        switch (a) {
        case A_UP: r = std::max(0, r - 1); break;
        case A_DOWN: r = std::min(2, r + 1); break;
        case A_LEFT: c = std::max(0, c - 1); break;
        case A_RIGHT: c = std::min(3, c + 1); break;
        case A_A: startGame(); return;
        case A_X: toggleSide(!G.humanWhite); return;
        case A_Y: themeIdx = (themeIdx + 1) % NTHEMES; return;
        default: return;
        }
        menuSel = r * 4 + c;
        return;
    }
    if (promoOpen) {
        int n = (int)promoMoves.size();
        if (a == A_LEFT) promoSel = (promoSel + n - 1) % n;
        else if (a == A_RIGHT) promoSel = (promoSel + 1) % n;
        else if (a == A_A) { Move m = promoMoves[promoSel]; playMove(m); }
        else if (a == A_B) { promoOpen = false; promoMoves.clear(); }
        return;
    }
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
    case A_X: pressButton(B_UNDO); break;
    case A_Y: requestHint(); break;
    case A_MINUS: newGame(); break;
    case A_ZL: pressButton(B_MENU); break;
    }
}

// ------------------------------------------------------------------ icons & buttons

enum Icon { I_NONE, I_BULB, I_UNDO, I_PLUS, I_GRID, I_PLAY, I_THEME, I_WHITE, I_BLACK };

static void drawIcon(int id, float cx, float cy, Col c) {
    switch (id) {
    case I_BULB:
        fillCircle(cx, cy - 3, 7.5f, c);
        fillRect(cx - 3.5f, cy + 4, 7, 3, c);
        fillRect(cx - 2.5f, cy + 8, 5, 2, c);
        break;
    case I_UNDO: {
        std::vector<SDL_Vertex> v;
        addTri(v, {cx - 10, cy}, {cx - 1, cy - 8}, {cx - 1, cy + 8}, c);
        flushTris(v);
        fillRect(cx - 2, cy - 3, 12, 6, c);
        break; }
    case I_PLUS:
        fillRect(cx - 8, cy - 2, 16, 4, c);
        fillRect(cx - 2, cy - 8, 4, 16, c);
        break;
    case I_GRID:
        for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) roundRect(cx - 9 + i * 10, cy - 9 + j * 10, 8, 8, 2, c);
        break;
    case I_PLAY: {
        std::vector<SDL_Vertex> v;
        addTri(v, {cx - 6, cy - 10}, {cx - 6, cy + 10}, {cx + 10, cy}, c);
        flushTris(v);
        break; }
    case I_THEME:
        for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++)
            fillRect(cx - 10 + i * 10, cy - 10 + j * 10, 10, 10, ((i + j) & 1) ? THEMES[themeIdx].dark : THEMES[themeIdx].light);
        break;
    case I_WHITE:
        fillCircle(cx, cy, 10, {20, 20, 20, 255});
        fillCircle(cx, cy, 8.5f, {250, 250, 250, 255});
        break;
    case I_BLACK:
        fillCircle(cx, cy, 10, {200, 200, 200, 255});
        fillCircle(cx, cy, 8.5f, {30, 30, 30, 255});
        break;
    }
}

// style: 0 normal, 1 primary (green), 2 disabled, 3 selected/active
static void drawButton(const SDL_Rect& r, const char* label, int icon, int style, TTF_Font* f = nullptr) {
    if (!f) f = fBtn;
    Col face, edge, txt = C_TEXT;
    switch (style) {
    case 1: face = C_GREEN; edge = C_GREEND; txt = {255, 255, 255, 255}; break;
    case 2: face = {55, 53, 50, 255}; edge = {44, 42, 40, 255}; txt = {112, 110, 106, 255}; break;
    case 3: face = {104, 100, 95, 255}; edge = {70, 67, 63, 255}; break;
    default: face = {76, 73, 69, 255}; edge = {54, 52, 48, 255}; break;
    }
    roundRect(r.x, r.y + 3, r.w, r.h - 3, 10, edge);
    roundRect(r.x, r.y, r.w, r.h - 3, 10, face);
    int tw = textW(f, label), iw = icon ? 26 : 0;
    int total = iw + tw;
    int x0 = r.x + (r.w - total) / 2;
    float cy = r.y + (r.h - 3) / 2.0f;
    if (icon) drawIcon(icon, x0 + 10, cy, txt);
    drawText(f, label, x0 + iw, (int)(cy - textH(f) / 2.0f), txt);
}

// ------------------------------------------------------------------ board rendering

static void pieceCounts(const Pos& p, int cnt[2][7]) {
    memset(cnt, 0, sizeof(int) * 14);
    for (int i = 0; i < 64; i++) if (p.b[i]) cnt[p.b[i] > 0 ? 0 : 1][abs(p.b[i])]++;
}
static int matSum(const int c[7]) { return c[1] * 1 + c[2] * 3 + c[3] * 3 + c[4] * 5 + c[5] * 9; }

static void drawBoard() {
    const Pos& p = cur();
    const Theme& th = THEMES[themeIdx];
    softShadow(BX - 6, BY - 6, 8 * SQ + 12, 8 * SQ + 12, 10);
    roundRect(BX - 6, BY - 6, 8 * SQ + 12, 8 * SQ + 12, 8, {20, 19, 17, 255});
    int kingSq = -1;
    if (inCheck(p)) {
        int s = p.wtm ? 1 : -1;
        for (int i = 0; i < 64; i++) if (p.b[i] == 6 * s) kingSq = i;
    }
    for (int sq = 0; sq < 64; sq++) {
        SDL_Rect r = sqRect(sq);
        bool light = ((sq / 8) + (sq % 8)) % 2 == 0;
        fillRect(r.x, r.y, r.w, r.h, light ? th.light : th.dark);
        if (!G.mv.empty() && (sq == G.mv.back().from || sq == G.mv.back().to)) fillRect(r.x, r.y, r.w, r.h, {255, 205, 40, 255}, 120);
        if (sq == selSq) fillRect(r.x, r.y, r.w, r.h, {255, 235, 70, 255}, 150);
        if (sq == kingSq) {
            fillCircle(r.x + SQ / 2.f, r.y + SQ / 2.f, SQ * 0.62f, {255, 40, 40, 255}, 60);
            fillCircle(r.x + SQ / 2.f, r.y + SQ / 2.f, SQ * 0.46f, {235, 50, 50, 255}, 150);
        }
    }
    // coordinates
    for (int i = 0; i < 8; i++) {
        int sqL = flipped ? (7 - i) * 8 + 7 : i * 8;
        SDL_Rect rl = sqRect(sqL);
        bool light = ((sqL / 8) + (sqL % 8)) % 2 == 0;
        drawText(fTiny, std::string(1, (char)('0' + (8 - sqL / 8))), rl.x + 4, rl.y + 2, light ? th.dark : th.light);
        int sqB = flipped ? 7 - i : 56 + i;
        SDL_Rect rb = sqRect(sqB);
        bool light2 = ((sqB / 8) + (sqB % 8)) % 2 == 0;
        drawText(fTiny, std::string(1, (char)('a' + sqB % 8)), rb.x + SQ - 4, rb.y + SQ - 18, light2 ? th.dark : th.light, 2);
    }
    // legal move markers
    for (auto& m : selMoves) {
        SDL_Rect r = sqRect(m.to);
        if (m.promo && m.promo != 5) continue; // draw one marker per target
        if (p.b[m.to] != 0) ringCircle(r.x + SQ / 2.f, r.y + SQ / 2.f, SQ * 0.5f, 8, {20, 20, 20, 255}, 80);
        else fillCircle(r.x + SQ / 2.f, r.y + SQ / 2.f, 11, {20, 20, 20, 255}, 85);
    }
    // pieces (the moving one is interpolated)
    float animT = 1.0f;
    if (anim.on) {
        animT = (SDL_GetTicks() - anim.t0) / 220.0f;
        if (animT >= 1.0f) { anim.on = false; animT = 1.0f; }
    }
    for (int sq = 0; sq < 64; sq++) {
        int v = p.b[sq];
        if (!v || (anim.on && sq == anim.to)) continue;
        SDL_Rect r = sqRect(sq);
        drawPiece(v > 0 ? 0 : 1, abs(v), (float)r.x, (float)r.y, (float)SQ);
    }
    if (anim.on) {
        SDL_Rect a = sqRect(anim.from), b = sqRect(anim.to);
        float e = 1 - powf(1 - animT, 3);
        int v = p.b[anim.to];
        if (v) drawPiece(v > 0 ? 0 : 1, abs(v), a.x + (b.x - a.x) * e, a.y + (b.y - a.y) * e, (float)SQ);
    }
    // hint
    if (hintValid) {
        SDL_Rect a = sqRect(hintMv.from), b = sqRect(hintMv.to);
        fillRect(a.x, a.y, SQ, SQ, C_BLUE, 90);
        fillRect(b.x, b.y, SQ, SQ, C_BLUE, 60);
        drawArrow(a.x + SQ / 2.f, a.y + SQ / 2.f, b.x + SQ / 2.f, b.y + SQ / 2.f, {C_BLUE.r, C_BLUE.g, C_BLUE.b, 215});
    }
    // controller cursor
    if (showCursor && !promoOpen) {
        SDL_Rect r = sqRect(cursorSq);
        setC(C_GREEN);
        for (int i = 0; i < 4; i++) { SDL_Rect q = {r.x + i, r.y + i, r.w - 2 * i, r.h - 2 * i}; SDL_RenderDrawRect(R, &q); }
    }
}

static void drawEvalBar() {
    int x = BX - 34, w = 14, y = BY, h = 8 * SQ;
    int e = evalWhite(cur());
    double frac = 0.5 + 0.5 * tanh(e / 450.0);
    roundRect(x, y, w, h, 5, {26, 25, 23, 255});
    int wh = (int)(h * frac);
    // top/bottom colours
    Col wc = {242, 242, 240, 255};
    if (flipped) { // white on top
        roundRect(x, y, w, std::max(wh, 8), 5, wc);
    } else {
        roundRect(x, y + h - std::max(wh, 8), w, std::max(wh, 8), 5, wc);
    }
    char buf[16];
    snprintf(buf, sizeof buf, "%+.1f", e / 100.0);
    drawText(fTiny, buf, x + w / 2, y - 22, C_DIM, 1);
}

static void drawCaptured(int x, int y, int size, int capColor, const int cnt[2][7], int advantage) {
    static const int INIT[7] = {0, 8, 2, 2, 2, 1, 1};
    float cx = (float)x;
    for (int t = 5; t >= 1; t--) {
        int miss = std::max(0, INIT[t] - cnt[capColor][t]);
        for (int k = 0; k < miss; k++) {
            drawPiece(capColor, t, cx, (float)y, (float)size, 255, false);
            cx += size * (t == 1 ? 0.42f : 0.62f);
        }
        if (miss) cx += size * 0.28f;
    }
    if (advantage > 0) drawText(fTiny, "+" + std::to_string(advantage), (int)(cx + 4), y + size / 2 - textH(fTiny) / 2, C_DIM);
}

static void drawPlayerBars() {
    const Bot& b = BOTS[botIdx];
    int cnt[2][7];
    pieceCounts(cur(), cnt);
    int diff = matSum(cnt[0]) - matSum(cnt[1]); // white - black
    bool botWhite = !G.humanWhite;
    int botAdv = botWhite ? diff : -diff, youAdv = -botAdv;
    bool toMoveWhite = cur().wtm;
    // top: bot
    int ty = 14;
    drawAvatar(BX + 24, ty + 26, 21, botIdx);
    drawText(fSml, std::string(b.name) + "  " + std::to_string(b.elo), BX + 56, ty + 2, C_TEXT);
    drawCaptured(BX + 56, ty + 28, 20, G.humanWhite ? 0 : 1, cnt, botAdv);
    if (G.result == 0 && (toMoveWhite == botWhite)) fillCircle(BX + 8 * SQ - 12, ty + 16, 5, C_AMBER);
    // bottom: you
    int by = BY + 8 * SQ + 12;
    drawFace(BX + 24, by + 24, 21, C_GREEN, 5);
    drawText(fSml, "You", BX + 56, by, C_TEXT);
    drawCaptured(BX + 56, by + 26, 20, G.humanWhite ? 1 : 0, cnt, youAdv);
    if (G.result == 0 && (toMoveWhite == G.humanWhite)) fillCircle(BX + 8 * SQ - 12, by + 14, 5, C_GREEN);
}

// ------------------------------------------------------------------ game screen: panel

struct Status { std::string title, sub; Col dot; };

static Status statusInfo() {
    const Bot& b = BOTS[botIdx];
    Status s;
    if (G.result != 0) {
        if (G.result == 3) { s.title = "Draw"; s.sub = G.reason; s.dot = C_AMBER; return s; }
        bool humanWon = (G.result == 1) == G.humanWhite;
        s.title = humanWon ? "You win!" : std::string(b.name) + " wins";
        s.sub = G.reason;
        s.dot = humanWon ? C_GREEN : C_RED;
        return s;
    }
    if (J.active && J.kind == 1) { s.title = "Finding a good move"; s.sub = "Hint is thinking..."; s.dot = C_BLUE; return s; }
    if (botTurn()) {
        int dots = (SDL_GetTicks() / 300) % 4;
        s.title = std::string(b.name) + " is thinking" + std::string(dots, '.');
        s.sub = "Rated " + std::to_string(b.elo);
        s.dot = C_AMBER;
        return s;
    }
    s.dot = C_GREEN;
    if (hintValid) { s.title = "Your move"; s.sub = "Hint: " + hintSan; s.dot = C_BLUE; }
    else if (inCheck(cur())) { s.title = "Your move"; s.sub = "You are in check!"; s.dot = C_RED; }
    else { s.title = "Your move"; s.sub = G.humanWhite ? "You are playing White" : "You are playing Black"; }
    return s;
}

static void drawPanel() {
    softShadow(PX, 24, PW, 672, 16, 5);
    roundRect(PX, 24, PW, 672, 16, C_CARD);
    drawPiece(0, 2, PX + 22, 32, 50, 255, true);
    drawText(fBig, "CHESS NX", PX + 80, 40, C_TEXT);
    drawText(fTiny, "HOMEBREW EDITION", PX + PW - 28, 54, C_DIM, 2);
    fillRect(PX + 28, 88, PW - 56, 1, C_LINE);

    Status st = statusInfo();
    roundRect(PX + 24, 104, PW - 48, 72, 12, C_CARD2);
    fillCircle(PX + 54, 140, 8, st.dot);
    drawText(fMid, st.title, PX + 76, 114, C_TEXT);
    drawText(fTiny, st.sub, PX + 76, 146, C_DIM);

    drawText(fTiny, "MOVES", PX + 28, 192, C_DIM);
    int plies = (int)G.san.size();
    int rows = (plies + 1) / 2;
    int maxRows = 13, first = std::max(0, rows - maxRows);
    for (int r = first; r < rows; r++) {
        int y = 214 + (r - first) * 29;
        if ((r & 1) == 0) roundRect(PX + 24, y - 2, PW - 48, 28, 6, C_CARD2);
        drawText(fSml, std::to_string(r + 1) + ".", PX + 42, y, C_DIM);
        bool lastW = (r * 2 == plies - 1), lastB = (r * 2 + 1 == plies - 1);
        if (lastW) roundRect(PX + 100, y - 1, 150, 26, 6, {70, 90, 52, 255});
        drawText(fSml, G.san[r * 2], PX + 112, y, C_TEXT);
        if (r * 2 + 1 < plies) {
            if (lastB) roundRect(PX + 280, y - 1, 150, 26, 6, {70, 90, 52, 255});
            drawText(fSml, G.san[r * 2 + 1], PX + 292, y, C_TEXT);
        }
    }
    if (plies == 0) drawText(fSml, "Moves will show up here", PX + PW / 2, 380, C_DIM, 1);

    drawButton(btnRect[B_HINT], "Hint", I_BULB, (humanTurn() && !J.active && !promoOpen) ? 1 : 2);
    drawButton(btnRect[B_UNDO], "Undo", I_UNDO, (G.hist.size() > 1 && !(J.active && J.kind == 1)) ? 0 : 2);
    drawButton(btnRect[B_NEW], "New", I_PLUS, 0);
    drawButton(btnRect[B_MENU], "Bots", I_GRID, 0);
    drawText(fTiny, "Y hint    X undo    - new game    ZL bots    ZR board", PX + PW / 2, 674, C_DIM, 1);
}

static void drawPromoDialog() {
    fillRect(BX, BY, 8 * SQ, 8 * SQ, {0, 0, 0, 255}, 150);
    SDL_Rect p = promoPanel();
    softShadow((float)p.x, (float)p.y, (float)p.w, (float)p.h, 16, 5);
    roundRect((float)p.x, (float)p.y, (float)p.w, (float)p.h, 16, C_CARD);
    drawText(fMid, "Promote pawn to", p.x + p.w / 2, p.y + 14, C_TEXT, 1);
    static const char* names[4] = {"Queen", "Rook", "Bishop", "Knight"};
    int color = G.humanWhite ? 0 : 1;
    for (int i = 0; i < (int)promoMoves.size(); i++) {
        SDL_Rect b = promoBtn(i);
        bool sel = (i == promoSel);
        roundRect((float)b.x, (float)b.y, (float)b.w, (float)b.h, 12, sel ? Col{70, 90, 52, 255} : C_CARD2);
        const Theme& th = THEMES[themeIdx];
        roundRect((float)b.x + 6, (float)b.y + 6, (float)b.w - 12, (float)b.h - 12, 10, (i & 1) ? th.dark : th.light);
        drawPiece(color, promoMoves[i].promo, (float)b.x + 6, (float)b.y + 6, (float)b.w - 12, 255, false);
        drawText(fTiny, names[i], b.x + b.w / 2, b.y + b.h + 8, sel ? C_GREEN : C_DIM, 1);
        if (sel) {
            setC(C_GREEN);
            for (int k = 0; k < 3; k++) { SDL_Rect q = {b.x - k, b.y - k, b.w + 2 * k, b.h + 2 * k}; SDL_RenderDrawRect(R, &q); }
        }
    }
}

static void drawGameOver() {
    Status st = statusInfo();
    float bw = 440, bh = 132, bx = BX + 4 * SQ - bw / 2, by = BY + 4 * SQ - bh / 2;
    softShadow(bx, by, bw, bh, 16, 5);
    roundRect(bx, by, bw, bh, 16, {30, 29, 27, 245});
    fillCircle(bx + 44, by + 46, 9, st.dot);
    drawText(fBig, st.title, (int)bx + 70, (int)by + 26, C_TEXT);
    drawText(fSml, st.sub, (int)bx + 70, (int)by + 66, C_DIM);
    drawText(fTiny, "Tap New or Bots (or press - / ZL)", (int)(bx + bw / 2), (int)by + 100, C_DIM, 1);
}

// ------------------------------------------------------------------ menu screen

static void drawLogo(int x, int y, int h) {
    drawPiece(0, 2, (float)x, (float)y, (float)h, 255, true);
}

static void drawMenu() {
    drawLogo(60, 18, 66);
    drawText(fTitle, "Play vs Computer", 132, 22, C_TEXT);
    drawText(fSml, "Pick an opponent. Ratings are approximate.", 134, 72, C_DIM);
    drawText(fBig, "CHESS NX", 1220, 34, C_DIM, 2);

    for (int i = 0; i < NBOTS; i++) {
        SDL_Rect r = cardRect(i);
        if (i % 4 == 0) drawText(fTiny, TIERS[i / 4], r.x + 4, r.y - 24, C_DIM);
        bool sel = (i == menuSel);
        const Bot& b = BOTS[i];
        if (sel) {
            roundRect(r.x - 5.f, r.y - 5.f, r.w + 10.f, r.h + 10.f, 18, C_GREEN, 255);
        }
        softShadow((float)r.x, (float)r.y, (float)r.w, (float)r.h, 14, sel ? 2 : 3);
        roundRect((float)r.x, (float)r.y, (float)r.w, (float)r.h, 14, sel ? Col{62, 59, 55, 255} : C_CARD);
        drawAvatar(r.x + 48.f, r.y + r.h / 2.f, 34, i);
        drawText(fMid, b.name, r.x + 96, r.y + 14, C_TEXT);
        drawText(fSml, std::to_string(b.elo), r.x + 96, r.y + 46, C_GREEN);
        drawText(fTiny, b.tag, r.x + 96, r.y + 76, C_DIM);
        // strength pips
        int pips = 1 + i * 5 / (NBOTS - 1);
        for (int k = 0; k < 6; k++) roundRect((float)(r.x + 96 + k * 14), (float)(r.y + 98), 10, 4, 2, k < pips ? C_GREEN : C_LINE);
    }

    roundRect(60, 604, 1160, 76, 16, C_CARD);
    drawText(fSml, "You play", 84, 632, C_DIM);
    drawButton(btnRect[M_WHITE], "White", I_WHITE, G.humanWhite ? 3 : 0);
    drawButton(btnRect[M_BLACK], "Black", I_BLACK, G.humanWhite ? 0 : 3);
    std::string tl = std::string("Board: ") + THEMES[themeIdx].name;
    drawButton(btnRect[M_THEME], tl.c_str(), I_THEME, 0);
    drawButton(btnRect[M_PLAY], "Play", I_PLAY, 1, fMid);
    drawText(fTiny, "D-pad choose    A play    X switch side    Y / ZR board style    + quit", 640, 692, C_DIM, 1);
}

static void render() {
    gradRect(0, 0, W, H, {56, 53, 49, 255}, {32, 30, 28, 255});
    if (screen == S_MENU) { drawMenu(); return; }
    drawEvalBar();
    drawBoard();
    drawPlayerBars();
    drawPanel();
    if (G.result != 0) drawGameOver();
    if (promoOpen) drawPromoDialog();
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
static int uciSq(const std::string& u, int o) { return (8 - (u[o + 1] - '0')) * 8 + (u[o] - 'a'); }
static void saveShot(const char* path) {
    SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_RenderReadPixels(R, nullptr, SDL_PIXELFORMAT_ARGB8888, s->pixels, s->pitch);
    SDL_SaveBMP(s, path);
    SDL_FreeSurface(s);
}
#endif

int main(int argc, char** argv) {
    const char* shotPath = nullptr;
    std::vector<std::string> playList, forceList, selectList;
    int shotBot = -1, shotTheme = 0;
    bool shotBlack = false, shotMenu = false;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) shotPath = argv[++i];
        else if (!strcmp(argv[i], "--bot") && i + 1 < argc) shotBot = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--theme") && i + 1 < argc) shotTheme = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--play")) { while (i + 1 < argc && argv[i + 1][0] != '-') playList.push_back(argv[++i]); }
        else if (!strcmp(argv[i], "--force")) { while (i + 1 < argc && argv[i + 1][0] != '-') forceList.push_back(argv[++i]); }
        else if (!strcmp(argv[i], "--select")) { while (i + 1 < argc && argv[i + 1][0] != '-') selectList.push_back(argv[++i]); }
        else if (!strcmp(argv[i], "--black")) shotBlack = true;
        else if (!strcmp(argv[i], "--menu")) shotMenu = true;
    }
    (void)shotPath; (void)playList; (void)forceList; (void)selectList; (void)shotBot; (void)shotTheme; (void)shotBlack; (void)shotMenu;

    rngSeed((uint32_t)time(nullptr));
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
    fTitle = openFont(40); fBig = openFont(30); fMid = openFont(25); fSml = openFont(20); fTiny = openFont(15); fBtn = openFont(19);
    buildPieces();
    layoutButtons();
    newGame();

#ifndef __SWITCH__
    if (shotPath) {
        themeIdx = shotTheme % NTHEMES;
        if (shotBot >= 0) { botIdx = shotBot; menuSel = shotBot; }
        if (shotMenu) { render(); saveShot(shotPath); printf("saved menu %s\n", shotPath); return 0; }
        screen = S_GAME;
        if (shotBlack) { G.humanWhite = false; newGame(); }
        for (auto& u : forceList) { // apply moves directly for both sides (testing only)
            int f = uciSq(u, 0), t = uciSq(u, 2);
            int pr = u.size() > 4 ? (u[4] == 'q' ? 5 : u[4] == 'r' ? 4 : u[4] == 'b' ? 3 : 2) : 0;
            std::vector<Move> all; legalMoves(cur(), all);
            for (auto& m : all) if (m.from == f && m.to == t && (!pr || m.promo == pr)) { playMove(m); break; }
        }
        anim.on = false;
        if (shotBlack && forceList.empty()) { while (G.san.empty()) { updateJobs(); SDL_Delay(5); } }
        for (auto& u : playList) {
            boardSelect(uciSq(u, 0));
            boardSelect(uciSq(u, 2));
            Uint32 t0 = SDL_GetTicks();
            while ((botTurn() || J.active) && SDL_GetTicks() - t0 < 120000) { updateJobs(); SDL_Delay(5); }
            printf("after %s: bot replied %s (%u ms)\n", u.c_str(), G.san.empty() ? "-" : G.san.back().c_str(), SDL_GetTicks() - t0);
        }
        anim.on = false;
        for (auto& u : selectList) { boardSelect(uciSq(u, 0)); if (u.size() >= 4) boardSelect(uciSq(u, 2)); }
        if (playList.empty() && forceList.empty() && selectList.empty() && !shotBlack) { requestHint(); while (J.active) { updateJobs(); SDL_Delay(5); } }
        render();
        saveShot(shotPath);
        printf("saved %s, plies=%d result=%d %s promoOpen=%d\n", shotPath, (int)G.san.size(), G.result, G.reason.c_str(), (int)promoOpen);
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
                float fx, fy;
                SDL_RenderWindowToLogical(R, e.button.x, e.button.y, &fx, &fy);
                onTap((int)fx, (int)fy);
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
                case SDLK_m: doAct(A_ZL); break;
                case SDLK_t: doAct(A_ZR); break;
                case SDLK_q: doAct(A_PLUS); break;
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
        if (d & HidNpadButton_ZL) doAct(A_ZL);
        if (d & HidNpadButton_ZR) doAct(A_ZR);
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
