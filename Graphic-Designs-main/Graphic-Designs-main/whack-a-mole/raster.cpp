
#include "raster.h"
#include "graphics.h"

#ifdef APPLE
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include <cmath>

namespace WhackRaster
{

namespace
{
    // The board geometry, the same numbers graphics.cpp uses for the frame.
    const float BOARD_X = 40.0f,  BOARD_Y = 30.0f;
    const float BOARD_W = 720.0f, BOARD_H = 440.0f;
    const float BOARD_R = 30.0f;          // rounded corner radius of the frame

    const float PI_F = 3.14159265358979f;

    inline float roundf_(float v) { return std::floor(v + 0.5f); }

    // True when 'deg' lies inside the arc that starts at startDeg and ends at
    // endDeg, both measured counter-clockwise.
    bool insideArc(float deg, float startDeg, float endDeg)
    {
        if (startDeg <= endDeg) return deg >= startDeg && deg <= endDeg;
        return deg >= startDeg || deg <= endDeg;          // the arc wraps past 0
    }

    // Angle of a point around (cx, cy), in degrees, 0..360, 0 = to the right.
    float angleOf(float cx, float cy, float x, float y)
    {
        float a = std::atan2(y - cy, x - cx) * 180.0f / PI_F;
        if (a < 0.0f) a += 360.0f;
        return a;
    }
}

// ---------------------------------------------------------------------------
// Bresenham's incremental line algorithm.
// The error term decides, at every step, whether to move diagonally or
// straight, so the whole line is produced with integer additions only.
// ---------------------------------------------------------------------------
void drawLineBresenham(float x0, float y0, float x1, float y1)
{
    int x = static_cast<int>(roundf_(x0));
    int y = static_cast<int>(roundf_(y0));
    const int xEnd = static_cast<int>(roundf_(x1));
    const int yEnd = static_cast<int>(roundf_(y1));

    const int dx =  std::abs(xEnd - x);
    const int dy = -std::abs(yEnd - y);
    const int sx = (x < xEnd) ? 1 : -1;
    const int sy = (y < yEnd) ? 1 : -1;

    int err = dx + dy;

    glBegin(GL_POINTS);
    for (;;)
    {
        glVertex2f(static_cast<float>(x), static_cast<float>(y));
        if (x == xEnd && y == yEnd) break;

        const int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x += sx; }
        if (e2 <= dx) { err += dx; y += sy; }
    }
    glEnd();
}

// ---------------------------------------------------------------------------
// DDA: step along the longer axis one pixel at a time and round the other
// coordinate. Simple, and the natural comparison with Bresenham.
// ---------------------------------------------------------------------------
void drawLineDDA(float x0, float y0, float x1, float y1)
{
    const float dx = x1 - x0;
    const float dy = y1 - y0;

    const float adx = std::fabs(dx);
    const float ady = std::fabs(dy);
    const int steps = static_cast<int>(adx > ady ? adx : ady);

    glBegin(GL_POINTS);
    if (steps == 0)
    {
        glVertex2f(roundf_(x0), roundf_(y0));
    }
    else
    {
        const float xi = dx / static_cast<float>(steps);
        const float yi = dy / static_cast<float>(steps);
        float x = x0, y = y0;
        for (int i = 0; i <= steps; ++i)
        {
            glVertex2f(roundf_(x), roundf_(y));
            x += xi;
            y += yi;
        }
    }
    glEnd();
}

// ---------------------------------------------------------------------------
// Midpoint circle algorithm.
// One octant is computed with the midpoint decision parameter, and every
// computed point is mirrored into the other seven octants.
// ---------------------------------------------------------------------------
void drawCircleMidpoint(float cx, float cy, float radius)
{
    drawArcMidpoint(cx, cy, radius, 0.0f, 360.0f);
}

void drawArcMidpoint(float cx, float cy, float radius, float startDeg, float endDeg)
{
    int x = static_cast<int>(roundf_(radius));
    int y = 0;
    int err = 1 - x;                 // initial decision parameter for the midpoint test

    glBegin(GL_POINTS);
    while (x >= y)
    {
        // the eight symmetric points of the current step
        const float px[8] = { cx + x, cx + y, cx - y, cx - x, cx - x, cx - y, cx + y, cx + x };
        const float py[8] = { cy + y, cy + x, cy + x, cy + y, cy - y, cy - x, cy - x, cy - y };

        for (int i = 0; i < 8; ++i)
        {
            const float a = angleOf(cx, cy, px[i], py[i]);
            if (insideArc(a, startDeg, endDeg))
                glVertex2f(px[i], py[i]);
        }

        ++y;
        if (err < 0)
        {
            err += 2 * y + 1;
        }
        else
        {
            --x;
            err += 2 * (y - x) + 1;
        }
    }
    glEnd();
}

// ---------------------------------------------------------------------------
// The stitched wooden border of the game board.
//   outer stitch : Bresenham lines + midpoint circle arcs   (dark thread)
//   inner stitch : DDA lines       + midpoint circle arcs   (light thread)
// The four corners are real quarter circles, so the stitches follow the
// rounded frame instead of cutting across it.
// ---------------------------------------------------------------------------
void drawFrameBorder(float dayFactor)
{
    // keep the day/night value inside 0..1 whatever the caller passes
    const float d = (dayFactor < 0.0f) ? 0.0f : (dayFactor > 1.0f ? 1.0f : dayFactor);
    const float tint = 1.0f - d;      // 0 = full day, 1 = full night

    // ---- outer stitch: Bresenham ----
    {
        const float inset = 5.0f;
        const float x0 = BOARD_X + inset,           y0 = BOARD_Y + inset;
        const float x1 = BOARD_X + BOARD_W - inset, y1 = BOARD_Y + BOARD_H - inset;
        const float r  = BOARD_R - inset;

        WhackGfx::applyColor(WhackGfx::mixColor(WhackGfx::Palette::FRAME_DARK,
                                                WhackGfx::Palette::NIGHT_TINT, 0.65f * tint));
        glPointSize(2.5f);

        drawLineBresenham(x0 + r, y0, x1 - r, y0);          // bottom
        drawLineBresenham(x0 + r, y1, x1 - r, y1);          // top
        drawLineBresenham(x0, y0 + r, x0, y1 - r);          // left
        drawLineBresenham(x1, y0 + r, x1, y1 - r);          // right

        drawArcMidpoint(x0 + r, y0 + r, r, 180.0f, 270.0f); // bottom-left
        drawArcMidpoint(x1 - r, y0 + r, r, 270.0f, 360.0f); // bottom-right
        drawArcMidpoint(x1 - r, y1 - r, r,   0.0f,  90.0f); // top-right
        drawArcMidpoint(x0 + r, y1 - r, r,  90.0f, 180.0f); // top-left
    }

    // ---- inner stitch: DDA ----
    {
        const float inset = 9.0f;
        const float x0 = BOARD_X + inset,           y0 = BOARD_Y + inset;
        const float x1 = BOARD_X + BOARD_W - inset, y1 = BOARD_Y + BOARD_H - inset;
        const float r  = BOARD_R - inset;

        WhackGfx::applyColor(WhackGfx::mixColor(WhackGfx::Palette::RIM_LIGHT,
                                                WhackGfx::Palette::NIGHT_TINT, 0.60f * tint));
        glPointSize(2.0f);

        drawLineDDA(x0 + r, y0, x1 - r, y0);
        drawLineDDA(x0 + r, y1, x1 - r, y1);
        drawLineDDA(x0, y0 + r, x0, y1 - r);
        drawLineDDA(x1, y0 + r, x1, y1 - r);

        drawArcMidpoint(x0 + r, y0 + r, r, 180.0f, 270.0f);
        drawArcMidpoint(x1 - r, y0 + r, r, 270.0f, 360.0f);
        drawArcMidpoint(x1 - r, y1 - r, r,   0.0f,  90.0f);
        drawArcMidpoint(x0 + r, y1 - r, r,  90.0f, 180.0f);
    }
}

} // namespace WhackRaster

