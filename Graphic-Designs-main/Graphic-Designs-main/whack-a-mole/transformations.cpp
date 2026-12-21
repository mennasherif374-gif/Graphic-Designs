
#include "transformations.h"

#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include <cmath>

namespace WhackTf
{

// A small arrow: a triangle plus a tail. Drawn around (0,0), so the caller
// only has to rotate and translate it into place.
static void markerShape(WhackGfx::Point2* out)
{
    // triangle head
    out[0].x =  0.0f;  out[0].y =  1.00f;
    out[1].x = -0.45f; out[1].y =  0.25f;
    out[2].x =  0.45f; out[2].y =  0.25f;
}

void drawSpinningMarker(float cx, float cy, float degrees, float size,
                        float r, float g, float b)
{
    WhackGfx::Point2 local[3];
    WhackGfx::Point2 world[3];
    markerShape(local);

    // scale -> rotate -> move to (cx, cy), all with the manual matrix
    const Mat3 model = multiply(multiply(translation(cx, cy), rotation(degrees)),
                                scaling(size, size));

    applyToPoints(model, local, world, 3);

    glColor3f(r, g, b);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 3; ++i) glVertex2f(world[i].x, world[i].y);
    glEnd();

    // a short tail from the centre, to make the spin obvious
    float tx, ty;
    apply(model, 0.0f, -0.15f, tx, ty);
    float hx, hy;
    apply(model, 0.0f, -0.75f, hx, hy);
    glBegin(GL_LINES);
    glVertex2f(tx, ty);
    glVertex2f(hx, hy);
    glEnd();
}

} // namespace WhackTf

