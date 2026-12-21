
#ifndef WHACK_RASTER_H
#define WHACK_RASTER_H

namespace WhackRaster
{

// Bresenham's incremental line algorithm. Draws the pixels between the two
// points (both ends included) with GL_POINTS.
void drawLineBresenham(float x0, float y0, float x1, float y1);

// DDA (Digital Differential Analyser) line algorithm: the same job as
// Bresenham, done by stepping along the longer axis and rounding every step.
void drawLineDDA(float x0, float y0, float x1, float y1);

// Midpoint circle algorithm. Draws the full circle of the given radius by
// computing one octant and mirroring it into the other seven.
void drawCircleMidpoint(float cx, float cy, float radius);

// The same midpoint circle, but only the part between startDeg and endDeg
// (degrees, counter-clockwise, 0 = to the right, 90 = up). Used for the four
// rounded corners of the board.
void drawArcMidpoint(float cx, float cy, float radius, float startDeg, float endDeg);

// Draws the two stitched borders of the wooden frame around the game board,
// using the algorithms above. dayFactor is the day/night value used by the
// rest of the scene, so the border gets darker at night like everything else.
void drawFrameBorder(float dayFactor = 1.0f);

} // namespace WhackRaster

#endif // WHACK_RASTER_H

