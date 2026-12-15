// ChessSwitch - chess.com-style chess for homebrew Switch (.nro)
// libnx + SDL2 + SDL2_ttf. Also builds on PC (without __SWITCH__) for testing.
// Piece art: Lichess "cburnett" set by Colin M.L. Burnett (GPLv2+).
// UI font: DejaVu Sans subset (embedded); CJK languages use the Switch shared system fonts.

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
#include <sys/stat.h>
#include "chess.hpp"
#include "fen.hpp"
#include "puzzles.h"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "stb_image.h"
#include "pieces_data.h"
#include "font_data.h"
#include "lang.h"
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
static const Col C_AMBER  = {246, 190, 70, 255};
static const Col C_RED    = {226, 88, 80, 255};
static const Col C_BLUE   = {70, 160, 255, 255};
static Col C_GREEN = {129, 182, 76, 255};   // accent colour: follows the board theme
static Col C_GREEND = {84, 124, 48, 255};

// ------------------------------------------------------------------ settings state

struct Theme { Col light, dark, accent; };
static const Theme THEMES[] = {
    {{238, 238, 210, 255}, {118, 150, 86, 255},  {129, 182, 76, 255}},   // classic green (chess.com)
    {{240, 217, 181, 255}, {181, 136, 99, 255},  {196, 142, 74, 255}},   // wood
    {{240, 240, 240, 255}, {96, 96, 100, 255},   {98, 128, 178, 255}},   // black & white
    {{246, 238, 236, 255}, {190, 62, 62, 255},   {214, 74, 70, 255}},    // red
    {{232, 238, 246, 255}, {86, 134, 198, 255},  {66, 140, 230, 255}},   // blue
    {{240, 232, 248, 255}, {138, 98, 190, 255},  {150, 100, 214, 255}},  // purple
    {{252, 236, 214, 255}, {228, 134, 52, 255},  {226, 128, 36, 255}},   // orange
    {{252, 234, 242, 255}, {220, 108, 158, 255}, {226, 98, 152, 255}},   // pink
    {{224, 240, 238, 255}, {64, 148, 148, 255},  {40, 164, 156, 255}},   // teal
    {{250, 243, 214, 255}, {186, 156, 66, 255},  {190, 146, 30, 255}},   // gold
    {{150, 160, 190, 255}, {66, 74, 104, 255},   {96, 120, 230, 255}},   // midnight
    {{228, 228, 224, 255}, {150, 150, 146, 255}, {130, 140, 154, 255}},  // stone
};
static const int NTHEMES = 12;
static int themeIdx = 0;
static int langIdx = 0;
enum { OR_TABLE, OR_AUTO, OR_FIXED };
static int orient = OR_TABLE;       // 2-player view mode
static bool noSave = false;

// learn-tab progress (saved with the settings)
static int streak = 0, lastDay = -1;
static std::vector<char> pzSolved, lsSolved;   // sized in main()
#include "lessons2.h"
static const int NLEG = 8, NLESSONS = NLEG + NLESSON2;
// V5 meta: XP, stats, achievements, options
static const int NACH = 10, NCLOCK = 5;
static const int CLOCK_MS[NCLOCK] = {0, 60000, 180000, 300000, 600000};
static int xp = 0, stPlayed = 0, stWon = 0, stLost = 0, stDrawn = 0, rushBest = 0, achMask = 0, clockIdx = 0;
static const int NPT = 7, NCOACH = 7;
static int pieceTheme = 0;
static int coachIdx = 0, coachElo = 3;
static bool soundOn = true, coachOn = true;
static int todayDay() { return (int)(time(nullptr) / 86400); }
static int curStreak() { return (lastDay >= todayDay() - 1) ? streak : 0; }

static const char* tr(int id) { return LANGS[langIdx].s[id]; }
static std::string trf(int id, const std::string& name) {
    std::string s = tr(id);
    size_t p = s.find("{}");
    if (p != std::string::npos) s.replace(p, 2, name);
    return s;
}

static void applyTheme(int i) {
    themeIdx = (i % NTHEMES + NTHEMES) % NTHEMES;
    C_GREEN = THEMES[themeIdx].accent;
    C_GREEND = {(Uint8)(C_GREEN.r * 62 / 100), (Uint8)(C_GREEN.g * 62 / 100), (Uint8)(C_GREEN.b * 62 / 100), 255};
}

static std::string settingsPath() {
#ifdef __SWITCH__
    return "sdmc:/switch/chessnx/settings.cfg";
#else
    return "chessnx_settings.cfg";
#endif
}

static void saveSettings() {
    if (noSave) return;
#ifdef __SWITCH__
    mkdir("sdmc:/switch", 0777);
    mkdir("sdmc:/switch/chessnx", 0777);
#endif
    FILE* f = fopen(settingsPath().c_str(), "w");
    if (!f) return;
    fprintf(f, "%d %d %d\n", themeIdx, langIdx, orient);
    fprintf(f, "%d %d\n", streak, lastDay);
    std::string a, b;
    for (char c : pzSolved) a += c ? '1' : '0';
    for (char c : lsSolved) b += c ? '1' : '0';
    fprintf(f, "%s\n%s\n", a.empty() ? "-" : a.c_str(), b.empty() ? "-" : b.c_str());
    fprintf(f, "%d %d %d %d %d %d %d %d %d %d\n", xp, stPlayed, stWon, stLost, stDrawn, rushBest, achMask, clockIdx, soundOn ? 1 : 0, coachOn ? 1 : 0);
    fprintf(f, "%d %d %d\n", pieceTheme, coachIdx, coachElo);
    fclose(f);
}

static void loadSettings(int& t, int& l, int& o) {
    FILE* f = fopen(settingsPath().c_str(), "r");
    if (!f) return;
    int a = 0, b = 0, c = 0;
    if (fscanf(f, "%d %d %d", &a, &b, &c) == 3) {
        if (a >= 0 && a < NTHEMES) t = a;
        if (b >= 0 && b < NLANGS) l = b;
        if (c >= 0 && c <= 2) o = c;
        char pa[512] = "", pb[64] = "";
        int st = 0, ld = -1;
        if (fscanf(f, "%d %d %511s %63s", &st, &ld, pa, pb) == 4) {
            streak = st; lastDay = ld;
            for (size_t i = 0; i < pzSolved.size() && pa[i]; i++) pzSolved[i] = pa[i] == '1';
            for (size_t i = 0; i < lsSolved.size() && pb[i]; i++) lsSolved[i] = pb[i] == '1';
            int v[10];
            if (fscanf(f, "%d %d %d %d %d %d %d %d %d %d", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8], &v[9]) == 10) {
                xp = v[0]; stPlayed = v[1]; stWon = v[2]; stLost = v[3]; stDrawn = v[4]; rushBest = v[5]; achMask = v[6];
                clockIdx = (v[7] >= 0 && v[7] < NCLOCK) ? v[7] : 0; soundOn = v[8] != 0; coachOn = v[9] != 0;
                int w[3];
                if (fscanf(f, "%d %d %d", &w[0], &w[1], &w[2]) == 3) {
                    if (w[0] >= 0 && w[0] < NPT) pieceTheme = w[0];
                    if (w[1] >= 0 && w[1] < NCOACH) coachIdx = w[1];
                    if (w[2] >= 0 && w[2] < 7) coachElo = w[2];
                }
            }
        }
    }
    fclose(f);
}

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

static void drawStar(float cx, float cy, float r, Col c) {
    std::vector<SDL_Vertex> v;
    SDL_FPoint p[10];
    for (int i = 0; i < 10; i++) {
        float a = -1.5707963f + i * 0.6283185f, rr = (i & 1) ? r * 0.45f : r;
        p[i] = {cx + rr * cosf(a), cy + rr * sinf(a)};
    }
    for (int i = 0; i < 10; i++) addTri(v, {cx, cy}, p[i], p[(i + 1) % 10], c);
    flushTris(v);
}

static void drawLine(float x0, float y0, float x1, float y1, float th, Col c) {
    float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy);
    if (l < 0.01f) return;
    float nx = -dy / l * th / 2, ny = dx / l * th / 2;
    std::vector<SDL_Vertex> v;
    addTri(v, {x0 + nx, y0 + ny}, {x0 - nx, y0 - ny}, {x1 - nx, y1 - ny}, c);
    addTri(v, {x0 + nx, y0 + ny}, {x1 - nx, y1 - ny}, {x1 + nx, y1 + ny}, c);
    flushTris(v);
}

static void drawCheck(float cx, float cy, float s, Col c) {
    drawLine(cx - s * 0.55f, cy + s * 0.05f, cx - s * 0.15f, cy + s * 0.45f, s * 0.28f, c);
    drawLine(cx - s * 0.15f, cy + s * 0.45f, cx + s * 0.6f, cy - s * 0.4f, s * 0.28f, c);
}

// ------------------------------------------------------------------ fonts (per language script)

static const int FONT_PT[6] = {40, 30, 25, 20, 15, 19};
static TTF_Font* fontCache[4][6];

#ifdef __SWITCH__
static PlFontData sharedFont[4];
static bool sharedGot[4];
#endif

static TTF_Font* openFontSrc(int src, int pt, bool bold = false) {
#ifdef __SWITCH__
    if (src > 0) {
        static const PlSharedFontType types[4] = {PlSharedFontType_Standard, PlSharedFontType_Standard,
                                                  PlSharedFontType_ChineseSimplified, PlSharedFontType_KO};
        if (!sharedGot[src]) {
            if (R_FAILED(plGetSharedFontByType(&sharedFont[src], types[src]))) return nullptr;
            sharedGot[src] = true;
        }
        return TTF_OpenFontRW(SDL_RWFromMem(sharedFont[src].address, sharedFont[src].size), 1, pt);
    }
#else
    if (src > 0) {
        static const int ttcIndex[4] = {0, 0, 2, 1}; // Noto Sans CJK TTC: JP, KR, SC
        TTF_Font* f = TTF_OpenFontIndex("/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc", pt, ttcIndex[src]);
        if (f) return f;
    }
#endif
    if (bold) return TTF_OpenFontRW(SDL_RWFromConstMem(FONT_INTER_B, (int)FONT_INTER_B_LEN), 0, pt);
    return TTF_OpenFontRW(SDL_RWFromConstMem(FONT_INTER, (int)FONT_INTER_LEN), 0, pt);
}

static TTF_Font* getFont(int src, int idx) {
    if (!fontCache[src][idx]) fontCache[src][idx] = openFontSrc(src, FONT_PT[idx], idx == 0 || idx == 1 || idx == 2 || idx == 5);
    return fontCache[src][idx];
}

static void applyLanguage(int i) {
    langIdx = (i % NLANGS + NLANGS) % NLANGS;
    int src = LANGS[langIdx].fontSrc;
    fTitle = getFont(src, 0); fBig = getFont(src, 1); fMid = getFont(src, 2);
    fSml = getFont(src, 3); fTiny = getFont(src, 4); fBtn = getFont(src, 5);
}

// ------------------------------------------------------------------ text

struct TexEntry { SDL_Texture* t; int w, h; };
static std::map<std::string, TexEntry> tcache;

static int drawText(TTF_Font* f, const std::string& s, int x, int y, Col c, int align = 0, int maxW = 0) {
    if (!f || s.empty()) return 0;
    char key[64];
    snprintf(key, sizeof key, "%p|%02x%02x%02x|", (void*)f, c.r, c.g, c.b);
    std::string k = std::string(key) + s;
    auto it = tcache.find(k);
    if (it == tcache.end()) {
        if (tcache.size() > 500) {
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
    if (maxW > 0 && e.w > maxW) d.w = maxW; // squeeze long translations to fit
    if (align == 1) d.x = x - d.w / 2;
    else if (align == 2) d.x = x - d.w;
    SDL_RenderCopy(R, e.t, nullptr, &d);
    return d.w;
}

static int textH(TTF_Font* f) { return f ? TTF_FontHeight(f) : 0; }
static int textW(TTF_Font* f, const std::string& s) {
    int w = 0, h = 0;
    if (f && !s.empty()) TTF_SizeUTF8(f, s.c_str(), &w, &h);
    return w;
}

// ------------------------------------------------------------------ pieces (Lichess cburnett art, embedded PNGs)

static const char* PT_NAMES[NPT] = {"Classic", "Neon", "Gold", "Ice & Fire", "Wood", "Candy", "Glass"};
struct PTDef { Col wl, wh, bl, bh; float walpha; };
static const PTDef PTDEFS[NPT] = {
    {{0, 0, 0, 255}, {255, 255, 255, 255}, {0, 0, 0, 255}, {255, 255, 255, 255}, 1.0f},
    {{6, 36, 70, 255}, {110, 242, 255, 255}, {44, 4, 52, 255}, {255, 80, 224, 255}, 1.0f},
    {{74, 50, 8, 255}, {255, 226, 120, 255}, {10, 10, 14, 255}, {200, 200, 218, 255}, 1.0f},
    {{16, 44, 92, 255}, {206, 238, 255, 255}, {74, 8, 0, 255}, {255, 140, 50, 255}, 1.0f},
    {{74, 42, 16, 255}, {246, 216, 164, 255}, {32, 14, 6, 255}, {160, 98, 54, 255}, 1.0f},
    {{150, 44, 98, 255}, {255, 218, 238, 255}, {18, 62, 112, 255}, {120, 218, 255, 255}, 1.0f},
    {{34, 58, 84, 255}, {238, 247, 255, 255}, {8, 14, 24, 255}, {120, 150, 180, 255}, 0.82f},
};
static SDL_Texture* pieceTex[NPT][2][7]; // [theme][0=white 1=black][1..6 = P N B R Q K]

static void buildPieces() {
    for (int c = 0; c < 2; c++)
        for (int t = 1; t <= 6; t++) {
            const PieceBlob& pb = PIECE_BLOBS[c * 6 + (t - 1)];
            int w = 0, h = 0, n = 0;
            unsigned char* px = stbi_load_from_memory(pb.d, (int)pb.n, &w, &h, &n, 4);
            for (int th = 0; th < NPT; th++) {
                pieceTex[th][c][t] = nullptr;
                if (!px) continue;
                std::vector<unsigned char> q(px, px + (size_t)w * h * 4);
                if (th > 0) {
                    const PTDef& d = PTDEFS[th];
                    Col lo = c ? d.bl : d.wl, hi = c ? d.bh : d.wh;
                    for (int i = 0; i < w * h; i++) {
                        unsigned char* p = &q[i * 4];
                        float lum = (0.30f * p[0] + 0.59f * p[1] + 0.11f * p[2]) / 255.f;
                        if (c) lum = powf(lum, 0.85f);
                        p[0] = (unsigned char)(lo.r + (hi.r - lo.r) * lum);
                        p[1] = (unsigned char)(lo.g + (hi.g - lo.g) * lum);
                        p[2] = (unsigned char)(lo.b + (hi.b - lo.b) * lum);
                        if (!c) p[3] = (unsigned char)(p[3] * d.walpha);
                    }
                }
                SDL_Texture* tex = SDL_CreateTexture(R, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, w, h);
                SDL_UpdateTexture(tex, nullptr, q.data(), w * 4);
                SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
                SDL_SetTextureScaleMode(tex, SDL_ScaleModeBest);
                pieceTex[th][c][t] = tex;
            }
            if (px) stbi_image_free(px);
        }
}

static void drawPieceT(int theme, int color, int type, float x, float y, float size, int alpha = 255, bool shadow = true, double angle = 0) {
    SDL_Texture* t = pieceTex[theme][color][type];
    if (!t) return;
    SDL_FRect d = {x, y, size, size};
    if (shadow) {
        SDL_SetTextureColorMod(t, 0, 0, 0);
        SDL_SetTextureAlphaMod(t, (Uint8)(alpha * 70 / 255));
        SDL_FRect s = {x + size * 0.02f, y + size * 0.05f, size, size};
        SDL_RenderCopyExF(R, t, nullptr, &s, angle, nullptr, SDL_FLIP_NONE);
    }
    SDL_SetTextureColorMod(t, 255, 255, 255);
    SDL_SetTextureAlphaMod(t, (Uint8)alpha);
    SDL_RenderCopyExF(R, t, nullptr, &d, angle, nullptr, SDL_FLIP_NONE);
    SDL_SetTextureAlphaMod(t, 255);
}

static void drawPiece(int color, int type, float x, float y, float size, int alpha = 255, bool shadow = true, double angle = 0) {
    drawPieceT(pieceTheme, color, type, x, y, size, alpha, shadow, angle);
}

// ------------------------------------------------------------------ off-screen surfaces (for the 180-degree tabletop view)

static SDL_Texture* rtStrip = nullptr;
static SDL_Texture* rtPromo = nullptr;

static SDL_Texture* getRT(SDL_Texture*& slot, int w, int h) {
    if (!slot) {
        slot = SDL_CreateTexture(R, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, w, h);
        if (slot) SDL_SetTextureBlendMode(slot, SDL_BLENDMODE_BLEND);
    }
    return slot;
}
static void beginRT(SDL_Texture* t) {
    SDL_SetRenderTarget(R, t);
    SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(R, 0, 0, 0, 0);
    SDL_RenderClear(R);
    SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND);
}
static void endRT(SDL_Texture* t, float x, float y, int w, int h, double angle) {
    SDL_SetRenderTarget(R, nullptr);
    SDL_FRect d = {x, y, (float)w, (float)h};
    SDL_RenderCopyExF(R, t, nullptr, &d, angle, nullptr, SDL_FLIP_NONE);
}

#include "people.h"

// ------------------------------------------------------------------ bots

struct Bot { const char* name; int elo; int depth, noise, rnd; Col col; };
static const Bot BOTS[] = {
    {"Milo",  100, 1, 900, 100, {255, 143, 171, 255}},
    {"Zoe",      200, 1, 800, 75,  {255, 183, 94, 255}},
    {"Toby",     300, 1, 600, 50,  {246, 222, 96, 255}},
    {"Nelson",   400, 1, 450, 30,  {170, 217, 112, 255}},
    {"Lily",     500, 1, 320, 15,  {104, 214, 170, 255}},
    {"Omar",     600, 1, 200, 5,   {96, 200, 226, 255}},
    {"Emma",     700, 2, 320, 0,   {110, 168, 255, 255}},
    {"Diego",    800, 2, 220, 0,   {156, 140, 255, 255}},
    {"Sofia",    900, 2, 140, 0,   {205, 132, 245, 255}},
    {"Max",     1000, 3, 130, 0,   {255, 128, 204, 255}},
    {"Ivan",    1200, 3, 25,  0,   {255, 118, 108, 255}},
    {"Vera",    1600, 4, 0,   0,   {233, 84, 84, 255}},
};
static const int NBOTS = 12;

static const int COACH_BOT[7] = {0, 2, 4, 6, 8, 10, 11};
static void drawAvatar(float cx, float cy, float r, int bi) { drawPortrait(cx, cy, r, bi, 0); }
static bool dragOn = false, dragMoved = false, dragWasSel = false, skipAnimOnce = false;
static int dragSq = -1, dragX = 0, dragY = 0, dragSX = 0, dragSY = 0;

// ------------------------------------------------------------------ game state


// ------------------------------------------------------------------ sound effects (synthesised, no asset files)
enum Sfx { SFX_MOVE, SFX_CAPTURE, SFX_CHECK, SFX_WIN, SFX_LOSE, SFX_DRAW, SFX_GOOD, SFX_BAD, SFX_LEVEL, SFX_TICK, SFX_COUNT };
static SDL_AudioDeviceID audioDev = 0;
static std::vector<Sint16> sfxBuf[SFX_COUNT];
static const int AUDIO_HZ = 22050;

struct NoteSpec { float f0, f1; int ms; float vol; int wave; }; // wave: 0 sine, 1 square, 2 noise
static void synthNotes(std::vector<Sint16>& out, std::initializer_list<NoteSpec> notes) {
    uint32_t rs = 12345;
    for (const NoteSpec& n : notes) {
        int N = AUDIO_HZ * n.ms / 1000;
        float ph = 0;
        for (int i = 0; i < N; i++) {
            float t = (float)i / N;
            float f = n.f0 + (n.f1 - n.f0) * t;
            ph += 6.2831853f * f / AUDIO_HZ;
            float env = (i < 60 ? i / 60.0f : 1.0f) * expf(-3.2f * t);
            float v;
            if (n.wave == 2) { rs = rs * 1664525u + 1013904223u; v = ((rs >> 16) & 0x7fff) / 16384.0f - 1.0f; }
            else if (n.wave == 1) v = sinf(ph) > 0 ? 0.6f : -0.6f;
            else v = sinf(ph) + 0.35f * sinf(2 * ph);
            out.push_back((Sint16)(v * env * n.vol * 9000));
        }
    }
}
static void initAudio() {
    synthNotes(sfxBuf[SFX_MOVE], {{520, 260, 60, 1.0f, 0}, {1400, 900, 18, 0.35f, 2}});
    synthNotes(sfxBuf[SFX_CAPTURE], {{300, 90, 120, 1.2f, 0}, {900, 300, 60, 0.7f, 2}});
    synthNotes(sfxBuf[SFX_CHECK], {{740, 740, 90, 0.9f, 0}, {988, 988, 150, 0.9f, 0}});
    synthNotes(sfxBuf[SFX_WIN], {{523, 523, 110, 0.9f, 0}, {659, 659, 110, 0.9f, 0}, {784, 784, 110, 0.9f, 0}, {1047, 1047, 330, 1.0f, 0}});
    synthNotes(sfxBuf[SFX_LOSE], {{392, 392, 160, 0.9f, 0}, {330, 330, 160, 0.9f, 0}, {262, 262, 380, 0.9f, 0}});
    synthNotes(sfxBuf[SFX_DRAW], {{440, 440, 150, 0.8f, 0}, {440, 440, 260, 0.6f, 0}});
    synthNotes(sfxBuf[SFX_GOOD], {{988, 988, 80, 0.8f, 0}, {1319, 1319, 220, 0.9f, 0}});
    synthNotes(sfxBuf[SFX_BAD], {{150, 110, 220, 0.9f, 1}});
    synthNotes(sfxBuf[SFX_LEVEL], {{523, 523, 80, 0.8f, 0}, {659, 659, 80, 0.8f, 0}, {784, 784, 80, 0.8f, 0}, {1047, 1047, 80, 0.8f, 0}, {1319, 1319, 300, 1.0f, 0}});
    synthNotes(sfxBuf[SFX_TICK], {{1500, 1500, 20, 0.6f, 0}});
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return;
    SDL_AudioSpec want, have;
    SDL_zero(want);
    want.freq = AUDIO_HZ; want.format = AUDIO_S16SYS; want.channels = 1; want.samples = 1024; want.callback = nullptr;
    audioDev = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    if (audioDev) SDL_PauseAudioDevice(audioDev, 0);
}
static void playSfx(int id) {
    if (!soundOn || !audioDev || id < 0 || id >= SFX_COUNT || sfxBuf[id].empty()) return;
    if (SDL_GetQueuedAudioSize(audioDev) > (Uint32)AUDIO_HZ * 2) SDL_ClearQueuedAudio(audioDev);
    SDL_QueueAudio(audioDev, sfxBuf[id].data(), (Uint32)(sfxBuf[id].size() * sizeof(Sint16)));
}

// ------------------------------------------------------------------ particles, toasts, animated background, XP
struct Part { float x, y, vx, vy, life, max, size; Col c; bool rect; bool glow = false; };
static std::vector<Part> parts;
static void spawnBurst(float x, float y, int n, Col c, float speed = 260) {
    for (int i = 0; i < n; i++) {
        float a = (float)(rngNext() % 6283) / 1000.0f, sp = speed * (0.35f + (rngNext() % 100) / 100.0f);
        parts.push_back({x, y, cosf(a) * sp, sinf(a) * sp - 60, 0.0f, 0.55f + (rngNext() % 50) / 100.0f, 3.0f + (rngNext() % 4), c, false});
    }
}
static void spawnConfetti(float x0, float x1, int n) {
    static const Col cols[6] = {{255, 214, 64, 255}, {255, 120, 120, 255}, {110, 200, 255, 255}, {160, 230, 110, 255}, {220, 140, 255, 255}, {255, 160, 70, 255}};
    for (int i = 0; i < n; i++)
        parts.push_back({x0 + (x1 - x0) * (rngNext() % 1000) / 1000.0f, -10.0f - (rngNext() % 200), ((int)(rngNext() % 200) - 100) * 0.6f, 120.0f + rngNext() % 160, 0.0f, 2.4f + (rngNext() % 100) / 100.0f, 7.0f + rngNext() % 5, cols[rngNext() % 6], true});
}
static Uint32 lastFrameT = 0;
static void updateParticles() {
    Uint32 now = SDL_GetTicks();
    float dt = lastFrameT ? std::min(0.05f, (now - lastFrameT) / 1000.0f) : 0.016f;
    lastFrameT = now;
    for (auto& p : parts) { p.life += dt; if (p.life < 0) continue; p.x += p.vx * dt; p.y += p.vy * dt; p.vy += (p.rect ? 90.0f : 420.0f) * dt; }
    parts.erase(std::remove_if(parts.begin(), parts.end(), [](const Part& p) { return p.life >= p.max; }), parts.end());
}
static void drawParticles() {
    for (auto& p : parts) {
        float k = 1.0f - p.life / p.max;
        int a = (int)(255 * std::min(1.0f, k * 2.0f));
        if (p.life < 0) continue;
        if (p.glow) { SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_ADD); fillCircle(p.x, p.y, p.size * (0.5f + k) * 1.6f, p.c, a / 3); fillCircle(p.x, p.y, p.size * (0.3f + k * 0.5f), {255, 255, 255, 255}, a); SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND); continue; }
        if (p.rect) fillRect(p.x, p.y, p.size, p.size * 1.5f, p.c, a);
        else fillCircle(p.x, p.y, p.size * (0.4f + k * 0.6f), p.c, a);
    }
}

struct Toast { std::string title, sub; };
static std::vector<Toast> toastQ;
static Uint32 toastT0 = 0;
static void pushToast(const std::string& t, const std::string& sub = "") { toastQ.push_back({t, sub}); }
static void drawToast() {
    if (toastQ.empty()) return;
    Uint32 now = SDL_GetTicks();
    if (!toastT0) toastT0 = now;
    float t = (now - toastT0) / 1000.0f, total = 3.2f;
    if (t >= total) { toastQ.erase(toastQ.begin()); toastT0 = 0; return; }
    float slide = t < 0.35f ? t / 0.35f : (t > total - 0.35f ? (total - t) / 0.35f : 1.0f);
    slide = 1 - (1 - slide) * (1 - slide);
    const Toast& q = toastQ[0];
    float w = 440, h = q.sub.empty() ? 64 : 84, x = W / 2 - w / 2, y = -h + (h + 14) * slide;
    softShadow(x, y, w, h, 18, 5);
    roundRect(x, y, w, h, 18, {30, 29, 27, 250});
    roundRect(x, y, 8, h, 4, C_GREEN);
    drawStar(x + 40, y + h / 2, 18, C_AMBER);
    drawText(fMid, q.title, (int)x + 74, (int)y + (q.sub.empty() ? 16 : 12), C_TEXT, 0, (int)w - 90);
    if (!q.sub.empty()) drawText(fSml, q.sub, (int)x + 74, (int)y + 48, C_DIM, 0, (int)w - 90);
}

static int levelOf(int x) { int l = 1; while (x >= 50 * l * l) l++; return l; }
static float levelFrac(int x) { int l = levelOf(x), lo = 50 * (l - 1) * (l - 1), hi = 50 * l * l; return (float)(x - lo) / (hi - lo); }
static int solvedTotal() { int n = 0; for (char c : pzSolved) n += c ? 1 : 0; return n; }
static int lessonsTotal() { int n = 0; for (char c : lsSolved) n += c ? 1 : 0; return n; }

static void unlockAch(int i) {
    if (achMask & (1 << i)) return;
    achMask |= (1 << i);
    std::string raw = tr(S_A0 + i);
    size_t bar = raw.find('|');
    pushToast(tr(S_ACHUNLOCK), bar == std::string::npos ? raw : raw.substr(0, bar));
    playSfx(SFX_LEVEL);
    spawnBurst(W / 2.0f, 40, 26, C_AMBER, 300);
}
static void checkAch() {
    if (solvedTotal() >= 10) unlockAch(3);
    if (solvedTotal() >= 50) unlockAch(4);
    if (curStreak() >= 3) unlockAch(5);
    if (rushBest >= 10) unlockAch(6);
    if (lessonsTotal() >= NLESSONS) unlockAch(7);
}
static void addXP(int n) {
    if (n <= 0) return;
    int before = levelOf(xp);
    xp += n;
    int after = levelOf(xp);
    if (after > before) { pushToast(tr(S_LEVELUP), trf(S_LEVEL, std::to_string(after))); playSfx(SFX_LEVEL); spawnConfetti(300, 980, 60); }
    checkAch();
}

enum Screen { SCR_MENU, SCR_GAME, SCR_SETTINGS, SCR_LEARN, SCR_PLIST, SCR_LLIST, SCR_PUZZLE, SCR_PROFILE, SCR_COACHES };
static Screen screen = SCR_MENU;
static int menuSel = 6;
static int botIdx = 6;

struct Game {
    std::vector<Pos> hist;
    std::vector<Move> mv;
    std::vector<std::string> san;
    std::vector<int> hm;
    bool humanWhite = true;
    bool two = false;       // two humans on one console
    int result = 0;         // 0 ongoing, 1 white wins, 2 black wins, 3 draw
    int reasonId = -1;      // Str id of the game-end reason
    int gen = 0;
    int ms[2] = {0, 0};     // clocks (white, black) in ms; ms0 == 0 means no clock
    int ms0 = 0;
    bool rewarded = false;  // XP / stats already granted for this game
    int fbQ = -1, fbPly = -1, fbLoss = 0; // coach review of the human's last analysed move
    bool coachGame = false;                // opponent is the chosen coach persona
    std::string cmsg, csub;                // coach speech + reason shown in the panel card
    int cmQ = -1, cmWho = 0, cmMood = 0;   // quality (-1 none, -2 game over), who spoke (0 you, 1 coach), portrait mood
};
static Game G;
static bool fxOn = true;                       // sounds + particles (off in screenshot mode)
static bool pendOn = false; static Pos pendPos; static Move pendMove = {0, 0, 0}; static int pendPly = 0;
static SDL_Rect sqRect(int sq);

// ------------------------------------------------------------------ V7 effects: rings, sparks, shake, flash, combo, splash
struct Ring { float x, y, delay, life, max, r1; Col c; float th; };
static std::vector<Ring> rings;
static void spawnRing(float x, float y, float r1, Col c, float delay = 0, float max = 0.55f, float th = 5) { if (fxOn) rings.push_back({x, y, delay, 0, max, r1, c, th}); }
static void spawnSparks(float x, float y, int n, Col c, float delay = 0) {
    if (!fxOn) return;
    for (int i = 0; i < n; i++) {
        float a = (float)(rngNext() % 6283) / 1000.0f, sp = 120.0f + rngNext() % 340;
        Part p = {x, y, cosf(a) * sp, sinf(a) * sp - 40, -delay, 0.5f + (rngNext() % 60) / 100.0f, 3.0f + (rngNext() % 3), c, false}; p.glow = true;
        parts.push_back(p);
    }
}
static Uint32 shakeT0 = 0; static float shakeAmp = 0;
static Uint32 flashT0 = 0; static Col flashC = {255, 255, 255, 255}; static int flashMax = 0; static float flashLen = 0.4f;
static void fxShake(float a) { if (fxOn) { shakeT0 = SDL_GetTicks(); shakeAmp = a; } }
static void fxFlash(Col c, int a, float len = 0.4f) { if (fxOn) { flashT0 = SDL_GetTicks(); flashC = c; flashMax = a; flashLen = len; } }
static Uint32 splashT0 = 0; static bool splashOn = false;
static void splashStart() { splashOn = true; splashT0 = SDL_GetTicks(); }
static bool splashActive() { return splashOn && (SDL_GetTicks() - splashT0) < 3400; }
static Uint32 goT0 = 0; static int goSeen = -1;

static void gradRectH(float x, float y, float w, float h, Col l, Col r) {
    SDL_Vertex v[6];
    SDL_FPoint p[4] = {{x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}};
    Col cc[4] = {l, r, r, l};
    int idx[6] = {0, 1, 2, 0, 2, 3};
    for (int i = 0; i < 6; i++) { v[i].position = p[idx[i]]; v[i].color = cc[idx[i]]; v[i].tex_coord = {0, 0}; }
    SDL_RenderGeometry(R, nullptr, v, 6, nullptr, 0);
}
static void rays(float cx, float cy, float len, int n, float rot, Col c, int a) {
    SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_ADD);
    std::vector<SDL_Vertex> v;
    for (int i = 0; i < n; i++) {
        float a0 = rot + 6.2831853f * i / n, a1 = a0 + 3.1415926f / n * 0.8f;
        SDL_Vertex t[3];
        t[0].position = {cx, cy}; t[0].color = {c.r, c.g, c.b, (Uint8)a};
        t[1].position = {cx + len * cosf(a0), cy + len * sinf(a0)}; t[1].color = {c.r, c.g, c.b, 0};
        t[2].position = {cx + len * cosf(a1), cy + len * sinf(a1)}; t[2].color = {c.r, c.g, c.b, 0};
        for (auto& q : t) { q.tex_coord = {0, 0}; v.push_back(q); }
    }
    flushTris(v);
    SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND);
}
static void glowDot(float x, float y, float r, Col c, int a) {
    SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_ADD);
    for (int i = 3; i >= 1; i--) fillCircle(x, y, r * i / 2.0f, c, a / (i * 2));
    SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND);
}
static void sparkle(float x, float y, float r, Col c, int a) {
    SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_ADD);
    drawLine(x - r, y, x + r, y, 1.6f, {c.r, c.g, c.b, (Uint8)a});
    drawLine(x, y - r, x, y + r, 1.6f, {c.r, c.g, c.b, (Uint8)a});
    fillCircle(x, y, r * 0.35f, {255, 255, 255, 255}, a);
    SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND);
}
static void drawRings() {
    Uint32 now = SDL_GetTicks(); static Uint32 last = 0;
    float dt = last ? std::min(0.05f, (now - last) / 1000.0f) : 0.016f; last = now;
    for (auto& r : rings) r.life += dt - (r.delay > 0 ? 0 : 0);
    for (auto& r : rings) {
        float t = r.life - r.delay;
        if (t < 0) continue;
        float k = t / r.max; if (k > 1) continue;
        float e = 1 - (1 - k) * (1 - k);
        SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_ADD);
        ringCircle(r.x, r.y, 8 + r.r1 * e, std::max(1.5f, r.th * (1 - k)), r.c, (int)(220 * (1 - k)));
        SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND);
    }
    rings.erase(std::remove_if(rings.begin(), rings.end(), [](const Ring& r) { return r.life - r.delay > r.max; }), rings.end());
}

static void drawBackground() {
    float t = SDL_GetTicks() / 1000.0f;
    Col ac = C_GREEN;
    fillCircle(180 + 90 * sinf(t * 0.13f), 150 + 60 * cosf(t * 0.11f), 330, ac, 30);
    fillCircle(1120 + 80 * cosf(t * 0.09f), 600 + 50 * sinf(t * 0.14f), 300, ac, 26);
    for (int i = 0; i < 9; i++) {
        float sp = 14.0f + (i * 7) % 11, size = 70.0f + (i * 37) % 60;
        float y = (float)H + 90 - fmodf(t * sp + i * 131.0f, (float)H + 180.0f);
        float x = 40.0f + (i * 149) % (W - 80) + 22.0f * sinf(t * 0.4f + i);
        drawPiece(i & 1, 1 + (i * 5) % 6, x, y, size, 30, false, 14.0 * sin(t * 0.3 + i));
    }
    if (fxOn) {
        for (int i = 0; i < 34; i++) {
            float x = (float)((i * 7919) % W), y = (float)((i * 104729) % H);
            float tw = 0.5f + 0.5f * sinf(t * (0.6f + (i % 5) * 0.25f) + i * 1.7f);
            if (tw > 0.55f) sparkle(x, y, 2.0f + 3.5f * tw, i % 3 == 0 ? ac : Col{255, 255, 255, 255}, (int)(120 * tw));
        }
        float ph = fmodf(t, 9.0f);
        if (ph < 0.9f) {
            float k = ph / 0.9f, sx = 1100 - 700 * k, sy = 40 + 260 * k;
            SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_ADD);
            for (int i = 0; i < 12; i++) drawLine(sx + i * 9.0f, sy - i * 5.2f, sx + (i + 1) * 9.0f, sy - (i + 1) * 5.2f, 3.0f - i * 0.2f, {255, 255, 255, (Uint8)((12 - i) * 14 * (1 - k))});
            SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND);
        }
    }
}


static int selSq = -1;
static std::vector<Move> selMoves;
static bool hintValid = false;
static int hintFrom = -1;            // learn tab: first-level hint highlights only the piece to move
static int starSq = -1;              // lesson target square
static bool taskInternal = false;    // true while the app itself plays a scripted move
static void taskTry(const Move& m);
static Move hintMv = {0, 0, 0};
static std::string hintSan;
static int cursorSq = 52;
static bool showCursor = false;
static bool running = true;

// promotion popup
static bool promoOpen = false;
static std::vector<Move> promoMoves; // ordered Q R B N
static int promoSel = 0;

// move animation
struct Anim { bool on = false; int from = 0, to = 0; Uint32 t0 = 0; };
static Anim anim;

struct RevItem { int q = 0, loss = 0, rsn = 0, rarg = 0; std::string better; Move bm; };
static bool reviewing = false;
static int revPly = 0;
static std::vector<RevItem> rev;
static std::vector<SDL_atomic_t> revFlag;
static SDL_Thread* revTh = nullptr;
static SDL_atomic_t revCancel;
static void stopReview();
static const Pos& cur() { return reviewing ? G.hist[revPly] : G.hist.back(); }

static bool isFlipped() {
    if (G.two) return orient == OR_AUTO && !cur().wtm;
    return !G.humanWhite;
}
static bool tabletop() { return G.two && orient == OR_TABLE; }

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
    G.result = 0; G.reasonId = -1;
    std::vector<Move> ms;
    legalMoves(p, ms);
    if (ms.empty()) {
        if (inCheck(p)) { G.result = p.wtm ? 2 : 1; G.reasonId = S_MATE; }
        else { G.result = 3; G.reasonId = S_STALE; }
        return;
    }
    if (insufficient(p)) { G.result = 3; G.reasonId = S_INSUFF; return; }
    if (G.hm.back() >= 100) { G.result = 3; G.reasonId = S_FIFTY; return; }
    int cnt = 0;
    for (auto& h : G.hist) if (sameRep(h, p)) cnt++;
    if (cnt >= 3) { G.result = 3; G.reasonId = S_THREEFOLD; }
}

static void clearSel() { selSq = -1; selMoves.clear(); promoOpen = false; promoMoves.clear(); }

static void newGame() {
    stopReview();
    G.hist.clear(); G.mv.clear(); G.san.clear(); G.hm.clear();
    G.hist.push_back(startPos());
    G.hm.push_back(0);
    G.gen++;
    G.ms0 = CLOCK_MS[clockIdx]; G.ms[0] = G.ms[1] = G.ms0;
    G.rewarded = false; G.fbQ = -1; G.fbPly = -1; pendOn = false; G.cmsg.clear(); G.csub.clear(); G.cmQ = -1; G.cmMood = 0;
    clearSel();
    hintValid = false;
    hintFrom = -1;
    anim.on = false;
    cursorSq = (G.two || G.humanWhite) ? 52 : 12;
    updateResult();
}

static void playMove(const Move& m) {
    if (screen == SCR_PUZZLE && !taskInternal) { taskTry(m); return; }
    hintFrom = -1;
    const Pos& p = cur();
    bool isCap = p.b[m.to] != 0 || (abs(p.b[m.from]) == 1 && (m.from % 8) != (m.to % 8));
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
    bool slide = !(G.two && orient == OR_AUTO) && !skipAnimOnce; skipAnimOnce = false;   // the board turns around in auto-flip, so no slide there
    anim.on = slide; anim.from = m.from; anim.to = m.to; anim.t0 = SDL_GetTicks();
    updateResult();
    if (fxOn && (screen == SCR_GAME || screen == SCR_PUZZLE)) {
        playSfx(inCheck(cur()) ? SFX_CHECK : isCap ? SFX_CAPTURE : SFX_MOVE);
        SDL_Rect r = sqRect(m.to); float cx = r.x + SQ / 2.0f, cy = r.y + SQ / 2.0f;
        if (isCap) {
            spawnBurst(cx, cy, 16, p.wtm ? Col{240, 240, 236, 255} : Col{70, 68, 64, 255});
            spawnSparks(cx, cy, 20, C_AMBER, 0.15f);
            spawnRing(cx, cy, SQ * 1.25f, {255, 255, 255, 255}, 0.18f, 0.45f, 5);
            fxShake(abs(p.b[m.to]) >= 5 ? 8.f : 3.5f);
        } else spawnRing(cx, cy, SQ * 0.8f, C_GREEN, 0.2f, 0.45f, 4);
        if (inCheck(cur()) && G.result == 0) { fxFlash({230, 50, 50, 255}, 70, 0.5f); fxShake(5.f); spawnRing(cx, cy, SQ * 1.6f, C_RED, 0.2f, 0.6f, 6); }
        if (G.result != 0 && G.result != 3 && inCheck(cur())) {
            fxFlash({255, 255, 255, 255}, 170, 0.7f); fxShake(11.f);
            spawnSparks(cx, cy, 50, C_AMBER, 0.2f);
            for (int i = 0; i < 3; i++) spawnRing(cx, cy, SQ * (2.0f + i), i == 1 ? C_AMBER : Col{255, 255, 255, 255}, 0.2f + i * 0.12f, 0.8f, 7);
        }
    }
}

static bool humanTurn() { return G.result == 0 && (G.two || cur().wtm == G.humanWhite); }
static bool botTurn() { return !G.two && G.result == 0 && cur().wtm != G.humanWhite; }

static void undo() {
    int n = (int)G.hist.size();
    int target = -1;
    if (G.two) target = n - 2;
    else for (int i = n - 2; i >= 0; i--)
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
    bool analyze = false; Pos anPos; Move anMove = {0, 0, 0}; int anPly = 0, q = -1, loss = 0, rsn = 0, rarg = 0; std::string better;
    bool selfAn = false; int selfQ = -1;
    SDL_atomic_t done;
    SDL_Thread* th = nullptr;
    Uint32 start = 0;
};
static Job J;

// coach review: how much worse was the played move than the best one (depth-3 search, centipawns) + a reason
static int pieceValC(int t) { static const int v[7] = {0, 1, 3, 3, 5, 9, 100}; return v[t < 0 ? -t : t]; }
struct AnRes { int q = 0, loss = 0, rsn = 0, rarg = 0; std::string better; Move bm; };
static AnRes analyzeFull(const Pos& p, const Move& m) {
    AnRes a;
    std::vector<Move> ms; legalMoves(p, ms);
    int best = -1000000, played = -1000000; Move bm = ms.empty() ? m : ms[0];
    for (auto& x : ms) {
        int sc = -nega(makeMove(p, x), 2, -100000, 100000, 1);
        sc = std::max(-3000, std::min(3000, sc));
        if (sc > best) { best = sc; bm = x; }
        if (x.from == m.from && x.to == m.to && x.promo == m.promo) played = sc;
    }
    a.bm = bm;
    a.loss = std::max(0, best - played);
    a.loss = std::min(a.loss, 5000);
    a.q = a.loss <= 8 ? 0 : a.loss <= 30 ? 1 : a.loss <= 70 ? 2 : a.loss <= 150 ? 3 : a.loss <= 320 ? 4 : 5;
    if (a.q >= 3) {
        auto mated = [](const Pos& n) { std::vector<Move> t; legalMoves(n, t); return t.empty() && inCheck(n); };
        Pos nb = makeMove(p, bm);
        bool bestMates = mated(nb);
        Pos n = makeMove(p, m);
        std::vector<Move> rep; legalMoves(n, rep);
        bool allowsMate = false; int hang = 0;
        for (auto& r : rep) {
            Pos n2 = makeMove(n, r);
            if (mated(n2)) allowsMate = true;
            int cap = n.b[r.to] < 0 ? -n.b[r.to] : n.b[r.to];
            if (cap >= 2 && cap < 6) {
                int att = n.b[r.from] < 0 ? -n.b[r.from] : n.b[r.from];
                std::vector<Move> t; legalMoves(n2, t);
                bool recap = false; for (auto& x : t) if (x.to == r.to) recap = true;
                if ((!recap || pieceValC(cap) > pieceValC(att)) && pieceValC(cap) > pieceValC(hang)) hang = cap;
            }
        }
        int capBest = p.b[bm.to] < 0 ? -p.b[bm.to] : p.b[bm.to];
        if (bestMates) a.rsn = 4;
        else if (allowsMate) a.rsn = 2;
        else if (hang) { a.rsn = 1; a.rarg = hang; }
        else if (capBest >= 2 && capBest < 6 && p.b[m.to] == 0) { a.rsn = 3; a.rarg = capBest; }
        else { a.rsn = 0; a.better = toSan(p, bm); }
    }
    return a;
}

static int revFn(void*) {
    for (int i = 0; i < (int)G.mv.size(); i++) {
        if (SDL_AtomicGet(&revCancel)) break;
        if ((i % 2 == 0) != G.humanWhite) continue;
        AnRes a = analyzeFull(G.hist[i], G.mv[i]);
        RevItem& r = rev[i]; r.q = a.q; r.loss = a.loss; r.rsn = a.rsn; r.rarg = a.rarg; r.better = a.better; r.bm = a.bm;
        SDL_AtomicSet(&revFlag[i], 1);
    }
    return 0;
}
static void stopReview() {
    if (revTh) { SDL_AtomicSet(&revCancel, 1); SDL_WaitThread(revTh, nullptr); revTh = nullptr; }
    reviewing = false;
}
static bool revAvailable() { return screen == SCR_GAME && !G.two && coachOn && G.result != 0 && !reviewing && G.mv.size() >= 2; }
static SDL_Rect revBtnRect() { return {BX + 4 * SQ - 175, BY + 4 * SQ + 51, 350, 40}; }
static bool revReady(int i) { return reviewing && i >= 0 && i < (int)revFlag.size() && SDL_AtomicGet(&revFlag[i]); }
static void startReview() {
    stopReview();
    int n = (int)G.mv.size();
    rev.assign(n, RevItem()); revFlag.assign(n, SDL_atomic_t());
    for (auto& f : revFlag) SDL_AtomicSet(&f, 0);
    SDL_AtomicSet(&revCancel, 0);
    anim.on = false; clearSel(); hintValid = false;
    revPly = G.humanWhite ? 0 : 1;
    reviewing = true;
    revTh = SDL_CreateThread(revFn, "review", nullptr);
}
static void revStep(int d) { int n = revPly + 2 * d; if (n >= 0 && n < (int)G.mv.size()) revPly = n; }

static int jobMain(void* p) {
    Job* j = (Job*)p;
    if (j->analyze) { AnRes a = analyzeFull(j->anPos, j->anMove); j->q = a.q; j->loss = a.loss; j->rsn = a.rsn; j->rarg = a.rarg; j->better = a.better; }
    j->res = bestMove(j->pos, j->depth, j->noise, j->rnd);
    if (j->selfAn) { AnRes b = analyzeFull(j->pos, j->res); j->selfQ = b.q; }
    SDL_AtomicSet(&j->done, 1);
    return 0;
}

static void startJob(int kind, int depth, int noise, int rnd) {
    J.active = true; J.kind = kind; J.gen = G.gen; J.pos = cur();
    J.depth = depth; J.noise = noise; J.rnd = rnd;
    J.analyze = (kind == 0 && pendOn); J.q = -1; J.selfAn = (kind == 0 && G.coachGame); J.selfQ = -1;
    if (J.analyze) { J.anPos = pendPos; J.anMove = pendMove; J.anPly = pendPly; }
    pendOn = false;
    SDL_AtomicSet(&J.done, 0);
    J.start = SDL_GetTicks();
    J.th = SDL_CreateThreadWithStackSize(jobMain, "think", 1 << 20, &J);
    if (!J.th) jobMain(&J); // fallback: think on the main thread
}

static bool persLang() { return !strcmp(LANGS[langIdx].code, "en") || !strcmp(LANGS[langIdx].code, "ro"); }
static std::string coachLine(int ci, int idx) { return COACHES[ci].L[!strcmp(LANGS[langIdx].code, "ro") ? 1 : 0][idx]; }
static std::string pieceNameC(int t) { return t == 2 ? tr(S_KNIGHT) : t == 3 ? tr(S_BISHOP) : t == 4 ? tr(S_ROOK) : t == 5 ? tr(S_QUEEN) : tr(S_PAWN); }
static std::string reasonText(int rsn, int rarg, const std::string& better) {
    switch (rsn) {
    case 1: return trf(S_R1, pieceNameC(rarg));
    case 2: return tr(S_R2);
    case 3: return trf(S_R3, pieceNameC(rarg));
    case 4: return tr(S_R4);
    default: return better.empty() ? std::string() : trf(S_R0, better);
    }
}
static std::string qSpeech(int ci, int q, int variant) { return persLang() ? coachLine(ci, 1 + q * 2 + (variant & 1)) : std::string(tr(S_Q0T + 2 * q)); }

static void updateJobs() {
    if (J.active && SDL_AtomicGet(&J.done)) {
        Uint32 minMs = (J.kind == 0) ? 550 : 0;
        if (SDL_GetTicks() - J.start >= minMs) {
            if (J.th) SDL_WaitThread(J.th, nullptr);
            J.th = nullptr;
            J.active = false;
            if (J.gen == G.gen && G.result == 0) {
                if (J.kind == 0 && J.analyze && J.q >= 0) {
                    G.fbQ = J.q; G.fbLoss = J.loss; G.fbPly = J.anPly;
                    G.cmsg = qSpeech(coachIdx, J.q, J.anPly); G.cmQ = J.q; G.cmWho = 0;
                    G.csub = J.q >= 3 ? reasonText(J.rsn, J.rarg, J.better) : std::string();
                    G.cmMood = J.q <= 1 ? 1 : J.q == 2 ? 0 : J.q == 3 ? 3 : 4;
                    if (fxOn) playSfx(J.q <= 1 ? SFX_GOOD : J.q >= 4 ? SFX_BAD : SFX_TICK);
                }
                if (J.kind == 0) {
                    playMove(J.res);
                    if (G.coachGame && J.selfQ >= 3) {
                        G.cmsg = std::string(!strcmp(LANGS[langIdx].code, "ro") ? COACHES[coachIdx].L[1][16 + J.selfQ - 3] : COACHES[coachIdx].L[0][16 + J.selfQ - 3]);
                        G.csub.clear(); G.cmQ = J.selfQ; G.cmWho = 1; G.cmMood = 2;
                    }
                }
                if (J.kind != 0) { hintMv = J.res; hintValid = true; hintSan = toSan(cur(), hintMv); }
            }
        }
    }
    if (screen == SCR_GAME && !J.active && botTurn()) {
        const Bot& b = BOTS[botIdx];
        startJob(0, b.depth, b.noise, b.rnd);
    }
}

static void requestHint() {
    if (screen != SCR_GAME || G.two || !humanTurn() || J.active || promoOpen) return;
    clearSel();
    startJob(1, 4, 0, 0);
}

// ------------------------------------------------------------------ clocks, game-end rewards, opening names

static Uint32 lastClockT = 0;
static void updateClock() {
    Uint32 now = SDL_GetTicks();
    int dt = lastClockT ? (int)std::min<Uint32>(250, now - lastClockT) : 0;
    lastClockT = now;
    if (screen != SCR_GAME || G.ms0 <= 0 || G.result != 0 || G.hist.size() < 3) return;
    int side = cur().wtm ? 0 : 1;
    G.ms[side] -= dt;
    if (G.ms[side] <= 0) {
        G.ms[side] = 0;
        G.result = side == 0 ? 2 : 1;
        G.reasonId = S_TIMEOUT;
        G.gen++;
    }
}

static void updateGameEnd() {
    if (screen != SCR_GAME || G.result == 0 || G.rewarded) return;
    G.rewarded = true;
    if (G.two) {
        unlockAch(8);
        addXP(15);
        if (fxOn) { playSfx(SFX_WIN); spawnConfetti(BX, BX + 8 * SQ, 50); }
        saveSettings();
        return;
    }
    const Bot& b = BOTS[botIdx];
    bool won = G.result != 3 && ((G.result == 1) == G.humanWhite);
    if (G.coachGame) {
        std::string l = coachLine(coachIdx, G.result == 3 ? 15 : won ? 14 : 13);
        G.cmsg = l; G.csub.clear(); G.cmQ = -2; G.cmWho = 1; G.cmMood = G.result == 3 ? 0 : won ? 4 : 1;
    }
    stPlayed++;
    int gain;
    if (G.result == 3) { stDrawn++; gain = 10 + b.elo / 100; if (fxOn) playSfx(SFX_DRAW); }
    else if (won) {
        stWon++; gain = 20 + b.elo / 20 + (G.ms0 > 0 ? 10 : 0);
        unlockAch(0);
        if (b.elo >= 1200) unlockAch(1);
        if (G.reasonId == S_MATE) unlockAch(2);
        if (G.ms0 > 0) unlockAch(9);
        if (fxOn) { playSfx(SFX_WIN); spawnConfetti(BX, BX + 8 * SQ, 70); }
    } else { stLost++; gain = 5; if (fxOn) playSfx(SFX_LOSE); }
    addXP(gain);
    pushToast(trf(S_XPGAIN, std::to_string(gain)));
    saveSettings();
}

struct OpeningDef { const char* seq; const char* name; };
static const OpeningDef OPENINGS[] = {
    {"e2e4", "King's Pawn Opening"}, {"d2d4", "Queen's Pawn Opening"}, {"c2c4", "English Opening"}, {"g1f3", "Reti Opening"},
    {"f2f4", "Bird's Opening"}, {"b2b3", "Nimzo-Larsen Attack"}, {"g2g3", "King's Fianchetto Opening"},
    {"e2e4 e7e5", "King's Pawn Game"}, {"e2e4 e7e5 g1f3", "King's Knight Opening"}, {"e2e4 e7e5 g1f3 b8c6", "King's Knight Opening"},
    {"e2e4 e7e5 g1f3 b8c6 f1b5", "Ruy Lopez"}, {"e2e4 e7e5 g1f3 b8c6 f1b5 a7a6", "Ruy Lopez: Morphy Defense"},
    {"e2e4 e7e5 g1f3 b8c6 f1c4", "Italian Game"}, {"e2e4 e7e5 g1f3 b8c6 f1c4 f8c5", "Giuoco Piano"},
    {"e2e4 e7e5 g1f3 b8c6 f1c4 g8f6", "Two Knights Defense"}, {"e2e4 e7e5 g1f3 b8c6 d2d4", "Scotch Game"},
    {"e2e4 e7e5 g1f3 g8f6", "Petrov's Defense"}, {"e2e4 e7e5 f1c4", "Bishop's Opening"}, {"e2e4 e7e5 f2f4", "King's Gambit"},
    {"e2e4 e7e5 b1c3", "Vienna Game"}, {"e2e4 c7c5", "Sicilian Defense"}, {"e2e4 c7c5 g1f3 d7d6", "Sicilian Defense: Open"},
    {"e2e4 c7c5 g1f3 b8c6", "Sicilian Defense: Old Sicilian"}, {"e2e4 e7e6", "French Defense"}, {"e2e4 c7c6", "Caro-Kann Defense"},
    {"e2e4 d7d5", "Scandinavian Defense"}, {"e2e4 d7d6", "Pirc Defense"}, {"e2e4 g7g6", "Modern Defense"}, {"e2e4 g8f6", "Alekhine's Defense"},
    {"d2d4 d7d5", "Queen's Pawn Game"}, {"d2d4 d7d5 c2c4", "Queen's Gambit"}, {"d2d4 d7d5 c2c4 e7e6", "Queen's Gambit Declined"},
    {"d2d4 d7d5 c2c4 d5c4", "Queen's Gambit Accepted"}, {"d2d4 d7d5 c1f4", "London System"}, {"d2d4 g8f6", "Indian Defense"},
    {"d2d4 g8f6 c2c4 g7g6", "King's Indian Defense"}, {"d2d4 g8f6 c1g5", "Trompowsky Attack"},
    {"d2d4 g8f6 c2c4 e7e6 b1c3 f8b4", "Nimzo-Indian Defense"}, {"d2d4 f7f5", "Dutch Defense"}, {"c2c4 e7e5", "English Opening: Reversed Sicilian"},
};
static std::string openingName() {
    std::string seq;
    for (size_t i = 0; i < G.mv.size() && i < 12; i++) { if (i) seq += ' '; seq += uciOf(G.mv[i]); }
    const char* best = nullptr; size_t bl = 0;
    for (auto& o : OPENINGS) {
        size_t l = strlen(o.seq);
        if (l > bl && seq.compare(0, l, o.seq) == 0 && (seq.size() == l || seq[l] == ' ')) { best = o.name; bl = l; }
    }
    return best ? best : "";
}

// ------------------------------------------------------------------ layout & buttons

enum Btn { B_HINT, B_UNDO, B_NEW, B_MENU, M_WHITE, M_BLACK, M_TWO, M_SETTINGS, M_PLAY, B_BACK, M_CLOCK, M_COACH, B_COUNT };
static SDL_Rect btnRect[B_COUNT];

static void layoutButtons() {
    int bw = (PW - 48 - 36) / 4;
    for (int i = 0; i < 4; i++) btnRect[i] = {PX + 24 + i * (bw + 12), 604, bw, 60};
    btnRect[M_WHITE]    = {PX + 140, 504, 178, 48};
    btnRect[M_BLACK]    = {PX + 326, 504, 178, 48};
    btnRect[M_TWO]      = {PX + 24, 560, 128, 48};
    btnRect[M_CLOCK]    = {PX + 160, 560, 140, 48};
    btnRect[M_COACH]    = {PX + 308, 560, 128, 48};
    btnRect[M_SETTINGS] = {PX + 444, 560, 68, 48};
    btnRect[M_PLAY]     = {PX + 24, 618, 480, 56};
    btnRect[B_BACK]     = {PX + 24, 618, 480, 56};
}

// home screen: board on the left, everything else in the right-hand panel
static SDL_Rect cardRect(int i) { return {PX + 24 + (i % 2) * 244, 126 + (i / 2) * 62, 236, 56}; }
static SDL_Rect themeRect(int i) { return {PX + 24 + (i % 2) * 244, 176 + (i / 2) * 62, 236, 56}; }
static SDL_Rect langRect(int i) { return {PX + 24 + (i % 2) * 244, 176 + (i / 2) * 54, 236, 48}; }
static SDL_Rect tabRect(int i) { return {PX + 24 + i * 165, 124, 158, 40}; }
static SDL_Rect coachCardRect(int i) { return {PX + 24 + (i % 2) * 244, 132 + (i / 2) * 58, 236, 52}; }
static SDL_Rect eloChip(int i) { return {PX + 24 + i * 70, 466, 64, 30}; }
static SDL_Rect pieceChip(int i) { return {PX + 24 + i * 70, 568, 64, 46}; }
static SDL_Rect optRect(int i) { return {PX + 24, 184 + i * 76, PW - 48, 64}; }

static SDL_Rect promoPanel() { return {BX + 56, BY + 192, 464, 192}; }
static bool promoRotated() { return tabletop() && !cur().wtm; }
static SDL_Rect promoBtnLocal(int i) { return {16 + i * 112, 56, 96, 96}; }
static SDL_Rect promoBtn(int i) {
    SDL_Rect p = promoPanel(), l = promoBtnLocal(i);
    if (promoRotated()) return {p.x + p.w - (l.x + l.w), p.y + p.h - (l.y + l.h), l.w, l.h};
    return {p.x + l.x, p.y + l.y, l.w, l.h};
}

static bool hit(const SDL_Rect& r, int x, int y) { return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h; }

static SDL_Rect sqRect(int sq) {
    int r = sq / 8, c = sq % 8;
    if (isFlipped()) { r = 7 - r; c = 7 - c; }
    return {BX + c * SQ, BY + r * SQ, SQ, SQ};
}

static int sqAt(int x, int y) {
    if (x < BX || y < BY || x >= BX + 8 * SQ || y >= BY + 8 * SQ) return -1;
    int c = (x - BX) / SQ, r = (y - BY) / SQ;
    if (isFlipped()) { r = 7 - r; c = 7 - c; }
    return r * 8 + c;
}

static void startGame(bool two) {
    G.two = two; G.coachGame = false;
    if (!two) botIdx = menuSel;
    newGame();
    screen = SCR_GAME;
}

static void startCoachGame() {
    G.two = false; G.coachGame = true;
    botIdx = COACH_BOT[coachElo];
    newGame();
    screen = SCR_GAME;
}

static void cycleOrient() { orient = (orient + 1) % 3; anim.on = false; saveSettings(); }

static void puzzleButton(int b);
static bool learnTap(int x, int y);
static SDL_Rect homeTabRect(int i);
static void learnAct(int a);

static void pressButton(int b) {
    if (screen == SCR_PUZZLE) { puzzleButton(b); return; }
    if (reviewing && screen == SCR_GAME) {
        if (b == B_HINT) revStep(-1); else if (b == B_UNDO) revStep(1); else if (b == B_NEW || b == B_MENU) stopReview();
        return;
    }
    switch (b) {
    case B_HINT: if (G.two) cycleOrient(); else requestHint(); break;
    case B_UNDO: if (!J.active || J.kind != 1) undo(); break;
    case B_NEW: newGame(); break;
    case B_MENU: G.two = false; newGame(); screen = SCR_MENU; menuSel = botIdx; break;
    case M_WHITE: G.humanWhite = true; break;
    case M_BLACK: G.humanWhite = false; break;
    case M_TWO: startGame(true); break;
    case M_SETTINGS: screen = SCR_SETTINGS; break;
    case M_CLOCK: clockIdx = (clockIdx + 1) % NCLOCK; saveSettings(); break;
    case M_PLAY: if (screen == SCR_COACHES) startCoachGame(); else startGame(false); break;
    case M_COACH: screen = SCR_COACHES; break;
    case B_BACK: saveSettings(); screen = SCR_MENU; break;
    }
}

static void boardSelect(int sq) {
    if (!humanTurn() || promoOpen) return;
    int s = G.two ? (cur().wtm ? 1 : -1) : (G.humanWhite ? 1 : -1);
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

static void setTheme(int i) { applyTheme(i); }
static void setLang(int i) { applyLanguage(i); }
static int setFocus = 0; // settings: 0 = themes, 1 = languages, 2 = options
static int optSel = 0;

static void onTap(int x, int y) {
    showCursor = false;
    if (screen == SCR_LEARN || screen == SCR_PLIST || screen == SCR_LLIST) { learnTap(x, y); return; }
    if (screen == SCR_PROFILE) {
        if (hit(homeTabRect(0), x, y)) screen = SCR_MENU;
        else if (hit(homeTabRect(1), x, y)) screen = SCR_LEARN;
        return;
    }
    if (screen == SCR_MENU) {
        if (hit(homeTabRect(1), x, y)) { screen = SCR_LEARN; return; }
        if (hit(homeTabRect(2), x, y)) { screen = SCR_PROFILE; return; }
        for (int i = 0; i < NBOTS; i++)
            if (hit(cardRect(i), x, y)) { if (menuSel == i) startGame(false); else menuSel = i; return; }
        for (int b : {M_WHITE, M_BLACK, M_TWO, M_CLOCK, M_COACH, M_SETTINGS, M_PLAY}) if (hit(btnRect[b], x, y)) { pressButton(b); return; }
        return;
    }
    if (screen == SCR_COACHES) {
        for (int i = 0; i < NCOACH; i++) if (hit(coachCardRect(i), x, y)) { if (coachIdx == i) startCoachGame(); else { coachIdx = i; saveSettings(); } return; }
        for (int i = 0; i < 7; i++) if (hit(eloChip(i), x, y)) { coachElo = i; saveSettings(); return; }
        if (hit(btnRect[M_TWO], x, y)) { screen = SCR_MENU; return; }
        for (int b : {M_WHITE, M_BLACK, M_CLOCK, M_PLAY}) if (hit(btnRect[b], x, y)) { pressButton(b); return; }
        return;
    }
    if (screen == SCR_SETTINGS) {
        for (int i = 0; i < 3; i++) if (hit(tabRect(i), x, y)) { setFocus = i; return; }
        if (setFocus == 2) {
            for (int i = 0; i < 2; i++) if (hit(optRect(i), x, y)) { optSel = i; if (i == 0) soundOn = !soundOn; else coachOn = !coachOn; saveSettings(); if (i == 0) playSfx(SFX_GOOD); return; }
        } else if (setFocus == 0) {
            for (int i = 0; i < NTHEMES; i++) if (hit(themeRect(i), x, y)) { setTheme(i); saveSettings(); return; }
            for (int i = 0; i < NPT; i++) if (hit(pieceChip(i), x, y)) { pieceTheme = i; saveSettings(); return; }
        }
        else { for (int i = 0; i < NLANGS; i++) if (hit(langRect(i), x, y)) { setLang(i); saveSettings(); return; } }
        if (hit(btnRect[B_BACK], x, y)) pressButton(B_BACK);
        return;
    }
    if (promoOpen) {
        for (int i = 0; i < (int)promoMoves.size(); i++)
            if (hit(promoBtn(i), x, y)) { Move m = promoMoves[i]; playMove(m); return; }
        if (!hit(promoPanel(), x, y)) { promoOpen = false; promoMoves.clear(); }
        return;
    }
    if (revAvailable() && hit(revBtnRect(), x, y)) { startReview(); return; }
    for (int b : {B_HINT, B_UNDO, B_NEW, B_MENU}) if (hit(btnRect[b], x, y)) { pressButton(b); return; }
    int sq = sqAt(x, y);
    if (sq >= 0) boardSelect(sq);
}

enum Act { A_UP, A_DOWN, A_LEFT, A_RIGHT, A_A, A_B, A_X, A_Y, A_ZL, A_ZR, A_PLUS, A_MINUS, A_L, A_R };

static void doAct(int a) {
    if (splashActive()) { splashOn = false; return; }
    if (a == A_PLUS) { running = false; return; }
    if (a == A_ZR) { applyTheme(themeIdx + 1); saveSettings(); return; }
    if (screen == SCR_GAME) {
        if (reviewing) {
            if (a == A_LEFT || a == A_UP || a == A_X) revStep(-1);
            else if (a == A_RIGHT || a == A_DOWN || a == A_A || a == A_Y) revStep(1);
            else if (a == A_B || a == A_ZL || a == A_MINUS) stopReview();
            return;
        }
        if (a == A_Y && revAvailable()) { startReview(); return; }
    }
    if (screen == SCR_LEARN || screen == SCR_PLIST || screen == SCR_LLIST) { learnAct(a); return; }
    if (screen == SCR_PUZZLE && a == A_MINUS) { pressButton(B_NEW); return; }
    if (screen == SCR_PROFILE) {
        if (a == A_L) screen = SCR_LEARN; else if (a == A_R || a == A_B || a == A_A) screen = SCR_MENU;
        return;
    }
    if (screen == SCR_COACHES) {
        int r = coachIdx / 2, c = coachIdx % 2;
        switch (a) {
        case A_UP: r = std::max(0, r - 1); break;
        case A_DOWN: r = std::min(3, r + 1); break;
        case A_LEFT: c = 0; break;
        case A_RIGHT: c = 1; break;
        case A_A: startCoachGame(); return;
        case A_B: screen = SCR_MENU; return;
        case A_X: G.humanWhite = !G.humanWhite; return;
        case A_ZL: clockIdx = (clockIdx + 1) % NCLOCK; saveSettings(); return;
        case A_L: coachElo = std::max(0, coachElo - 1); saveSettings(); return;
        case A_R: coachElo = std::min(6, coachElo + 1); saveSettings(); return;
        default: return;
        }
        int ni = r * 2 + c; if (ni < NCOACH) coachIdx = ni; saveSettings();
        return;
    }
    if (a == A_L || a == A_R) { if (screen == SCR_MENU) screen = (a == A_L) ? SCR_PROFILE : SCR_LEARN; return; }
    if (screen == SCR_MENU) {
        int r = menuSel / 2, c = menuSel % 2;
        switch (a) {
        case A_UP: r = std::max(0, r - 1); break;
        case A_DOWN: r = std::min(5, r + 1); break;
        case A_LEFT: c = std::max(0, c - 1); break;
        case A_RIGHT: c = std::min(1, c + 1); break;
        case A_A: startGame(false); return;
        case A_X: G.humanWhite = !G.humanWhite; return;
        case A_Y: screen = SCR_SETTINGS; return;
        case A_B: screen = SCR_COACHES; return;
        case A_MINUS: startGame(true); return;
        case A_ZL: clockIdx = (clockIdx + 1) % NCLOCK; saveSettings(); return;
        default: return;
        }
        menuSel = r * 2 + c;
        return;
    }
    if (screen == SCR_SETTINGS) {
        if (a == A_X) { pieceTheme = (pieceTheme + 1) % NPT; saveSettings(); return; }
        if (a == A_B || (a == A_A && setFocus != 2)) { pressButton(B_BACK); return; }
        if (setFocus == 2) {
            if (a == A_UP) optSel = 0;
            else if (a == A_DOWN) optSel = 1;
            else if (a == A_LEFT) setFocus = 1;
            else if (a == A_A) { if (optSel == 0) soundOn = !soundOn; else coachOn = !coachOn; saveSettings(); if (optSel == 0) playSfx(SFX_GOOD); }
            return;
        }
        if (setFocus == 0) {
            int i = themeIdx;
            if (a == A_UP && i >= 2) i -= 2;
            else if (a == A_DOWN && i + 2 < NTHEMES) i += 2;
            else if (a == A_LEFT && (i % 2) == 1) i -= 1;
            else if (a == A_RIGHT) { if ((i % 2) == 0) i += 1; else setFocus = 1; }
            if (i != themeIdx) { setTheme(i); saveSettings(); }
        } else {
            int i = langIdx;
            if (a == A_UP && i >= 2) i -= 2;
            else if (a == A_DOWN && i + 2 < NLANGS) i += 2;
            else if (a == A_LEFT) { if (i % 2) i -= 1; else setFocus = 0; }
            else if (a == A_RIGHT) { if (i % 2 == 0 && i + 1 < NLANGS) i += 1; else setFocus = 2; }
            if (i != langIdx) { setLang(i); saveSettings(); }
        }
        return;
    }
    if (promoOpen) {
        int n = (int)promoMoves.size();
        int dir = promoRotated() ? -1 : 1; // arrows follow what the promoting player sees
        if (a == A_LEFT) promoSel = (promoSel + n - dir) % n;
        else if (a == A_RIGHT) promoSel = (promoSel + dir) % n;
        else if (a == A_A) { Move m = promoMoves[promoSel]; playMove(m); }
        else if (a == A_B) { promoOpen = false; promoMoves.clear(); }
        return;
    }
    if (a <= A_RIGHT) {
        showCursor = true;
        int r = cursorSq / 8, c = cursorSq % 8;
        bool fl = isFlipped();
        if (fl) { r = 7 - r; c = 7 - c; }
        if (a == A_UP) r = std::max(0, r - 1);
        if (a == A_DOWN) r = std::min(7, r + 1);
        if (a == A_LEFT) c = std::max(0, c - 1);
        if (a == A_RIGHT) c = std::min(7, c + 1);
        if (fl) { r = 7 - r; c = 7 - c; }
        cursorSq = r * 8 + c;
        return;
    }
    switch (a) {
    case A_A: showCursor = true; boardSelect(cursorSq); break;
    case A_B: clearSel(); hintValid = false; break;
    case A_X: pressButton(B_UNDO); break;
    case A_Y: pressButton(B_HINT); break;
    case A_MINUS: newGame(); break;
    case A_ZL: pressButton(B_MENU); break;
    }
}

static bool beginDrag(int x, int y) {
    if ((screen != SCR_GAME && screen != SCR_PUZZLE) || promoOpen) return false;
    int sq = sqAt(x, y);
    if (sq < 0 || !humanTurn()) return false;
    int sd = G.two ? (cur().wtm ? 1 : -1) : (G.humanWhite ? 1 : -1);
    if (cur().b[sq] * sd <= 0) return false;
    showCursor = false;
    dragWasSel = (selSq == sq);
    if (!dragWasSel) boardSelect(sq);
    if (selSq != sq) return false;
    dragOn = true; dragMoved = false; dragSq = sq; dragX = dragSX = x; dragY = dragSY = y;
    return true;
}
static void pointerDown(int x, int y) { if (splashActive()) { splashOn = false; return; } if (!beginDrag(x, y)) onTap(x, y); }
static void pointerMove(int x, int y) {
    if (!dragOn) return;
    dragX = x; dragY = y;
    if (abs(x - dragSX) + abs(y - dragSY) > 14) dragMoved = true;
}
static void pointerUp(int x, int y) {
    if (!dragOn) return;
    dragOn = false;
    if (dragMoved) {
        int t = sqAt(x, y); bool ok = false;
        for (auto& m : selMoves) if (m.to == t) ok = true;
        if (ok) { skipAnimOnce = true; boardSelect(t); }
    } else if (dragWasSel) clearSel();
}

// ------------------------------------------------------------------ icons & buttons

enum Icon { I_NONE, I_BULB, I_UNDO, I_PLUS, I_GRID, I_PLAY, I_WHITE, I_BLACK, I_TWO, I_GEAR, I_FLIP, I_BACK, I_CLOCK, I_PERSON };

static void drawIcon(int id, float cx, float cy, Col c) {
    switch (id) {
    case I_BULB:
        fillCircle(cx, cy - 3, 7.5f, c);
        fillRect(cx - 3.5f, cy + 4, 7, 3, c);
        fillRect(cx - 2.5f, cy + 8, 5, 2, c);
        break;
    case I_UNDO:
    case I_BACK: {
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
    case I_WHITE:
        fillCircle(cx, cy, 10, {20, 20, 20, 255});
        fillCircle(cx, cy, 8.5f, {250, 250, 250, 255});
        break;
    case I_BLACK:
        fillCircle(cx, cy, 10, {200, 200, 200, 255});
        fillCircle(cx, cy, 8.5f, {30, 30, 30, 255});
        break;
    case I_TWO:
        fillCircle(cx - 6, cy - 3, 5, c);
        fillCircle(cx + 6, cy - 3, 5, c);
        fillRect(cx - 11, cy + 3, 10, 6, c);
        fillRect(cx + 1, cy + 3, 10, 6, c);
        break;
    case I_GEAR:
        ringCircle(cx, cy, 8, 4, c);
        for (int k = 0; k < 4; k++) {
            float a = k * 0.7853982f;
            std::vector<SDL_Vertex> v;
            float ca = cosf(a), sa = sinf(a);
            SDL_FPoint p0 = {cx + ca * 11 - sa * 2.4f, cy + sa * 11 + ca * 2.4f}, p1 = {cx + ca * 11 + sa * 2.4f, cy + sa * 11 - ca * 2.4f};
            SDL_FPoint q0 = {cx - ca * 11 - sa * 2.4f, cy - sa * 11 + ca * 2.4f}, q1 = {cx - ca * 11 + sa * 2.4f, cy - sa * 11 - ca * 2.4f};
            addTri(v, p0, p1, q0, c);
            addTri(v, p1, q1, q0, c);
            flushTris(v);
        }
        break;
    case I_PERSON:
        fillCircle(cx, cy - 4, 5.5f, c);
        fillEllipse(cx, cy + 10, 10, 8, c);
        break;
    case I_CLOCK:
        ringCircle(cx, cy, 10, 3, c);
        fillRect(cx - 1.5f, cy - 7, 3, 8, c);
        fillRect(cx - 1.5f, cy - 1.5f, 7, 3, c);
        break;
    case I_FLIP: {
        std::vector<SDL_Vertex> v;
        addTri(v, {cx - 4, cy - 10}, {cx - 10, cy - 1}, {cx + 2, cy - 1}, c);
        addTri(v, {cx + 4, cy + 10}, {cx + 10, cy + 1}, {cx - 2, cy + 1}, c);
        flushTris(v);
        break; }
    }
}

// style: 0 normal, 1 primary (accent), 2 disabled, 3 selected/active
static void drawButton(const SDL_Rect& r, const std::string& label, int icon, int style, TTF_Font* f = nullptr) {
    if (!f) f = fBtn;
    Col face, edge, txt = C_TEXT;
    switch (style) {
    case 1: face = C_GREEN; edge = C_GREEND; txt = {255, 255, 255, 255}; break;
    case 2: face = {55, 53, 50, 255}; edge = {44, 42, 40, 255}; txt = {112, 110, 106, 255}; break;
    case 3: face = {104, 100, 95, 255}; edge = {70, 67, 63, 255}; break;
    default: face = {76, 73, 69, 255}; edge = {54, 52, 48, 255}; break;
    }
    roundRect((float)r.x, r.y + 3.f, (float)r.w, r.h - 3.f, 10, edge);
    roundRect((float)r.x, (float)r.y, (float)r.w, r.h - 3.f, 10, face);
    if (icon && label.empty()) { drawIcon(icon, r.x + r.w / 2.0f, r.y + (r.h - 3) / 2.0f, txt); return; }
    int iw = icon ? 28 : 0;
    int maxT = r.w - 20 - iw;
    int tw = std::min(textW(f, label), maxT);
    int x0 = r.x + (r.w - (iw + tw)) / 2;
    float cy = r.y + (r.h - 3) / 2.0f;
    if (icon) drawIcon(icon, x0 + 10, cy, txt);
    drawText(f, label, x0 + iw, (int)(cy - textH(f) / 2.0f), txt, 0, maxT);
}

// ------------------------------------------------------------------ board rendering

static void pieceCounts(const Pos& p, int cnt[2][7]) {
    memset(cnt, 0, sizeof(int) * 14);
    for (int i = 0; i < 64; i++) if (p.b[i]) cnt[p.b[i] > 0 ? 0 : 1][abs(p.b[i])]++;
}
static int matSum(const int c[7]) { return c[1] * 1 + c[2] * 3 + c[3] * 3 + c[4] * 5 + c[5] * 9; }

static void drawClockPill(float xr, float y, int ms, bool active) {
    char b[16];
    if (ms < 10000) snprintf(b, sizeof b, "0:%04.1f", ms / 1000.0); else snprintf(b, sizeof b, "%d:%02d", ms / 60000, (ms / 1000) % 60);
    float w = 96, h = 32;
    bool low = ms < 10000;
    roundRect(xr - w, y, w, h, 8, active ? (low ? Col{196, 64, 58, 255} : Col{236, 234, 230, 255}) : Col{26, 25, 23, 255});
    drawText(fSml, b, (int)(xr - w / 2), (int)(y + (h - textH(fSml)) / 2), active ? (low ? Col{255, 255, 255, 255} : Col{34, 32, 30, 255}) : (low ? C_RED : C_DIM), 1, (int)w - 8);
}

static const Col QCOL[6] = {{120, 190, 60, 255}, {70, 160, 255, 255}, {150, 200, 100, 255}, {246, 190, 70, 255}, {240, 140, 50, 255}, {226, 70, 64, 255}};
static const char* QSYM[6] = {"", "!", "", "?!", "?", "??"};
static void drawQBadge(float cx, float cy, int q) {
    fillCircle(cx, cy, 15, {0, 0, 0, 255}, 70);
    fillCircle(cx, cy, 13, QCOL[q]);
    if (q == 0) drawStar(cx, cy + 1, 8, {255, 255, 255, 255});
    else if (q == 2) drawCheck(cx, cy, 11, {255, 255, 255, 255});
    else drawText(fTiny, QSYM[q], (int)cx, (int)cy - textH(fTiny) / 2, {255, 255, 255, 255}, 1);
}

static void drawBoard() {
    const Pos& p = cur();
    const Theme& th = THEMES[themeIdx];
    bool fl = isFlipped();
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
        if (!reviewing && !G.mv.empty() && (sq == G.mv.back().from || sq == G.mv.back().to)) fillRect(r.x, r.y, r.w, r.h, {255, 205, 40, 255}, 120);
        if (sq == selSq) fillRect(r.x, r.y, r.w, r.h, {255, 235, 70, 255}, 150);
        if (sq == kingSq) {
            fillCircle(r.x + SQ / 2.f, r.y + SQ / 2.f, SQ * 0.62f, {255, 40, 40, 255}, 60);
            fillCircle(r.x + SQ / 2.f, r.y + SQ / 2.f, SQ * 0.46f, {235, 50, 50, 255}, 150);
        }
    }
    if (fxOn) {   // light sweep across the board
        float ph = fmodf(SDL_GetTicks() / 1000.0f, 8.0f) / 1.8f;
        if (ph < 1.0f) {
            SDL_Rect clip = {BX, BY, 8 * SQ, 8 * SQ}; SDL_RenderSetClipRect(R, &clip);
            float bx = BX - 120 + ph * (8 * SQ + 300), sk = 120;
            SDL_Vertex v[12]; int n = 0;
            auto vtx = [&](float x, float y, Uint8 a) { SDL_Vertex q; q.position = {x, y}; q.color = {255, 255, 255, a}; q.tex_coord = {0, 0}; v[n++] = q; };
            vtx(bx - 80 - sk, BY + 8 * SQ, 0); vtx(bx - 80, (float)BY, 0); vtx(bx, (float)BY, 46);
            vtx(bx - 80 - sk, BY + 8 * SQ, 0); vtx(bx, (float)BY, 46); vtx(bx - sk, BY + 8 * SQ, 46);
            vtx(bx - sk, BY + 8 * SQ, 46); vtx(bx, (float)BY, 46); vtx(bx + 80, (float)BY, 0);
            vtx(bx - sk, BY + 8 * SQ, 46); vtx(bx + 80, (float)BY, 0); vtx(bx + 80 - sk, BY + 8 * SQ, 0);
            SDL_RenderGeometry(R, nullptr, v, 12, nullptr, 0);
            SDL_RenderSetClipRect(R, nullptr);
        }
    }
    // coordinates
    for (int i = 0; i < 8; i++) {
        int sqL = fl ? (7 - i) * 8 + 7 : i * 8;
        SDL_Rect rl = sqRect(sqL);
        bool light = ((sqL / 8) + (sqL % 8)) % 2 == 0;
        drawText(fTiny, std::string(1, (char)('0' + (8 - sqL / 8))), rl.x + 4, rl.y + 2, light ? th.dark : th.light);
        int sqB = fl ? 7 - i : 56 + i;
        SDL_Rect rb = sqRect(sqB);
        bool light2 = ((sqB / 8) + (sqB % 8)) % 2 == 0;
        drawText(fTiny, std::string(1, (char)('a' + sqB % 8)), rb.x + SQ - 4, rb.y + SQ - 18, light2 ? th.dark : th.light, 2);
    }
    // legal move markers
    for (auto& m : selMoves) {
        SDL_Rect r = sqRect(m.to);
        if (m.promo && m.promo != 5) continue; // one marker per target
        if (p.b[m.to] != 0) ringCircle(r.x + SQ / 2.f, r.y + SQ / 2.f, SQ * 0.5f, 8, {20, 20, 20, 255}, 80);
        else fillCircle(r.x + SQ / 2.f, r.y + SQ / 2.f, 11 + 2.0f * sinf(SDL_GetTicks() / 200.0f + m.to), {20, 20, 20, 255}, 85);
    }
    // pieces (the moving one is interpolated); in tabletop mode black's pieces face black's player
    bool rotBlack = tabletop();
    float animT = 1.0f;
    if (anim.on) {
        animT = (SDL_GetTicks() - anim.t0) / 260.0f;
        if (animT >= 1.0f) { anim.on = false; animT = 1.0f; }
    }
    for (int sq = 0; sq < 64; sq++) {
        int v = p.b[sq];
        if (!v || (anim.on && sq == anim.to)) continue;
        SDL_Rect r = sqRect(sq);
        if (dragOn && dragMoved && sq == dragSq) continue;
        if (sq == selSq) { float pu = 0.5f + 0.5f * sinf(SDL_GetTicks() / 180.0f); fillCircle(r.x + SQ / 2.f, r.y + SQ / 2.f + 4, SQ * (0.46f + 0.05f * pu), C_AMBER, (int)(70 + 70 * pu)); }
        if (sq == selSq) drawPiece(v > 0 ? 0 : 1, abs(v), r.x - 3.0f, r.y - 7.0f, SQ + 6.0f, 255, true, (v < 0 && rotBlack) ? 180.0 : 0.0);
        else drawPiece(v > 0 ? 0 : 1, abs(v), (float)r.x, (float)r.y, (float)SQ, 255, true, (v < 0 && rotBlack) ? 180.0 : 0.0);
    }
    if (anim.on) {
        SDL_Rect a = sqRect(anim.from), b = sqRect(anim.to);
        auto ez = [](float k) { k = std::max(0.f, std::min(1.f, k)); float u = k - 1; return 1 + 2.2f * u * u * u + 1.2f * u * u; };
        float e = ez(animT);
        int v = p.b[anim.to];
        if (v) {
            if (fxOn) for (int g = 3; g >= 1; g--) { float eg = ez(animT - g * 0.07f); drawPiece(v > 0 ? 0 : 1, abs(v), a.x + (b.x - a.x) * eg, a.y + (b.y - a.y) * eg, (float)SQ, 80 / g, false, (v < 0 && rotBlack) ? 180.0 : 0.0); }
            float sz = SQ * (1.0f + 0.12f * sinf(3.14159f * std::min(1.f, animT)));
            drawPiece(v > 0 ? 0 : 1, abs(v), a.x + (b.x - a.x) * e - (sz - SQ) / 2, a.y + (b.y - a.y) * e - (sz - SQ) / 2 - 6 * sinf(3.14159f * std::min(1.f, animT)), sz, 255, true, (v < 0 && rotBlack) ? 180.0 : 0.0);
        }
    }
    if (dragOn && dragMoved && p.b[dragSq]) {
        int t = sqAt(dragX, dragY);
        bool ok = false; for (auto& m : selMoves) if (m.to == t) ok = true;
        if (t >= 0 && ok) { SDL_Rect r = sqRect(t); fillRect(r.x, r.y, r.w, r.h, {255, 255, 255, 255}, 70); ringCircle(r.x + SQ / 2.f, r.y + SQ / 2.f, SQ * 0.5f, 5, {255, 255, 255, 255}, 190); }
        int v = p.b[dragSq]; float sz = SQ * 1.28f;
        drawPiece(v > 0 ? 0 : 1, abs(v), dragX - sz / 2, dragY - sz / 2 - 10, sz, 255, true, (v < 0 && rotBlack) ? 180.0 : 0.0);
    }
    if (screen == SCR_GAME && !G.two && G.fbQ >= 0 && G.fbPly >= 0 && G.fbPly < (int)G.mv.size() && G.fbPly >= (int)G.mv.size() - 2) {
        SDL_Rect r = sqRect(G.mv[G.fbPly].to);
        drawQBadge(r.x + SQ - 12.0f, r.y + 13.0f, G.fbQ);
    }
    if (reviewing && revReady(revPly)) {
        const RevItem& it = rev[revPly]; const Move& m = G.mv[revPly];
        SDL_Rect a = sqRect(m.from), b = sqRect(m.to);
        if (it.q >= 3) { SDL_Rect c = sqRect(it.bm.from), d = sqRect(it.bm.to); drawArrow(c.x + c.w / 2.f, c.y + c.h / 2.f, d.x + d.w / 2.f, d.y + d.h / 2.f, {70, 160, 255, 230}); }
        drawArrow(a.x + a.w / 2.f, a.y + a.h / 2.f, b.x + b.w / 2.f, b.y + b.h / 2.f, QCOL[it.q]);
        drawQBadge(b.x + SQ - 12.0f, b.y + 13.0f, it.q);
    }
    // hint
    if (hintValid) {
        SDL_Rect a = sqRect(hintMv.from), b = sqRect(hintMv.to);
        fillRect(a.x, a.y, SQ, SQ, C_BLUE, 90);
        fillRect(b.x, b.y, SQ, SQ, C_BLUE, 60);
        drawArrow(a.x + SQ / 2.f, a.y + SQ / 2.f, b.x + SQ / 2.f, b.y + SQ / 2.f, {C_BLUE.r, C_BLUE.g, C_BLUE.b, 215});
    }
    if (hintFrom >= 0) {
        SDL_Rect a = sqRect(hintFrom);
        fillRect(a.x, a.y, SQ, SQ, C_BLUE, 110);
        float pulse = 0.5f + 0.5f * sinf(SDL_GetTicks() / 220.0f);
        ringCircle(a.x + SQ / 2.f, a.y + SQ / 2.f, SQ * (0.40f + 0.06f * pulse), 5, C_BLUE, 230);
    }
    if (starSq >= 0) {
        SDL_Rect a = sqRect(starSq);
        float pulse = 0.5f + 0.5f * sinf(SDL_GetTicks() / 260.0f);
        fillRect(a.x, a.y, SQ, SQ, C_AMBER, 70 + (int)(50 * pulse));
        drawStar(a.x + SQ / 2.f, a.y + SQ / 2.f, 24 + 3 * pulse, {255, 214, 64, 255});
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
    Col wc = {242, 242, 240, 255};
    if (isFlipped()) roundRect(x, y, w, std::max(wh, 8), 5, wc);
    else roundRect(x, y + h - std::max(wh, 8), w, std::max(wh, 8), 5, wc);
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

struct Status { std::string title, sub; Col dot; };

static Status statusInfo() {
    Status s;
    if (reviewing) {
        s.title = trf(S_REVIEW, PERSONAS[P_COACH0 + coachIdx].name);
        int tot = 0, k = 0; for (int i = G.humanWhite ? 0 : 1; i < (int)G.mv.size(); i += 2) { tot++; if (i <= revPly) k = tot; }
        s.sub = std::to_string(k) + " / " + std::to_string(tot); s.dot = C_BLUE; return s;
    }
    if (G.result != 0) {
        std::string reason = G.reasonId >= 0 ? tr(G.reasonId) : "";
        if (G.result == 3) { s.title = tr(S_DRAW); s.sub = reason; s.dot = C_AMBER; return s; }
        if (G.two) {
            s.title = tr(G.result == 1 ? S_WHITE_WINS : S_BLACK_WINS);
            s.sub = reason; s.dot = C_GREEN; return s;
        }
        const Bot& b = BOTS[botIdx];
        bool humanWon = (G.result == 1) == G.humanWhite;
        s.title = humanWon ? std::string(tr(S_YOUWIN)) : trf(S_WINS, b.name);
        s.sub = reason;
        s.dot = humanWon ? C_GREEN : C_RED;
        return s;
    }
    if (G.two) {
        s.title = tr(cur().wtm ? S_WHITE_MOVE : S_BLACK_MOVE);
        s.sub = inCheck(cur()) ? tr(S_CHECK) : "";
        s.dot = inCheck(cur()) ? C_RED : C_GREEN;
        return s;
    }
    const Bot& b = BOTS[botIdx];
    if (J.active && J.kind == 1) { s.title = tr(S_FINDING); s.sub = tr(S_HINTTHINK); s.dot = C_BLUE; return s; }
    if (botTurn()) {
        int dots = (SDL_GetTicks() / 300) % 4;
        s.title = trf(S_THINKING, b.name) + std::string(dots, '.');
        s.sub = std::string(tr(S_RATED)) + " " + std::to_string(b.elo);
        s.dot = C_AMBER;
        return s;
    }
    s.dot = C_GREEN;
    if (hintValid) { s.title = tr(S_YOURMOVE); s.sub = std::string(tr(S_HINTWORD)) + ": " + hintSan; s.dot = C_BLUE; }
    else if (inCheck(cur())) { s.title = tr(S_YOURMOVE); s.sub = tr(S_INCHECK); s.dot = C_RED; }
    else { s.title = tr(S_YOURMOVE); s.sub = tr(G.humanWhite ? S_YOUWHITE : S_YOUBLACK); }
    return s;
}

// one player strip for 2-player mode (drawn off-screen so it can be turned 180 degrees for the player across the table)
static void drawSideStrip(int color, int y, bool rot, const int cnt[2][7], int adv) {
    const int w = 8 * SQ, h = 52;
    SDL_Texture* rt = getRT(rtStrip, w, h);
    if (!rt) return;
    beginRT(rt);
    roundRect(0, 0, (float)w, (float)h, 12, C_CARD);
    fillCircle(28, 26, 20, {88, 85, 81, 255});
    drawPiece(color, 6, 10, 8, 36, 255, false);
    drawText(fSml, tr(color == 0 ? S_WHITE : S_BLACK), 62, 4, C_TEXT, 0, 150);
    drawCaptured(62, 28, 20, 1 - color, cnt, adv);
    std::string st; Col sc = C_GREEN;
    bool mine = (cur().wtm == (color == 0));
    if (G.result != 0) {
        if (G.result == 3) { st = tr(S_DRAW); sc = C_AMBER; }
        else if ((G.result == 1) == (color == 0)) { st = tr(S_YOUWIN); sc = C_GREEN; }
        else { st = tr(S_YOULOSE); sc = C_RED; }
    } else if (mine) {
        if (inCheck(cur())) { st = tr(S_CHECK); sc = C_RED; } else st = tr(S_YOURMOVE);
    }
    int re = w - 20 - (G.ms0 > 0 ? 112 : 0);
    if (G.ms0 > 0) drawClockPill((float)(w - 10), 10, G.ms[color], G.result == 0 && mine && G.hist.size() >= 3);
    if (!st.empty()) {
        int tw = std::min(textW(fSml, st), 190);
        drawText(fSml, st, re, 14, sc, 2, 190);
        fillCircle((float)(re - tw - 14), 26, 6, sc);
    }
    endRT(rt, (float)BX, (float)y, w, h, rot ? 180.0 : 0.0);
}

static int oppPi() { bool c = (screen == SCR_GAME && G.coachGame) || screen == SCR_COACHES; return c ? P_COACH0 + coachIdx : botIdx; }
static void drawPlayerBars() {
    int cnt[2][7];
    pieceCounts(cur(), cnt);
    int diff = matSum(cnt[0]) - matSum(cnt[1]); // white - black
    if (G.two) {
        bool fl = isFlipped();
        int topColor = fl ? 0 : 1, botColor = fl ? 1 : 0;
        int topAdv = topColor == 0 ? diff : -diff, botAdv = botColor == 0 ? diff : -diff;
        drawSideStrip(topColor, 10, tabletop() && topColor == 1, cnt, topAdv);
        drawSideStrip(botColor, BY + 8 * SQ + 10, false, cnt, botAdv);
        return;
    }
    const Bot& b = BOTS[botIdx];
    bool botWhite = !G.humanWhite;
    int botAdv = botWhite ? diff : -diff, youAdv = -botAdv;
    bool toMoveWhite = cur().wtm;
    int ty = 14;
    drawAvatar(BX + 24, ty + 26, 21, oppPi());
    if (screen == SCR_GAME && J.active && J.kind == 0 && G.result == 0) { float pu = 0.5f + 0.5f * sinf(SDL_GetTicks() / 160.0f); ringCircle(BX + 24, ty + 26.f, 24.5f, 3, C_GREEN, (int)(120 + 130 * pu)); }
    drawText(fSml, std::string(PERSONAS[oppPi()].name) + "  " + std::to_string(b.elo), BX + 56, ty + 2, C_TEXT);
    drawCaptured(BX + 56, ty + 28, 20, G.humanWhite ? 0 : 1, cnt, botAdv);
    if (screen == SCR_GAME && G.result == 0 && (toMoveWhite == botWhite)) fillCircle(BX + 8 * SQ - 12, ty + 16, 5, C_AMBER);
    {
        bool showClk = screen == SCR_GAME ? G.ms0 > 0 : clockIdx > 0;
        if (showClk) {
            int mb = screen == SCR_GAME ? G.ms[botWhite ? 0 : 1] : CLOCK_MS[clockIdx];
            drawClockPill(BX + 8 * SQ - 28, (float)ty, mb, screen == SCR_GAME && G.result == 0 && toMoveWhite == botWhite);
            int mh = screen == SCR_GAME ? G.ms[G.humanWhite ? 0 : 1] : CLOCK_MS[clockIdx];
            drawClockPill(BX + 8 * SQ - 28, (float)(BY + 8 * SQ + 12), mh, screen == SCR_GAME && G.result == 0 && toMoveWhite == G.humanWhite);
        }
    }
    int by = BY + 8 * SQ + 12;
    drawPortrait(BX + 24, by + 24, 21, P_YOU, 0);
    drawText(fSml, tr(S_YOU), BX + 56, by, C_TEXT);
    drawCaptured(BX + 56, by + 26, 20, G.humanWhite ? 1 : 0, cnt, youAdv);
    if (screen == SCR_GAME && G.result == 0 && (toMoveWhite == G.humanWhite)) fillCircle(BX + 8 * SQ - 12, by + 14, 5, C_GREEN);
}

// ------------------------------------------------------------------ game screen: panel

static void drawPanelFrame() {
    softShadow(PX, 24, PW, 672, 16, 5);
    roundRect(PX, 24, PW, 672, 16, C_CARD);
    drawPiece(0, 2, PX + 22, 32, 50, 255, true);
    drawText(fBig, "CHESSSWITCH", PX + 80, 40, C_TEXT);
    drawText(fTiny, tr(S_HOMEBREW), PX + PW - 28, 54, C_DIM, 2, 200);
    fillRect(PX + 28, 88, PW - 56, 1, C_LINE);
    gradRect((float)PX + 28, 87, 120.f, 3, C_GREEN, {C_GREEN.r, C_GREEN.g, C_GREEN.b, 0});
    fillRect((float)PX + 18, 25, PW - 36.f, 1, {255, 255, 255, 255}, 22);   // glassy top edge
}

static void drawCoach(float cx, float cy, float r, int mood);
static int drawWrap(TTF_Font* f, const std::string& s, int x, int y, int w, Col c, int maxLines = 6);

static void drawPanel() {
    drawPanelFrame();

    Status st = statusInfo();
    roundRect(PX + 24, 104, PW - 48, 72, 12, C_CARD2);
    fillCircle(PX + 54, 140, 8, st.dot);
    drawText(fMid, st.title, PX + 76, 114, C_TEXT, 0, PW - 120);
    drawText(fTiny, st.sub, PX + 76, 146, C_DIM, 0, PW - 120);

    bool coachCard = G.coachGame && !G.two && !reviewing;
    bool revCard = reviewing;
    int labelY = (coachCard || revCard) ? 322 : 192;
    if (revCard) {
        const Persona& pr = PERSONAS[P_COACH0 + coachIdx];
        roundRect(PX + 24, 184, PW - 48, 128, 12, C_CARD2);
        bool rd = revReady(revPly);
        const RevItem* it = rd ? &rev[revPly] : nullptr;
        drawCoach(PX + 24 + 40, 184 + 50, 30, it ? (it->q <= 1 ? 1 : it->q == 2 ? 0 : it->q == 3 ? 3 : 4) : 0);
        int tx = PX + 24 + 84, tw = PW - 48 - 84 - 14;
        if (it) fillCircle(tx + 7.f, 184 + 20.f, 7, QCOL[it->q]);
        std::string head = it ? std::string(tr(S_YOU)) + "  -  " + tr(S_Q0 + 2 * it->q) : std::string(pr.name);
        drawText(fSml, head, tx + (it ? 20 : 0), 184 + 8, it ? QCOL[it->q] : C_AMBER, 0, tw - (it ? 20 : 0));
        std::string say = it ? qSpeech(coachIdx, it->q, revPly) : std::string(tr(S_ANALYSING));
        int yy = 184 + 38 + drawWrap(fTiny, say, tx, 184 + 38, tw, C_TEXT, 3) + 4;
        if (it && it->q >= 3) drawWrap(fTiny, reasonText(it->rsn, it->rarg, it->better), tx, yy, tw, C_DIM, 2);
    }
    if (coachCard) {
        const Persona& pr = PERSONAS[P_COACH0 + coachIdx];
        roundRect(PX + 24, 184, PW - 48, 128, 12, C_CARD2);
        drawCoach(PX + 24 + 40, 184 + 50, 30, G.cmMood);
        int tx = PX + 24 + 84, tw = PW - 48 - 84 - 14;
        bool dot = G.cmQ >= 0;
        std::string head = pr.name;
        if (dot) head = std::string(G.cmWho == 0 ? tr(S_YOU) : pr.name) + "  -  " + tr(S_Q0 + 2 * G.cmQ);
        if (dot) fillCircle(tx + 7.f, 184 + 20.f, 7, QCOL[G.cmQ]);
        drawText(fSml, head, tx + (dot ? 20 : 0), 184 + 8, dot ? QCOL[G.cmQ] : C_AMBER, 0, tw - (dot ? 20 : 0));
        std::string say = G.cmsg.empty() ? (persLang() ? coachLine(coachIdx, 0) : std::string(tr(S_C_HELLO))) : G.cmsg;
        int yy = 184 + 38;
        {
            static std::string lastSay; static Uint32 sayT0 = 0;
            if (say != lastSay) { lastSay = say; sayT0 = SDL_GetTicks(); }
            size_t n = fxOn ? (size_t)((SDL_GetTicks() - sayT0) / 16) : say.size();
            std::string shown = say;
            if (n < say.size()) { while (n > 0 && ((unsigned char)say[n] & 0xC0) == 0x80) n--; shown = say.substr(0, n); }
            yy += drawWrap(fTiny, shown, tx, yy, tw, C_TEXT, 3) + 4;
            if (shown.size() < say.size()) yy = 184 + 38 + 3 * (textH(fTiny) + 3) + 4 - 0;
        }
        if (!G.csub.empty()) drawWrap(fTiny, G.csub, tx, yy, tw, C_DIM, 2);
    }
    drawText(fTiny, tr(S_MOVES), PX + 28, labelY, C_DIM);
    {
        std::string op = openingName();
        if (!op.empty()) drawText(fTiny, op, PX + PW - 28, labelY, C_AMBER, 2, PW - 150);
    }
    int plies = (int)G.san.size();
    int rows = (plies + 1) / 2;
    int rowsY0 = labelY + 22;
    int maxRows = (590 - rowsY0) / 29, first = std::max(0, rows - maxRows);
    for (int r = first; r < rows; r++) {
        int y = rowsY0 + (r - first) * 29;
        if ((r & 1) == 0) roundRect(PX + 24, y - 2, PW - 48, 28, 6, C_CARD2);
        drawText(fSml, std::to_string(r + 1) + ".", PX + 42, y, C_DIM);
        int hl = reviewing ? revPly : plies - 1; bool lastW = (r * 2 == hl), lastB = (r * 2 + 1 == hl);
        if (lastW) roundRect(PX + 100, y - 1, 150, 26, 6, C_GREEND);
        drawText(fSml, G.san[r * 2], PX + 112, y, C_TEXT);
        if (r * 2 + 1 < plies) {
            if (lastB) roundRect(PX + 280, y - 1, 150, 26, 6, C_GREEND);
            drawText(fSml, G.san[r * 2 + 1], PX + 292, y, C_TEXT);
        }
    }
    if (plies == 0) drawText(fSml, tr(S_NOMOVES), PX + PW / 2, coachCard ? 430 : 380, C_DIM, 1, PW - 80);

    if (reviewing) {
        bool hasP = revPly >= 2, hasN = revPly + 2 < (int)G.mv.size();
        drawButton(btnRect[B_HINT], "<", I_BACK, hasP ? 0 : 2);
        drawButton(btnRect[B_UNDO], ">", I_NONE, hasN ? 1 : 2);
        drawButton(btnRect[B_NEW], tr(S_BACK), I_BACK, 0);
        drawButton(btnRect[B_MENU], tr(S_BOTS), I_GRID, 2);
        drawText(fTiny, std::string("< >  /  A ") + tr(S_PLAY) + "    B " + tr(S_BACK), PX + PW / 2, 674, C_DIM, 1, PW - 40);
        return;
    }
    if (G.two) {
        static const int names[3] = {S_VIEW_TABLE, S_VIEW_AUTO, S_VIEW_FIXED};
        drawButton(btnRect[B_HINT], tr(names[orient]), I_FLIP, 0);
    } else {
        drawButton(btnRect[B_HINT], tr(S_HINT), I_BULB, (humanTurn() && !J.active && !promoOpen) ? 1 : 2);
    }
    drawButton(btnRect[B_UNDO], tr(S_UNDO), I_UNDO, (G.hist.size() > 1 && !(J.active && J.kind == 1)) ? 0 : 2);
    drawButton(btnRect[B_NEW], tr(S_NEW), I_PLUS, 0);
    drawButton(btnRect[B_MENU], tr(S_BOTS), I_GRID, 0);
    std::string tip = std::string("Y ") + (G.two ? tr(S_BOARD) : tr(S_HINT)) + "    X " + tr(S_UNDO) + "    - " + tr(S_NEW) + "    ZL " + tr(S_BOTS) + "    ZR " + tr(S_BOARDSTYLE);
    drawText(fTiny, tip, PX + PW / 2, 674, C_DIM, 1, PW - 40);
}

static void drawPromoDialog() {
    fillRect(BX, BY, 8 * SQ, 8 * SQ, {0, 0, 0, 255}, 150);
    SDL_Rect p = promoPanel();
    bool rot = promoRotated();
    softShadow((float)p.x, (float)p.y, (float)p.w, (float)p.h, 16, 5);
    SDL_Texture* rt = getRT(rtPromo, p.w, p.h);
    if (!rt) return;
    beginRT(rt);
    roundRect(0, 0, (float)p.w, (float)p.h, 16, C_CARD);
    drawText(fMid, tr(S_PROMOTE), p.w / 2, 14, C_TEXT, 1, p.w - 40);
    int names[4] = {S_QUEEN, S_ROOK, S_BISHOP, S_KNIGHT};
    int color = cur().wtm ? 0 : 1;
    const Theme& th = THEMES[themeIdx];
    for (int i = 0; i < (int)promoMoves.size(); i++) {
        SDL_Rect b = promoBtnLocal(i);
        bool sel = (i == promoSel);
        roundRect((float)b.x, (float)b.y, (float)b.w, (float)b.h, 12, sel ? C_GREEND : C_CARD2);
        roundRect((float)b.x + 6, (float)b.y + 6, (float)b.w - 12, (float)b.h - 12, 10, (i & 1) ? th.dark : th.light);
        drawPiece(color, promoMoves[i].promo, (float)b.x + 6, (float)b.y + 6, (float)b.w - 12, 255, false);
        drawText(fTiny, tr(names[i]), b.x + b.w / 2, b.y + b.h + 8, sel ? C_GREEN : C_DIM, 1, 104);
        if (sel) {
            setC(C_GREEN);
            for (int k = 0; k < 3; k++) { SDL_Rect q = {b.x - k, b.y - k, b.w + 2 * k, b.h + 2 * k}; SDL_RenderDrawRect(R, &q); }
        }
    }
    endRT(rt, (float)p.x, (float)p.y, p.w, p.h, rot ? 180.0 : 0.0);
}

static void drawGameOver() {
    Status st = statusInfo();
    if (goSeen != G.gen) { goSeen = G.gen; goT0 = SDL_GetTicks(); }
    float t = fxOn ? (SDL_GetTicks() - goT0) / 1000.0f : 9.0f;
    float k = std::min(1.0f, t / 0.5f);
    float u = k - 1; float sc = 1 + 1.6f * u * u * u + 0.6f * u * u; sc = std::max(0.f, sc);
    float cx = BX + 4 * SQ, cy = BY + 4 * SQ;
    bool humanSide = !G.two;
    bool won = G.result != 3 && (G.two || ((G.result == 1) == G.humanWhite));
    Col rc = G.result == 3 ? Col{200, 200, 210, 255} : (G.two || won) ? C_GREEN : C_RED;
    fillRect((float)BX, (float)BY, 8.f * SQ, 8.f * SQ, {0, 0, 0, 255}, (int)(120 * k));
    rays(cx, cy, 340 * sc, 14, t * 0.35f, rc, 70);
    glowDot(cx, cy, 150 * sc, rc, 60);
    float bw = 500 * sc, bh = 214 * sc, bx = cx - bw / 2, by = cy - bh / 2;
    softShadow(bx, by, bw, bh, 18, 6);
    roundRect(bx - 2, by - 2, bw + 4, bh + 4, 20, rc);
    roundRect(bx, by, bw, bh, 18, {28, 27, 25, 248});
    gradRect(bx + 2, by + 2, bw - 4, 40 * sc, {rc.r, rc.g, rc.b, 60}, {rc.r, rc.g, rc.b, 0});
    if (k < 0.8f) return;
    float bob = sinf(t * 3.0f) * 2.0f;
    if (humanSide) {
        int pi = oppPi();
        drawPortrait(cx - 190, cy - 6 + (won ? 0 : bob), 40, pi, G.result == 3 ? 0 : won ? 4 : 1);
        drawPortrait(cx + 190, cy - 6 + (won ? bob : 0), 40, P_YOU, G.result == 3 ? 0 : won ? 1 : 2);
        if (G.result != 3) drawStar(won ? cx + 190 : cx - 190, cy - 62 + (won ? bob : 0), 14, C_AMBER);
    } else {
        drawPiece(0, 6, cx - 224, cy - 40, 68, 255, true);
        drawPiece(1, 6, cx + 156, cy - 40, 68, 255, true);
    }
    drawText(fBig, st.title, (int)cx, (int)(by + 28), C_TEXT, 1, 280);
    drawText(fSml, st.sub, (int)cx, (int)(by + 78), rc, 1, 280);
    if (revAvailable()) drawButton(revBtnRect(), trf(S_REVIEW, PERSONAS[P_COACH0 + coachIdx].name), I_BULB, 1);
    else drawText(fTiny, tr(S_GAMEOVER_TIP), (int)cx, (int)(by + bh - 36), C_DIM, 1, (int)bw - 24);
    if (fxOn && won && t < 4) { static Uint32 lastSpark = 0; if (SDL_GetTicks() - lastSpark > 120) { lastSpark = SDL_GetTicks(); spawnSparks(BX + (float)(rngNext() % (8 * SQ)), BY + 40.f + rngNext() % 200, 3, C_AMBER); } }
}

// ------------------------------------------------------------------ learn tab: Coach Kai, daily puzzle, puzzles, lessons

struct LessonDef { const char* fen; int target; int goal; int titleStr; }; // goal 0 = reach the star square, 1 = deliver mate
static int sqOf(const char* n) { return (8 - (n[1] - '0')) * 8 + (n[0] - 'a'); }
static const LessonDef LESSONS[NLEG] = {
    {"4k3/8/8/8/8/8/8/R3K3 w - -", 8, 0, S_ROOK},        // Ra7
    {"4k3/8/8/8/8/8/P7/2B1K3 w - -", 30, 0, S_BISHOP},    // Bg5 -> index set below via sqOf
    {"4k3/8/8/8/4N3/8/P7/4K3 w - -", 42, 0, S_KNIGHT},
    {"4k3/8/8/8/8/8/8/3QK3 w - -", 38, 0, S_QUEEN},
    {"4k3/8/8/8/8/8/P7/4K3 w - -", 51, 0, S_KING},
    {"4k3/8/8/3n4/4P3/8/8/4K3 w - -", 27, 0, S_PAWN},
    {"4k3/8/8/8/8/8/4r3/4K3 w - -", 52, 0, S_CHECK},
    {"6k1/5ppp/8/8/8/8/8/R3K3 w - -", 0, 1, S_MATE},
};
static int lessonTarget(int i) {
    static const char* t[NLEG] = {"a7", "g5", "c3", "g4", "d2", "d5", "e2", ""};
    if (i >= NLEG) return -1;
    return t[i][0] ? sqOf(t[i]) : -1;
}

static bool isRo() { return !strcmp(LANGS[langIdx].code, "ro"); }
static std::string lessonTitle(int i) { return i < NLEG ? std::string(tr(LESSONS[i].titleStr)) : std::string(LESSON2[i - NLEG].title[isRo() ? 1 : 0]); }
static std::string lessonCat(int i) { return i < NLEG ? std::string("Basics") : std::string(LESSON2[i - NLEG].cat[0]); }
static int lessonPiece(int i) { static const int pieceOf[NLEG] = {4, 3, 2, 5, 6, 1, 4, 5}; return i < NLEG ? pieceOf[i] : LESSON2[i - NLEG].piece; }
static std::string lessonIntro(int i) { return i < NLEG ? std::string(tr(S_L0 + i)) : std::string(LESSON2[i - NLEG].intro[isRo() ? 1 : 0]); }
enum { TK_PUZZLE, TK_LESSON };
struct Task {
    bool active = false;
    int type = TK_PUZZLE;
    int id = 0;                 // puzzle index or lesson index
    bool daily = false;
    int from = SCR_LEARN;       // screen to return to (a Screen value)
    std::vector<std::string> sol;
    int step = 0;
    int mode = 0;               // 0 scripted puzzle, 1 reach target, 2 deliver mate
    int kind = 0;               // puzzle kind
    int target = -1;
    bool solved = false, revealed = false;
    int hintLevel = 0;
    Uint32 oppAt = 0, solvedAt = 0, moodAt = 0;
    int mood = 0;               // 0 happy, 1 cheering, 2 oops, 3 thinking
    std::string say;
    bool savedSide = true;
    bool rush = false, over = false;   // puzzle rush
    Uint32 rushEnd = 0, nextAt = 0;
    int lives = 3, score = 0;
};
static Task T;

static int learnSel = 0, plistKind = 0, plistSel = 0, llistSel = 0;
static int kindStart[4] = {0, 0, 0, 0};   // PUZZLES are grouped by kind; kindStart[k]..kindStart[k+1]-1

static void setCoach(const std::string& text, int mood) { T.say = text; T.mood = mood; T.moodAt = SDL_GetTicks(); }

static Move parseUci(const Pos& p, const std::string& u) {
    int f = sqOf(u.c_str()), t = sqOf(u.c_str() + 2);
    int pr = u.size() > 4 ? (u[4] == 'q' ? 5 : u[4] == 'r' ? 4 : u[4] == 'b' ? 3 : 2) : 0;
    std::vector<Move> all; legalMoves(p, all);
    for (auto& m : all) if (m.from == f && m.to == t && (!pr || m.promo == pr)) return m;
    return Move{f, t, pr};
}
static bool isMatePos(const Pos& p) { std::vector<Move> m; legalMoves(p, m); return m.empty() && inCheck(p); }

static void splitSol(const char* s, std::vector<std::string>& out) {
    out.clear();
    std::string cur;
    for (const char* c = s; ; c++) {
        if (*c == ' ' || !*c) { if (!cur.empty()) out.push_back(cur); cur.clear(); if (!*c) break; }
        else cur += *c;
    }
}

static void taskLoadPosition(const char* fen) {
    Pos p;
    if (!fenToPos(fen, p)) p = startPos();
    G.two = false;
    G.humanWhite = p.wtm;
    G.hist.clear(); G.mv.clear(); G.san.clear(); G.hm.clear();
    G.hist.push_back(p); G.hm.push_back(0);
    G.gen++;
    clearSel();
    promoOpen = false; promoMoves.clear();
    hintValid = false; hintFrom = -1; anim.on = false;
    cursorSq = p.wtm ? 52 : 12;
    updateResult();
}

static void taskStartCommon(int from) {
    if (!T.active) T.savedSide = G.humanWhite;
    T.active = true; T.from = from; T.step = 0; T.solved = false; T.revealed = false; T.hintLevel = 0;
    T.oppAt = 0; T.solvedAt = 0; screen = SCR_PUZZLE; showCursor = false;
}

static void startPuzzleRaw(int idx, int from, bool daily, bool rush) {
    idx = (idx % NPUZZLES + NPUZZLES) % NPUZZLES;
    taskStartCommon(from);
    T.rush = rush; T.nextAt = 0;
    T.type = TK_PUZZLE; T.id = idx; T.daily = daily; T.kind = PUZZLES[idx].kind; T.mode = 0; T.target = -1;
    splitSol(PUZZLES[idx].sol, T.sol);
    taskLoadPosition(PUZZLES[idx].fen);
    starSq = -1;
    setCoach(tr(T.kind == 0 ? S_C_M1 : T.kind == 1 ? S_C_M2 : S_C_START), 3);
}
static void startPuzzle(int idx, int from, bool daily) { startPuzzleRaw(idx, from, daily, false); }

static int rushPick() {
    int kind = T.score < 4 ? 0 : T.score < 9 ? (int)(rngNext() % 2) : (int)(rngNext() % 3);
    int lo = kindStart[kind], hi = kindStart[kind + 1];
    return lo + (int)(rngNext() % (uint32_t)(hi - lo));
}
static void rushNext() { startPuzzleRaw(rushPick(), SCR_LEARN, false, true); }
static void startRush() {
    T.score = 0; T.lives = 3; T.over = false;
    rushNext();
    T.rushEnd = SDL_GetTicks() + 180000;
    setCoach(tr(S_RUSHINTRO), 1);
}
static void rushFinish(int why) { // 0 = time, 1 = out of lives
    if (T.over) return;
    T.over = true; T.nextAt = 0; T.oppAt = 0;
    stPlayed += 0;
    if (T.score > rushBest) rushBest = T.score;
    addXP(T.score * 5);
    if (T.score >= 10) unlockAch(6);
    setCoach(std::string(tr(why == 0 ? S_RUSHTIME : S_RUSHLIVES)) + " " + trf(S_SCORE, std::to_string(T.score)), T.score >= 5 ? 1 : 2);
    if (fxOn) { playSfx(T.score >= 5 ? SFX_WIN : SFX_LOSE); if (T.score >= 5) spawnConfetti(PX, PX + PW, 50); }
    checkAch();
    saveSettings();
}

static void startLesson(int idx, int from) {
    idx = (idx % NLESSONS + NLESSONS) % NLESSONS;
    taskStartCommon(from);
    T.type = TK_LESSON; T.id = idx; T.daily = false; T.kind = 0; T.sol.clear();
    if (idx >= NLEG) {
        const Lesson2& L2 = LESSON2[idx - NLEG];
        T.mode = 0; T.target = -1;
        splitSol(L2.sol, T.sol);
        taskLoadPosition(L2.fen);
        starSq = -1;
    } else {
        T.mode = LESSONS[idx].goal == 0 ? 1 : 2;
        T.target = lessonTarget(idx);
        taskLoadPosition(LESSONS[idx].fen);
        starSq = T.target;
    }
    setCoach(lessonIntro(idx), 0);
}

static int dailyIndex() { return (int)(((long long)todayDay() * 37 + 11) % NPUZZLES); }

static void taskExit() {
    T.active = false; T.rush = false; T.over = false;
    starSq = -1; hintFrom = -1; hintValid = false;
    G.two = false; G.humanWhite = T.savedSide;
    newGame();
    screen = (Screen)T.from;
}

static void taskFinish() {
    T.solved = true; T.solvedAt = SDL_GetTicks();
    if (fxOn) playSfx(SFX_GOOD);
    if (T.type == TK_LESSON) {
        if (!lsSolved[T.id]) addXP(20);
        lsSolved[T.id] = 1;
        setCoach(T.id >= NLEG ? std::string(LESSON2[T.id - NLEG].done[isRo() ? 1 : 0]) : std::string(tr(S_C_LDONE)), 1);
        if (fxOn) spawnConfetti(PX, PX + PW, 40);
    } else if (T.rush) {
        T.score++;
        if (!pzSolved[T.id]) pzSolved[T.id] = 1;
        T.nextAt = SDL_GetTicks() + 500;
        setCoach(tr(S_C_GOOD), 1);
        checkAch();
        starSq = -1; hintFrom = -1; hintValid = false;
        return;
    } else {
        if (!T.revealed) {
            if (!pzSolved[T.id]) addXP(15);
            pzSolved[T.id] = 1;
        }
        if (T.daily && !T.revealed) {
            int d = todayDay();
            if (lastDay != d) { streak = (lastDay == d - 1) ? streak + 1 : 1; lastDay = d; addXP(25); }
        }
        setCoach(tr(S_C_SOLVED), 1);
        if (fxOn) spawnConfetti(PX, PX + PW, 40);
    }
    checkAch();
    starSq = -1; hintFrom = -1; hintValid = false;
    saveSettings();
}

static void taskTry(const Move& m) {
    promoOpen = false; promoMoves.clear();
    if (T.solved || T.oppAt || T.over || T.nextAt) { clearSel(); return; }
    const Pos before = cur();
    bool ok = false;
    if (T.mode == 0) {
        Move want = parseUci(before, T.sol[T.step]);
        bool lastUser = T.step + 1 >= (int)T.sol.size();
        bool same = m.from == want.from && m.to == want.to && m.promo == want.promo;
        ok = same || (lastUser && T.kind != 2 && isMatePos(makeMove(before, m)));
    } else if (T.mode == 1) ok = (m.to == T.target);
    else ok = isMatePos(makeMove(before, m));
    if (!ok) {
        clearSel();
        setCoach(tr(S_C_WRONG), 2);
        if (fxOn) playSfx(SFX_BAD);
        if (T.rush) {
            T.lives--;
            if (T.lives <= 0) rushFinish(1); else T.nextAt = SDL_GetTicks() + 700;
        }
        return;
    }
    taskInternal = true; playMove(m); taskInternal = false;
    T.step++;
    if (T.mode != 0 || T.step >= (int)T.sol.size()) { taskFinish(); return; }
    setCoach(tr(S_C_GOOD), 0);
    T.oppAt = SDL_GetTicks() + 650;
}

static void updateTask() {
    if (screen != SCR_PUZZLE || !T.active) return;
    if (T.rush && !T.over) {
        if (SDL_GetTicks() >= T.rushEnd) rushFinish(0);
        else if (T.nextAt && SDL_GetTicks() >= T.nextAt) { T.nextAt = 0; rushNext(); }
    }
    if (T.oppAt && SDL_GetTicks() >= T.oppAt) {
        T.oppAt = 0;
        if (T.step < (int)T.sol.size()) {
            Move r = parseUci(cur(), T.sol[T.step]);
            taskInternal = true; playMove(r); taskInternal = false;
            T.step++;
            if (T.type == TK_LESSON) setCoach(lessonIntro(T.id), 3); else setCoach(tr(T.kind == 0 ? S_C_M1 : S_C_START), 3);
        }
    }
}

static Move taskAnswer() {
    const Pos& p = cur();
    if (T.mode == 0) return parseUci(p, T.sol[std::min(T.step, (int)T.sol.size() - 1)]);
    std::vector<Move> all; legalMoves(p, all);
    for (auto& m : all) {
        if (T.mode == 1 && m.to == T.target) return m;
        if (T.mode == 2 && isMatePos(makeMove(p, m))) return m;
    }
    return all.empty() ? Move{0, 0, 0} : all[0];
}

static void puzzleButton(int b) {
    if (T.rush && b != B_MENU) {
        if (b == B_NEW) {
            if (T.over) startRush();
            else if (!T.nextAt && !T.oppAt) { T.lives--; if (fxOn) playSfx(SFX_BAD); if (T.lives <= 0) rushFinish(1); else rushNext(); }
        }
        return;
    }
    switch (b) {
    case B_HINT: // Hint: first highlight the piece, then show the arrow
        if (T.solved || T.oppAt) break;
        if (T.hintLevel == 0) { hintFrom = taskAnswer().from; T.hintLevel = 1; setCoach(tr(S_C_HINT1), 3); }
        else { hintMv = taskAnswer(); hintValid = true; hintFrom = -1; T.hintLevel = 2; setCoach(tr(S_C_HINT2), 3); }
        break;
    case B_UNDO: // Solution
        if (T.solved || T.oppAt) break;
        hintMv = taskAnswer(); hintValid = true; hintFrom = -1; T.hintLevel = 2; T.revealed = true;
        setCoach(tr(S_C_SOL), 3);
        break;
    case B_NEW: // Next
        if (T.type == TK_LESSON) {
            if (T.id + 1 < NLESSONS) startLesson(T.id + 1, T.from); else taskExit();
        } else if (T.daily) taskExit();
        else {
            int k = T.kind, lo = kindStart[k], hi = kindStart[k + 1];
            int n = T.id + 1; if (n >= hi) n = lo;
            startPuzzle(n, T.from, false);
        }
        break;
    case B_MENU: taskExit(); break;
    }
}

// ---- drawing: wrapped text, coach, bubbles
static int drawWrap(TTF_Font* f, const std::string& s, int x, int y, int w, Col c, int maxLines) {
    std::vector<std::string> lines;
    std::string cur;
    int lastSp = -1;
    for (size_t i = 0; i < s.size();) {
        unsigned char b = (unsigned char)s[i];
        size_t n = b < 0x80 ? 1 : (b >> 5) == 6 ? 2 : (b >> 4) == 14 ? 3 : 4;
        std::string ch = s.substr(i, n);
        i += n;
        if (ch != " " && !cur.empty() && textW(f, cur + ch) > w) {
            if (lastSp >= 0) { lines.push_back(cur.substr(0, lastSp)); cur = cur.substr(lastSp + 1) + ch; }
            else { lines.push_back(cur); cur = ch; }
            lastSp = -1;
        } else {
            cur += ch;
            if (ch == " ") lastSp = (int)cur.size() - 1;
        }
    }
    if (!cur.empty()) lines.push_back(cur);
    int lh = textH(f) + 3, yy = y;
    for (int i = 0; i < (int)lines.size() && i < maxLines; i++) { drawText(f, lines[i], x, yy, c, 0, w + 6); yy += lh; }
    return yy - y;
}

static void drawCoach(float cx, float cy, float r, int mood) {
    cy += sinf(SDL_GetTicks() / 500.0f) * 1.5f;
    drawPortrait(cx, cy, r, P_COACH0 + coachIdx, mood);
}

static void drawBubble(int x, int y, int w, int h, const std::string& text, TTF_Font* f = nullptr) {
    if (!f) f = fSml;
    softShadow((float)x, (float)y, (float)w, (float)h, 14, 3);
    roundRect((float)x, (float)y, (float)w, (float)h, 14, C_CARD2);
    std::vector<SDL_Vertex> v;
    addTri(v, {x + 1.f, y + 26.f}, {x - 14.f, y + 40.f}, {x + 1.f, y + 54.f}, C_CARD2);
    flushTris(v);
    drawWrap(f, text, x + 16, y + 12, w - 32, C_TEXT, (h - 16) / (textH(f) + 3));
}

static SDL_Rect homeTabRect(int i) { return {PX + 24 + i * 165, 94, 158, 30}; }
static void drawHomeTabs(int active) {
    for (int i = 0; i < 3; i++) {
        SDL_Rect r = homeTabRect(i);
        bool on = (i == active);
        roundRect((float)r.x, (float)r.y, (float)r.w, (float)r.h, 9, on ? C_GREEN : C_CARD2);
        drawText(fSml, tr(i == 0 ? S_PLAY : i == 1 ? S_LEARN : S_PROFILE), r.x + r.w / 2, r.y + (r.h - textH(fSml)) / 2, on ? Col{255, 255, 255, 255} : C_DIM, 1, r.w - 16);
    }
}

static int solvedCount(int lo, int hi) { int n = 0; for (int i = lo; i < hi; i++) n += pzSolved[i] ? 1 : 0; return n; }
static int lessonsDone() { int n = 0; for (char c : lsSolved) n += c ? 1 : 0; return n; }
static SDL_Rect learnCard(int i) {
    static const int ys[4] = {228, 336, 420, 504}, hs[4] = {100, 76, 76, 76};
    return {PX + 24, ys[i], PW - 48, hs[i]};
}
static void drawProgress(int x, int y, int w, int done, int total) {
    roundRect((float)x, (float)y, (float)w, 8, 4, C_LINE);
    if (total > 0 && done > 0) roundRect((float)x, (float)y, std::max(8.f, (float)w * done / total), 8, 4, C_GREEN);
}

static void drawLearn() {
    drawPanelFrame();
    drawHomeTabs(1);
    drawCoach(PX + 24 + 40, 134 + 46, 34, 0);
    drawBubble(PX + 112, 134, PW - 24 - 112 - 24 + 24, 84, tr(S_C_HELLO));
    for (int i = 0; i < 4; i++) {
        SDL_Rect r = learnCard(i);
        bool sel = (i == learnSel);
        if (sel) roundRect(r.x - 3.f, r.y - 3.f, r.w + 6.f, r.h + 6.f, 17, C_GREEN);
        softShadow((float)r.x, (float)r.y, (float)r.w, (float)r.h, 14, 2);
        roundRect((float)r.x, (float)r.y, (float)r.w, (float)r.h, 14, sel ? Col{62, 59, 55, 255} : C_CARD2);
        float icx = r.x + 48.f, icy = r.y + r.h / 2.f;
        if (i == 0) { // calendar with today's day number
            roundRect(icx - 28, icy - 30, 56, 60, 9, {236, 236, 232, 255});
            roundRect(icx - 28, icy - 30, 56, 20, 9, C_GREEN);
            fillRect(icx - 28, icy - 20, 56, 10, C_GREEN);
            time_t t = time(nullptr); struct tm* lt = localtime(&t);
            drawText(fMid, std::to_string(lt ? lt->tm_mday : 1), (int)icx, (int)icy - 8, {40, 38, 36, 255}, 1);
        } else if (i == 1) drawPiece(0, 2, icx - 32, icy - 33, 64, 255, true);
        else if (i == 2) drawPiece(0, 1, icx - 32, icy - 33, 64, 255, true);
        else { // lightning bolt
            std::vector<SDL_Vertex> v;
            addTri(v, {icx + 6, icy - 32}, {icx - 20, icy + 4}, {icx - 1, icy + 4}, C_AMBER);
            addTri(v, {icx - 6, icy + 32}, {icx + 20, icy - 6}, {icx + 1, icy - 6}, C_AMBER);
            addTri(v, {icx + 6, icy - 32}, {icx - 1, icy + 4}, {icx + 1, icy - 6}, C_AMBER);
            addTri(v, {icx - 6, icy + 32}, {icx + 1, icy - 6}, {icx - 1, icy + 4}, C_AMBER);
            flushTris(v);
        }
        int tx = r.x + 100, tw = r.w - 100 - 44;
        const char* title = i == 0 ? tr(S_DAILY) : i == 1 ? tr(S_PUZZLES) : i == 2 ? tr(S_LESSONS) : tr(S_RUSH);
        drawText(fMid, title, tx, r.y + 8, C_TEXT, 0, i == 3 ? tw - 110 : tw);
        if (i == 0) {
            drawText(fTiny, tr(S_DAILYSUB), tx, r.y + 38, C_DIM, 0, tw);
            bool done = (lastDay == todayDay());
            drawText(fSml, trf(S_STREAK, std::to_string(curStreak())), tx, r.y + 56, C_AMBER, 0, tw);
            fillCircle(tx + 8.f, r.y + 90.f, 5, done ? C_GREEN : C_DIM);
            drawText(fTiny, tr(done ? S_SOLVEDTODAY : S_NOTYET), tx + 22, r.y + 81, done ? C_GREEN : C_DIM, 0, tw - 20);
        } else if (i == 1) {
            drawText(fTiny, trf(S_PROGRESS, std::to_string(solvedCount(0, NPUZZLES)) + "/" + std::to_string(NPUZZLES)), tx, r.y + 38, C_DIM, 0, tw);
            drawProgress(tx, r.y + 60, tw, solvedCount(0, NPUZZLES), NPUZZLES);
        } else if (i == 2) {
            drawText(fTiny, trf(S_PROGRESS, std::to_string(lessonsDone()) + "/" + std::to_string(NLESSONS)), tx, r.y + 38, C_DIM, 0, tw);
            drawProgress(tx, r.y + 60, tw, lessonsDone(), NLESSONS);
        } else {
            drawText(fTiny, tr(S_RUSHSUB), tx, r.y + 40, C_DIM, 0, tw);
            drawText(fTiny, trf(S_BEST, std::to_string(rushBest)), r.x + r.w - 44, r.y + 14, C_AMBER, 2, 120);
        }
        drawLine(r.x + r.w - 30.f, icy - 9, r.x + r.w - 20.f, icy, 4, C_DIM);
        drawLine(r.x + r.w - 20.f, icy, r.x + r.w - 30.f, icy + 9, 4, C_DIM);
    }
    drawText(fTiny, std::string("A ") + tr(S_PLAY) + "   L/R " + tr(S_PROFILE) + "   B " + tr(S_BACK) + "   ZR " + tr(S_BOARDSTYLE), PX + PW / 2, 678, C_DIM, 1, PW - 40);
}

static SDL_Rect kindTab(int i) { return {PX + 24 + i * 164, 124, 160, 40}; }
static SDL_Rect pzTile(int i) { return {PX + 24 + (i % 9) * 54, 178 + (i / 9) * 54, 50, 50}; }
static int llistTop = 0;   // first visible row
static SDL_Rect lsTile(int i) { int r = i / 2 - llistTop; if (r < 0 || r >= 7) return {-1000, -1000, 0, 0}; return {PX + 24 + (i % 2) * 244, 128 + r * 68, 236, 62}; }
static void llistFollow() { int r = llistSel / 2; if (r < llistTop) llistTop = r; if (r >= llistTop + 7) llistTop = r - 6; }
static SDL_Rect llUp() { return {PX + PW - 88, 90, 28, 26}; }
static SDL_Rect llDown() { return {PX + PW - 54, 90, 28, 26}; }

static void drawPlist() {
    drawPanelFrame();
    drawText(fSml, tr(S_PUZZLES), PX + 28, 96, C_DIM, 0, 260);
    drawText(fTiny, trf(S_PROGRESS, std::to_string(solvedCount(0, NPUZZLES)) + "/" + std::to_string(NPUZZLES)), PX + PW - 28, 99, C_DIM, 2, 220);
    for (int k = 0; k < 3; k++) {
        SDL_Rect r = kindTab(k);
        bool on = (k == plistKind);
        roundRect((float)r.x, (float)r.y, (float)r.w, (float)r.h, 10, on ? C_GREEN : C_CARD2);
        drawText(fTiny, tr(S_PK0 + k), r.x + r.w / 2, r.y + (r.h - textH(fTiny)) / 2, on ? Col{255, 255, 255, 255} : C_DIM, 1, r.w - 14);
    }
    int lo = kindStart[plistKind], hi = kindStart[plistKind + 1], n = hi - lo;
    for (int i = 0; i < n; i++) {
        SDL_Rect r = pzTile(i);
        bool sel = (i == plistSel), done = pzSolved[lo + i] != 0;
        if (sel) roundRect(r.x - 3.f, r.y - 3.f, r.w + 6.f, r.h + 6.f, 12, C_AMBER);
        roundRect((float)r.x, (float)r.y, (float)r.w, (float)r.h, 9, done ? C_GREEND : C_CARD2);
        if (done) drawCheck(r.x + r.w / 2.f, r.y + r.h / 2.f, 20, {255, 255, 255, 255});
        else drawText(fSml, std::to_string(i + 1), r.x + r.w / 2, r.y + (r.h - textH(fSml)) / 2, sel ? C_TEXT : C_DIM, 1, r.w - 6);
    }
    drawCoach(PX + 24 + 40, 442, 34, 0);
    drawBubble(PX + 112, 410, PW - 24 - 112, 84, tr(plistKind == 0 ? S_C_M1 : plistKind == 1 ? S_C_M2 : S_C_START));
    drawButton(btnRect[B_BACK], tr(S_BACK), I_BACK, 1);
    drawText(fTiny, std::string("D-pad   A ") + tr(S_PLAY) + "   L/R " + tr(S_PUZZLES) + "   B " + tr(S_BACK), PX + PW / 2, 678, C_DIM, 1, PW - 40);
}

static void drawLlist() {
    drawPanelFrame();
    drawText(fSml, tr(S_LESSONS), PX + 28, 96, C_DIM, 0, 200);
    drawText(fTiny, trf(S_PROGRESS, std::to_string(lessonsDone()) + "/" + std::to_string(NLESSONS)), PX + PW - 100, 99, C_DIM, 2, 200);
    for (int d = 0; d < 2; d++) {
        SDL_Rect r = d ? llDown() : llUp();
        roundRect((float)r.x, (float)r.y, (float)r.w, (float)r.h, 7, C_CARD2);
        float cx = r.x + r.w / 2.f, cy = r.y + r.h / 2.f, k = d ? 1.f : -1.f;
        std::vector<SDL_Vertex> v; addTri(v, {cx - 7, cy - 3 * k}, {cx + 7, cy - 3 * k}, {cx, cy + 4 * k}, C_DIM); flushTris(v);
    }
    for (int i = 0; i < NLESSONS; i++) {
        SDL_Rect r = lsTile(i);
        if (r.w == 0) continue;
        bool sel = (i == llistSel), done = lsSolved[i] != 0;
        if (sel) roundRect(r.x - 3.f, r.y - 3.f, r.w + 6.f, r.h + 6.f, 15, C_GREEN);
        roundRect((float)r.x, (float)r.y, (float)r.w, (float)r.h, 12, sel ? Col{62, 59, 55, 255} : C_CARD2);
        drawPiece(0, lessonPiece(i), r.x + 6.f, r.y + 5.f, 52, 255, true);
        drawText(fTiny, lessonCat(i) + "  " + std::to_string(i + 1), r.x + 64, r.y + 8, i < NLEG ? C_DIM : C_AMBER, 0, r.w - 64 - 36);
        drawText(fSml, lessonTitle(i), r.x + 64, r.y + 30, C_TEXT, 0, r.w - 64 - 36);
        if (done) { fillCircle(r.x + r.w - 20.f, r.y + 20.f, 11, C_GREEN); drawCheck(r.x + r.w - 20.f, r.y + 20.f, 12, {255, 255, 255, 255}); }
    }
    drawButton(btnRect[B_BACK], tr(S_BACK), I_BACK, 1);
    drawText(fTiny, std::string("D-pad   A ") + tr(S_PLAY) + "   B " + tr(S_BACK), PX + PW / 2, 678, C_DIM, 1, PW - 40);
}

static void drawConfetti() {
    if (!T.solved || T.rush) return;
    float t = (SDL_GetTicks() - T.solvedAt) / 1000.0f;
    if (t > 3.2f) return;
    static const Col cols[5] = {{255, 214, 64, 255}, {255, 120, 120, 255}, {110, 200, 255, 255}, {160, 230, 110, 255}, {220, 140, 255, 255}};
    for (int i = 0; i < 46; i++) {
        uint32_t h = (uint32_t)(i * 2654435761u + 12345u); h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
        float x = PX + 20 + (h % (PW - 40)), delay = (h >> 8 & 255) / 255.0f * 0.7f;
        float y = 30 + (t - delay) * (260 + (h >> 16 & 127)) ;
        if (t < delay || y > 690) continue;
        x += sinf(t * 4 + i) * 14;
        Col c = cols[i % 5];
        int a = t > 2.6f ? (int)(255 * (3.2f - t) / 0.6f) : 255;
        fillRect(x, y, 8, 12, c, a);
    }
}

static void drawPuzzle() {
    drawPanelFrame();
    std::string title;
    if (T.rush) title = tr(S_RUSH);
    else if (T.type == TK_LESSON) title = trf(S_LESSON, std::to_string(T.id + 1)) + " - " + lessonTitle(T.id);
    else if (T.daily) title = tr(S_DAILY);
    else title = std::string(tr(S_PK0 + T.kind)) + "  #" + std::to_string(T.id - kindStart[T.kind] + 1);
    drawText(fSml, title, PX + 28, 96, C_DIM, 0, PW - 56);
    drawCoach(PX + 24 + 44, 126 + 70, 40, T.mood);
    drawBubble(PX + 124, 126, PW - 24 - 124, 150, T.say, fMid);
    int ny = 296;
    if (T.rush) {
        int left = T.over ? 0 : (int)std::max<int>(0, (int)(T.rushEnd - SDL_GetTicks()));
        roundRect(PX + 24, ny, PW - 48, 72, 12, C_CARD2);
        char tb[16]; snprintf(tb, sizeof tb, "%d:%02d", left / 60000, (left / 1000) % 60);
        drawText(fBig, tb, PX + 44, ny + 8, left < 15000 ? C_RED : C_TEXT, 0, 160);
        for (int i = 0; i < 3; i++) {
            float hx = PX + PW - 60.f - i * 40, hy = ny + 28.f;
            Col hc = (2 - i) < T.lives ? C_RED : Col{70, 67, 63, 255};
            fillCircle(hx - 7, hy - 4, 9, hc); fillCircle(hx + 7, hy - 4, 9, hc);
            std::vector<SDL_Vertex> v; addTri(v, {hx - 15.5f, hy - 1}, {hx + 15.5f, hy - 1}, {hx, hy + 16}, hc); flushTris(v);
        }
        roundRect(PX + 44, ny + 58.f, PW - 88, 6, 3, C_LINE);
        roundRect(PX + 44, ny + 58.f, std::max(6.f, (PW - 88) * left / 180000.0f), 6, 3, left < 15000 ? C_RED : C_GREEN);
    } else if (!T.solved) {
        bool w = cur().wtm;
        roundRect(PX + 24, ny, PW - 48, 72, 12, C_CARD2);
        drawPiece(w ? 0 : 1, 6, PX + 34.f, ny + 2.f, 66, 255, true);
        drawText(fMid, tr(w ? S_WHITE_MOVE : S_BLACK_MOVE), PX + 112, ny + 22, C_TEXT, 0, PW - 48 - 100 - 20);
        if (T.type == TK_PUZZLE) { // step pips
            int total = (int)(T.sol.size() + 1) / 2, done = (T.step + 1) / 2;
            for (int i = 0; i < total; i++) roundRect((float)(PX + 112 + i * 34), ny + 58.f, 28, 6, 3, i < done ? C_GREEN : C_LINE);
        }
    } else {
        roundRect(PX + 24, ny, PW - 48, 72, 12, C_GREEND);
        fillCircle(PX + 66.f, ny + 36.f, 22, C_GREEN);
        drawCheck(PX + 66.f, ny + 36.f, 24, {255, 255, 255, 255});
        std::string msg = T.type == TK_LESSON ? tr(S_C_LDONE) : T.daily ? trf(S_STREAK, std::to_string(curStreak())) : tr(S_C_SOLVED);
        drawText(fMid, msg, PX + 104, ny + 22, {255, 255, 255, 255}, 0, PW - 48 - 104 - 16);
    }
    // progress card
    {
        int cy = 388;
        roundRect(PX + 24, cy, PW - 48, 84, 12, C_CARD2);
        std::string a1, a2; int done = 0, total = 1;
        if (T.rush) { a1 = trf(S_SCORE, std::to_string(T.score)); a2 = trf(S_BEST, std::to_string(std::max(rushBest, T.score))); done = T.score; total = std::max(10, T.score); }
        else if (T.type == TK_LESSON) { a1 = tr(S_LESSONS); done = lessonsDone(); total = NLESSONS; }
        else if (T.daily) { a1 = tr(S_DAILY); done = std::min(curStreak(), 7); total = 7; }
        else { int lo = kindStart[T.kind], hi = kindStart[T.kind + 1]; a1 = tr(S_PK0 + T.kind); done = solvedCount(lo, hi); total = hi - lo; }
        if (!T.rush) a2 = T.daily && T.type == TK_PUZZLE ? trf(S_STREAK, std::to_string(curStreak())) : trf(S_PROGRESS, std::to_string(done) + "/" + std::to_string(total));
        drawText(fSml, a1, PX + 44, cy + 14, C_TEXT, 0, 240);
        drawText(fSml, a2, PX + PW - 44, cy + 14, C_AMBER, 2, 220);
        drawProgress(PX + 44, cy + 52, PW - 88, done, total);
    }
    bool off = T.solved || T.oppAt || T.rush;
    drawButton(btnRect[B_HINT], tr(S_HINT), I_BULB, off ? 2 : 0);
    drawButton(btnRect[B_UNDO], tr(S_SOLUTION), I_GRID, off ? 2 : 0, fTiny);
    drawButton(btnRect[B_NEW], tr(S_NEXT), I_PLAY, (T.solved && !T.rush) || T.over ? 1 : 0, fTiny);
    drawButton(btnRect[B_MENU], tr(S_BACK), I_BACK, 0, fTiny);
    drawText(fTiny, std::string("Y ") + tr(S_HINT) + "   X " + tr(S_SOLUTION) + "   - " + tr(S_NEXT) + "   ZL " + tr(S_BACK), PX + PW / 2, 678, C_DIM, 1, PW - 40);
    drawConfetti();
}

// ---- input
static void learnOpen(int i) {
    if (i == 0) startPuzzle(dailyIndex(), SCR_LEARN, true);
    else if (i == 1) { screen = SCR_PLIST; }
    else if (i == 2) screen = SCR_LLIST;
    else startRush();
}

static bool learnTap(int x, int y) {
    if (screen == SCR_LEARN) {
        if (hit(homeTabRect(0), x, y)) { screen = SCR_MENU; return true; }
        if (hit(homeTabRect(2), x, y)) { screen = SCR_PROFILE; return true; }
        for (int i = 0; i < 4; i++) if (hit(learnCard(i), x, y)) { if (learnSel == i) learnOpen(i); else learnSel = i; return true; }
        return true;
    }
    if (screen == SCR_PLIST) {
        for (int k = 0; k < 3; k++) if (hit(kindTab(k), x, y)) { plistKind = k; plistSel = 0; return true; }
        int n = kindStart[plistKind + 1] - kindStart[plistKind];
        for (int i = 0; i < n; i++) if (hit(pzTile(i), x, y)) { plistSel = i; startPuzzle(kindStart[plistKind] + i, SCR_PLIST, false); return true; }
        if (hit(btnRect[B_BACK], x, y)) screen = SCR_LEARN;
        return true;
    }
    if (screen == SCR_LLIST) {
        if (hit(llUp(), x, y)) { llistTop = std::max(0, llistTop - 3); return true; }
        if (hit(llDown(), x, y)) { llistTop = std::min(std::max(0, (NLESSONS + 1) / 2 - 7), llistTop + 3); return true; }
        for (int i = 0; i < NLESSONS; i++) if (hit(lsTile(i), x, y)) { llistSel = i; startLesson(i, SCR_LLIST); return true; }
        if (hit(btnRect[B_BACK], x, y)) screen = SCR_LEARN;
        return true;
    }
    return false;
}

static void learnAct(int a) {
    if (screen == SCR_LEARN) {
        switch (a) {
        case A_UP: learnSel = std::max(0, learnSel - 1); break;
        case A_DOWN: learnSel = std::min(3, learnSel + 1); break;
        case A_A: learnOpen(learnSel); break;
        case A_B: case A_L: screen = SCR_MENU; break;
        case A_R: screen = SCR_PROFILE; break;
        }
    } else if (screen == SCR_PLIST) {
        int n = kindStart[plistKind + 1] - kindStart[plistKind];
        switch (a) {
        case A_LEFT: plistSel = std::max(0, plistSel - 1); break;
        case A_RIGHT: plistSel = std::min(n - 1, plistSel + 1); break;
        case A_UP: if (plistSel >= 9) plistSel -= 9; break;
        case A_DOWN: if (plistSel + 9 < n) plistSel += 9; break;
        case A_L: plistKind = (plistKind + 2) % 3; plistSel = 0; break;
        case A_R: plistKind = (plistKind + 1) % 3; plistSel = 0; break;
        case A_A: startPuzzle(kindStart[plistKind] + plistSel, SCR_PLIST, false); break;
        case A_B: screen = SCR_LEARN; break;
        }
    } else if (screen == SCR_LLIST) {
        switch (a) {
        case A_LEFT: if (llistSel % 2) llistSel--; break;
        case A_RIGHT: if (llistSel % 2 == 0 && llistSel + 1 < NLESSONS) llistSel++; break;
        case A_UP: if (llistSel >= 2) llistSel -= 2; break;
        case A_DOWN: if (llistSel + 2 < NLESSONS) llistSel += 2; break;
        case A_A: startLesson(llistSel, SCR_LLIST); break;
        case A_B: screen = SCR_LEARN; break;
        }
        llistFollow();
    }
}

// ------------------------------------------------------------------ home screen (board left, menu right)

static void drawProfile() {
    drawPanelFrame();
    drawHomeTabs(2);
    // level card
    roundRect(PX + 24, 134, PW - 48, 96, 14, C_CARD2);
    drawPortrait(PX + 24 + 52, 134 + 48, 34, P_YOU, 1);
    int lv = levelOf(xp);
    drawText(fBig, trf(S_LEVEL, std::to_string(lv)), PX + 24 + 104, 134 + 12, C_TEXT, 0, 230);
    drawText(fSml, trf(S_XPF, std::to_string(xp)), PX + PW - 24 - 20, 134 + 18, C_AMBER, 2, 150);
    drawProgress(PX + 24 + 104, 134 + 66, PW - 48 - 104 - 20, (int)(levelFrac(xp) * 1000), 1000);
    // stats
    const int sv[4] = {stPlayed, stWon, stLost, stDrawn};
    const int sl[4] = {S_PLAYED, S_WON, S_LOST, S_DRAWN};
    for (int i = 0; i < 4; i++) {
        SDL_Rect r = {PX + 24 + i * 124, 242, 116, 66};
        roundRect((float)r.x, (float)r.y, (float)r.w, (float)r.h, 12, C_CARD2);
        drawText(fMid, std::to_string(sv[i]), r.x + r.w / 2, r.y + 8, i == 1 ? C_GREEN : i == 2 ? C_RED : C_TEXT, 1, r.w - 10);
        drawText(fTiny, tr(sl[i]), r.x + r.w / 2, r.y + 42, C_DIM, 1, r.w - 10);
    }
    int got = 0; for (int i = 0; i < NACH; i++) got += (achMask >> i) & 1;
    drawText(fSml, tr(S_ACHS), PX + 28, 322, C_DIM, 0, 300);
    drawText(fTiny, std::to_string(got) + "/" + std::to_string(NACH), PX + PW - 28, 326, C_AMBER, 2);
    for (int i = 0; i < NACH; i++) {
        SDL_Rect r = {PX + 24 + (i % 2) * 248, 350 + (i / 2) * 58, 240, 52};
        bool on = (achMask >> i) & 1;
        roundRect((float)r.x, (float)r.y, (float)r.w, (float)r.h, 10, C_CARD2);
        fillCircle(r.x + 28.f, r.y + 26.f, 17, on ? C_AMBER : Col{70, 67, 63, 255});
        if (on) drawStar(r.x + 28.f, r.y + 27.f, 11, {40, 38, 36, 255});
        else { roundRect(r.x + 21.f, r.y + 25.f, 14, 11, 3, {120, 117, 112, 255}); ringCircle(r.x + 28.f, r.y + 24.f, 5, 2.5f, {120, 117, 112, 255}); }
        std::string raw = tr(S_A0 + i), ti = raw, de;
        size_t bar = raw.find('|');
        if (bar != std::string::npos) { ti = raw.substr(0, bar); de = raw.substr(bar + 1); }
        drawText(fSml, ti, r.x + 56, r.y + 4, on ? C_TEXT : C_DIM, 0, r.w - 64);
        drawText(fTiny, de, r.x + 56, r.y + 29, C_DIM, 0, r.w - 64);
    }
    drawText(fTiny, std::string("L/R   B ") + tr(S_BACK) + "   ZR " + tr(S_BOARDSTYLE), PX + PW / 2, 678, C_DIM, 1, PW - 40);
}

static void drawMenu() {
    drawPanelFrame();
    drawHomeTabs(0);
    for (int i = 0; i < NBOTS; i++) {
        SDL_Rect r = cardRect(i);
        bool sel = (i == menuSel);
        const Bot& b = BOTS[i];
        if (sel) roundRect(r.x - 3.f, r.y - 3.f, r.w + 6.f, r.h + 6.f, 15, C_GREEN, 255);
        roundRect((float)r.x, (float)r.y, (float)r.w, (float)r.h, 12, sel ? Col{62, 59, 55, 255} : C_CARD2);
        drawAvatar(r.x + 32.f, r.y + r.h / 2.f, 19, i);
        drawText(fSml, b.name, r.x + 62, r.y + 5, C_TEXT, 0, 100);
        drawText(fSml, std::to_string(b.elo), r.x + r.w - 12, r.y + 5, C_GREEN, 2);
        drawText(fTiny, tr(S_BT0 + i), r.x + 62, r.y + 31, C_DIM, 0, r.w - 62 - 10);
    }
    drawText(fSml, tr(S_YOUPLAY), PX + 28, 516, C_DIM, 0, 108);
    drawButton(btnRect[M_WHITE], tr(S_WHITE), I_WHITE, G.humanWhite ? 3 : 0);
    drawButton(btnRect[M_BLACK], tr(S_BLACK), I_BLACK, G.humanWhite ? 0 : 3);
    drawButton(btnRect[M_TWO], tr(S_TWO), I_TWO, 0);
    drawButton(btnRect[M_CLOCK], clockIdx == 0 ? std::string(tr(S_NOCLOCK)) : trf(S_MINF, std::to_string(CLOCK_MS[clockIdx] / 60000)), I_CLOCK, clockIdx ? 3 : 0, fTiny);
    drawButton(btnRect[M_COACH], tr(S_COACHES), I_PERSON, 0, fTiny);
    drawButton(btnRect[M_SETTINGS], "", I_GEAR, 0);
    { float pu = 0.5f + 0.5f * sinf(SDL_GetTicks() / 400.0f); SDL_Rect pr = btnRect[M_PLAY]; roundRect(pr.x - 4.f, pr.y - 4.f, pr.w + 8.f, pr.h + 8.f, 14, C_GREEN, (int)(25 + 45 * pu)); }
    drawButton(btnRect[M_PLAY], tr(S_PLAY), I_PLAY, 1, fMid);
    std::string tip = std::string("A ") + tr(S_PLAY) + "   X " + tr(S_SIDE) + "   - " + tr(S_TWO) + "   Y " + tr(S_SETTINGS) + "   B " + tr(S_COACHES) + "   ZL " + tr(S_NOCLOCK) + "   + " + tr(S_QUIT);
    drawText(fTiny, tip, PX + PW / 2, 678, C_DIM, 1, PW - 40);
}

static void drawCoaches() {
    drawPanelFrame();
    drawText(fSml, tr(S_COACHES), PX + 28, 96, C_DIM, 0, PW - 56);
    bool ro = !strcmp(LANGS[langIdx].code, "ro");
    for (int i = 0; i < NCOACH; i++) {
        SDL_Rect r = coachCardRect(i);
        bool sel = (i == coachIdx);
        if (sel) roundRect(r.x - 3.f, r.y - 3.f, r.w + 6.f, r.h + 6.f, 15, C_GREEN);
        roundRect((float)r.x, (float)r.y, (float)r.w, (float)r.h, 12, sel ? Col{62, 59, 55, 255} : C_CARD2);
        drawPortrait(r.x + 28.f, r.y + r.h / 2.f, 20, P_COACH0 + i, sel ? 1 : 0);
        drawText(fSml, PERSONAS[P_COACH0 + i].name, r.x + 58, r.y + 4, C_TEXT, 0, r.w - 66);
        std::string tg = COACHES[i].tag[ro ? 1 : 0];
        size_t dsh = tg.find("  -  ");
        drawText(fTiny, dsh == std::string::npos ? tg : tg.substr(0, dsh), r.x + 58, r.y + 28, C_DIM, 0, r.w - 66);
    }
    {
        SDL_Rect r = {PX + 24, 372, PW - 48, 70};
        roundRect((float)r.x, (float)r.y, (float)r.w, (float)r.h, 12, C_CARD2);
        float bob = sinf(SDL_GetTicks() / 500.0f) * 1.5f;
        drawPortrait(r.x + 40.f, r.y + 35.f + bob, 28, P_COACH0 + coachIdx, 1);
        std::string tg = COACHES[coachIdx].tag[ro ? 1 : 0];
        size_t dsh = tg.find("  -  ");
        drawText(fMid, PERSONAS[P_COACH0 + coachIdx].name, r.x + 84, r.y + 4, C_TEXT, 0, 150);
        drawText(fTiny, dsh == std::string::npos ? tg : tg.substr(dsh + 5), r.x + 84 + 150, r.y + 12, C_AMBER, 0, r.w - 84 - 156);
        std::string say = persLang() ? coachLine(coachIdx, 0) : std::string(tr(S_C_HELLO));
        drawWrap(fTiny, "\"" + say + "\"", r.x + 84, r.y + 36, r.w - 96, C_DIM, 2);
    }
    drawText(fTiny, tr(S_DIFFICULTY), PX + 28, 446, C_DIM);
    for (int i = 0; i < 7; i++) {
        SDL_Rect r = eloChip(i);
        bool sel = (i == coachElo);
        roundRect((float)r.x, (float)r.y, (float)r.w, (float)r.h, 9, sel ? C_GREEN : C_CARD2);
        drawText(fSml, std::to_string(BOTS[COACH_BOT[i]].elo), r.x + r.w / 2, r.y + (r.h - textH(fSml)) / 2, sel ? Col{255, 255, 255, 255} : C_DIM, 1, r.w - 6);
    }
    drawText(fSml, tr(S_YOUPLAY), PX + 28, 516, C_DIM, 0, 108);
    drawButton(btnRect[M_WHITE], tr(S_WHITE), I_WHITE, G.humanWhite ? 3 : 0);
    drawButton(btnRect[M_BLACK], tr(S_BLACK), I_BLACK, G.humanWhite ? 0 : 3);
    drawButton(btnRect[M_TWO], tr(S_BACK), I_BACK, 0, fTiny);
    drawButton(btnRect[M_CLOCK], clockIdx == 0 ? std::string(tr(S_NOCLOCK)) : trf(S_MINF, std::to_string(CLOCK_MS[clockIdx] / 60000)), I_CLOCK, clockIdx ? 3 : 0, fTiny);
    { float pu = 0.5f + 0.5f * sinf(SDL_GetTicks() / 400.0f); SDL_Rect pr = btnRect[M_PLAY]; roundRect(pr.x - 4.f, pr.y - 4.f, pr.w + 8.f, pr.h + 8.f, 14, C_GREEN, (int)(25 + 45 * pu)); }
    drawButton(btnRect[M_PLAY], trf(S_PLAYVS, PERSONAS[P_COACH0 + coachIdx].name), I_PLAY, 1, fMid);
    drawText(fTiny, std::string("A ") + tr(S_PLAY) + "   X " + tr(S_SIDE) + "   B " + tr(S_BACK) + "   L/R " + tr(S_DIFFICULTY) + "   ZL " + tr(S_NOCLOCK), PX + PW / 2, 678, C_DIM, 1, PW - 40);
}

// ------------------------------------------------------------------ settings (same layout, board shows the theme live)

static void drawSettings() {
    drawPanelFrame();
    drawText(fSml, tr(S_SETTINGS), PX + 28, 96, C_DIM, 0, PW - 56);
    const Theme& cur_t = THEMES[themeIdx];
    for (int i = 0; i < 3; i++) {
        SDL_Rect r = tabRect(i);
        bool on = (setFocus == i);
        roundRect((float)r.x, (float)r.y, (float)r.w, (float)r.h, 10, on ? cur_t.accent : C_CARD2);
        drawText(fSml, tr(i == 0 ? S_BOARDSTYLE : i == 1 ? S_LANGUAGE : S_OPTIONS), r.x + r.w / 2, r.y + (r.h - textH(fSml)) / 2, on ? Col{255, 255, 255, 255} : C_DIM, 1, r.w - 20);
    }
    if (setFocus == 2) {
        for (int i = 0; i < 2; i++) {
            SDL_Rect r = optRect(i);
            bool on = i == 0 ? soundOn : coachOn, sel = (i == optSel);
            if (sel) roundRect(r.x - 3.f, r.y - 3.f, r.w + 6.f, r.h + 6.f, 15, cur_t.accent);
            roundRect((float)r.x, (float)r.y, (float)r.w, (float)r.h, 12, sel ? Col{62, 59, 55, 255} : C_CARD2);
            drawText(fMid, tr(i == 0 ? S_SOUND : S_COACHFB), r.x + 20, r.y + (r.h - textH(fMid)) / 2, C_TEXT, 0, r.w - 190);
            // toggle switch
            float tx = r.x + r.w - 150.f, ty = r.y + r.h / 2.f - 16;
            roundRect(tx, ty, 62, 32, 16, on ? C_GREEN : Col{86, 83, 79, 255});
            fillCircle(on ? tx + 46 : tx + 16, ty + 16, 12, {255, 255, 255, 255});
            drawText(fSml, tr(on ? S_ON : S_OFF), r.x + r.w - 20, r.y + (r.h - textH(fSml)) / 2, on ? C_GREEN : C_DIM, 2, 72);
        }
    } else if (setFocus == 0) {
        for (int i = 0; i < NTHEMES; i++) {
            SDL_Rect r = themeRect(i);
            bool sel = (i == themeIdx);
            const Theme& t = THEMES[i];
            if (sel) roundRect(r.x - 3.f, r.y - 3.f, r.w + 6.f, r.h + 6.f, 15, t.accent);
            roundRect((float)r.x, (float)r.y, (float)r.w, (float)r.h, 12, sel ? Col{62, 59, 55, 255} : C_CARD2);
            const int s = 14; // mini board preview (4 x 3 squares)
            float bx0 = r.x + 10.f, by0 = r.y + (r.h - 3 * s) / 2.f;
            for (int a = 0; a < 4; a++) for (int b = 0; b < 3; b++)
                fillRect(bx0 + a * s, by0 + b * s, (float)s, (float)s, ((a + b) & 1) ? t.dark : t.light);
            drawPiece(0, 2, bx0, by0, (float)s, 255, false);
            drawPiece(1, 5, bx0 + 2 * s, by0 + s, (float)s, 255, false);
            drawText(fSml, tr(S_TH0 + i), r.x + 78, r.y + (r.h - textH(fSml)) / 2, C_TEXT, 0, r.w - 78 - 40);
            fillCircle(r.x + r.w - 20.f, r.y + r.h / 2.f, 8, t.accent);
        }
        drawText(fTiny, std::string(tr(S_PIECES)) + ":  " + PT_NAMES[pieceTheme], PX + 28, 545, C_DIM, 0, PW - 56);
        for (int i = 0; i < NPT; i++) {
            SDL_Rect r = pieceChip(i);
            bool sel = (i == pieceTheme);
            if (sel) roundRect(r.x - 3.f, r.y - 3.f, r.w + 6.f, r.h + 6.f, 12, cur_t.accent);
            roundRect((float)r.x, (float)r.y, (float)r.w, (float)r.h, 10, sel ? Col{62, 59, 55, 255} : C_CARD2);
            drawPieceT(i, 0, 2, r.x + 2.f, r.y + 5.f, 30, 255, false);
            drawPieceT(i, 1, 2, r.x + 31.f, r.y + 5.f, 30, 255, false);
        }
    } else {
        for (int i = 0; i < NLANGS; i++) {
            SDL_Rect r = langRect(i);
            bool sel = (i == langIdx);
            roundRect((float)r.x, (float)r.y, (float)r.w, (float)r.h, 10, sel ? cur_t.accent : C_CARD2);
            TTF_Font* f = getFont(LANGS[i].fontSrc, 3);
            drawText(f, LANGS[i].name, r.x + 14, r.y + (r.h - textH(f)) / 2, sel ? Col{255, 255, 255, 255} : C_TEXT, 0, r.w - 62);
            std::string code = LANGS[i].code;
            for (auto& ch : code) ch = (char)toupper((unsigned char)ch);
            drawText(fTiny, code, r.x + r.w - 12, r.y + (r.h - textH(fTiny)) / 2, sel ? Col{255, 255, 255, 255} : C_DIM, 2);
        }
    }
    drawButton(btnRect[B_BACK], tr(S_BACK), I_BACK, 1);
    drawText(fTiny, "D-pad    A / B " + std::string(tr(S_BACK)) + "    ZR " + tr(S_BOARDSTYLE) + "    X " + tr(S_PIECES), PX + PW / 2, 678, C_DIM, 1, PW - 40);
}

static void drawHome() {
    showCursor = false;
    bool bars = (screen == SCR_MENU || screen == SCR_SETTINGS || screen == SCR_COACHES);
    if (screen == SCR_COACHES) botIdx = COACH_BOT[coachElo];
    else if (bars) botIdx = menuSel;     // top player bar previews the selected bot
    drawBoard();
    if (bars) drawPlayerBars();
    switch (screen) {
    case SCR_MENU: drawMenu(); break;
    case SCR_SETTINGS: drawSettings(); break;
    case SCR_COACHES: drawCoaches(); break;
    case SCR_LEARN: drawLearn(); break;
    case SCR_PROFILE: drawProfile(); break;
    case SCR_PLIST: drawPlist(); break;
    default: drawLlist(); break;
    }
}

static void renderScene() {
    if (screen == SCR_PUZZLE) { drawBoard(); drawPuzzle(); if (promoOpen) drawPromoDialog(); return; }
    if (screen != SCR_GAME) { drawHome(); return; }
    drawEvalBar();
    drawBoard();
    drawPlayerBars();
    drawPanel();
    if (G.result != 0 && !reviewing) drawGameOver();
    if (promoOpen) drawPromoDialog();
}

static void drawSplash() {
    if (!splashActive()) { splashOn = false; return; }
    float t = (SDL_GetTicks() - splashT0) / 1000.0f;
    float fade = t > 2.7f ? std::max(0.f, 1 - (t - 2.7f) / 0.7f) : 1.f;
    int A = (int)(255 * fade);
    fillRect(0, 0, W, H, {12, 11, 10, 255}, A);
    gradRect(0, 0, W, H, {C_GREEND.r, C_GREEND.g, C_GREEND.b, (Uint8)(90 * fade)}, {0, 0, 0, 0});
    float cx = W / 2.0f, cy = H / 2.0f - 50;
    rays(cx, cy, 700, 18, t * 0.3f, C_GREEN, (int)(60 * fade));
    glowDot(cx, cy, 260, C_GREEN, (int)(120 * fade));
    float k = std::min(1.0f, t / 0.9f); float u = k - 1; float e = 1 + 2.4f * u * u * u + 1.4f * u * u;
    float sz = 250 * e;
    drawPiece(0, 2, cx - sz / 2, cy - sz / 2 - 6 * sinf(t * 2), sz, A, true);
    ringCircle(cx, cy, 170 + 14 * sinf(t * 3), 3, C_GREEN, (int)(150 * fade));
    std::string title = "CHESSSWITCH";
    int tw = textW(fTitle, title), x0 = (int)(cx - tw / 2);
    int adv = 0;
    for (size_t i = 0; i < title.size(); i++) {
        float st = 0.7f + i * 0.07f; if (t < st) { adv += textW(fTitle, std::string(1, title[i])) ; continue; }
        float kk = std::min(1.0f, (t - st) / 0.25f);
        drawText(fTitle, std::string(1, title[i]), x0 + adv, (int)(cy + 150 - (1 - kk) * 30), i >= 5 ? C_GREEN : C_TEXT);
        adv += textW(fTitle, std::string(1, title[i]));
    }
    if (t > 1.5f) {
        drawText(fMid, "Made by OviC", (int)cx, (int)(cy + 216), C_AMBER, 1);
        sparkle(cx - 118, cy + 230, 8 + 3 * sinf(t * 6), C_AMBER, 200); sparkle(cx + 118, cy + 230, 8 + 3 * cosf(t * 6), C_AMBER, 200);
    }
    for (int i = 0; i < 24; i++) { float a = i * 2.399f + t * 0.4f, r = 150 + (i * 37) % 260; sparkle(cx + r * cosf(a), cy + r * 0.7f * sinf(a), 3 + (i % 4), i % 2 ? C_GREEN : Col{255, 255, 255, 255}, (int)(150 * fade * (0.5f + 0.5f * sinf(t * 4 + i)))); }
    drawText(fTiny, "A / touch", (int)cx, H - 36, C_DIM, 1);
}

static Screen lastScr = SCR_MENU; static Uint32 transT0 = 0;
static void render() {
    gradRect(0, 0, W, H, {56, 53, 49, 255}, {32, 30, 28, 255});
    drawBackground();
    Uint32 now = SDL_GetTicks();
    SDL_Rect vp = {0, 0, W, H};
    if (fxOn && shakeAmp > 0) {
        float tt = (now - shakeT0) / 380.0f;
        if (tt < 1) { float kk = (1 - tt) * (1 - tt) * shakeAmp; vp.x = (int)(sinf(now * 0.09f) * kk); vp.y = (int)(cosf(now * 0.12f) * kk); } else shakeAmp = 0;
    }
    SDL_RenderSetViewport(R, &vp);
    renderScene();
    SDL_RenderSetViewport(R, nullptr);
    if (fxOn) updateParticles();
    drawRings();
    drawParticles();
    if (fxOn && flashMax > 0) {
        float ft = (now - flashT0) / 1000.0f / flashLen;
        if (ft < 1) fillRect(0, 0, W, H, flashC, (int)(flashMax * (1 - ft) * (1 - ft))); else flashMax = 0;
    }
    if (screen != lastScr) { lastScr = screen; transT0 = now; }
    float tk = (now - transT0) / 420.0f;
    if (fxOn && tk < 1 && transT0) {
        fillRect(0, 0, W, H, {16, 15, 14, 255}, (int)(170 * (1 - tk) * (1 - tk)));
        float sx = -260 + (W + 520) * tk;
        SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_ADD);
        gradRectH(sx - 220, 0, 220, (float)H, {C_GREEN.r, C_GREEN.g, C_GREEN.b, 0}, {C_GREEN.r, C_GREEN.g, C_GREEN.b, 70});
        gradRectH(sx, 0, 90, (float)H, {C_GREEN.r, C_GREEN.g, C_GREEN.b, 70}, {C_GREEN.r, C_GREEN.g, C_GREEN.b, 0});
        SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND);
    }
    drawToast();
    drawSplash();
}

// ------------------------------------------------------------------ main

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
    int shotBot = -1, shotTheme = -1, shotLang = -1, shotOrient = -1;
    int shotReview = -1; int shotPuzzle = -1, shotLesson = -1; bool shotVerify = false, shotLearn = false, shotPlist = false, shotLlist = false, shotDaily = false, shotSolve = false, shotWrong = false;
    int shotSplash = -1; bool shotSheet = false, shotCoachScreen = false, shotCoachGame = false, shotDragHold = false; int shotPT = -1, shotCoach = -1, shotCoachElo = -1; std::string shotDrag;
    bool shotTimeout = false, shotQTest = false, shotFx = false, shotProfile = false, shotRush = false, shotOptTab = false; int shotClock = -1;
    bool shotLangTab = false, shotBlack = false, shotMenu = false, shotSettings = false, shotTwo = false;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) shotPath = argv[++i];
        else if (!strcmp(argv[i], "--bot") && i + 1 < argc) shotBot = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--theme") && i + 1 < argc) shotTheme = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--lang") && i + 1 < argc) shotLang = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--orient") && i + 1 < argc) shotOrient = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--play")) { while (i + 1 < argc && argv[i + 1][0] != '-') playList.push_back(argv[++i]); }
        else if (!strcmp(argv[i], "--force")) { while (i + 1 < argc && argv[i + 1][0] != '-') forceList.push_back(argv[++i]); }
        else if (!strcmp(argv[i], "--select")) { while (i + 1 < argc && argv[i + 1][0] != '-') selectList.push_back(argv[++i]); }
        else if (!strcmp(argv[i], "--black")) shotBlack = true;
        else if (!strcmp(argv[i], "--menu")) shotMenu = true;
        else if (!strcmp(argv[i], "--settings")) shotSettings = true;
        else if (!strcmp(argv[i], "--two")) shotTwo = true;
        else if (!strcmp(argv[i], "--langtab")) shotLangTab = true;
        else if (!strcmp(argv[i], "--verify")) shotVerify = true;
        else if (!strcmp(argv[i], "--review") && i + 1 < argc) shotReview = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--fx")) shotFx = true;
        else if (!strcmp(argv[i], "--splash") && i + 1 < argc) shotSplash = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--qtest")) shotQTest = true;
        else if (!strcmp(argv[i], "--timeout")) shotTimeout = true;
        else if (!strcmp(argv[i], "--coachscreen")) shotCoachScreen = true;
        else if (!strcmp(argv[i], "--sheet")) shotSheet = true;
        else if (!strcmp(argv[i], "--coachgame")) shotCoachGame = true;
        else if (!strcmp(argv[i], "--coach") && i + 1 < argc) shotCoach = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--coachelo") && i + 1 < argc) shotCoachElo = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--pt") && i + 1 < argc) shotPT = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--drag") && i + 1 < argc) shotDrag = argv[++i];
        else if (!strcmp(argv[i], "--draghold")) shotDragHold = true;
        else if (!strcmp(argv[i], "--clock") && i + 1 < argc) shotClock = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--profile")) shotProfile = true;
        else if (!strcmp(argv[i], "--rush")) shotRush = true;
        else if (!strcmp(argv[i], "--optionstab")) shotOptTab = true;
        else if (!strcmp(argv[i], "--learn")) shotLearn = true;
        else if (!strcmp(argv[i], "--plist")) shotPlist = true;
        else if (!strcmp(argv[i], "--llist")) shotLlist = true;
        else if (!strcmp(argv[i], "--daily")) shotDaily = true;
        else if (!strcmp(argv[i], "--solve")) shotSolve = true;
        else if (!strcmp(argv[i], "--wrong")) shotWrong = true;
        else if (!strcmp(argv[i], "--puzzle") && i + 1 < argc) shotPuzzle = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--lesson") && i + 1 < argc) shotLesson = atoi(argv[++i]);
    }
    (void)shotPath; (void)playList; (void)forceList; (void)selectList; (void)shotBot; (void)shotTheme; (void)shotLang;
    (void)shotOrient; (void)shotLangTab; (void)shotPuzzle; (void)shotLesson; (void)shotLearn; (void)shotVerify; (void)shotReview; (void)shotFx; (void)shotQTest; (void)shotTimeout; (void)shotCoachScreen; (void)shotSheet; (void)shotSplash; (void)shotCoachGame; (void)shotDragHold; (void)shotPT; (void)shotCoach; (void)shotCoachElo; (void)shotProfile; (void)shotRush; (void)shotOptTab; (void)shotClock; (void)shotPlist; (void)shotLlist; (void)shotDaily; (void)shotSolve; (void)shotWrong; (void)shotBlack; (void)shotMenu; (void)shotSettings; (void)shotTwo;
    noSave = (shotPath != nullptr);
    fxOn = (shotPath == nullptr) || shotFx;

    rngSeed((uint32_t)time(nullptr));
#ifdef __SWITCH__
    plInitialize(PlServiceType_User);
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    PadState pad;
    padInitializeDefault(&pad);
#endif
    if (SDL_Init(SDL_INIT_VIDEO) < 0) { SDL_Log("SDL_Init: %s", SDL_GetError()); return 1; }
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    SDL_Window* win = SDL_CreateWindow("ChessSwitch", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, W, H, 0);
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
    if (fxOn) initAudio();
    if (shotPath == nullptr) splashStart();
    pzSolved.assign(NPUZZLES, 0);
    lsSolved.assign(NLESSONS, 0);
    for (int k = 0; k < 4; k++) kindStart[k] = NPUZZLES;
    for (int i = NPUZZLES - 1; i >= 0; i--) kindStart[PUZZLES[i].kind] = i;
    kindStart[3] = NPUZZLES;
    {
        int t = 0, l = 0, o = OR_TABLE;
        if (!noSave) loadSettings(t, l, o);
        orient = o;
        applyTheme(t);
        applyLanguage(l);
    }
    buildPieces();
    for (int pi = 0; pi < (int)(sizeof PERSONAS / sizeof PERSONAS[0]); pi++) for (int md = 0; md < NPERSONA_MOODS; md++) portraitTex[pi][md] = bakePortrait(PERSONAS[pi], md);
    layoutButtons();
    newGame();

#ifndef __SWITCH__
    if (shotPath) {
        if (shotTheme >= 0) applyTheme(shotTheme);
        if (shotLang >= 0) applyLanguage(shotLang);
        if (shotOrient >= 0) orient = shotOrient;
        if (shotBot >= 0) { botIdx = shotBot; menuSel = shotBot; }
        if (shotQTest) {
            struct QT { const char* fen; const char* mv; int expectLo, expectHi; };
            const QT tests[] = {
                {"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq -", "e2e4", 0, 2},
                {"r1bqkbnr/pppp1ppp/2n5/4p2Q/2B1P3/8/PPPP1PPP/RNB1K1NR b KQkq -", "g8f6", 4, 5},
                {"r1bqkbnr/pppp1ppp/2n5/4p2Q/2B1P3/8/PPPP1PPP/RNB1K1NR b KQkq -", "g7g6", 0, 3},
                {"rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq -", "d1h5", 0, 3},
                {"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq -", "f2f3", 1, 4},
                {"4k3/8/8/8/8/8/4q3/R3K3 w - -", "a1a8", 3, 5},
                {"4k3/8/8/8/3p4/8/8/2Q1K3 w - -", "c1c3", 3, 5},
                {"6k1/5ppp/8/8/8/8/8/R3K3 w - -", "e1d1", 3, 5},
                {"4k3/8/8/3q4/8/8/8/3RK3 w - -", "e1f1", 3, 5},
            };
            int bad = 0;
            for (auto& t : tests) {
                Pos p; fenToPos(t.fen, p);
                Move m = parseUci(p, t.mv); int q, loss;
                AnRes ar = analyzeFull(p, m); q = ar.q; loss = ar.loss;
                printf("  reason=%d arg=%d better=%s | %s\n", ar.rsn, ar.rarg, ar.better.c_str(), reasonText(ar.rsn, ar.rarg, ar.better).c_str());
                bool ok = q >= t.expectLo && q <= t.expectHi;
                printf("%-8s q=%d loss=%d %s\n", t.mv, q, loss, ok ? "ok" : "UNEXPECTED"); if (!ok) bad++;
            }
            return bad ? 1 : 0;
        }
        if (shotClock >= 0) { clockIdx = shotClock; newGame(); }
        if (shotPT >= 0) pieceTheme = shotPT % NPT;
        if (shotCoach >= 0) coachIdx = shotCoach % NCOACH;
        if (shotCoachElo >= 0) coachElo = shotCoachElo % 7;
        if (shotSplash >= 0) { fxOn = true; splashOn = true; splashT0 = SDL_GetTicks() - shotSplash; render(); saveShot(shotPath); return 0; }
        if (shotSheet) {
            gradRect(0, 0, W, H, {56, 53, 49, 255}, {32, 30, 28, 255});
            for (int i = 0; i < 20; i++) drawPortrait(70 + (i % 10) * 125.f, 70 + (i / 10) * 135.f, 58, i, 0);
            for (int m = 0; m < 5; m++) { drawPortrait(70 + m * 125.f, 340 + 0.f, 58, 13 + 0, m); drawPortrait(700 + m * 125.f, 340.f, 58, 17, m); }
            for (int m = 0; m < 5; m++) { drawPortrait(70 + m * 125.f, 470.f, 58, 15, m); drawPortrait(700 + m * 125.f, 470.f, 58, 19, m); }
            for (int i = 0; i < 12; i++) drawPortrait(50 + i * 52.f, 600.f, 22, i, 0);
            for (int i = 0; i < 8; i++) drawPortrait(700 + i * 52.f, 600.f, 22, 12 + i, 0);
            saveShot(shotPath); return 0; }
        if (shotCoachScreen) { screen = SCR_COACHES; render(); saveShot(shotPath); printf("saved coach screen\n"); return 0; }
        if (shotProfile) { xp = 235; stPlayed = 14; stWon = 9; stLost = 3; stDrawn = 2; achMask = 0b1000100111; screen = SCR_PROFILE; render(); saveShot(shotPath); printf("saved profile\n"); return 0; }
        if (shotRush) { startRush(); rushBest = 12; T.score = 4; T.lives = 2; render(); saveShot(shotPath); printf("saved rush\n"); return 0; }
        if (shotMenu) { render(); saveShot(shotPath); printf("saved menu %s\n", shotPath); return 0; }
        if (shotSettings) { screen = SCR_SETTINGS; if (shotLangTab) setFocus = 1; if (shotOptTab) setFocus = 2; render(); saveShot(shotPath); printf("saved settings %s\n", shotPath); return 0; }
        if (shotVerify) { // drive every puzzle and lesson through the real input path (select piece, select square)
            int bad = 0;
            auto drive = [&](const char* what, int id) {
                for (int guard = 0; guard < 8 && !T.solved; guard++) {
                    Move a = taskAnswer();
                    boardSelect(a.from); boardSelect(a.to);
                    if (promoOpen) { for (auto& m : promoMoves) if (m.promo == a.promo) { Move mm = m; playMove(mm); break; } }
                    if (T.oppAt) { T.oppAt = 1; updateTask(); }
                }
                if (!T.solved) { printf("FAIL %s %d\n", what, id); bad++; }
            };
            for (int i = 0; i < NPUZZLES; i++) { startPuzzle(i, SCR_PLIST, false); drive("puzzle", i); }
            for (int i = 0; i < NLESSONS; i++) { startLesson(i, SCR_LLIST); drive("lesson", i); }
            printf("verify done: %d puzzles, %d lessons, %d failures\n", NPUZZLES, NLESSONS, bad);
            return bad ? 1 : 0;
        }
        if (shotLearn) { screen = SCR_LEARN; render(); saveShot(shotPath); printf("saved learn\n"); return 0; }
        if (shotPlist) { screen = SCR_PLIST; plistSel = 3; for (int i = 0; i < 6; i++) pzSolved[kindStart[plistKind] + i] = 1; render(); saveShot(shotPath); printf("saved plist\n"); return 0; }
        if (shotLlist) { screen = SCR_LLIST; lsSolved[0] = lsSolved[1] = 1; llistSel = 2; render(); saveShot(shotPath); printf("saved llist\n"); return 0; }
        if (shotPuzzle >= 0 || shotLesson >= 0 || shotDaily) {
            if (shotDaily) startPuzzle(dailyIndex(), SCR_LEARN, true);
            else if (shotPuzzle >= 0) startPuzzle(shotPuzzle, SCR_PLIST, false);
            else startLesson(shotLesson, SCR_LLIST);
            if (shotWrong) { // play some legal move that is not the answer
                std::vector<Move> all; legalMoves(cur(), all);
                Move ans = taskAnswer();
                for (auto& m : all) if (!(m.from == ans.from && m.to == ans.to) && m.to != T.target) { taskTry(m); break; }
            }
            if (shotSolve) { // play the scripted solution through the real move handler
                for (int guard = 0; guard < 8 && !T.solved; guard++) {
                    Move a = taskAnswer(); taskTry(a);
                    if (T.oppAt) { SDL_Delay(700); updateTask(); }
                }
                SDL_Delay(300);
            }
            if (!forceList.empty() && forceList[0] == "hint1") puzzleButton(B_HINT);
            if (!forceList.empty() && forceList[0] == "hint2") { puzzleButton(B_HINT); puzzleButton(B_HINT); }
            anim.on = false;
            render(); saveShot(shotPath);
            printf("saved puzzle id=%d solved=%d step=%d say=%s\n", T.id, (int)T.solved, T.step, T.say.c_str());
            return 0;
        }
        screen = SCR_GAME;
        if (shotTwo) { G.two = true; newGame(); }
        if (shotCoachGame) { G.coachGame = true; if (shotBot < 0) botIdx = COACH_BOT[coachElo]; newGame(); }
        if (shotBlack) { G.humanWhite = false; newGame(); }
        for (auto& u : forceList) { // apply moves directly for both sides (testing only)
            int f = uciSq(u, 0), t = uciSq(u, 2);
            int pr = u.size() > 4 ? (u[4] == 'q' ? 5 : u[4] == 'r' ? 4 : u[4] == 'b' ? 3 : 2) : 0;
            std::vector<Move> all; legalMoves(cur(), all);
            for (auto& m : all) if (m.from == f && m.to == t && (!pr || m.promo == pr)) { playMove(m); break; }
        }
        anim.on = false;
        if (shotTimeout) { G.ms[cur().wtm ? 0 : 1] = 40; SDL_Delay(120); updateClock(); updateClock(); updateGameEnd(); }
        if (shotBlack && forceList.empty()) { while (G.san.empty()) { updateJobs(); SDL_Delay(5); } }
        for (auto& u : playList) {
            boardSelect(uciSq(u, 0));
            boardSelect(uciSq(u, 2));
            Uint32 t0 = SDL_GetTicks();
            while ((botTurn() || J.active) && SDL_GetTicks() - t0 < 120000) { updateJobs(); SDL_Delay(5); }
            printf("after %s: bot replied %s (%u ms)\n", u.c_str(), G.san.empty() ? "-" : G.san.back().c_str(), SDL_GetTicks() - t0);
        }
        anim.on = false;
        if (shotDrag.size() >= 4) {
            SDL_Rect a = sqRect(uciSq(shotDrag, 0)), b = sqRect(uciSq(shotDrag, 2));
            pointerDown(a.x + SQ / 2, a.y + SQ / 2);
            pointerMove(a.x + SQ / 2 + 20, a.y + SQ / 2 - 20);
            if (shotDragHold) pointerMove(b.x + SQ / 2 + 10, b.y + SQ / 2 + 14);
            else { pointerMove(b.x + SQ / 2, b.y + SQ / 2); pointerUp(b.x + SQ / 2, b.y + SQ / 2); }
            Uint32 t0 = SDL_GetTicks();
            while (!shotDragHold && (botTurn() || J.active) && SDL_GetTicks() - t0 < 120000) { updateJobs(); SDL_Delay(5); }
            printf("drag %s -> plies=%d last=%s\n", shotDrag.c_str(), (int)G.san.size(), G.san.empty() ? "-" : G.san.back().c_str());
        }
        for (auto& u : selectList) { boardSelect(uciSq(u, 0)); if (u.size() >= 4) boardSelect(uciSq(u, 2)); }
        if (playList.empty() && forceList.empty() && selectList.empty() && !shotBlack && !shotTwo) { requestHint(); while (J.active) { updateJobs(); SDL_Delay(5); } }
        if (shotReview >= 0) {
            SDL_Rect b = revBtnRect(); onTap(b.x + b.w / 2, b.y + b.h / 2);
            int last = (int)G.mv.size() - 1; while (((last % 2 == 0) != G.humanWhite)) last--;
            while (!revReady(last)) SDL_Delay(5);
            for (int k = 0; k < shotReview; k++) revStep(1);
            for (int i = 0; i < (int)G.mv.size(); i++) if (revReady(i)) printf("ply %d q=%d loss=%d rsn=%d\n", i, rev[i].q, rev[i].loss, rev[i].rsn);
        }
        render();
        saveShot(shotPath);
        printf("saved %s, plies=%d result=%d promoOpen=%d\n", shotPath, (int)G.san.size(), G.result, (int)promoOpen);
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
            else if (e.type == SDL_FINGERDOWN) pointerDown((int)(e.tfinger.x * W), (int)(e.tfinger.y * H));
            else if (e.type == SDL_FINGERMOTION) pointerMove((int)(e.tfinger.x * W), (int)(e.tfinger.y * H));
            else if (e.type == SDL_FINGERUP) pointerUp((int)(e.tfinger.x * W), (int)(e.tfinger.y * H));
            else if (e.type == SDL_MOUSEMOTION && e.motion.which != SDL_TOUCH_MOUSEID) {
                float fx, fy;
                SDL_RenderWindowToLogical(R, e.motion.x, e.motion.y, &fx, &fy);
                pointerMove((int)fx, (int)fy);
            }
            else if (e.type == SDL_MOUSEBUTTONUP && e.button.which != SDL_TOUCH_MOUSEID) {
                float fx, fy;
                SDL_RenderWindowToLogical(R, e.button.x, e.button.y, &fx, &fy);
                pointerUp((int)fx, (int)fy);
            }
            else if (e.type == SDL_MOUSEBUTTONDOWN && e.button.which != SDL_TOUCH_MOUSEID) {
                float fx, fy;
                SDL_RenderWindowToLogical(R, e.button.x, e.button.y, &fx, &fy);
                pointerDown((int)fx, (int)fy);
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
                case SDLK_l: doAct(A_L); break;
                case SDLK_r: doAct(A_R); break;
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
        if (d & HidNpadButton_L) doAct(A_L);
        if (d & HidNpadButton_R) doAct(A_R);
#endif
        updateJobs();
        updateTask();
        updateClock();
        updateGameEnd();
        render();
        SDL_RenderPresent(R);
#ifndef __SWITCH__
        SDL_Delay(8);
#endif
    }

    saveSettings();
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
