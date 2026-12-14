/*
 * graphics.h
 * ---------------------------------------------------------------------------
 * Whack-a-Mole  |  Person 1 : Game Graphics & Visual Design
 *
 * This header is the ONLY thing the other team members need to include.
 * It contains NO OpenGL code, so it can be included anywhere.
 *
 * Everything lives inside the namespace  WhackGfx  to avoid name clashes with
 * the files of the other team members.
 *
 * ------------------------- AGREED COORDINATE SYSTEM -------------------------
 *  - The game "world" is 800 x 600 units.
 *  - Origin (0,0) = bottom-left corner,  X grows to the right, Y grows UP.
 *  - Call setupProjection(w, h) from the reshape callback.  It keeps the 4:3
 *    shape (black bars appear if the window has another aspect ratio), so the
 *    drawing is never distorted, whatever the window size.
 *  - Mouse (GLUT) has origin at TOP-left.  Use windowToWorld() to convert.
 *  - Top part of the world (y > 480) is free for the HUD (score / timer text).
 *
 * ------------------------------- HOLE LAYOUT --------------------------------
 *      col 0    col 1    col 2
 *  row 0  [0]      [1]      [2]     (top row,    y = 300)
 *  row 1  [3]      [4]      [5]     (bottom row, y = 130)
 *  index = row * 3 + col       x = 190, 400, 610
 * ---------------------------------------------------------------------------
 */
#ifndef WHACK_GRAPHICS_H
#define WHACK_GRAPHICS_H

namespace WhackGfx
{

// ============================ World & layout constants ======================
const float WORLD_WIDTH  = 800.0f;   // suggested window width  (pixels)
const float WORLD_HEIGHT = 600.0f;   // suggested window height (pixels)

const int   HOLE_COLUMNS = 3;
const int   HOLE_ROWS    = 2;
const int   HOLE_COUNT   = 6;

const float HOLE_FIRST_X   = 190.0f; // x of column 0
const float HOLE_STEP_X    = 210.0f; // distance between columns
const float HOLE_TOP_ROW_Y = 300.0f; // y of row 0 (top row)
const float HOLE_STEP_Y    = 170.0f; // distance between rows

const float HOLE_RADIUS_X  = 68.0f;  // half width  of a hole (ellipse)
const float HOLE_RADIUS_Y  = 26.0f;  // half height of a hole (ellipse)

const float MOLE_HEIGHT     = 115.0f; // height of the mole above the hole centre
const float MOLE_HALF_WIDTH = 50.0f;  // half width of the mole (for hit tests)

// ================================= Data types ===============================
struct Point2 { float x; float y; };

struct Color  { float r; float g; float b; float a; };   // all values 0..1

// How the mole looks.
enum MoleMood
{
    MOLE_NORMAL = 0,   // happy face
    MOLE_HIT    = 1    // just whacked: X eyes, open mouth, stars
};

// State of one hole, filled by Person 2 and passed to drawHoles().
struct MoleView
{
    float    raise;    // 0 = hidden inside the hole ... 1 = fully out
    MoleMood mood;
    MoleView() : raise(0.0f), mood(MOLE_NORMAL) {}
};

// ============================== Colour system ===============================
// Helpers (see graphics.cpp)
Color makeColor(float r, float g, float b, float a = 1.0f);
Color mixColor(const Color& a, const Color& b, float t);   // t=0 -> a, t=1 -> b
Color shadeColor(const Color& c, float factor);            // <1 darker, >1 lighter
Color withAlpha(const Color& c, float alpha);
void  applyColor(const Color& c);                          // glColor4f wrapper

// The whole palette of the game. Change a value here and it changes everywhere.
namespace Palette
{
    // --- sky / day-night ---
    const Color SKY_TOP           = { 0.28f, 0.60f, 0.95f, 1.0f };
    const Color SKY_HORIZON       = { 0.74f, 0.91f, 1.00f, 1.0f };
    const Color NIGHT_SKY_TOP     = { 0.02f, 0.04f, 0.16f, 1.0f };
    const Color NIGHT_SKY_HORIZON = { 0.14f, 0.17f, 0.38f, 1.0f };
    const Color NIGHT_TINT        = { 0.02f, 0.03f, 0.20f, 1.0f };
    const Color SUN_CORE          = { 1.00f, 0.93f, 0.45f, 1.0f };
    const Color SUN_GLOW          = { 1.00f, 0.82f, 0.25f, 1.0f };
    const Color MOON              = { 0.95f, 0.95f, 0.86f, 1.0f };
    const Color CLOUD             = { 1.00f, 1.00f, 1.00f, 1.0f };
    const Color WHITE             = { 1.00f, 1.00f, 1.00f, 1.0f };

    // --- scenery ---
    const Color HILL_FAR          = { 0.50f, 0.74f, 0.58f, 1.0f };
    const Color HILL_NEAR         = { 0.38f, 0.66f, 0.38f, 1.0f };
    const Color MEADOW_TOP        = { 0.52f, 0.80f, 0.36f, 1.0f };
    const Color MEADOW_BOTTOM     = { 0.30f, 0.60f, 0.24f, 1.0f };
    const Color GRASS_BLADE       = { 0.25f, 0.58f, 0.22f, 1.0f };
    const Color FLOWER_PINK       = { 0.97f, 0.50f, 0.68f, 1.0f };
    const Color FLOWER_YELLOW     = { 1.00f, 0.86f, 0.25f, 1.0f };
    const Color FLOWER_WHITE      = { 0.98f, 0.97f, 0.95f, 1.0f };
    const Color FLOWER_CENTER     = { 0.95f, 0.62f, 0.12f, 1.0f };
    const Color STONE             = { 0.58f, 0.58f, 0.56f, 1.0f };
    const Color STONE_LIGHT       = { 0.80f, 0.80f, 0.78f, 1.0f };
    const Color SHADOW            = { 0.00f, 0.00f, 0.00f, 0.25f };

    // --- game board ---
    const Color FRAME_LIGHT       = { 0.70f, 0.45f, 0.24f, 1.0f };
    const Color FRAME_DARK        = { 0.42f, 0.25f, 0.12f, 1.0f };
    const Color LAWN_LIGHT        = { 0.46f, 0.84f, 0.34f, 1.0f };
    const Color LAWN_DARK         = { 0.27f, 0.62f, 0.21f, 1.0f };
    const Color LAWN_EDGE         = { 0.16f, 0.42f, 0.14f, 1.0f };
    const Color LAWN_STRIPE       = { 1.00f, 1.00f, 1.00f, 0.07f };

    // --- holes ---
    const Color HOLE_HALO         = { 0.62f, 0.92f, 0.45f, 0.35f };
    const Color RIM_LIGHT         = { 0.76f, 0.58f, 0.38f, 1.0f };
    const Color RIM_DARK          = { 0.45f, 0.30f, 0.17f, 1.0f };
    const Color HOLE_WALL         = { 0.30f, 0.18f, 0.10f, 1.0f };
    const Color HOLE_DEEP         = { 0.06f, 0.03f, 0.02f, 1.0f };

    // --- mole ---
    const Color FUR_DARK          = { 0.25f, 0.18f, 0.14f, 1.0f };
    const Color FUR_MID           = { 0.40f, 0.30f, 0.24f, 1.0f };
    const Color FUR_LIGHT         = { 0.74f, 0.60f, 0.48f, 1.0f };
    const Color MOLE_NOSE         = { 0.96f, 0.50f, 0.58f, 1.0f };
    const Color MOLE_NOSE_SHINE   = { 1.00f, 0.82f, 0.86f, 1.0f };
    const Color MOLE_EAR_INNER    = { 0.92f, 0.58f, 0.58f, 1.0f };
    const Color MOLE_CHEEK        = { 1.00f, 0.45f, 0.48f, 0.55f };
    const Color MOLE_EYE          = { 0.05f, 0.04f, 0.04f, 1.0f };
    const Color MOLE_MOUTH        = { 0.28f, 0.05f, 0.08f, 1.0f };
    const Color CLAW              = { 0.96f, 0.91f, 0.78f, 1.0f };
    const Color TEETH             = { 1.00f, 0.99f, 0.93f, 1.0f };
    const Color STAR_YELLOW       = { 1.00f, 0.90f, 0.20f, 1.0f };
    const Color HIT_BUMP          = { 0.88f, 0.36f, 0.30f, 0.75f };

    // --- added in the visual enhancement pass (new names only, nothing renamed) ---
    const Color SUNSET_TOP        = { 0.55f, 0.35f, 0.62f, 1.0f };   // sky at sunset (top)
    const Color SUNSET_HORIZON    = { 1.00f, 0.55f, 0.35f, 1.0f };   // sky at sunset (horizon)
    const Color SUNSET_SUN        = { 1.00f, 0.55f, 0.20f, 1.0f };   // orange sun / horizon glow
    const Color CLOUD_SHADE       = { 0.80f, 0.86f, 0.95f, 1.0f };   // bluish cloud underside
    const Color BUSH_LIGHT        = { 0.36f, 0.68f, 0.34f, 1.0f };
    const Color BUSH_DARK         = { 0.20f, 0.46f, 0.22f, 1.0f };
    const Color FIREFLY           = { 1.00f, 0.95f, 0.45f, 1.0f };
    const Color BUTTERFLY_ORANGE  = { 1.00f, 0.60f, 0.20f, 1.0f };
    const Color BUTTERFLY_BLUE    = { 0.45f, 0.65f, 1.00f, 1.0f };
}

// ============================ Window / coordinates ==========================
// Call from the GLUT reshape callback (glutReshapeFunc).
// Sets viewport + orthographic projection 0..800 x 0..600 (keeps 4:3).
void setupProjection(int windowWidth, int windowHeight);

// Converts GLUT mouse coordinates (origin top-left, pixels) to world
// coordinates (origin bottom-left).  Returns false if the click is outside the
// game area (inside the black bars).
bool windowToWorld(int mouseX, int mouseY, int windowWidth, int windowHeight,
                   float& worldX, float& worldY);

// Centre of hole 0..5 (see the layout at the top).  Invalid index -> (0,0).
Point2 getHoleCenter(int holeIndex);

// True if the world point (x, y) touches the visible mole of that hole.
bool isPointOnMole(int holeIndex, float moleRaise, float worldX, float worldY);

// =================================== Drawing ================================
// dayFactor : 1 = bright day, 0 = night, around 0.5 = orange sunset sky.

void drawBackground(float dayFactor = 1.0f);   // sky, sun/moon, hills, meadow
void drawGameBoard();                          // wooden frame + green lawn

// One hole: dark hole + mole (clipped so it comes OUT of the hole) + front lip.
// raise 0 = hidden, 1 = fully out.  If raise <= 0 only the empty hole is drawn.
void drawHole(int holeIndex, float raise = 0.0f, MoleMood mood = MOLE_NORMAL);

// All six holes.  'moles' = array of HOLE_COUNT elements, or 0 for empty holes.
void drawHoles(const MoleView* moles = 0);

// A mole drawn freely at (x, y) = the point where its body meets the hole
// centre line.  Not clipped (use drawHole() to make it come out of a hole).
void drawMole(float x, float y, float scale = 1.0f, MoleMood mood = MOLE_NORMAL);

// Darkens the whole scene at night (alpha blending).  Called by
// drawGameGraphics(); call it yourself only if you draw the layers separately.
void drawDayNightTint(float dayFactor);

// Everything in the right order: background, board, holes+moles, night tint.
// Call this once per frame, after glClear and before your HUD text.
void drawGameGraphics(const MoleView* moles = 0, float dayFactor = 1.0f);

} // namespace WhackGfx

#endif // WHACK_GRAPHICS_H
