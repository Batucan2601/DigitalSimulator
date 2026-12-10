#ifndef CONTROLS_H
#define CONTROLS_H
#include <core/ClassLogger.h>
#include <core/LogicElements/LogicElements.h>
#include <core/common_types.h>
#include "raylib.h"
#include <cmath>

class CircuitController;
namespace Controls
{
    void Controls_set_camera(unsigned int screen_width, unsigned int screen_height);
    void Controls_update(std::shared_ptr<CircuitController> circuit);

    Camera2D Controls_get_camera();

    // mouse
    void Controls_Mouse_click();
    void Controls_Handle_Continous(SP_Circuit circuit);

    void HandleMouseDrag(SP_Circuit circuit, const Vector2& mousePosition);
    void HandleMouseRelease(SP_Circuit circuit);
    // keyboard
    void Control_Keyboard_Event();
    Vector2 Generate_straight_lines(const Vector2& start, const Vector2& end);
    // TODO this does not belong here

}  // namespace Controls

#endif