#include <core/Util/RaylibExtensions.h>

namespace RaylibExt
{
    namespace
    {
        void DrawDot(float x, float y, float size, Color color)
        {
            DrawRectangleV({x - size / 2.0f, y - size / 2.0f}, {size, size}, color);
        }
    }  // namespace

    void DrawGrid2D(int slices, float spacing, float pointSize, Color color)
    {
        int halfSlices = slices / 2;
        for (int x = -halfSlices; x <= halfSlices; x++)
        {
            for (int y = -halfSlices; y <= halfSlices; y++)
            {
                DrawDot(static_cast<float>(x) * spacing, static_cast<float>(y) * spacing, pointSize,
                        color);
            }
        }
    }

    void DrawPointAcross(Vector2 start, Vector2 end, float pointSize, int spacing, Color color)
    {
        if (spacing <= 0)
            return;
        float min_x = start.x > end.x ? end.x : start.x;
        float max_x = start.x > end.x ? start.x : end.x;
        float min_y = start.y > end.y ? end.y : start.y;
        float max_y = start.y > end.y ? start.y : end.y;
        for (int i = static_cast<int>(min_x); static_cast<float>(i) <= max_x; i += spacing)
        {
            DrawDot(static_cast<float>(i), start.y, pointSize, color);
        }
        for (int i = static_cast<int>(min_y); static_cast<float>(i) <= max_y; i += spacing)
        {
            DrawDot(start.x, static_cast<float>(i), pointSize, color);
        }
    }

    bool CheckCollisionPointRecWithMargin(Vector2 point, Rectangle rec, float margin)
    {
        Rectangle expanded = {rec.x - margin, rec.y - margin, rec.width + 2 * margin,
                              rec.height + 2 * margin};
        return (point.x >= expanded.x) && (point.x <= (expanded.x + expanded.width)) &&
               (point.y >= expanded.y) && (point.y <= (expanded.y + expanded.height));
    }
}  // namespace RaylibExt
