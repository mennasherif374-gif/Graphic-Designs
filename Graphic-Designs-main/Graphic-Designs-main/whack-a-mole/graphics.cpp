
#include "graphics.h"

#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include <cmath>

namespace WhackGfx
{

using namespace Palette;   

// ----------------------------- helpers -------------------------------------
const float PI_F = 3.14159265f;

const int   ELLIPSE_SEGMENTS   = 40;
const int   ROUND_RECT_STEPS   = 8;                       
const int   ROUND_RECT_POINTS  = 4 * (ROUND_RECT_STEPS + 1);

// Board geometry (world units)
const float BOARD_X = 40.0f,  BOARD_Y = 30.0f;
const float BOARD_W = 720.0f, BOARD_H = 440.0f;
const float FRAME_RADIUS = 30.0f;
const float LAWN_INSET   = 12.0f;
const float LAWN_RADIUS  = 20.0f;

// Hole geometry: thickness of the dirt ring around the hole
const float RIM_X = 9.0f;
const float RIM_Y = 8.0f;

// How far the mole is pushed down to be completely hidden when raise = 0
const float MOLE_SINK = MOLE_HEIGHT + 30.0f;

// Background
const float SKY_BASE_Y = 430.0f;                          

float clamp01(float v)
{
    return (v < 0.0f) ? 0.0f : ((v > 1.0f) ? 1.0f : v);
}

// Small deterministic random generator (same picture every frame, no flicker)
static float randomFloat(unsigned int& seed)
{
    seed = seed * 1664525u + 1013904223u;
    return static_cast<float>(seed >> 8) / 16777216.0f;   
}

// Smooth 0..1 transition between lo and hi
static float smoothStep(float v, float lo, float hi)
{
    float t = clamp01((v - lo) / (hi - lo));
    return t * t * (3.0f - 2.0f * t);
}

// Turn on transparency and smooth points, then restore the old state.
static void beginDraw()
{
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT |
                 GL_POINT_BIT | GL_COLOR_BUFFER_BIT | GL_SCISSOR_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_POINT_SMOOTH);
}

static void endDraw()
{
    glPopAttrib();
}

// ---------------------------- basic shapes ---------------------------------

// Ellipse filled with a radial gradient (centre colour -> edge colour).
// Primitive: GL_TRIANGLE_FAN
static void fillEllipseGradient(float cx, float cy, float rx, float ry,
                         const Color& centerColor, const Color& edgeColor,
                         int segments = ELLIPSE_SEGMENTS)
{
    glBegin(GL_TRIANGLE_FAN);
    applyColor(centerColor);
    glVertex2f(cx, cy);
    applyColor(edgeColor);
    for (int i = 0; i <= segments; ++i)
    {
        float a = 2.0f * PI_F * i / segments;
        glVertex2f(cx + rx * std::cos(a), cy + ry * std::sin(a));
    }
    glEnd();
}

static void fillEllipse(float cx, float cy, float rx, float ry, const Color& c,
                 int segments = ELLIPSE_SEGMENTS)
{
    fillEllipseGradient(cx, cy, rx, ry, c, c, segments);
}

// Ellipse outline.  Primitive: GL_LINE_LOOP
static void outlineEllipse(float cx, float cy, float rx, float ry, const Color& c,
                    float width, int segments = ELLIPSE_SEGMENTS)
{
    glLineWidth(width);
    applyColor(c);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < segments; ++i)
    {
        float a = 2.0f * PI_F * i / segments;
        glVertex2f(cx + rx * std::cos(a), cy + ry * std::sin(a));
    }
    glEnd();
}

// Computes the outline points of a rounded rectangle (counter-clockwise).
static void roundRectPoints(float x, float y, float w, float h, float r,
                    float* px, float* py)
{
    const float cx[4] = { x + w - r, x + r,     x + r, x + w - r };
    const float cy[4] = { y + h - r, y + h - r, y + r, y + r     };
    int n = 0;
    for (int c = 0; c < 4; ++c)
    {
        // each corner is a 90-degree arc; s walks along that arc
        for (int s = 0; s <= ROUND_RECT_STEPS; ++s)
        {
            const float degrees = 90.0f * c + 90.0f * s / ROUND_RECT_STEPS;
            const float a = degrees * PI_F / 180.0f;      
            px[n] = cx[c] + r * std::cos(a);
            py[n] = cy[c] + r * std::sin(a);
            ++n;
        }
    }
}

// Rounded rectangle with a vertical colour gradient (bottom -> top).
// Primitive: GL_TRIANGLE_FAN
static void fillRoundRect(float x, float y, float w, float h, float r,
                   const Color& top, const Color& bottom)
{
    float px[ROUND_RECT_POINTS], py[ROUND_RECT_POINTS];
    roundRectPoints(x, y, w, h, r, px, py);

    glBegin(GL_TRIANGLE_FAN);
    applyColor(mixColor(bottom, top, 0.5f));
    glVertex2f(x + w * 0.5f, y + h * 0.5f);
    for (int i = 0; i < ROUND_RECT_POINTS; ++i)
    {
        applyColor(mixColor(bottom, top, (py[i] - y) / h));
        glVertex2f(px[i], py[i]);
    }
    applyColor(mixColor(bottom, top, (py[0] - y) / h));   
    glVertex2f(px[0], py[0]);
    glEnd();
}

// Primitive: GL_LINE_LOOP
static void outlineRoundRect(float x, float y, float w, float h, float r,
                      const Color& c, float width)
{
    float px[ROUND_RECT_POINTS], py[ROUND_RECT_POINTS];
    roundRectPoints(x, y, w, h, r, px, py);

    glLineWidth(width);
    applyColor(c);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < ROUND_RECT_POINTS; ++i)
        glVertex2f(px[i], py[i]);
    glEnd();
}

// Five-pointed star (used for the "dizzy" stars).  Primitive: GL_TRIANGLE_FAN
static void drawStar(float cx, float cy, float outer, float inner, const Color& c)
{
    glBegin(GL_TRIANGLE_FAN);
    applyColor(c);
    glVertex2f(cx, cy);
    for (int i = 0; i <= 10; ++i)
    {
        float r = (i % 2 == 0) ? outer : inner;
        float a = PI_F / 2.0f + i * PI_F / 5.0f;
        glVertex2f(cx + r * std::cos(a), cy + r * std::sin(a));
    }
    glEnd();
}

// ------------------------------ scenery ------------------------------------

// A small tuft of three grass blades.  Primitive: GL_TRIANGLES
static void drawGrassTuft(float x, float y, float size, const Color& base)
{
    const float lean[3]   = { -0.45f, 0.0f, 0.45f };
    const float height[3] = {  0.80f, 1.0f, 0.75f };

    glBegin(GL_TRIANGLES);
    for (int k = 0; k < 3; ++k)
    {
        float bx = x + (k - 1) * size * 0.22f;
        float h  = size * height[k];
        float w  = size * 0.11f;
        applyColor(shadeColor(base, 0.80f));
        glVertex2f(bx - w, y);
        glVertex2f(bx + w, y);
        applyColor(shadeColor(base, 1.20f));
        glVertex2f(bx + lean[k] * size * 0.5f, y + h);
    }
    glEnd();
}

// Flower: stem (GL_LINES) + 5 round petals + centre (GL_TRIANGLE_FAN).
static void drawFlower(float x, float y, float size, const Color& petal)
{
    glLineWidth(2.0f);
    applyColor(shadeColor(Palette::GRASS_BLADE, 0.85f));
    glBegin(GL_LINES);
    glVertex2f(x, y - size * 1.7f);
    glVertex2f(x, y);
    glEnd();

    for (int k = 0; k < 5; ++k)
    {
        float a = PI_F / 2.0f + 2.0f * PI_F * k / 5.0f;
        fillEllipse(x + size * 0.55f * std::cos(a), y + size * 0.55f * std::sin(a),
                    size * 0.45f, size * 0.45f, petal, 14);
    }
    fillEllipse(x, y, size * 0.40f, size * 0.40f, Palette::FLOWER_CENTER, 14);
}

// Small stone.  Primitive: GL_POLYGON (convex, 7 corners)
// One lumpy 7-corner blob (used for the stone and its highlight).
static void stoneBlob(float cx, float cy, float rx, float ry, const Color& c)
{
    const float radius[7] = { 1.0f, 0.92f, 1.0f, 0.95f, 1.0f, 0.90f, 0.98f };

    glBegin(GL_POLYGON);
    applyColor(c);
    for (int i = 0; i < 7; ++i)
    {
        const float a = 2.0f * PI_F * i / 7.0f + 0.3f;
        glVertex2f(cx + rx * radius[i] * std::cos(a),
                   cy + ry * radius[i] * std::sin(a));
    }
    glEnd();
}

// Small stone: shadow + body + highlight.  Primitive: GL_POLYGON
static void drawStone(float x, float y, float size)
{
    fillEllipse(x + size * 0.1f, y - size * 0.30f, size * 1.1f, size * 0.30f,
                Palette::SHADOW, 20);

    stoneBlob(x, y, size, size * 0.6f, Palette::STONE);
    stoneBlob(x - size * 0.15f, y + size * 0.12f, size * 0.5f, size * 0.28f,
              withAlpha(Palette::STONE_LIGHT, 0.85f));
}

// Rolling hill.  Primitive: GL_QUAD_STRIP
static void drawHills(float baseY, float topY, float amplitude, float frequency,
               float phase, const Color& color, float baseShade)
{
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= 40; ++i)
    {
        float x = 20.0f * i;
        float y = topY + amplitude * std::sin(x * frequency + phase);
        applyColor(shadeColor(color, baseShade));
        glVertex2f(x, baseY);
        applyColor(color);
        glVertex2f(x, y);
    }
    glEnd();
}

// 'warm' (0..1) turns the sun orange at sunset.
static void drawSun(float cx, float cy, float alpha, float warm)
{
    if (alpha <= 0.01f) return;

    const Color core = mixColor(Palette::SUN_CORE, Palette::SUNSET_SUN, warm);
    const Color glow = mixColor(Palette::SUN_GLOW, Palette::SUNSET_SUN, warm);

    fillEllipseGradient(cx, cy, 72.0f, 72.0f,
                        withAlpha(glow, 0.40f * alpha),
                        withAlpha(glow, 0.0f), 36);

    glLineWidth(3.0f);
    applyColor(withAlpha(core, 0.85f * alpha));
    glBegin(GL_LINES);                                    
    for (int i = 0; i < 12; ++i)
    {
        float a = 2.0f * PI_F * i / 12.0f;
        glVertex2f(cx + 40.0f * std::cos(a), cy + 40.0f * std::sin(a));
        glVertex2f(cx + 56.0f * std::cos(a), cy + 56.0f * std::sin(a));
    }
    glEnd();

    fillEllipseGradient(cx, cy, 32.0f, 32.0f,
                        withAlpha(mixColor(Palette::WHITE, core, 0.5f * warm), alpha),
                        withAlpha(core, alpha), 36);
}

static void drawMoon(float cx, float cy, float alpha)
{
    if (alpha <= 0.01f) return;

    fillEllipseGradient(cx, cy, 56.0f, 56.0f,
                        withAlpha(Palette::MOON, 0.25f * alpha),
                        withAlpha(Palette::MOON, 0.0f), 36);
    fillEllipseGradient(cx, cy, 30.0f, 30.0f,
                        withAlpha(Palette::MOON, alpha),
                        withAlpha(shadeColor(Palette::MOON, 0.85f), alpha), 36);

    const Color crater = withAlpha(shadeColor(Palette::MOON, 0.75f), 0.7f * alpha);
    fillEllipse(cx - 9.0f,  cy + 8.0f,  7.0f, 7.0f, crater, 16);
    fillEllipse(cx + 10.0f, cy - 6.0f,  5.0f, 5.0f, crater, 16);
    fillEllipse(cx - 2.0f,  cy - 14.0f, 4.0f, 4.0f, crater, 16);
}

// Cloud = overlapping ellipses: a bluish underside, the puffs, and a small highlight.
// 'tint' lets the cloud turn pink at sunset.
static void drawCloud(float cx, float cy, float s, float alpha, const Color& tint)
{
    const Color c     = withAlpha(tint, alpha);
    const Color shade = withAlpha(mixColor(Palette::CLOUD_SHADE, tint, 0.3f), alpha);

    fillEllipse(cx + 2.0f * s,  cy - 5.0f * s,  50.0f * s, 14.0f * s, shade);   
    fillEllipse(cx,             cy,             48.0f * s, 18.0f * s, c);
    fillEllipse(cx - 28.0f * s, cy + 10.0f * s, 26.0f * s, 20.0f * s, c);
    fillEllipse(cx + 6.0f * s,  cy + 18.0f * s, 32.0f * s, 26.0f * s, c);
    fillEllipse(cx + 34.0f * s, cy + 8.0f * s,  24.0f * s, 18.0f * s, c);
    fillEllipse(cx + 2.0f * s,  cy + 30.0f * s, 12.0f * s,  5.0f * s,
                withAlpha(Palette::WHITE, 0.55f * alpha), 16);                   
}

// Four-point sparkle.  Primitive: GL_TRIANGLE_FAN
static void drawSparkle(float cx, float cy, float size, const Color& c)
{
    glBegin(GL_TRIANGLE_FAN);
    applyColor(c);
    glVertex2f(cx, cy);
    for (int i = 0; i <= 8; ++i)
    {
        float r = (i % 2 == 0) ? size : size * 0.28f;     
        float a = i * PI_F / 4.0f;
        glVertex2f(cx + r * std::cos(a), cy + r * std::sin(a));
    }
    glEnd();
}

// Round bush made of three overlapping gradient ellipses + ground shadow.
static void drawBush(float x, float y, float size)
{
    fillEllipse(x, y - size * 0.15f, size * 1.5f, size * 0.25f, SHADOW, 20);
    fillEllipseGradient(x - size * 0.6f, y + size * 0.35f, size * 0.75f, size * 0.65f,
                        BUSH_LIGHT, BUSH_DARK, 24);
    fillEllipseGradient(x + size * 0.6f, y + size * 0.30f, size * 0.70f, size * 0.60f,
                        BUSH_LIGHT, BUSH_DARK, 24);
    fillEllipseGradient(x, y + size * 0.55f, size * 0.85f, size * 0.75f,
                        shadeColor(BUSH_LIGHT, 1.1f), BUSH_DARK, 24);
    fillEllipse(x - size * 0.25f, y + size * 0.85f, size * 0.25f, size * 0.12f,
                withAlpha(WHITE, 0.18f), 12);                                 
}

// Small static butterfly (4 wings + body + antennae).  Primitive: GL_LINES for the body.
static void drawButterfly(float x, float y, float size, const Color& wing, float alpha)
{
    if (alpha <= 0.02f) return;

    for (int s = -1; s <= 1; s += 2)
    {
        fillEllipse(x + s * size * 0.55f, y + size * 0.35f, size * 0.55f, size * 0.75f,
                    withAlpha(wing, alpha), 16);                              
        fillEllipse(x + s * size * 0.40f, y - size * 0.45f, size * 0.38f, size * 0.50f,
                    withAlpha(shadeColor(wing, 0.85f), alpha), 16);           
    }
    glLineWidth(2.0f);
    applyColor(withAlpha(Palette::FUR_DARK, alpha));
    glBegin(GL_LINES);
    glVertex2f(x, y - size * 0.7f);  glVertex2f(x, y + size * 0.6f);                
    glVertex2f(x, y + size * 0.6f);  glVertex2f(x - size * 0.4f, y + size * 1.1f);   
    glVertex2f(x, y + size * 0.6f);  glVertex2f(x + size * 0.4f, y + size * 1.1f);
    glEnd();
}

// Fireflies for the night (fixed positions on the free margins, no flicker).
// Primitive: GL_POINTS (bright core) + soft glow ellipses.
static void drawFireflies(float alpha)
{
    if (alpha <= 0.02f) return;

    static const float pos[14][2] = {
        {16, 60}, {26, 180}, {14, 300}, {30, 420}, {770, 50}, {784, 170}, {770, 320},
        {786, 430}, {120, 495}, {300, 510}, {520, 490}, {650, 515}, {240, 16}, {560, 14}
    };
    for (int i = 0; i < 14; ++i)
        fillEllipseGradient(pos[i][0], pos[i][1], 9.0f, 9.0f,
                            withAlpha(Palette::FIREFLY, 0.45f * alpha),
                            withAlpha(Palette::FIREFLY, 0.0f), 14);

    glPointSize(3.5f);
    applyColor(withAlpha(Palette::FIREFLY, alpha));
    glBegin(GL_POINTS);
    for (int i = 0; i < 14; ++i)
        glVertex2f(pos[i][0], pos[i][1]);
    glEnd();
}

// One slightly wavy wood-grain line.  Primitive: GL_LINE_STRIP
// (the caller sets the colour and line width)
static void drawGrainLine(float x0, float y0, float x1, float y1, float wave, float phase)
{
    const int STEPS = 24;
    const float nx = -(y1 - y0), ny = (x1 - x0);          
    const float len = std::sqrt(nx * nx + ny * ny);

    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= STEPS; ++i)
    {
        const float t = static_cast<float>(i) / STEPS;
        const float w = wave * std::sin(t * 14.0f + phase);
        // slide along the line (t), then step sideways by w to give it thickness
        const float sideX = w * nx / len;
        const float sideY = w * ny / len;
        glVertex2f(x0 + (x1 - x0) * t + sideX,
                   y0 + (y1 - y0) * t + sideY);
    }
    glEnd();
}

// Stars, visible only at night.  Primitive: GL_POINTS
static void drawStars(float alpha)
{
    if (alpha <= 0.02f) return;

    // The same fixed star positions and brightness on every frame.
    static const float stars[45][3] = {
        { 429.756927f, 563.308838f, 0.91893065f },
        { 343.666565f, 484.253937f, 0.796575606f },
        { 207.599976f, 523.633057f, 0.889718354f },
        { 175.421616f, 501.233124f, 0.918310761f },
        { 508.008514f, 517.111328f, 0.708289564f },
        { 536.59198f, 556.283386f, 0.561158657f },
        { 307.161438f, 550.995605f, 0.749720931f },
        { 687.769531f, 475.667114f, 0.982694149f },
        { 184.357361f, 532.897461f, 0.830317736f },
        { 503.720154f, 556.335083f, 0.892585456f },
        { 728.977356f, 532.828003f, 0.932294607f },
        { 435.027893f, 562.618896f, 0.800653577f },
        { 134.032013f, 580.115112f, 0.534878731f },
        { 327.075195f, 506.822266f, 0.663279653f },
        { 314.085999f, 490.444153f, 0.668718457f },
        { 377.512268f, 533.393494f, 0.962375581f },
        { 589.258972f, 546.538452f, 0.785575449f },
        { 195.398331f, 463.815796f, 0.890686154f },
        { 799.65918f, 461.221405f, 0.678349018f },
        { 100.980713f, 512.815796f, 0.884083033f },
        { 706.010254f, 593.153931f, 0.903762579f },
        { 124.60656f, 552.850464f, 0.867001593f },
        { 742.390625f, 597.798035f, 0.607798338f },
        { 276.545807f, 454.954102f, 0.542501867f },
        { 65.9080505f, 488.489471f, 0.738438129f },
        { 616.532959f, 516.791809f, 0.894861519f },
        { 45.7912903f, 489.291992f, 0.507710218f },
        { 702.618164f, 475.044342f, 0.56137836f },
        { 700.784973f, 591.918213f, 0.541700959f },
        { 793.448364f, 535.919678f, 0.90242219f },
        { 778.890259f, 467.822723f, 0.589321375f },
        { 566.380981f, 516.522034f, 0.735984743f },
        { 227.401154f, 592.968384f, 0.854462743f },
        { 345.863861f, 467.88504f, 0.836274445f },
        { 573.842041f, 501.116577f, 0.627995789f },
        { 562.295898f, 569.567932f, 0.706550598f },
        { 479.817047f, 551.169983f, 0.83210063f },
        { 631.11499f, 542.695801f, 0.855626822f },
        { 689.940674f, 559.4776f, 0.505918264f },
        { 305.140106f, 595.07312f, 0.616557598f },
        { 226.922897f, 568.46991f, 0.564739585f },
        { 460.226715f, 585.388245f, 0.976196349f },
        { 631.539368f, 532.90509f, 0.511136413f },
        { 675.074646f, 545.43103f, 0.716834724f },
        { 762.624023f, 563.746826f, 0.571850717f },
    };
    glPointSize(2.5f);
    glBegin(GL_POINTS);
    for (int i = 0; i < 45; ++i)
    {
        float x = stars[i][0];
        float y = stars[i][1];
        float twinkle = stars[i][2];
        applyColor(withAlpha(Palette::WHITE, alpha * twinkle));
        glVertex2f(x, y);
    }
    glEnd();

    // a few bigger stars (sparkles), same positions every frame
    static const float big[5][2] = { {90, 560}, {250, 520}, {400, 585}, {560, 545}, {770, 500} };
    for (int i = 0; i < 5; ++i)
        drawSparkle(big[i][0], big[i][1], 6.0f, withAlpha(Palette::WHITE, 0.9f * alpha));
}

// ---------------------- window <-> world conversion ------------------------

// The biggest 4:3 area that fits in the window, centred (black bars fill the rest).
struct Viewport
{
    int x, y, w, h;
};

static Viewport computeViewport(int winW, int winH)
{
    if (winW < 1) winW = 1;
    if (winH < 1) winH = 1;

    const float scaleX = static_cast<float>(winW) / WORLD_WIDTH;
    const float scaleY = static_cast<float>(winH) / WORLD_HEIGHT;
    const float scale  = (scaleX < scaleY) ? scaleX : scaleY;

    Viewport vp;
    vp.w = static_cast<int>(WORLD_WIDTH  * scale);
    vp.h = static_cast<int>(WORLD_HEIGHT * scale);
    vp.x = (winW - vp.w) / 2;
    vp.y = (winH - vp.h) / 2;
    return vp;
}

// ---------------------------- mole parts -----------------------------------
// x = 0 is the mole centre, y = 0 is the hole centre line, MOLE_HEIGHT = 115.
static void drawMoleParts(MoleMood mood)
{
    const bool hit = (mood == MOLE_HIT);
    const Color outline = shadeColor(FUR_DARK, 0.55f);

    // ---- 1. Body (big dark ellipse with a lighter centre) ----
    fillEllipseGradient(0.0f, 15.0f, 42.0f, 62.0f, shadeColor(FUR_MID, 1.1f), FUR_DARK);
    outlineEllipse(0.0f, 15.0f, 42.0f, 62.0f, outline, 2.0f);

    // ---- 2. Belly ----
    fillEllipseGradient(0.0f, 4.0f, 24.0f, 38.0f, FUR_LIGHT,
                        mixColor(FUR_LIGHT, FUR_MID, 0.6f));

    // soft light on the left side of the body (alpha blending) ...
    fillEllipse(-26.0f, 22.0f, 7.0f, 30.0f, withAlpha(WHITE, 0.10f), 20);

    // ... and little "V" fur strokes on the belly (GL_LINES)
    glLineWidth(1.5f);
    applyColor(withAlpha(FUR_MID, 0.75f));
    glBegin(GL_LINES);
    for (int row = 0; row < 4; ++row)
    {
        const float y = 18.0f - 13.0f * row;
        glVertex2f(-6.0f, y + 5.0f);  glVertex2f(0.0f, y);
        glVertex2f( 0.0f, y);         glVertex2f(6.0f, y + 5.0f);
    }
    glEnd();

    // ---- 3. Fur strokes on the sides of the body (GL_LINES) ----
    glLineWidth(2.0f);
    applyColor(FUR_DARK);
    glBegin(GL_LINES);
    for (int s = -1; s <= 1; s += 2)
    {
        glVertex2f(s * 34.0f,  12.0f); glVertex2f(s * 30.0f,  21.0f);
        glVertex2f(s * 37.0f,  -4.0f); glVertex2f(s * 32.0f,   5.0f);
        glVertex2f(s * 30.0f, -20.0f); glVertex2f(s * 26.0f, -12.0f);
    }
    glEnd();

    // ---- 4. Paws with claws ----
    for (int s = -1; s <= 1; s += 2)
    {
        const float px = s * 37.0f;
        fillEllipseGradient(px, 8.0f, 14.0f, 12.0f, FUR_MID, FUR_DARK, 24);
        outlineEllipse(px, 8.0f, 14.0f, 12.0f, outline, 1.5f, 24);

        glBegin(GL_TRIANGLES);                             
        applyColor(CLAW);
        for (int k = -1; k <= 1; ++k)
        {
            float bx = px + k * 6.0f;
            glVertex2f(bx - 3.0f, 15.0f);
            glVertex2f(bx + 3.0f, 15.0f);
            glVertex2f(bx + k * 1.5f, 26.0f);
        }
        glEnd();
    }

    // ---- 5. Ears (drawn before the head so the head overlaps them) ----
    for (int s = -1; s <= 1; s += 2)
    {
        fillEllipseGradient(s * 36.0f, 96.0f, 12.0f, 12.0f, FUR_MID, FUR_DARK, 20);
        outlineEllipse(s * 36.0f, 96.0f, 12.0f, 12.0f, outline, 1.5f, 20);
        fillEllipse(s * 36.0f, 96.0f, 6.5f, 6.5f, MOLE_EAR_INNER, 16);
    }

    // soft shadow under the chin: the head looks like it is in front of the body
    fillEllipse(0.0f, 27.0f, 36.0f, 9.0f, withAlpha(FUR_DARK, 0.55f), 24);

    // ---- 6. Head ----
    fillEllipseGradient(0.0f, 64.0f, 46.0f, 40.0f, shadeColor(FUR_MID, 1.2f),
                        mixColor(FUR_MID, FUR_DARK, 0.5f));
    outlineEllipse(0.0f, 64.0f, 46.0f, 40.0f, outline, 2.0f);
    fillEllipse(-15.0f, 86.0f, 17.0f, 7.0f, withAlpha(WHITE, 0.14f), 20);   // light reflection

    // ---- 7. Fur: tufts on top (GL_TRIANGLES) and strokes (GL_LINES) ----
    if (!hit)
    {
        const float tuftLean[3]   = { -2.0f, 0.0f, 2.0f };
        const float tuftHeight[3] = { 10.0f, 13.0f, 10.0f };
        glBegin(GL_TRIANGLES);
        applyColor(FUR_DARK);
        for (int k = 0; k < 3; ++k)
        {
            float x = (k - 1) * 9.0f;
            glVertex2f(x - 5.0f, 101.0f);
            glVertex2f(x + 5.0f, 101.0f);
            glVertex2f(x + tuftLean[k], 101.0f + tuftHeight[k]);
        }
        glEnd();
    }
    glLineWidth(2.0f);
    applyColor(withAlpha(FUR_DARK, 0.8f));
    glBegin(GL_LINES);
    for (int s = -1; s <= 1; s += 2)
    {
        glVertex2f(s * 28.0f, 84.0f); glVertex2f(s * 24.0f, 92.0f);
        glVertex2f(s * 34.0f, 74.0f); glVertex2f(s * 30.0f, 82.0f);
    }
    glEnd();

    // ---- 8. Muzzle and cheeks ----
    fillEllipseGradient(0.0f, 50.0f, 27.0f, 19.0f, FUR_LIGHT,
                        mixColor(FUR_LIGHT, FUR_MID, 0.6f));
    for (int s = -1; s <= 1; s += 2)
        fillEllipse(s * 31.0f, 52.0f, 9.0f, 6.0f, MOLE_CHEEK, 20);

    // ---- 9. Whisker dots (GL_POINTS) and whiskers (GL_LINES) ----
    glPointSize(3.0f);
    applyColor(FUR_DARK);
    glBegin(GL_POINTS);
    for (int s = -1; s <= 1; s += 2)
    {
        glVertex2f(s * 10.0f, 52.0f);
        glVertex2f(s * 15.0f, 47.0f);
        glVertex2f(s * 8.0f,  46.0f);
    }
    glEnd();

    glLineWidth(1.5f);
    applyColor(shadeColor(FUR_DARK, 0.8f));
    glBegin(GL_LINES);
    for (int s = -1; s <= 1; s += 2)
        for (int k = -1; k <= 1; ++k)
        {
            glVertex2f(s * 22.0f, 49.0f + k * 4.0f);
            glVertex2f(s * 54.0f, 52.0f + k * 9.0f);
        }
    glEnd();

    // ---- 10. Eyes ----
    for (int s = -1; s <= 1; s += 2)
    {
        const float ex = s * 17.0f;
        const float ey = 70.0f;
        if (!hit)
        {
            fillEllipse(ex, ey, 6.0f, 7.5f, MOLE_EYE, 20);
            fillEllipse(ex + 2.0f, ey + 3.0f, 2.4f, 2.4f, WHITE, 12);   // shine
            fillEllipse(ex - 2.0f, ey - 2.5f, 1.2f, 1.2f, WHITE, 10);
        }
        else
        {
            glLineWidth(3.0f);                                           // X eyes
            applyColor(MOLE_EYE);
            glBegin(GL_LINES);
            glVertex2f(ex - 5.0f, ey - 5.0f); glVertex2f(ex + 5.0f, ey + 5.0f);
            glVertex2f(ex - 5.0f, ey + 5.0f); glVertex2f(ex + 5.0f, ey - 5.0f);
            glEnd();
        }
    }

    // ---- 10b. Eyebrows (GL_LINES): friendly when normal, worried when hit ----
    glLineWidth(2.5f);
    applyColor(outline);
    glBegin(GL_LINES);
    for (int s = -1; s <= 1; s += 2)
    {
        const float innerX = s * 17.0f - s * 5.0f;          
        const float outerX = s * 17.0f + s * 7.0f;
        const float innerY = hit ? 83.0f : 81.0f;
        const float outerY = hit ? 79.0f : 82.0f;
        glVertex2f(innerX, innerY);
        glVertex2f(outerX, outerY);
    }
    glEnd();

    // ---- 11. Nose ----
    fillEllipse(0.0f, 58.0f, 11.0f, 8.0f, MOLE_NOSE, 24);
    fillEllipse(-3.5f, 60.5f, 3.5f, 2.2f, MOLE_NOSE_SHINE, 12);
    fillEllipse(-3.5f, 56.5f, 1.4f, 1.0f, withAlpha(FUR_DARK, 0.7f), 8);    // nostrils
    fillEllipse( 3.5f, 56.5f, 1.4f, 1.0f, withAlpha(FUR_DARK, 0.7f), 8);

    // ---- 12. Mouth and teeth ----
    if (!hit)
    {
        glLineWidth(2.0f);
        applyColor(outline);
        glBegin(GL_LINES);                                 // line nose -> mouth
        glVertex2f(0.0f, 50.0f);
        glVertex2f(0.0f, 43.0f);
        glEnd();

        glBegin(GL_LINE_STRIP);                            // smile
        for (int i = 0; i <= 8; ++i)
        {
            float x = -10.0f + 20.0f * i / 8.0f;
            float t = x / 10.0f;
            glVertex2f(x, 47.0f - 4.0f * (1.0f - t * t));
        }
        glEnd();

        applyColor(TEETH);
        glBegin(GL_QUADS);                                 // two buck teeth
        glVertex2f(-4.4f, 36.5f); glVertex2f(-0.4f, 36.5f);
        glVertex2f(-0.4f, 43.0f); glVertex2f(-4.4f, 43.5f);
        glVertex2f( 0.4f, 36.5f); glVertex2f( 4.4f, 36.5f);
        glVertex2f( 4.4f, 43.5f); glVertex2f( 0.4f, 43.0f);
        glEnd();

        glLineWidth(1.0f);
        applyColor(withAlpha(outline, 0.8f));
        glBegin(GL_LINE_LOOP);
        glVertex2f(-4.4f, 36.5f); glVertex2f(-0.4f, 36.5f);
        glVertex2f(-0.4f, 43.0f); glVertex2f(-4.4f, 43.5f);
        glEnd();
        glBegin(GL_LINE_LOOP);
        glVertex2f(0.4f, 36.5f); glVertex2f(4.4f, 36.5f);
        glVertex2f(4.4f, 43.5f); glVertex2f(0.4f, 43.0f);
        glEnd();
    }
    else
    {
        fillEllipse(0.0f, 41.0f, 8.0f, 6.0f, MOLE_MOUTH, 18);        // open mouth
        fillEllipse(0.0f, 38.5f, 4.5f, 2.8f, MOLE_NOSE, 12);         // tongue
    }

    // ---- 13. "Whacked" decorations ----
    if (hit)
    {
        fillEllipse(17.0f, 92.0f, 8.0f, 6.0f, HIT_BUMP, 16);         // bump
        drawStar(-18.0f, 106.0f, 5.5f, 2.4f, STAR_YELLOW);
        drawStar(  0.0f, 110.0f, 6.0f, 2.6f, STAR_YELLOW);
        drawStar( 18.0f, 106.0f, 5.5f, 2.4f, STAR_YELLOW);

        // impact lines around the bump (GL_LINES)
        glLineWidth(2.0f);
        applyColor(withAlpha(STAR_YELLOW, 0.9f));
        glBegin(GL_LINES);
        for (int i = 0; i < 6; ++i)
        {
            const float a = 0.3f + i * PI_F / 3.0f;
            glVertex2f(17.0f + 12.0f * std::cos(a), 92.0f + 10.0f * std::sin(a));
            glVertex2f(17.0f + 20.0f * std::cos(a), 92.0f + 17.0f * std::sin(a));
        }
        glEnd();

        // sparkles around the head
        drawSparkle(-54.0f, 108.0f, 7.0f, WHITE);
        drawSparkle( 56.0f,  92.0f, 6.0f, WHITE);
        drawSparkle(-34.0f, 120.0f, 5.0f, STAR_YELLOW);
    }
}

// ----------------------------- hole parts ----------------------------------

// Makes the outer edge of the dirt ring lumpy: returns a scale >= 1 for angle 'a'.
// The back and the front of the hole use the same formula, so the halves fit.
static float dirtScale(float a, int holeIndex)
{
    const float k = static_cast<float>(holeIndex);
    return 1.0f + 0.022f * (1.0f + std::sin(7.0f * a + 1.7f * k))
                + 0.012f * (1.0f + std::sin(11.0f * a + 2.3f * k));
}

// Back of the hole: halo, shadow, dirt ring, dark inside (3 depth layers).
static void drawHoleBack(int index)
{
    const Point2 c = getHoleCenter(index);

    // soft light halo on the grass + drop shadow
    fillEllipse(c.x, c.y - 4.0f, HOLE_RADIUS_X + 24.0f, HOLE_RADIUS_Y + 15.0f, HOLE_HALO);
    fillEllipse(c.x + 3.0f, c.y - 6.0f, HOLE_RADIUS_X + 13.0f, HOLE_RADIUS_Y + 9.0f, SHADOW);

    // layer 1: dirt ring with a lumpy edge (dark near the hole, lighter outside)
    const int RING_STEPS = 48;
    glBegin(GL_TRIANGLE_FAN);
    applyColor(RIM_DARK);
    glVertex2f(c.x, c.y);
    applyColor(RIM_LIGHT);
    for (int i = 0; i <= RING_STEPS; ++i)
    {
        const float a = 2.0f * PI_F * i / RING_STEPS;
        const float s = dirtScale(a, index);
        glVertex2f(c.x + (HOLE_RADIUS_X + RIM_X) * s * std::cos(a),
                   c.y + (HOLE_RADIUS_Y + RIM_Y) * s * std::sin(a));
    }
    glEnd();

    glLineWidth(2.0f);
    applyColor(shadeColor(RIM_DARK, 0.6f));
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < RING_STEPS; ++i)
    {
        const float a = 2.0f * PI_F * i / RING_STEPS;
        const float s = dirtScale(a, index);
        glVertex2f(c.x + (HOLE_RADIUS_X + RIM_X) * s * std::cos(a),
                   c.y + (HOLE_RADIUS_Y + RIM_Y) * s * std::sin(a));
    }
    glEnd();

    // layer 1b: darker, damp soil right around the hole
    fillEllipseGradient(c.x, c.y, HOLE_RADIUS_X + 4.0f, HOLE_RADIUS_Y + 3.0f,
                        HOLE_WALL, mixColor(RIM_DARK, RIM_LIGHT, 0.3f));

    // layer 2: back wall of the hole
    fillEllipse(c.x, c.y, HOLE_RADIUS_X, HOLE_RADIUS_Y, HOLE_WALL);

    // layer 3: deep darkness (shifted down so the wall shows as a crescent)
    fillEllipseGradient(c.x, c.y - 5.0f, HOLE_RADIUS_X * 0.92f, HOLE_RADIUS_Y * 0.80f,
                        HOLE_DEEP, mixColor(HOLE_DEEP, HOLE_WALL, 0.6f));
    outlineEllipse(c.x, c.y, HOLE_RADIUS_X, HOLE_RADIUS_Y, HOLE_DEEP, 2.0f);

    // dirt crumbs around the ring (GL_POINTS)
    unsigned int seed = 100u + static_cast<unsigned int>(index) * 31u;
    glPointSize(3.0f);
    applyColor(RIM_DARK);
    glBegin(GL_POINTS);
    for (int k = 0; k < 10; ++k)
    {
        float a = randomFloat(seed) * 2.0f * PI_F;
        float rx = HOLE_RADIUS_X + RIM_X + 3.0f + randomFloat(seed) * 10.0f;
        float ry = HOLE_RADIUS_Y + RIM_Y + 2.0f + randomFloat(seed) * 6.0f;
        glVertex2f(c.x + rx * std::cos(a), c.y + ry * std::sin(a));
    }
    glEnd();

    // two small stones next to the hole (sides alternate between holes)
    const float side = (index % 2 == 0) ? 1.0f : -1.0f;
    drawStone(c.x + side * (HOLE_RADIUS_X + RIM_X + 22.0f), c.y - 6.0f,  6.0f);
    drawStone(c.x - side * (HOLE_RADIUS_X + RIM_X + 18.0f), c.y + 16.0f, 4.0f);

    // grass behind the hole (the mole is drawn in front of it)
    drawGrassTuft(c.x - 58.0f, c.y + HOLE_RADIUS_Y + RIM_Y + 4.0f, 14.0f, GRASS_BLADE);
    drawGrassTuft(c.x + 66.0f, c.y + HOLE_RADIUS_Y + RIM_Y + 2.0f, 12.0f, GRASS_BLADE);
}

// Front lip of the hole: drawn AFTER the mole, so the mole looks like it is
// inside the hole.  Primitive: GL_QUAD_STRIP
static void drawHoleFront(int index)
{
    const Point2 c = getHoleCenter(index);
    const int STEPS = 24;
    const Color innerColor = mixColor(RIM_DARK, RIM_LIGHT, 0.88f);

    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= STEPS; ++i)
    {
        float a  = PI_F + PI_F * i / STEPS;                 // lower half only
        float ca = std::cos(a), sa = std::sin(a);
        float lump = dirtScale(a, index);                   // same lumpy edge as the back
        applyColor(innerColor);
        glVertex2f(c.x + HOLE_RADIUS_X * ca, c.y + HOLE_RADIUS_Y * sa);
        applyColor(RIM_LIGHT);
        glVertex2f(c.x + (HOLE_RADIUS_X + RIM_X) * lump * ca,
                   c.y + (HOLE_RADIUS_Y + RIM_Y) * lump * sa);
    }
    glEnd();

    // outlines of the lip (GL_LINE_STRIP)
    glLineWidth(2.0f);
    applyColor(shadeColor(RIM_DARK, 0.6f));
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= STEPS; ++i)
    {
        float a = PI_F + PI_F * i / STEPS;
        float lump = dirtScale(a, index);
        glVertex2f(c.x + (HOLE_RADIUS_X + RIM_X) * lump * std::cos(a),
                   c.y + (HOLE_RADIUS_Y + RIM_Y) * lump * std::sin(a));
    }
    glEnd();
    applyColor(HOLE_DEEP);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= STEPS; ++i)
    {
        float a = PI_F + PI_F * i / STEPS;
        glVertex2f(c.x + HOLE_RADIUS_X * std::cos(a), c.y + HOLE_RADIUS_Y * std::sin(a));
    }
    glEnd();

    // grass in FRONT of the lower corners (drawn after the mole, so it overlaps it a little)
    drawGrassTuft(c.x - 82.0f, c.y - 26.0f, 13.0f, GRASS_BLADE);
    drawGrassTuft(c.x + 84.0f, c.y - 28.0f, 12.0f, GRASS_BLADE);
}

// The mole may only show above the front edge of its hole (scissor test).
static void enableHoleClip(const Point2& c)
{
    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);

    const float scaleX = viewport[2] / WORLD_WIDTH;
    const float scaleY = viewport[3] / WORLD_HEIGHT;

    // the hole's box, from its bottom edge up to the top of the world
    const float worldLeft   = c.x - (HOLE_RADIUS_X + RIM_X);
    const float worldBottom = c.y - HOLE_RADIUS_Y;
    const float worldWidth  = 2.0f * (HOLE_RADIUS_X + RIM_X);

    // same rectangle in window pixels, which is what glScissor takes
    const int x = static_cast<int>(std::floor(viewport[0] + worldLeft * scaleX));
    const int y = static_cast<int>(std::floor(viewport[1] + worldBottom * scaleY));
    const int w = static_cast<int>(std::ceil(worldWidth * scaleX)) + 1;
    const int h = static_cast<int>(std::ceil((WORLD_HEIGHT - worldBottom) * scaleY)) + 1;

    if (w < 1 || h < 1) return;          // a window too small to draw in

    glEnable(GL_SCISSOR_TEST);
    glScissor(x, y, w, h);
}

// -------------------------- colour system ----------------------------------
Color makeColor(float r, float g, float b, float a)
{
    Color c = { r, g, b, a };
    return c;
}

Color mixColor(const Color& a, const Color& b, float t)
{
    t = clamp01(t);
    return makeColor(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t,
                     a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t);
}

Color shadeColor(const Color& c, float factor)
{
    return makeColor(clamp01(c.r * factor), clamp01(c.g * factor),
                     clamp01(c.b * factor), c.a);
}

Color withAlpha(const Color& c, float alpha)
{
    return makeColor(c.r, c.g, c.b, alpha);
}

void applyColor(const Color& c)
{
    glColor4f(c.r, c.g, c.b, c.a);
}

// ---------------------------- public API -----------------------------------

// ------------------------- window / coordinates ----------------------------
void setupProjection(int windowWidth, int windowHeight)
{
    const Viewport vp = computeViewport(windowWidth, windowHeight);
    glViewport(vp.x, vp.y, vp.w, vp.h);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, WORLD_WIDTH, 0.0, WORLD_HEIGHT, -1.0, 1.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

bool windowToWorld(int mouseX, int mouseY, int windowWidth, int windowHeight,
                   float& worldX, float& worldY)
{
    const Viewport vp = computeViewport(windowWidth, windowHeight);
    if (vp.w <= 0 || vp.h <= 0) return false;

    // GLUT's Y starts at the top, OpenGL's Y starts at the bottom.
    const int yFromBottom = windowHeight - mouseY;

    worldX = (mouseX - vp.x) * WORLD_WIDTH / vp.w;
    worldY = (yFromBottom - vp.y) * WORLD_HEIGHT / vp.h;

    return worldX >= 0.0f && worldX <= WORLD_WIDTH &&
           worldY >= 0.0f && worldY <= WORLD_HEIGHT;
}

Point2 getHoleCenter(int holeIndex)
{
    Point2 p = { 0.0f, 0.0f };
    if (holeIndex < 0 || holeIndex >= HOLE_COUNT) return p;

    const int col = holeIndex % HOLE_COLUMNS;
    const int row = holeIndex / HOLE_COLUMNS;
    p.x = HOLE_FIRST_X + HOLE_STEP_X * col;
    p.y = HOLE_TOP_ROW_Y - HOLE_STEP_Y * row;
    return p;
}

bool isPointOnMole(int holeIndex, float moleRaise, float worldX, float worldY)
{
    if (holeIndex < 0 || holeIndex >= HOLE_COUNT) return false;
    const float r = clamp01(moleRaise);
    if (r <= 0.0f) return false;

    const Point2 c = getHoleCenter(holeIndex);
    const float top    = c.y + r * MOLE_SINK - 30.0f;   // same offset used in drawHole()
    const float bottom = c.y - HOLE_RADIUS_Y;

    return worldX >= c.x - MOLE_HALF_WIDTH && worldX <= c.x + MOLE_HALF_WIDTH &&
           worldY >= bottom && worldY <= top;
}

// ------------------------------ background ---------------------------------
void drawBackground(float dayFactor)
{
    beginDraw();
    const float day = clamp01(dayFactor);

    // 'sunset' is 0 at full day and at full night, and 1 when dayFactor = 0.5
    const float sunset = 1.0f - std::fabs(2.0f * day - 1.0f);

    Color skyTop     = mixColor(NIGHT_SKY_TOP, SKY_TOP, day);
    Color skyHorizon = mixColor(NIGHT_SKY_HORIZON, SKY_HORIZON, day);
    skyTop     = mixColor(skyTop,     SUNSET_TOP,     0.45f * sunset);
    skyHorizon = mixColor(skyHorizon, SUNSET_HORIZON, 0.75f * sunset);

    // Sky: one flat quad + one gradient quad.  Primitive: GL_QUADS
    glBegin(GL_QUADS);
    applyColor(skyHorizon);
    glVertex2f(0.0f, 0.0f);            glVertex2f(WORLD_WIDTH, 0.0f);
    glVertex2f(WORLD_WIDTH, SKY_BASE_Y); glVertex2f(0.0f, SKY_BASE_Y);

    applyColor(skyHorizon);
    glVertex2f(0.0f, SKY_BASE_Y);      glVertex2f(WORLD_WIDTH, SKY_BASE_Y);
    applyColor(skyTop);
    glVertex2f(WORLD_WIDTH, WORLD_HEIGHT); glVertex2f(0.0f, WORLD_HEIGHT);
    glEnd();

    // Night sky objects / day sky objects fade into each other
    drawStars(1.0f - smoothStep(day, 0.15f, 0.55f));
    drawSun(700.0f, 540.0f, smoothStep(day, 0.30f, 0.60f), sunset);
    drawMoon(700.0f, 540.0f, 1.0f - smoothStep(day, 0.20f, 0.50f));

    // warm glow low on the horizon at sunset (alpha blending)
    if (sunset > 0.01f)
        fillEllipseGradient(620.0f, 470.0f, 420.0f, 90.0f,
                            withAlpha(SUNSET_SUN, 0.45f * sunset),
                            withAlpha(SUNSET_SUN, 0.0f), 40);

    const float cloudAlpha = 0.55f + 0.40f * day;
    const Color cloudTint  = mixColor(CLOUD, SUNSET_HORIZON, 0.45f * sunset);
    drawCloud(130.0f, 545.0f, 0.9f, cloudAlpha, cloudTint);
    drawCloud(470.0f, 565.0f, 0.7f, cloudAlpha, cloudTint);
    drawCloud(610.0f, 588.0f, 0.5f, cloudAlpha, cloudTint);

    // Hills (a pale far layer that blends with the sky colour, then two greener layers)
    drawHills(400.0f, 492.0f, 14.0f, 0.009f, 1.2f, mixColor(HILL_FAR, skyHorizon, 0.55f), 0.95f);
    drawHills(400.0f, 478.0f, 20.0f, 0.012f, 0.5f, HILL_FAR,  0.85f);
    drawHills(400.0f, 462.0f, 14.0f, 0.020f, 2.0f, HILL_NEAR, 0.85f);

    glBegin(GL_QUADS);                                     // meadow gradient
    applyColor(MEADOW_BOTTOM);
    glVertex2f(0.0f, 0.0f);   glVertex2f(WORLD_WIDTH, 0.0f);
    applyColor(MEADOW_TOP);
    glVertex2f(WORLD_WIDTH, 440.0f); glVertex2f(0.0f, 440.0f);
    glEnd();
    drawHills(430.0f, 446.0f, 6.0f, 0.030f, 4.0f, MEADOW_TOP, 1.0f);

    // Bushes on the horizon (the board hides their lower part)
    drawBush( 20.0f, 462.0f, 20.0f);
    drawBush(150.0f, 466.0f, 17.0f);
    drawBush(380.0f, 468.0f, 15.0f);
    drawBush(610.0f, 466.0f, 18.0f);
    drawBush(782.0f, 462.0f, 22.0f);

    // Small decorations on the free margins (the board hides the centre)
    for (int i = 0; i < 14; ++i)
        drawGrassTuft(20.0f + 56.0f * i, 2.0f + 3.0f * (i % 3), 16.0f + 6.0f * (i % 2), GRASS_BLADE);
    drawGrassTuft(12.0f, 200.0f, 18.0f, GRASS_BLADE);
    drawGrassTuft(788.0f, 240.0f, 18.0f, GRASS_BLADE);
    drawGrassTuft(10.0f, 350.0f, 16.0f, GRASS_BLADE);
    drawGrassTuft(790.0f, 150.0f, 16.0f, GRASS_BLADE);

    drawFlower(20.0f, 110.0f, 7.0f, FLOWER_PINK);
    drawFlower(24.0f, 260.0f, 6.0f, FLOWER_YELLOW);
    drawFlower(16.0f, 400.0f, 7.0f, FLOWER_WHITE);
    drawFlower(780.0f, 90.0f, 6.0f, FLOWER_YELLOW);
    drawFlower(776.0f, 230.0f, 7.0f, FLOWER_PINK);
    drawFlower(784.0f, 380.0f, 6.0f, FLOWER_WHITE);

    drawStone(24.0f, 14.0f, 9.0f);
    drawStone(180.0f, 8.0f, 8.0f);
    drawStone(620.0f, 9.0f, 7.0f);
    drawStone(770.0f, 12.0f, 11.0f);

    // Daytime butterflies and night-time fireflies (they fade in and out with dayFactor)
    const float dayLife = smoothStep(day, 0.55f, 0.90f);
    drawButterfly( 22.0f, 330.0f, 8.0f, BUTTERFLY_ORANGE, dayLife);
    drawButterfly(782.0f, 300.0f, 7.0f, BUTTERFLY_BLUE,   dayLife);
    drawFireflies(1.0f - smoothStep(day, 0.15f, 0.50f));
    endDraw();
}

// -------------------------------- board ------------------------------------
void drawGameBoard()
{
    beginDraw();

    const float lawnX = BOARD_X + LAWN_INSET;
    const float lawnY = BOARD_Y + LAWN_INSET;
    const float lawnW = BOARD_W - 2.0f * LAWN_INSET;
    const float lawnH = BOARD_H - 2.0f * LAWN_INSET;

    // Drop shadow, then the wooden frame
    fillRoundRect(BOARD_X + 6.0f, BOARD_Y - 8.0f, BOARD_W, BOARD_H, FRAME_RADIUS, SHADOW, SHADOW);
    fillRoundRect(BOARD_X, BOARD_Y, BOARD_W, BOARD_H, FRAME_RADIUS, FRAME_LIGHT, FRAME_DARK);
    outlineRoundRect(BOARD_X, BOARD_Y, BOARD_W, BOARD_H, FRAME_RADIUS,
                     shadeColor(FRAME_DARK, 0.6f), 2.0f);

    // Wood grain on the four sides of the frame (wavy GL_LINE_STRIP lines)
    glLineWidth(1.5f);
    applyColor(withAlpha(shadeColor(FRAME_DARK, 0.6f), 0.40f));
    drawGrainLine( 72.0f, 462.0f, 728.0f, 462.0f, 0.8f, 0.0f);
    drawGrainLine( 72.0f, 466.0f, 728.0f, 466.0f, 0.8f, 2.0f);
    drawGrainLine( 72.0f,  34.0f, 728.0f,  34.0f, 0.8f, 1.0f);
    drawGrainLine( 72.0f,  38.0f, 728.0f,  38.0f, 0.8f, 3.0f);
    drawGrainLine( 44.0f,  70.0f,  44.0f, 430.0f, 0.8f, 0.5f);
    drawGrainLine( 48.0f,  70.0f,  48.0f, 430.0f, 0.8f, 2.5f);
    drawGrainLine(752.0f,  70.0f, 752.0f, 430.0f, 0.8f, 1.5f);
    drawGrainLine(756.0f,  70.0f, 756.0f, 430.0f, 0.8f, 3.5f);

    // Light reflection on the top of the frame (GL_LINES)
    glLineWidth(3.0f);
    applyColor(withAlpha(WHITE, 0.30f));
    glBegin(GL_LINES);
    glVertex2f(70.0f, 467.0f);
    glVertex2f(730.0f, 467.0f);
    glEnd();

    // Nails along the frame (GL_POINTS)
    glPointSize(5.0f);
    applyColor(shadeColor(FRAME_DARK, 0.45f));
    glBegin(GL_POINTS);
    for (int i = 0; i < 7; ++i)
    {
        glVertex2f(100.0f + 100.0f * i, 464.0f);
        glVertex2f(100.0f + 100.0f * i, 36.0f);
    }
    glEnd();

    // Green lawn with vertical gradient + dark edge
    fillRoundRect(lawnX, lawnY, lawnW, lawnH, LAWN_RADIUS, LAWN_LIGHT, LAWN_DARK);
    outlineRoundRect(lawnX, lawnY, lawnW, lawnH, LAWN_RADIUS, LAWN_EDGE, 3.0f);

    // Inner shadow: a few thin outlines inside the edge that fade out (alpha blending)
    for (int k = 1; k <= 4; ++k)
        outlineRoundRect(lawnX + 2.0f * k, lawnY + 2.0f * k, lawnW - 4.0f * k, lawnH - 4.0f * k,
                         LAWN_RADIUS - 2.0f * k, withAlpha(LAWN_EDGE, 0.30f - 0.06f * k), 3.0f);

    // Mowing stripes: transparent white quads (alpha blending)
    glBegin(GL_QUADS);
    applyColor(LAWN_STRIPE);
    for (int i = 0; i < 6; ++i)
    {
        float x = 72.0f + 116.0f * i;
        glVertex2f(x, 62.0f);           glVertex2f(x + 58.0f, 62.0f);
        glVertex2f(x + 58.0f, 438.0f);  glVertex2f(x, 438.0f);
    }
    glEnd();

    // Soft light and dark patches on the lawn, so it is not one flat green
    const Color lightPatch = withAlpha(WHITE, 0.09f);
    const Color darkPatch  = withAlpha(LAWN_EDGE, 0.12f);
    fillEllipseGradient(150.0f, 380.0f, 110.0f, 50.0f, lightPatch, withAlpha(WHITE, 0.0f));
    fillEllipseGradient(620.0f, 400.0f, 120.0f, 45.0f, darkPatch,  withAlpha(LAWN_EDGE, 0.0f));
    fillEllipseGradient(400.0f, 215.0f, 150.0f, 55.0f, lightPatch, withAlpha(WHITE, 0.0f));
    fillEllipseGradient( 95.0f, 200.0f,  60.0f, 80.0f, darkPatch,  withAlpha(LAWN_EDGE, 0.0f));
    fillEllipseGradient(715.0f, 230.0f,  60.0f, 80.0f, lightPatch, withAlpha(WHITE, 0.0f));
    fillEllipseGradient(400.0f,  70.0f, 160.0f, 28.0f, darkPatch,  withAlpha(LAWN_EDGE, 0.0f));

    // Grass speckles (GL_POINTS), same positions every frame
    unsigned int seed = 4242u;
    glPointSize(2.5f);
    glBegin(GL_POINTS);
    for (int i = 0; i < 140; ++i)
    {
        float x = 64.0f + randomFloat(seed) * 672.0f;
        float y = 54.0f + randomFloat(seed) * 392.0f;
        if (i % 2 == 0) applyColor(withAlpha(shadeColor(LAWN_DARK, 0.85f), 0.55f));
        else            applyColor(withAlpha(shadeColor(LAWN_LIGHT, 1.15f), 0.55f));
        glVertex2f(x, y);
    }
    glEnd();

    // Tufts and flowers at the edges of the lawn (far from the mole areas)
    for (int i = 0; i < 4; ++i)
    {
        drawGrassTuft(85.0f + 210.0f * i, 58.0f, 20.0f, GRASS_BLADE);
        drawGrassTuft(85.0f + 210.0f * i, 428.0f, 20.0f, GRASS_BLADE);
    }
    for (int i = 0; i < 3; ++i)                                  // along the left and right edges
    {
        drawGrassTuft( 68.0f, 140.0f + 100.0f * i, 16.0f, GRASS_BLADE);
        drawGrassTuft(732.0f, 170.0f + 100.0f * i, 16.0f, GRASS_BLADE);
    }
    drawFlower(78.0f, 420.0f, 6.0f, FLOWER_PINK);
    drawFlower(722.0f, 420.0f, 6.0f, FLOWER_YELLOW);
    drawFlower(78.0f, 82.0f, 6.0f, FLOWER_WHITE);
    drawFlower(722.0f, 82.0f, 6.0f, FLOWER_PINK);
    endDraw();
}

// ----------------------------- holes and mole ------------------------------
void drawMole(float x, float y, float scale, MoleMood mood)
{
    beginDraw();
    glPushMatrix();
    glTranslatef(x, y, 0.0f);
    // a mole that has just been whacked leans over for a moment (R3 : glRotatef)
    glRotatef((mood == MOLE_HIT) ? -12.0f : 0.0f, 0.0f, 0.0f, 1.0f);
    glScalef(scale, scale, 1.0f);
    drawMoleParts(mood);
    glPopMatrix();
    endDraw();
}

void drawHole(int holeIndex, float raise, MoleMood mood)
{
    if (holeIndex < 0 || holeIndex >= HOLE_COUNT) return;

    beginDraw();
    const Point2 c = getHoleCenter(holeIndex);
    const float r = clamp01(raise);

    drawHoleBack(holeIndex);

    if (r > 0.0f)
    {
        enableHoleClip(c);
        drawMole(c.x, c.y - (1.0f - r) * MOLE_SINK, 1.0f, mood);
        glDisable(GL_SCISSOR_TEST);
    }

    drawHoleFront(holeIndex);
    endDraw();
}

void drawHoles(const MoleView* moles)
{
    for (int i = 0; i < HOLE_COUNT; ++i)
    {
        if (moles) drawHole(i, moles[i].raise, moles[i].mood);
        else       drawHole(i, 0.0f, MOLE_NORMAL);
    }
}

// ------------------------------- night tint --------------------------------
void drawDayNightTint(float dayFactor)
{
    const float night = 1.0f - clamp01(dayFactor);
    if (night <= 0.01f) return;

    beginDraw();
    applyColor(withAlpha(Palette::NIGHT_TINT, 0.40f * night));
    glBegin(GL_QUADS);                       // one transparent dark-blue layer
    glVertex2f(0.0f, 0.0f);
    glVertex2f(WORLD_WIDTH, 0.0f);
    glVertex2f(WORLD_WIDTH, WORLD_HEIGHT);
    glVertex2f(0.0f, WORLD_HEIGHT);
    glEnd();
    endDraw();
}

// ------------------------------ whole scene --------------------------------
void drawGameGraphics(const MoleView* moles, float dayFactor)
{
    drawBackground(dayFactor);
    drawGameBoard();
    drawHoles(moles);
    drawDayNightTint(dayFactor);
}

} // namespace WhackGfx
