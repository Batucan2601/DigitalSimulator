#ifndef RAYLIB_EXTENSIONS_H
#define RAYLIB_EXTENSIONS_H

#include <raylib.h>

// Helpers that used to live as local patches inside the vendored raylib copy.
// Keeping them here lets us use an unmodified upstream raylib.
namespace RaylibExt
{
    // Draw a 2D dot grid centered at (0, 0).
    void DrawGrid2D(int slices, float spacing, float pointSize, Color color);

    // Draw dots every `spacing` units along the horizontal and vertical span between start and end.
    void DrawPointAcross(Vector2 start, Vector2 end, float pointSize, int spacing, Color color);

    // Point/rectangle collision with a tolerance margin around the rectangle, so small targets are
    // easier to hit with the mouse.
    constexpr float DEFAULT_COLLISION_MARGIN = 4.0f;
    bool CheckCollisionPointRecWithMargin(Vector2 point, Rectangle rec,
                                          float margin = DEFAULT_COLLISION_MARGIN);
}  // namespace RaylibExt

#endif
