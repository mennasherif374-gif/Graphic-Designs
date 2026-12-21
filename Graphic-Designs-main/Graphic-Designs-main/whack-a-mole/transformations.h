
#ifndef WHACK_TRANSFORMS_H
#define WHACK_TRANSFORMS_H

#include <cmath>
#include "graphics.h"   // for WhackGfx::Point2

namespace WhackTf
{

// A 2D homogeneous matrix stored row by row.
//   | m[0][0] m[0][1] m[0][2] |   | x |
//   | m[1][0] m[1][1] m[1][2] | * | y |
//   | m[2][0] m[2][1] m[2][2] |   | 1 |
struct Mat3
{
    float m[3][3];
};

// The identity matrix: leaves every point where it is.
inline Mat3 identity()
{
    Mat3 r;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            r.m[i][j] = (i == j) ? 1.0f : 0.0f;
    return r;
}

// Matrix product a * b. Applying (a*b) to a point is the same as applying b
// first and then a, which is how the OpenGL stack behaves too.
inline Mat3 multiply(const Mat3& a, const Mat3& b)
{
    Mat3 r;
    for (int i = 0; i < 3; ++i)
    {
        for (int j = 0; j < 3; ++j)
        {
            r.m[i][j] = 0.0f;
            for (int k = 0; k < 3; ++k)
                r.m[i][j] += a.m[i][k] * b.m[k][j];
        }
    }
    return r;
}

// Translation by (tx, ty).
inline Mat3 translation(float tx, float ty)
{
    Mat3 r = identity();
    r.m[0][2] = tx;
    r.m[1][2] = ty;
    return r;
}

// Rotation by degrees, counter-clockwise (the same direction as glRotatef).
inline Mat3 rotation(float degrees)
{
    const float rad = degrees * 3.14159265f / 180.0f;
    const float c = std::cos(rad);
    const float s = std::sin(rad);
    Mat3 r = identity();
    r.m[0][0] =  c;  r.m[0][1] = -s;
    r.m[1][0] =  s;  r.m[1][1] =  c;
    return r;
}

// Scaling around the origin.
inline Mat3 scaling(float sx, float sy)
{
    Mat3 r = identity();
    r.m[0][0] = sx;
    r.m[1][1] = sy;
    return r;
}

// The one line that does the actual work: multiply the matrix by the point
// (x, y, 1) and drop the homogeneous third coordinate again.
inline void apply(const Mat3& mat, float x, float y, float& outX, float& outY)
{
    outX = mat.m[0][0] * x + mat.m[0][1] * y + mat.m[0][2] * 1.0f;
    outY = mat.m[1][0] * x + mat.m[1][1] * y + mat.m[1][2] * 1.0f;
}

// Apply the same matrix to a whole list of points.
inline void applyToPoints(const Mat3& mat, const WhackGfx::Point2* in,
                          WhackGfx::Point2* out, int count)
{
    for (int i = 0; i < count; ++i)
        apply(mat, in[i].x, in[i].y, out[i].x, out[i].y);
}

// Rotation about an arbitrary centre: move the centre to the origin, rotate,
// move it back. Written as three matrices multiplied together, so the code
// shows exactly the order that is being applied.
inline Mat3 rotationAbout(float cx, float cy, float degrees)
{
    return multiply(multiply(translation(cx, cy), rotation(degrees)),
                    translation(-cx, -cy));
}

// ============================================================================
// Drawing helpers (implemented in transformations.cpp, they use OpenGL).
// ============================================================================

// The visible part of R3: a small triangle with a spoke that spins above the
// mole that is currently up. It uses the manual matrix, not glRotatef.
void drawSpinningMarker(float cx, float cy, float degrees, float size,
                        float r, float g, float b);

} // namespace WhackTf

#endif // WHACK_TRANSFORMS_H

