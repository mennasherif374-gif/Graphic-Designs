/*
 * button_drawer.cpp  -  Person 3
 * ---------------------------------------------------------------------------
 * Visual style of Person 3's game interface: modern, flat and minimal.
 *
 *   - dark flat panels with a thin border and a soft shadow,
 *   - flat rounded buttons (no gloss) with simple icons,
 *   - large bold numbers drawn as smooth rounded strokes (own digit shapes,
 *     so they look the same on every computer),
 *   - one palette and one corner radius for everything.
 *
 * Only OpenGL primitives are used (GL_TRIANGLE_FAN, GL_QUADS, GL_TRIANGLES,
 * GL_LINE_LOOP).  Nothing here changes the game: it only READS the GameController.
 * ---------------------------------------------------------------------------
 */
#include "button_drawer.h"

#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include <cmath>
#include <cstdio>
#include <cstring>

namespace WhackGame
{
    // ======================== color palette (one place) ========================
    struct Color { float r, g, b; };

    static const Color PANEL_TOP    = { 0.110f, 0.120f, 0.165f };
    static const Color PANEL_BOTTOM = { 0.075f, 0.085f, 0.120f };
    static const Color PANEL_EDGE   = { 0.250f, 0.280f, 0.370f };
    static const Color TEXT_MUTED   = { 0.640f, 0.690f, 0.800f };
    static const Color WHITE        = { 1.000f, 1.000f, 1.000f };
    static const Color ORANGE       = { 0.980f, 0.620f, 0.160f };
    static const Color RED          = { 0.920f, 0.260f, 0.280f };
    static const Color GREEN        = { 0.160f, 0.700f, 0.500f };
    static const Color GOLD         = { 1.000f, 0.800f, 0.280f };
    static const Color BLACK        = { 0.000f, 0.000f, 0.000f };

    static const float RADIUS = 10.0f;               // the same corner radius everywhere

    static float gAlpha = 1.0f;                      // 1 = solid; < 1 only for soft shadows

    static Color mix(const Color& a, const Color& b, float t)
    {
        Color c = { a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t };
        return c;
    }
    static Color lighten(const Color& a, float t) { return mix(a, WHITE, t); }
    static Color darken(const Color& a, float t)  { return mix(a, BLACK, t); }
    static float clamp01(float v)                 { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
    static void  setColor(const Color& c)         { glColor4f(c.r, c.g, c.b, gAlpha); }

    // ============================ basic shapes ==============================
    static const float PI = 3.14159265f;
    static const int   CORNER_STEPS = 6;

    // Rounded rectangle with a vertical gradient (top color -> bottom color).
    static void roundedRectFill(float x, float y, float w, float h, float r,
                                const Color& top, const Color& bottom)
    {
        if (r > h * 0.5f) r = h * 0.5f;
        if (r > w * 0.5f) r = w * 0.5f;

        const float cx[4] = { x + w - r, x + w - r, x + r, x + r };
        const float cy[4] = { y + r, y + h - r, y + h - r, y + r };

        glBegin(GL_TRIANGLE_FAN);
        setColor(mix(top, bottom, 0.5f));
        glVertex2f(x + w * 0.5f, y + h * 0.5f);
        for (int c = 0; c < 4; ++c)
            for (int i = 0; i <= CORNER_STEPS; ++i)
            {
                const float a  = (c * 90.0f + 90.0f * i / CORNER_STEPS - 90.0f) * PI / 180.0f;
                const float px = cx[c] + r * std::cos(a);
                const float py = cy[c] + r * std::sin(a);
                setColor(mix(bottom, top, (py - y) / h));
                glVertex2f(px, py);
            }
        {   // close the fan on its first outline point
            const float a = -90.0f * PI / 180.0f;
            setColor(mix(bottom, top, (cy[0] + r * std::sin(a) - y) / h));
            glVertex2f(cx[0] + r * std::cos(a), cy[0] + r * std::sin(a));
        }
        glEnd();
    }

    static void roundedRectOutline(float x, float y, float w, float h, float r, float lineWidth)
    {
        if (r > h * 0.5f) r = h * 0.5f;
        if (r > w * 0.5f) r = w * 0.5f;
        const float cx[4] = { x + w - r, x + w - r, x + r, x + r };
        const float cy[4] = { y + r, y + h - r, y + h - r, y + r };

        glLineWidth(lineWidth);
        glBegin(GL_LINE_LOOP);
        for (int c = 0; c < 4; ++c)
            for (int i = 0; i <= CORNER_STEPS; ++i)
            {
                const float a = (c * 90.0f + 90.0f * i / CORNER_STEPS - 90.0f) * PI / 180.0f;
                glVertex2f(cx[c] + r * std::cos(a), cy[c] + r * std::sin(a));
            }
        glEnd();
    }

    static void fillCircle(float cx, float cy, float r, int sides)
    {
        glBegin(GL_TRIANGLE_FAN);
        glVertex2f(cx, cy);
        for (int i = 0; i <= sides; ++i)
        {
            const float a = 2.0f * PI * i / sides;
            glVertex2f(cx + r * std::cos(a), cy + r * std::sin(a));
        }
        glEnd();
    }

    // Soft shadow = a few very transparent dark shapes, a little bigger each time.
    // (Blending is switched on by the draw functions below.)
    static void softShadow(float x, float y, float w, float h, float r)
    {
        gAlpha = 0.07f;
        for (int i = 0; i < 4; ++i)
        {
            const float e = 1.5f * i;
            roundedRectFill(x - e, y - 2.0f - e, w + 2 * e, h + 2 * e, r + e, BLACK, BLACK);
        }
        gAlpha = 1.0f;
    }

    // A small 5-point star.
    static void fillStar(float cx, float cy, float outer, float inner)
    {
        glBegin(GL_TRIANGLE_FAN);
        glVertex2f(cx, cy);
        for (int i = 0; i <= 10; ++i)
        {
            const float rad = (i % 2 == 0) ? outer : inner;
            const float a   = (90.0f + 36.0f * i) * PI / 180.0f;
            glVertex2f(cx + rad * std::cos(a), cy + rad * std::sin(a));
        }
        glEnd();
    }

    // ============================ small text ================================
    // GLUT bitmap text has a fixed size in PIXELS, while the drawing is in WORLD
    // units (800 x 600) and the window can be bigger or smaller.  These two factors
    // convert pixel sizes to world units, so everything stays centered.
    static void pixelScale(float& sx, float& sy)
    {
        GLint vp[4] = { 0, 0, 800, 600 };
        glGetIntegerv(GL_VIEWPORT, vp);
        sx = (vp[2] > 0) ? vp[2] / 800.0f : 1.0f;
        sy = (vp[3] > 0) ? vp[3] / 600.0f : 1.0f;
    }

    static void drawText(void* font, float x, float y, const char* text)
    {
        glRasterPos2f(x, y);
        for (const char* c = text; *c != '\0'; ++c) glutBitmapCharacter(font, *c);
    }

    static float textWidth(void* font, const char* text)       // in WORLD units
    {
        float sx, sy;
        pixelScale(sx, sy);
        return static_cast<float>(glutBitmapLength(font, reinterpret_cast<const unsigned char*>(text))) / sx;
    }

    // ===================== big numbers: rounded stroke digits ================
    // Every digit is a few lines / arcs in a unit box (0.6 wide, 1 high).  Each line
    // is drawn as a thick stroke with round ends, which gives bold, friendly numbers.
    struct Pt { float x, y; };

    struct Path
    {
        Pt  p[64];
        int n;
        Path() : n(0) {}
        void add(float x, float y)
        {
            if (n < 64) { p[n].x = x; p[n].y = y; ++n; }
        }
        // arc of an ellipse, angles in degrees (a1 < a0 goes clockwise)
        void arc(float cx, float cy, float rx, float ry, float a0, float a1)
        {
            const int steps = static_cast<int>(std::fabs(a1 - a0) / 15.0f) + 1;
            for (int i = 0; i <= steps; ++i)
            {
                const float a = (a0 + (a1 - a0) * i / steps) * PI / 180.0f;
                add(cx + rx * std::cos(a), cy + ry * std::sin(a));
            }
        }
    };

    // Draws the path as a thick stroke.  Unit box -> world: x = ox + px*s, y = oy + py*s.
    // 'rotate' turns the glyph 180 degrees (a "9" is a rotated "6").
    static void strokePath(const Path& path, float ox, float oy, float s, float hw, bool rotate)
    {
        float wx[64], wy[64];
        for (int i = 0; i < path.n; ++i)
        {
            const float px = rotate ? 0.6f - path.p[i].x : path.p[i].x;
            const float py = rotate ? 1.0f - path.p[i].y : path.p[i].y;
            wx[i] = ox + px * s;
            wy[i] = oy + py * s;
        }
        for (int i = 0; i + 1 < path.n; ++i)
        {
            const float dx = wx[i + 1] - wx[i], dy = wy[i + 1] - wy[i];
            const float len = std::sqrt(dx * dx + dy * dy);
            if (len < 0.0001f) continue;
            const float nx = -dy / len * hw, ny = dx / len * hw;
            glBegin(GL_QUADS);
            glVertex2f(wx[i] + nx,     wy[i] + ny);
            glVertex2f(wx[i + 1] + nx, wy[i + 1] + ny);
            glVertex2f(wx[i + 1] - nx, wy[i + 1] - ny);
            glVertex2f(wx[i] - nx,     wy[i] - ny);
            glEnd();
        }
        for (int i = 0; i < path.n; ++i) fillCircle(wx[i], wy[i], hw, 8);     // round joints and ends
    }

    // Draws one digit with its bottom-left at (ox, oy), height s.
    static void drawGlyph(int digit, float ox, float oy, float s, float hw)
    {
        Path a, b;
        bool rotate = false;
        switch (digit)
        {
        case 0:
            a.arc(0.3f, 0.70f, 0.30f, 0.30f, 180.0f, 0.0f);
            a.arc(0.3f, 0.30f, 0.30f, 0.30f, 0.0f, -180.0f);
            a.add(a.p[0].x, a.p[0].y);                                  // close the loop
            break;
        case 1:
            a.add(0.08f, 0.78f); a.add(0.30f, 1.0f); a.add(0.30f, 0.0f);
            break;
        case 2:
            a.arc(0.3f, 0.72f, 0.29f, 0.28f, 165.0f, -40.0f);
            a.add(0.02f, 0.0f); a.add(0.6f, 0.0f);
            break;
        case 3:
            a.arc(0.3f, 0.745f, 0.26f, 0.255f, 155.0f, -90.0f);
            a.arc(0.3f, 0.245f, 0.28f, 0.245f, 90.0f, -155.0f);
            break;
        case 4:
            a.add(0.46f, 0.0f); a.add(0.46f, 1.0f); a.add(0.0f, 0.32f); a.add(0.6f, 0.32f);
            break;
        case 5:
            a.add(0.56f, 1.0f); a.add(0.08f, 1.0f); a.add(0.03f, 0.47f);
            a.arc(0.3f, 0.31f, 0.30f, 0.31f, 150.0f, -150.0f);
            break;
        case 6: case 9:
            a.arc(0.62f, 0.34f, 0.62f, 0.66f, 102.0f, 180.0f);
            b.arc(0.3f, 0.31f, 0.30f, 0.31f, 180.0f, -180.0f);
            rotate = (digit == 9);
            break;
        case 7:
            a.add(0.0f, 1.0f); a.add(0.6f, 1.0f); a.add(0.2f, 0.0f);
            break;
        default:   // 8
            a.arc(0.3f, 0.745f, 0.25f, 0.255f, 90.0f, -270.0f);
            b.arc(0.3f, 0.245f, 0.27f, 0.245f, 90.0f, -270.0f);
            break;
        }
        strokePath(a, ox, oy, s, hw, rotate);
        if (b.n > 0) strokePath(b, ox, oy, s, hw, rotate);
    }

    static const float GLYPH_ADVANCE = 0.92f;       // distance between digits, in digit heights
    static const float COLON_ADVANCE = 0.40f;

    // Width of a text made of digits and ':' (all digits have the same width, so the
    // numbers do not jump while counting).
    static float numberWidth(const char* text, float s)
    {
        float w = 0.0f;
        for (const char* c = text; *c != '\0'; ++c) w += (*c == ':' ? COLON_ADVANCE : GLYPH_ADVANCE) * s;
        return w;
    }

    // Draws digits / ':' left-aligned: 'x' is the left edge, 'y' the bottom of the digits.
    static void drawNumber(const char* text, float x, float y, float s, const Color& color)
    {
        const float hw = s * 0.085f;                  // stroke half thickness
        setColor(color);
        float cx = x + hw;
        for (const char* c = text; *c != '\0'; ++c)
        {
            if (*c == ':')
            {
                fillCircle(cx + 0.10f * s, y + hw + 0.30f * s, hw * 1.05f, 10);
                fillCircle(cx + 0.10f * s, y + hw + 0.70f * s, hw * 1.05f, 10);
                cx += COLON_ADVANCE * s;
            }
            else
            {
                drawGlyph(*c - '0', cx, y + hw, s, hw);
                cx += GLYPH_ADVANCE * s;
            }
        }
    }

    // ============================== panels ==================================
    // Panel positions (world units, as before): top band y = 528 .. 590
    static const float HUD_Y = 528.0f;
    static const float HUD_H = 62.0f;

    // Flat dark panel: soft shadow, subtle gradient, thin border.
    static void drawPanel(float x, float y, float w, float h, const Color& edge)
    {
        softShadow(x, y, w, h, RADIUS);
        roundedRectFill(x, y, w, h, RADIUS, PANEL_TOP, PANEL_BOTTOM);
        setColor(edge);
        roundedRectOutline(x, y, w, h, RADIUS, 1.5f);
    }

    // Small caps-like label at the top left of a panel.
    static void drawPanelLabel(float x, float y, const char* text)
    {
        setColor(TEXT_MUTED);
        drawText(GLUT_BITMAP_HELVETICA_12, x, y, text);
    }

    // Starts / ends a block of drawing: blending on for the soft shadows, and the
    // previous OpenGL state is restored afterwards so we never disturb other code.
    static void beginUI()
    {
        glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_LINE_BIT);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
    static void endUI() { glPopAttrib(); }

    static void drawScoreBox(float x, float y, float w, const char* label, int value,
                             float digitHeight, bool withStar, const Color& edge)
    {
        drawPanel(x, y, w, HUD_H, edge);
        float labelX = x + 16.0f;
        if (withStar)
        {
            setColor(GOLD);
            fillStar(x + 22.0f, y + HUD_H - 14.0f, 6.5f, 2.9f);
            labelX = x + 34.0f;
        }
        drawPanelLabel(labelX, y + HUD_H - 19.0f, label);

        if (value > 9999) value = 9999;                  // four digits are shown
        char text[16];
        std::sprintf(text, "%d", value);
        drawNumber(text, x + 16.0f, y + 8.0f, digitHeight, WHITE);
    }

    void drawScorePanel(const GameController& game)
    {
        beginUI();
        drawScoreBox(20.0f, HUD_Y, 190.0f, "SCORE", game.getScore(), 26.0f, false, PANEL_EDGE);
        drawScoreBox(222.0f, HUD_Y, 120.0f, "BEST", game.getBestScore(), 26.0f, true, PANEL_EDGE);
        endUI();
    }

    void drawTimerPanel(const GameController& game)
    {
        beginUI();
        const float w = 190.0f, h = HUD_H, x = 800.0f - 20.0f - w, y = HUD_Y;

        const int msLeft = game.getTimeLeftMs();
        const int total  = GAME_DURATION_SECONDS * 1000;

        // warning amount 0..1: fades in smoothly between 11 s and 9 s left (not before the start)
        float warn = 0.0f;
        if (game.getState() != GAME_READY) warn = clamp01((11000.0f - msLeft) / 2000.0f);
        // gentle pulse of the border in the last 5 seconds (while playing)
        float pulse = 0.0f;
        if (game.isRunning() && msLeft <= 5000)
            pulse = 0.5f + 0.5f * std::cos(2.0f * PI * (msLeft % 1000) / 1000.0f);

        const Color digitColor = mix(WHITE, RED, warn);
        drawPanel(x, y, w, h, mix(PANEL_EDGE, RED, warn * (0.55f + 0.45f * pulse)));
        drawPanelLabel(x + 16.0f, y + h - 19.0f, "TIME");

        // thin progress bar on the label row: how much of the 30 s is left
        const float bx = x + 62.0f, bw = w - 62.0f - 16.0f, by = y + h - 17.0f, bh = 5.0f;
        roundedRectFill(bx, by, bw, bh, 2.5f, PANEL_BOTTOM, darken(PANEL_EDGE, 0.2f));
        const float frac = clamp01(static_cast<float>(msLeft) / static_cast<float>(total));
        if (frac > 0.0f)
        {
            const Color barColor = mix(ORANGE, RED, warn);
            const float fw = (bw * frac < bh) ? bh : bw * frac;
            roundedRectFill(bx, by, fw, bh, 2.5f, lighten(barColor, 0.12f), barColor);
        }

        // countdown "M:SS"
        const int secondsLeft = game.getTimeLeftSeconds();
        char text[16];
        std::sprintf(text, "%d:%02d", secondsLeft / 60, secondsLeft % 60);
        drawNumber(text, x + 16.0f, y + 8.0f, 26.0f, digitColor);
        endUI();
    }

    // ============================== buttons =================================
    static int              hoveredButton = -1;       // -1 = none, else a ButtonId
    static int              pressedButton = -1;
    static MouseToWorldFunc converter = 0;

    static int buttonAt(int x, int y)
    {
        float wx = 0.0f, wy = 0.0f;
        if (!converter || !converter(x, y, wx, wy)) return -1;
        if (GameController::buttonContains(BUTTON_PRIMARY, wx, wy)) return BUTTON_PRIMARY;
        if (GameController::buttonContains(BUTTON_RESTART, wx, wy)) return BUTTON_RESTART;
        return -1;
    }

    void setButtonMouseConverter(MouseToWorldFunc f) { converter = f; }

    void onMouseMotion(int x, int y) { hoveredButton = buttonAt(x, y); }

    void onMousePressVisual(int button, int state, int x, int y)
    {
        if (button != GLUT_LEFT_BUTTON) return;
        hoveredButton = buttonAt(x, y);
        pressedButton = (state == GLUT_DOWN) ? hoveredButton : -1;
    }

    // Simple white icons: play, pause, restart.
    enum ButtonIcon { ICON_PLAY, ICON_PAUSE, ICON_RESTART };

    static void drawIcon(ButtonIcon icon, float cx, float cy, float size)
    {
        const float r = size * 0.5f;
        setColor(WHITE);
        if (icon == ICON_PLAY)
        {
            glBegin(GL_TRIANGLES);
            glVertex2f(cx - r * 0.60f, cy - r);
            glVertex2f(cx - r * 0.60f, cy + r);
            glVertex2f(cx + r * 0.95f, cy);
            glEnd();
        }
        else if (icon == ICON_PAUSE)
        {
            roundedRectFill(cx - r * 0.78f, cy - r, r * 0.62f, size, 1.5f, WHITE, WHITE);
            roundedRectFill(cx + r * 0.16f, cy - r, r * 0.62f, size, 1.5f, WHITE, WHITE);
        }
        else   // restart: a round arrow made of one stroke and a small triangle
        {
            Path ring;
            ring.arc(0.0f, 0.0f, r * 0.80f, r * 0.80f, 35.0f, 300.0f);
            const float hw = 1.25f;
            for (int i = 0; i + 1 < ring.n; ++i)
            {
                const float x0 = cx + ring.p[i].x,     y0 = cy + ring.p[i].y;
                const float x1 = cx + ring.p[i + 1].x, y1 = cy + ring.p[i + 1].y;
                const float dx = x1 - x0, dy = y1 - y0, len = std::sqrt(dx * dx + dy * dy);
                if (len < 0.0001f) continue;
                const float nx = -dy / len * hw, ny = dx / len * hw;
                glBegin(GL_QUADS);
                glVertex2f(x0 + nx, y0 + ny); glVertex2f(x1 + nx, y1 + ny);
                glVertex2f(x1 - nx, y1 - ny); glVertex2f(x0 - nx, y0 - ny);
                glEnd();
                fillCircle(x0, y0, hw, 6);
            }
            fillCircle(cx + ring.p[ring.n - 1].x, cy + ring.p[ring.n - 1].y, hw, 6);
            // arrow head at the start of the arc (35 degrees)
            const float ex = cx + r * 0.80f * std::cos(35.0f * PI / 180.0f);
            const float ey = cy + r * 0.80f * std::sin(35.0f * PI / 180.0f);
            glBegin(GL_TRIANGLES);
            glVertex2f(ex - r * 0.15f, ey + r * 0.70f);
            glVertex2f(ex + r * 0.85f, ey + r * 0.25f);
            glVertex2f(ex + r * 0.05f, ey - r * 0.45f);
            glEnd();
        }
    }

    static void drawOneButton(ButtonId id, const char* label, ButtonIcon icon, const Color& base)
    {
        const ButtonRect rc = GameController::getButtonRect(id);
        const bool pressed = (pressedButton == static_cast<int>(id));
        const bool hover   = (hoveredButton == static_cast<int>(id));

        // flat colors: hover = a little lighter, pressed = a little darker and 1 unit lower
        Color body = base;
        if (hover)   body = lighten(base, 0.12f);
        if (pressed) body = darken(base, 0.12f);

        const float x = rc.x, y = rc.y - (pressed ? 1.0f : 0.0f), w = rc.width, h = rc.height;

        if (!pressed) softShadow(x, y, w, h, RADIUS);
        roundedRectFill(x, y, w, h, RADIUS, lighten(body, 0.07f), body);     // very subtle transition

        // icon + label, centered together (pixel sizes are converted to world units)
        float sx, sy;
        pixelScale(sx, sy);
        void* font = GLUT_BITMAP_HELVETICA_18;
        const float labelW = textWidth(font, label);
        const float iconSize = 11.0f, iconGap = 8.0f;
        const bool showIcon = (labelW + iconSize + iconGap + 14.0f) <= w;    // only if it fits
        const float groupW = labelW + (showIcon ? iconSize + iconGap : 0.0f);
        const float left = x + (w - groupW) * 0.5f;
        const float centerY = y + h * 0.5f;

        if (showIcon) drawIcon(icon, left + iconSize * 0.5f, centerY, iconSize);
        setColor(WHITE);
        drawText(font, left + (showIcon ? iconSize + iconGap : 0.0f), centerY - 6.0f / sy, label);
    }

    void drawButtons(const GameController& game)
    {
        beginUI();
        // main button: green to start / resume / play again, orange while playing (= pause)
        if (game.getState() == GAME_RUNNING)
            drawOneButton(BUTTON_PRIMARY, game.getPrimaryButtonLabel(), ICON_PAUSE, ORANGE);
        else
            drawOneButton(BUTTON_PRIMARY, game.getPrimaryButtonLabel(), ICON_PLAY, GREEN);

        drawOneButton(BUTTON_RESTART, game.getRestartButtonLabel(), ICON_RESTART, RED);
        endUI();
    }

    void drawGameUI(const GameController& game)
    {
        drawScorePanel(game);
        drawTimerPanel(game);
        drawButtons(game);
    }
}
