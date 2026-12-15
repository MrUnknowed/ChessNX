// People: procedurally drawn illustrated portraits (bots + coaches) and coach dialogue.
// All characters are original inventions; any resemblance to real people is accidental.
#pragma once

struct Persona {
    const char* name;
    Col skin, hair, shirt, bg, eye;
    int hairStyle;   // 0 bald 1 crop 2 side-part 3 long 4 curly 5 bun 6 slick 7 bob
    int beard;       // 0 none 1 stubble 2 full 3 moustache 4 goatee
    int glasses;     // 0 none 1 round 2 square
    int hat;         // 0 none 1 beanie 2 cap
    int outfit;      // 0 tee 1 suit+tie 2 hoodie 3 sweater/cardigan
    bool female, phones;
    float fw;        // face width factor
    int age;         // 0 young 1 adult 2 old
    int brow;        // -1 soft  0 neutral  1 stern
    Col accent;
};

static Col shade(Col c, float k, int a = 255) { return {(Uint8)std::min(255.f, c.r * k), (Uint8)std::min(255.f, c.g * k), (Uint8)std::min(255.f, c.b * k), (Uint8)a}; }

static void fillEllipse(float cx, float cy, float rx, float ry, Col col, int a = -1) {
    if (a >= 0) col.a = (Uint8)a;
    const int N = 40;
    std::vector<SDL_Vertex> v;
    for (int i = 0; i < N; i++) {
        float a0 = 6.2831853f * i / N, a1 = 6.2831853f * (i + 1) / N;
        addTri(v, {cx, cy}, {cx + rx * cosf(a0), cy + ry * sinf(a0)}, {cx + rx * cosf(a1), cy + ry * sinf(a1)}, col);
    }
    flushTris(v);
}
static void fillQuad(SDL_FPoint a, SDL_FPoint b, SDL_FPoint c, SDL_FPoint d, Col col) {
    std::vector<SDL_Vertex> v; addTri(v, a, b, c, col); addTri(v, a, c, d, col); flushTris(v);
}
// tapered stroke from p to q (thickness t0 at p, t1 at q), slightly curved by lifting the middle
static void taper(float x0, float y0, float x1, float y1, float t0, float t1, Col col, float bow = 0) {
    float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy); if (l < 0.01f) return;
    float nx = -dy / l, ny = dx / l, mx = (x0 + x1) / 2 + nx * bow, my = (y0 + y1) / 2 + ny * bow;
    float tm = (t0 + t1) / 2;
    std::vector<SDL_Vertex> v;
    SDL_FPoint a0 = {x0 + nx * t0 / 2, y0 + ny * t0 / 2}, a1 = {x0 - nx * t0 / 2, y0 - ny * t0 / 2};
    SDL_FPoint m0 = {mx + nx * tm / 2, my + ny * tm / 2}, m1 = {mx - nx * tm / 2, my - ny * tm / 2};
    SDL_FPoint b0 = {x1 + nx * t1 / 2, y1 + ny * t1 / 2}, b1 = {x1 - nx * t1 / 2, y1 - ny * t1 / 2};
    addTri(v, a0, a1, m1, col); addTri(v, a0, m1, m0, col);
    addTri(v, m0, m1, b1, col); addTri(v, m0, b1, b0, col);
    flushTris(v);
}

// Draws the whole portrait on a 256x256 canvas (opaque background).
static void paintPortrait(const Persona& p, int mood) {
    const float hx = 128, hy = 112, rx = 46 * p.fw, ry = 58;
    Col skin = p.skin, skinD = shade(skin, 0.80f), skinDD = shade(skin, 0.66f), skinL = shade(skin, 1.07f);
    Col hair = p.hair, hairD = shade(hair, 0.7f), hairL = shade(hair, 1.35f);
    Col dark = {34, 30, 30, 255};
    // background: soft gradient + glow
    gradRect(0, 0, 256, 256, shade(p.bg, 1.12f), shade(p.bg, 0.72f));
    fillCircle(128, 100, 112, shade(p.bg, 1.3f), 40);
    // shoulders / clothes
    Col sh = p.shirt, shD = shade(sh, 0.75f);
    if (p.outfit == 2) fillEllipse(hx, 196, 62, 44, shD);                       // hood behind the neck
    fillEllipse(hx, 288, 124, 92, shD);
    fillEllipse(hx, 292, 118, 90, sh);
    fillEllipse(hx - 38, 238, 40, 26, shade(sh, 1.12f), 90);                    // light on the shoulder
    // back hair (long styles)
    if (p.hairStyle == 3) { fillEllipse(hx, 150, rx + 20, 88, hairD); fillEllipse(hx, 146, rx + 17, 84, hair); }
    if (p.hairStyle == 7) { fillEllipse(hx, 138, rx + 14, 66, hairD); fillEllipse(hx, 134, rx + 11, 62, hair); }
    if (p.hairStyle == 4) { for (int i = 0; i < 14; i++) { float a = 3.1416f * (1.0f + i / 13.0f); fillCircle(hx + (rx + 14) * cosf(a), hy - 6 + (ry - 4) * sinf(a) * 0.95f, 17, hair); } }
    // neck
    fillQuad({hx - 21, 150}, {hx + 21, 150}, {hx + 25, 214}, {hx - 25, 214}, skinD);
    fillEllipse(hx, 214, 25, 9, skinD);
    // neckline / collar
    if (p.outfit == 0 || p.outfit == 2) { fillEllipse(hx, 212, 34, 20, skinD); fillEllipse(hx, 209, 32, 17, shade(skin, 0.86f)); }
    else {
        fillQuad({hx - 36, 206}, {hx + 36, 206}, {hx + 2, 268}, {hx - 2, 268}, skinD);
        if (p.outfit == 1) {
            fillQuad({hx - 34, 204}, {hx - 2, 226}, {hx, 268}, {hx - 58, 232}, {245, 245, 245, 255});
            fillQuad({hx + 34, 204}, {hx + 2, 226}, {hx, 268}, {hx + 58, 232}, {235, 235, 235, 255});
            fillQuad({hx - 6, 226}, {hx + 6, 226}, {hx + 9, 268}, {hx - 9, 268}, p.accent);
            fillQuad({hx - 5, 222}, {hx + 5, 222}, {hx + 6, 231}, {hx - 6, 231}, shade(p.accent, 0.8f));
        } else {
            fillQuad({hx - 38, 202}, {hx - 2, 228}, {hx, 268}, {hx - 62, 234}, shade(sh, 1.15f));
            fillQuad({hx + 38, 202}, {hx + 2, 228}, {hx, 268}, {hx + 62, 234}, shade(sh, 1.05f));
        }
    }
    if (p.outfit == 2) { drawLine(hx - 14, 222, hx - 18, 262, 3, {230, 230, 230, 255}); drawLine(hx + 14, 222, hx + 18, 262, 3, {230, 230, 230, 255}); }
    // chin shadow on the neck
    fillEllipse(hx, 168, rx - 4, 22, skinDD, 120);
    // ears
    for (int s = -1; s <= 1; s += 2) { fillEllipse(hx + s * (rx + 1), hy + 8, 9, 13, skinD); fillEllipse(hx + s * (rx + 1), hy + 8, 5, 8, shade(skin, 0.7f), 160); }
    // head (dark rim first, lit ellipse on top gives volume)
    fillEllipse(hx, hy, rx, ry, skinD);
    fillEllipse(hx - 4, hy - 1, rx - 3, ry - 2, skin);
    fillEllipse(hx - 12, hy - 14, rx * 0.55f, ry * 0.5f, skinL, 90);           // forehead highlight
    // cheek blush + jaw taper shading
    fillEllipse(hx - 26, hy + 26, 12, 8, {235, 120, 110, 255}, p.female ? 55 : 28);
    fillEllipse(hx + 26, hy + 26, 12, 8, {235, 120, 110, 255}, p.female ? 55 : 28);
    // hair top (cap, then forehead redrawn so the hairline looks natural)
    int hs = p.hairStyle;
    if (hs == 1 || hs == 2 || hs == 5 || hs == 6 || hs == 7 || hs == 3 || hs == 4) {
        float top = (hs == 4) ? 14.f : 5.f;
        fillEllipse(hx - 1, hy - 28 - top * 0.3f, rx + 4, 38 + top, hair);
        float hlY = (hs == 6) ? 54.f : (hs == 3 || hs == 7 || hs == 2) ? 46.f : 49.f;
        fillEllipse(hx - 3, hy + 4 - (60 - hlY) * 0.2f, rx - 8, hlY - 8, skin);
        fillEllipse(hx - 3, hy - 6, rx - 6, hlY - 20, skin);
        // fringe / part
        if (hs == 2) { fillEllipse(hx - 14, hy - 38, rx * 0.8f, 18, hair); fillEllipse(hx + 6, hy - 32, rx * 0.5f, 10, hair); taper(hx - 6, hy - 52, hx + 4, hy - 22, 1.6f, 1.6f, hairD); }
        if (hs == 3 || hs == 7) { fillEllipse(hx - 22, hy - 30, rx * 0.65f, 24, hair); fillEllipse(hx + 24, hy - 30, rx * 0.6f, 22, hair); }
        if (hs == 4) fillEllipse(hx, hy - 38, rx - 2, 20, hair);
        if (hs == 6) { for (int i = -3; i <= 3; i++) taper(hx + i * 9, hy - 52, hx + i * 11, hy - 34, 1.6f, 1.2f, hairD, 2); }
        fillEllipse(hx - 14, hy - 44, rx * 0.5f, 7, hairL, 70);
        if (hs == 5) { fillCircle(hx, hy - 76, 17, hair); fillCircle(hx - 4, hy - 80, 8, hairL, 60); }
    }
    // old-age lines
    if (p.age >= 1) { for (int i = 0; i < 2 + p.age; i++) drawLine(hx - 22, hy - 32 + i * 6, hx + 22, hy - 32 + i * 6, 1.4f, skinDD); }
    if (p.age >= 2) { arcStroke(hx - 18, hy + 30, 14, 0.2f, 1.1f, 1.8f, skinDD); arcStroke(hx + 18, hy + 30, 14, 2.0f, 2.95f, 1.8f, skinDD); }
    // beard (behind the mouth)
    if (p.beard == 2) {
        for (int s = -1; s <= 1; s += 2) fillEllipse(hx + s * 28, hy + 22, 17, 30, hair);
        fillEllipse(hx, hy + 38, rx - 3, 31, hair);
        fillEllipse(hx, hy + 28, rx - 12, 17, shade(skin, 1.0f));                // cheeks left free
        fillEllipse(hx, hy + 36, 23, 12, hair, 0);
        fillEllipse(hx, hy + 44, rx - 12, 20, hair);
        fillEllipse(hx - 10, hy + 54, 18, 9, hairL, 60);
    } else if (p.beard == 1) { fillEllipse(hx, hy + 34, rx - 4, 28, hair, 62); fillEllipse(hx, hy + 20, rx - 10, 14, skin, 0); }
    else if (p.beard == 4) { fillEllipse(hx, hy + 52, 12, 11, hair); }
    // nose
    fillEllipse(hx + 2, hy + 22, 8, 11, skinD, 95);
    fillEllipse(hx - 1, hy + 20, 5, 10, skinL, 130);
    fillEllipse(hx - 6, hy + 31, 4, 2.6f, skinDD, 220); fillEllipse(hx + 8, hy + 31, 4, 2.6f, skinDD, 220);
    fillEllipse(hx + 1, hy + 33, 9, 3, skinD, 150);
    // eyes
    float ey = hy + 4, ex = 21;
    float lidK = (mood == 4) ? 1.35f : (mood == 2) ? 1.15f : (mood == 1) ? 0.85f : 1.0f;
    for (int s = -1; s <= 1; s += 2) {
        float cx = hx + s * ex;
        fillEllipse(cx, ey + 1, 12.5f, 8.5f * lidK, skinD, 90);               // socket shadow
        fillEllipse(cx, ey, 11, 6.8f * lidK, {245, 243, 240, 255});
        float lx = (mood == 3 ? 2.0f : 0.6f) * 1.0f;
        fillCircle(cx + lx, ey + (mood == 2 ? 0.5f : 0), 5.6f, p.eye);
        fillCircle(cx + lx, ey, 5.6f, shade(p.eye, 0.55f), 70);
        fillCircle(cx + lx, ey, 2.9f, dark);
        fillCircle(cx + lx - 1.8f, ey - 1.8f, 1.5f, {255, 255, 255, 255});
        // lid
        arcStroke(cx, ey + 3.6f * lidK, 11.2f * 1.0f, 3.4f, 6.02f, p.female ? 3.2f : 2.4f, dark, 220);
        if (mood == 1) arcStroke(cx, ey + 4.2f, 10.8f, 0.25f, 2.9f, 2.2f, skinD, 160);     // smile squint
        if (p.female) { drawLine(cx + s * 10.5f, ey - 2.5f, cx + s * 14.5f, ey - 6, 1.8f, dark); }
        if (p.age >= 1) arcStroke(cx, ey + 9, 10, 0.3f, 2.8f, 1.2f, skinDD, 120);
    }
    // brows
    {
        float by = hy - 13 - (mood == 4 ? 5 : mood == 1 ? 2 : 0), th = p.female ? 3.8f : 5.8f;
        Col bc = shade(hair, 0.85f);
        if (p.hairStyle == 0 && p.age == 2) bc = shade(p.hair, 0.9f);
        for (int s = -1; s <= 1; s += 2) {
            float inner = by + (p.brow == 1 ? 3.5f : p.brow == -1 ? -1.0f : 0.5f);
            float outer = by - (p.brow == 1 ? -0.5f : 3.0f) + (p.brow == -1 ? 1.5f : 0);
            if (mood == 2) { inner -= 4; outer += 1.5f; }                      // worried: inner ends up
            if (mood == 3 && s == 1) { inner -= 4; outer -= 6; }               // smirk: one brow lifted
            if (mood == 4) { inner -= 1; outer -= 1; }
            taper(hx + s * 9, inner, hx + s * 33, outer, th, th * 0.55f, bc, -2.2f);
        }
    }
    // moustache / goatee top
    if (p.beard == 3 || p.beard == 4 || p.beard == 2) {
        float my = hy + 40;
        for (int s = -1; s <= 1; s += 2) { taper(hx, my - 1, hx + s * 22, my + 4, 9, 4, hair, 1.5f * s); }
        fillEllipse(hx, my - 3, 6, 4, hair);
    }
    // mouth
    {
        float my = hy + 47 + (p.beard == 2 ? 3 : 0);
        Col lip = p.female ? Col{196, 78, 90, 255} : shade(skin, 0.66f); lip.r = (Uint8)std::min(255, lip.r + 30);
        Col lipD = shade(lip, 0.72f);
        if (mood == 1) {
            std::vector<SDL_Vertex> v; SDL_FPoint c = {hx, my - 2};
            for (int i = 0; i < 18; i++) { float a0 = 3.1416f * i / 18, a1 = 3.1416f * (i + 1) / 18; addTri(v, c, {hx + 15 * cosf(a0), c.y + 10 * sinf(a0)}, {hx + 15 * cosf(a1), c.y + 10 * sinf(a1)}, {60, 25, 30, 255}); }
            flushTris(v);
            fillEllipse(hx, my - 1.5f, 12.5f, 3.2f, {250, 250, 248, 255});
            arcStroke(hx, my - 6, 16, 0.18f, 2.96f, 2.4f, lipD);
        } else if (mood == 2) {
            fillEllipse(hx, my + 1, 9, 5.5f, {70, 28, 32, 255});
            fillRect(hx - 8, my - 2.5f, 16, 3.4f, {246, 246, 244, 255});
            arcStroke(hx, my + 3, 11, 3.4f, 6.0f, 2.2f, lipD);
            fillEllipse(hx + rx + 8, hy - 24, 4.5f, 7, {120, 200, 255, 255}, 230);   // sweat drop
        } else if (mood == 4) {
            fillEllipse(hx, my + 2, 7, 9, {70, 28, 32, 255});
            ringCircle(hx, my + 2, 9, 2.4f, lipD); 
        } else if (mood == 3) {
            arcStroke(hx + 6, my - 3.5f, 14, 0.3f, 2.1f, 2.8f, lipD);
            drawLine(hx - 12, my - 0.5f, hx - 3, my + 0.7f, 2.6f, lipD);
        } else {
            drawLine(hx - 11, my, hx + 11, my, 2.6f, lipD);
            arcStroke(hx, my - 5, 12, 0.5f, 2.64f, 2.0f, lip, 190);
            if (p.female) arcStroke(hx, my + 2, 11, 3.5f, 5.9f, 4.2f, lip);
        }
        if (p.beard == 2 && mood != 1 && mood != 2 && mood != 4) fillEllipse(hx, my + 8, 13, 4, hair, 0);
    }
    // glasses
    if (p.glasses) {
        Col fr = p.glasses == 1 ? Col{196, 160, 70, 255} : Col{36, 36, 40, 255};
        for (int s = -1; s <= 1; s += 2) {
            float cx = hx + s * ex;
            fillEllipse(cx, ey, 15.5f, p.glasses == 1 ? 14.f : 11.5f, {200, 225, 255, 255}, 34);
            if (p.glasses == 1) ringCircle(cx, ey, 15, 2.8f, fr);
            else { roundRect(cx - 16, ey - 12, 32, 24, 5, fr); roundRect(cx - 13.5f, ey - 9.5f, 27, 19, 3, {0, 0, 0, 0}); }
            drawLine(cx + s * 15, ey - 2, hx + s * (rx + 2), ey - 4, 2.4f, fr);
        }
        if (p.glasses == 2) { for (int s = -1; s <= 1; s += 2) { float cx = hx + s * ex; fillEllipse(cx, ey, 12.5f, 8.8f, {245, 243, 240, 255}); fillCircle(cx + 0.6f, ey, 5.6f, p.eye); fillCircle(cx + 0.6f, ey, 2.9f, dark); fillCircle(cx - 1.2f, ey - 1.8f, 1.5f, {255, 255, 255, 255}); arcStroke(cx, ey + 3.6f, 11.2f, 3.4f, 6.02f, 2.4f, dark, 220); } }
        drawLine(hx - 7, ey - 1, hx + 7, ey - 1, 2.6f, fr);
    }
    // hats
    if (p.hat == 1) { fillEllipse(hx, hy - 34, rx + 6, 40, p.accent); fillRect(hx - rx - 6, hy - 40, 2 * rx + 12, 14, shade(p.accent, 0.78f)); fillCircle(hx, hy - 72, 7, shade(p.accent, 1.2f)); }
    if (p.hat == 2) { fillEllipse(hx, hy - 36, rx + 5, 34, p.accent); fillEllipse(hx, hy - 30, rx + 7, 12, shade(p.accent, 0.8f)); fillEllipse(hx - 16, hy - 24, rx * 0.9f, 8, shade(p.accent, 0.7f)); }
    if (p.phones) {
        arcStroke(hx, hy - 4, rx + 13, 3.14159f, 6.2832f, 8, {44, 44, 50, 255});
        arcStroke(hx, hy - 4, rx + 13, 3.6f, 4.2f, 3, {120, 120, 130, 255});
        for (int s = -1; s <= 1; s += 2) { roundRect(hx + s * (rx + 11) - 11, hy - 2, 22, 36, 9, {44, 44, 50, 255}); roundRect(hx + s * (rx + 11) - 6, hy + 4, 12, 24, 6, p.accent); }
    }
}

static const int NPERSONA_MOODS = 5;
static SDL_Texture* portraitTex[40][NPERSONA_MOODS];
static SDL_Texture* portraitTarget = nullptr;

static SDL_Texture* bakePortrait(const Persona& p, int mood) {
    if (!portraitTarget) portraitTarget = SDL_CreateTexture(R, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, 256, 256);
    if (!portraitTarget) return nullptr;
    SDL_SetRenderTarget(R, portraitTarget);
    SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND);
    paintPortrait(p, mood);
    std::vector<Uint8> px(256 * 256 * 4);
    SDL_RenderReadPixels(R, nullptr, SDL_PIXELFORMAT_RGBA32, px.data(), 256 * 4);
    SDL_SetRenderTarget(R, nullptr);
    const int O = 128;
    std::vector<Uint8> out(O * O * 4);
    for (int y = 0; y < O; y++) for (int x = 0; x < O; x++) {
        int acc[3] = {0, 0, 0};
        for (int dy = 0; dy < 2; dy++) for (int dx = 0; dx < 2; dx++) {   // zoomed crop (192 px of the 256 px canvas) with 2x2 supersampling
            int sx = std::min(255, 32 + (int)((x + dx * 0.5f) * 1.5f)), sy = std::min(255, 26 + (int)((y + dy * 0.5f) * 1.5f));
            const Uint8* s = &px[(sy * 256 + sx) * 4]; acc[0] += s[0]; acc[1] += s[1]; acc[2] += s[2]; }
        float dd = sqrtf((x + 0.5f - 64) * (x + 0.5f - 64) + (y + 0.5f - 64) * (y + 0.5f - 64));
        float al = std::max(0.f, std::min(1.f, 64.f - dd));       // soft circular edge
        Uint8* o = &out[(y * O + x) * 4];
        o[0] = (Uint8)(acc[0] / 4); o[1] = (Uint8)(acc[1] / 4); o[2] = (Uint8)(acc[2] / 4); o[3] = (Uint8)(al * 255);
    }
    SDL_Texture* t = SDL_CreateTexture(R, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, O, O);
    SDL_UpdateTexture(t, nullptr, out.data(), O * 4);
    SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
    SDL_SetTextureScaleMode(t, SDL_ScaleModeBest);
    return t;
}

// ---- cast ----------------------------------------------------------------
static const Col SK1 = {250, 218, 190, 255}, SK2 = {236, 190, 150, 255}, SK3 = {208, 156, 112, 255}, SK4 = {160, 110, 76, 255}, SK5 = {112, 74, 52, 255}, SK6 = {240, 206, 170, 255};
// index 0..11 bots, 12 = "you", 13..19 coaches
static const Persona PERSONAS[] = {
    // name     skin  hair                 shirt                 bg                    eye                    hs bd gl ht of  fem   ph    fw   age brow accent
    {"Milo",   SK1, {120, 80, 50, 255},  {240, 160, 70, 255},  {255, 160, 130, 255}, {110, 150, 90, 255},   1, 0, 0, 0, 0, false, false, 1.04f, 0, -1, {240, 160, 70, 255}},
    {"Zoe",    SK2, {60, 40, 30, 255},   {240, 110, 150, 255}, {250, 180, 100, 255}, {120, 80, 50, 255},    5, 0, 0, 0, 0, true,  false, 0.96f, 0, -1, {240, 110, 150, 255}},
    {"Toby",   SK3, {30, 26, 24, 255},   {110, 190, 90, 255},  {240, 210, 100, 255}, {80, 60, 40, 255},     4, 0, 0, 0, 0, false, false, 1.02f, 0, -1, {110, 190, 90, 255}},
    {"Nelson", SK5, {24, 22, 22, 255},   {90, 150, 230, 255},  {150, 215, 110, 255}, {60, 40, 30, 255},     1, 1, 0, 0, 0, false, false, 1.0f,  0, 0,  {90, 150, 230, 255}},
    {"Lily",   SK1, {210, 150, 70, 255}, {120, 210, 180, 255}, {110, 215, 170, 255}, {70, 140, 200, 255},   3, 0, 0, 0, 3, true,  false, 0.94f, 0, -1, {120, 210, 180, 255}},
    {"Omar",   SK3, {36, 30, 28, 255},   {90, 190, 220, 255},  {110, 200, 225, 255}, {70, 50, 35, 255},     2, 4, 0, 0, 0, false, false, 1.0f,  1, 0,  {90, 190, 220, 255}},
    {"Emma",   SK6, {150, 90, 50, 255},  {100, 150, 250, 255}, {120, 170, 255, 255}, {80, 130, 90, 255},    7, 0, 1, 0, 3, true,  false, 0.95f, 1, 0,  {100, 150, 250, 255}},
    {"Diego",  SK3, {26, 22, 22, 255},   {150, 130, 250, 255}, {160, 145, 255, 255}, {70, 45, 30, 255},     2, 1, 0, 0, 2, false, false, 1.02f, 1, 0,  {150, 130, 250, 255}},
    {"Sofia",  SK2, {40, 28, 26, 255},   {190, 120, 235, 255}, {205, 135, 245, 255}, {90, 60, 40, 255},     3, 0, 0, 0, 1, true,  false, 0.95f, 1, 0,  {190, 120, 235, 255}},
    {"Max",    SK1, {190, 170, 120, 255},{235, 110, 190, 255}, {255, 130, 205, 255}, {70, 120, 170, 255},   6, 1, 2, 0, 1, false, false, 1.04f, 1, 1,  {235, 110, 190, 255}},
    {"Ivan",   SK2, {70, 60, 56, 255},   {220, 100, 90, 255},  {255, 120, 110, 255}, {90, 110, 130, 255},   6, 2, 0, 0, 1, false, false, 1.06f, 2, 1,  {220, 100, 90, 255}},
    {"Vera",   SK1, {40, 40, 46, 255},   {220, 75, 75, 255},   {235, 90, 90, 255},   {60, 100, 150, 255},   6, 0, 2, 0, 1, true,  false, 0.93f, 2, 1,  {210, 60, 60, 255}},
    {"You",    SK2, {80, 56, 40, 255},   {110, 170, 70, 255},  {96, 140, 70, 255},   {80, 110, 80, 255},     1, 0, 0, 0, 0, false, false, 1.0f,  0, 0,  {110, 170, 70, 255}},
    // coaches
    {"Viktor", SK2, {170, 170, 170, 255},{50, 54, 66, 255},    {150, 70, 60, 255},   {90, 110, 130, 255},   6, 3, 0, 0, 1, false, false, 1.06f, 2, 1,  {150, 40, 40, 255}},
    {"Nora",   SK1, {226, 192, 120, 255},{110, 120, 150, 255}, {110, 150, 190, 255}, {100, 150, 180, 255},  3, 0, 0, 0, 3, true,  false, 0.93f, 0, 0,  {110, 120, 150, 255}},
    {"Jayden", SK5, {28, 24, 24, 255},   {60, 60, 70, 255},    {130, 90, 200, 255},  {70, 46, 30, 255},     1, 1, 0, 0, 2, false, true,  1.0f,  0, 0,  {160, 90, 240, 255}},
    {"Sam",    SK2, {130, 70, 40, 255},  {80, 120, 100, 255},  {190, 150, 90, 255},  {70, 110, 80, 255},    2, 1, 1, 0, 1, false, false, 1.02f, 1, -1, {210, 120, 60, 255}},
    {"Mei",    SK6, {28, 24, 26, 255},   {200, 90, 110, 255},  {240, 170, 180, 255}, {80, 50, 40, 255},     7, 0, 0, 0, 1, true,  false, 0.94f, 0, -1, {230, 110, 140, 255}},
    {"Rafa",   SK3, {24, 22, 22, 255},   {40, 40, 46, 255},    {230, 150, 70, 255},  {60, 40, 28, 255},     6, 4, 0, 0, 1, false, false, 1.03f, 1, 1,  {220, 60, 60, 255}},
    {"Leo",    SK1, {236, 236, 232, 255},{150, 100, 70, 255},  {120, 170, 150, 255}, {100, 130, 160, 255},  1, 2, 1, 0, 3, false, false, 1.04f, 2, -1, {120, 80, 50, 255}},
};
static const int P_YOU = 12, P_COACH0 = 13;

static void drawPortrait(float cx, float cy, float r, int pi, int mood = 0) {
    if (pi < 0 || pi >= (int)(sizeof PERSONAS / sizeof PERSONAS[0])) return;
    if (mood < 0 || mood >= NPERSONA_MOODS) mood = 0;
    SDL_Texture*& t = portraitTex[pi][mood];
    if (!t) t = bakePortrait(PERSONAS[pi], mood);
    fillCircle(cx, cy + r * 0.07f, r + 1.5f, {0, 0, 0, 255}, 70);
    if (!t) { fillCircle(cx, cy, r, PERSONAS[pi].bg); return; }
    SDL_FRect d = {cx - r, cy - r, 2 * r, 2 * r};
    SDL_RenderCopyF(R, t, nullptr, &d);
    ringCircle(cx, cy, r, 1.6f, {255, 255, 255, 255}, 40);
}

// ---- coach dialogue --------------------------------------------------------
// line layout: 0 hello | 1..12 quality q0a,q0b .. q5a,q5b | 13 coach wins | 14 coach loses | 15 draw | 16..18 coach's own slip (inaccuracy, mistake, blunder)
struct CoachDef { const char* tag[2]; const char* L[2][19]; };
static const CoachDef COACHES[NCOACH] = {
{ {"Stern veteran  -  tough love", "Veteran sever  -  dragoste dură"}, {
 {"Sit. Play. Don't embarrass me.", "Correct. Even a stopped clock is right twice a day.", "Exactly what I would have played.", "Good. Keep thinking like that.", "Strong. I approve. Barely.", "Acceptable.", "Fine. Nothing special.", "Careless. Look again.", "Hm. I expected more of you.", "That was a mistake. A real one.", "In my day we lost points for this.", "Terrible! Did you even look?", "Blunder. Back to the basics.", "As expected. Study more.", "You beat me. Today I respect you.", "A draw. Acceptable, not impressive.", "Hm. Slightly inaccurate.", "I made a mistake. It happens. Rarely.", "A blunder! Unacceptable. Even for me."},
 {"Stai jos. Joacă. Nu mă face de râs.", "Corect. Și un ceas oprit arată ora bună de două ori pe zi.", "Exact ce aș fi jucat și eu.", "Bine. Continuă să gândești așa.", "Puternic. Aprob. Cu greu.", "Acceptabil.", "Bine. Nimic special.", "Neglijent. Mai uită-te o dată.", "Hm. Mă așteptam la mai mult.", "Asta a fost o greșeală. Una adevărată.", "Pe vremea mea pierdeai puncte pentru asta.", "Groaznic! Te-ai uitat măcar?", "Gafă. Înapoi la baze.", "Cum m-am așteptat. Mai studiază.", "M-ai bătut. Azi te respect.", "Remiză. Acceptabil, nu impresionant.", "Hm. Puțin imprecis.", "Am greșit. Se întâmplă. Rar.", "O gafă! Inacceptabil. Chiar și pentru mine."}} },
{ {"Calm strategist  -  few words", "Strateg calm  -  puține cuvinte"}, {
 {"Let's play. Take your time.", "Precisely. The best move.", "Perfect. Quietly strong.", "A very good move.", "Nicely judged.", "Solid. Playable.", "Reasonable. Not the sharpest.", "A small inaccuracy. Noted.", "Slightly off. Think about structure.", "That weakens your position.", "A mistake. Look for what changed.", "That loses a lot. Breathe, then continue.", "A blunder. It happens to everyone.", "Good game. We can review it later.", "Well played. I underestimated you.", "A fair result.", "Imprecise. I'll adjust.", "I misjudged that.", "Oh. That was a blunder."},
 {"Să jucăm. Nu te grăbi.", "Exact. Cea mai bună mutare.", "Perfect. Liniștit de puternic.", "O mutare foarte bună.", "Bine gândit.", "Solid. Jucabil.", "Rezonabil. Nu cea mai ascuțită.", "O mică imprecizie. Notat.", "Ușor deplasat. Gândește-te la structură.", "Asta îți slăbește poziția.", "O greșeală. Caută ce s-a schimbat.", "Asta pierde mult. Respiră și continuă.", "O gafă. Se întâmplă oricui.", "Joc bun. Îl analizăm mai târziu.", "Bine jucat. Te-am subestimat.", "Un rezultat corect.", "Imprecis. Mă ajustez.", "Am judecat greșit.", "Oh. Asta a fost o gafă."}} },
{ {"Hyped streamer  -  pure energy", "Streamer energic  -  energie pură"}, {
 {"YO chat, we're playing! Let's gooo!", "BEST MOVE! Absolute cinema!", "Engine-level play, no cap!", "Ooooh that's clean!", "Big brain energy right there!", "Solid, solid. We take those.", "Not bad, chat approves.", "Eh, little sus. Could be better.", "Mehhh, chat is shaking its head.", "Oof, that's a mistake bro.", "Bruh... that's not it.", "BLUNDER! Chat, clip that!", "NOOOO! What was that?!", "GG EZ! ...jk, good game!", "WHAT?! Chat, I got cooked!", "A draw?! Rematch right now!", "Hmm that was kinda sus of me.", "OOPS! I misclicked, I swear!", "BLUNDER! Don't clip that!!"},
 {"YO chat, jucăm! Hai că merge!", "CEA MAI BUNĂ MUTARE! Cinema pur!", "Joc de motor de șah, fără cap!", "Oooh, e curat!", "Energie de creier mare!", "Solid, solid. Le luăm și pe astea.", "Nu e rău, chatul aprobă.", "Hmm, puțin dubios. Se putea mai bine.", "Mehhh, chatul dă din cap.", "Uf, asta e o greșeală, frate.", "Bruh... nu asta e.", "GAFĂ! Chat, dă clip la asta!", "NUUU! Ce a fost asta?!", "GG EZ! ...glumesc, joc bun!", "CE?! Chat, m-a fiert!", "Remiză?! Revanșa chiar acum!", "Hmm, asta a fost cam dubioasă.", "OOPS! Am dat click greșit, jur!", "GAFĂ! Nu da clip la asta!!"}} },
{ {"Patient teacher  -  explains why", "Profesor răbdător  -  explică de ce"}, {
 {"Welcome! I'll explain things as we go.", "Best move! Exactly what the position needs.", "Perfect, that's textbook.", "Great move, you're thinking well.", "Very nice, that improves your position.", "Good move, though a slightly better one exists.", "Decent choice. Keep developing.", "Small inaccuracy. Let's see why.", "Not the best, because the position offered more.", "That's a mistake. Check what it allows.", "Mistake! Always check the reply first.", "That's a blunder. Good learning moment!", "Blunder! Don't worry, we learn from it.", "Good game! Want to review it together?", "You won! Let's see what I missed.", "A draw. A useful learning game.", "Hmm, my move was slightly inaccurate.", "Oops, a mistake. Teachers err too!", "Oh no, a blunder! Great chance for you."},
 {"Bine ai venit! Îți explic pe parcurs.", "Cea mai bună mutare! Exact ce cere poziția.", "Perfect, e ca în manual.", "Mutare grozavă, gândești bine.", "Foarte frumos, îți îmbunătățește poziția.", "Mutare bună, deși există una puțin mai bună.", "Alegere decentă. Continuă dezvoltarea.", "Mică imprecizie. Să vedem de ce.", "Nu cea mai bună, poziția oferea mai mult.", "Asta e o greșeală. Verifică ce permite.", "Greșeală! Verifică mereu mai întâi răspunsul.", "Asta e o gafă. Bun moment de învățat!", "Gafă! Nu-ți face griji, învățăm din ea.", "Joc bun! Îl analizăm împreună?", "Ai câștigat! Să vedem ce am ratat.", "Remiză. Un joc bun de învățat.", "Hmm, mutarea mea a fost ușor imprecisă.", "Hopa, o greșeală. Și profesorii greșesc!", "Vai, o gafă! Ocazie excelentă pentru tine."}} },
{ {"Kind coach  -  always encouraging", "Antrenoare blândă  -  mereu încurajatoare"}, {
 {"Hello! Let's have a nice game together.", "Wonderful! That's the best move!", "Perfect! I'm so proud of you.", "Great job, that was very smart.", "Lovely move!", "Good! There was a tiny better one.", "Nice try, you're doing well.", "Almost! A small slip, it's okay.", "Hmm, maybe look once more? Little slip.", "Oh dear, a mistake, but you can recover.", "That one is a mistake. Don't give up!", "Oh no, a blunder... deep breath, keep going!", "A blunder, but everyone has them.", "Good game! You tried so hard.", "You won! Congratulations, wow!", "A draw! We both did well.", "Oops, a small slip on my side.", "Oh no, I made a mistake!", "Oh dear, I blundered! Your turn to shine."},
 {"Salut! Să jucăm frumos împreună.", "Minunat! Asta e cea mai bună mutare!", "Perfect! Sunt tare mândră de tine.", "Bravo, a fost foarte inteligent.", "Mutare frumoasă!", "Bine! Exista una puțin mai bună.", "Bună încercare, te descurci bine.", "Aproape! O mică scăpare, nu-i nimic.", "Hmm, poate te mai uiți o dată?", "Vai, o greșeală, dar te poți redresa.", "Asta e o greșeală. Nu renunța!", "Vai, o gafă... respiră adânc, continuă!", "O gafă, dar toți le facem.", "Joc bun! Te-ai străduit mult.", "Ai câștigat! Felicitări, uau!", "Remiză! Amândoi am jucat bine.", "Hopa, o mică scăpare de-a mea.", "Vai, am făcut o greșeală!", "Vai, am dat-o în bară! E rândul tău."}} },
{ {"Cocky showman  -  loves trash talk", "Show-man încrezut  -  iubește tachinările"}, {
 {"Ready to lose? Let's make it quick.", "Hm, nice. You got lucky.", "Best move. Even I'd play that.", "Not bad, kid.", "Okay, okay, I see you.", "Meh. I've seen better.", "Playable. Boring.", "Ha! Sloppy.", "Is that all you've got?", "Ahaha, a mistake! Thanks.", "You're making this too easy.", "BLUNDER! Hahaha, gift accepted!", "Wow. That's painful to watch.", "Too easy. Come back when you're ready.", "...Lucky. Rematch. Now.", "A draw? I let you have that.", "Pff, that was on purpose.", "Tch. Okay, a mistake. Don't tell anyone.", "NO! A blunder?! That doesn't count!"},
 {"Gata să pierzi? Hai să fie repede.", "Hm, drăguț. Ai avut noroc.", "Cea mai bună. Și eu aș juca asta.", "Nu e rău, puștiule.", "Bine, bine, te văd.", "Meh. Am văzut și mai bune.", "Jucabil. Plictisitor.", "Ha! Neglijent.", "Asta e tot ce ai?", "Ahaha, o greșeală! Mersi.", "Faci totul prea ușor.", "GAFĂ! Hahaha, cadou primit!", "Wow. E dureros de privit.", "Prea ușor. Revino când ești gata.", "...Noroc. Revanșa. Acum.", "Remiză? Ți-am lăsat-o eu.", "Pff, a fost intenționat.", "Tch. Bine, o greșeală. Nu spune nimănui.", "NU! O gafă?! Asta nu se pune!"}} },
{ {"Warm grandpa  -  wise and gentle", "Bunic cald  -  înțelept și blând"}, {
 {"Ah, a game! Sit, sit. Tea's ready.", "Beautiful, my dear. The best move!", "Ah! Just what I'd have found. Maybe.", "Very good! You've got a gift.", "Nice one, I smiled at that.", "Good enough, good enough.", "Hm, fair. A touch better exists.", "Hm, a little slip. We all slip.", "Not quite, young one.", "Oh my, that's a mistake. Look again.", "Ah, a mistake. Cost me a tooth once!", "Oh my goodness, a blunder! Easy now.", "Ho ho, a blunder! Don't fret.", "Ha! The old man still has it.", "You've beaten me! I'm proud, truly.", "A draw, how civilised.", "Hm, my old eyes missed that.", "Oh dear, I've erred. Old age!", "Oh my, a blunder! Forgive an old man."},
 {"Ah, o partidă! Stai, stai. Ceaiul e gata.", "Frumos, dragul meu. Cea mai bună mutare!", "Ah! Exact ce-aș fi găsit și eu. Poate.", "Foarte bine! Ai talent.", "Frumoasă, am zâmbit.", "Destul de bine.", "Hm, bine. Există una ceva mai bună.", "Hm, o mică scăpare. Toți greșim.", "Nu chiar, tinere.", "Vai, asta e o greșeală. Mai uită-te.", "Ah, o greșeală. Odată m-a costat un dinte!", "Doamne, o gafă! Calm.", "Ho ho, e o gafă! Nu te îngriji.", "Ha! Bătrânul încă se pricepe.", "M-ai bătut! Sunt mândru, sincer.", "Remiză, ce civilizat.", "Hm, ochii mei bătrâni au ratat asta.", "Vai, am greșit. Bătrânețea!", "Doamne, o gafă! Iartă un bătrân."}} },
};
