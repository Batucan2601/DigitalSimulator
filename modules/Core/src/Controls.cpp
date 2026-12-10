#include <core/Controls.h>
#include <core/Util/RaylibExtensions.h>

#include <core/Component.h>
#include <core/GUI/BaseWindow.h>
#include <core/GUI/GUIEditor.h>
#include <core/GUI/Tools.h>
#include <core/LogicElements/LogicElementBase.h>
#include <core/LogicElements/LogicElements.h>
#include <core/LogicElements/logicElementFactory.h>
#include "raylib.h"
#include <core/Application.h>
#include <core/CircuitController.h>
#include <iostream>
#include <memory>
#include <queue>
#include <core/Util/Utils.h>

namespace Controls
{

    static Camera2D camera = {};
    // since we draw raylib inside a texture and pass it to imgui we need a transform.
    static void ConvertMouseCoord(Vector2& mouse_pos)
    {
        auto* base_window = Application::getGUIWindow("Editor");

        if (!base_window)
        {
            std::cerr << "Error: Editor window not found!" << std::endl;
            return;
        }

        auto* editor_window = dynamic_cast<GUI::Editor*>(base_window);

        if (!editor_window)
        {
            std::cerr << "Error: dynamic_cast failed! Object is not of type Editor." << std::endl;
            return;
        }
        
        // Correct way to access ImageMin
        Vector2 virtualMouse;
        virtualMouse.x = (mouse_pos.x - editor_window->m_editor_render.window.ImageMin.x);
        virtualMouse.y = (mouse_pos.y - editor_window->m_editor_render.window.ImageMin.y);

        mouse_pos = GetScreenToWorld2D(virtualMouse, camera);
    }
    static SP_Circuit selected_circuit;
    static Vector2 mouse_pos;

    // Every queued event carries the modifier state of the frame it was created in.
    static InputEvent MakeEvent(InputType type)
    {
        InputEvent event;
        event.type = type;
        event.shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
        event.ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
#ifdef __APPLE__
        // Cmd acts as Ctrl on macOS (Cmd+Z / Cmd+Y).
        event.ctrl = event.ctrl || IsKeyDown(KEY_LEFT_SUPER) || IsKeyDown(KEY_RIGHT_SUPER);
#endif
        event.alt = IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT);
        return event;
    }

    void Controls_set_camera(unsigned int screen_width, unsigned int screen_height)
    {
        camera.target = {0.0f, 0.0f};  // Camera looks at the origin initially
        camera.offset = {screen_width / 2.0f,
                         screen_height / 2.0f};  // Offset to center the camera in the window
        camera.rotation = 0.0f;                  // No rotation
        camera.zoom = 1.0f;                      // Default zoom
    }

    void Controls_update(std::shared_ptr<CircuitController> circuitController)
    {
        // Drag camera with the left mouse button
        if (IsMouseButtonDown(MOUSE_RIGHT_BUTTON))
        {
            // Get the mouse movement since the last frame
            Vector2 mouseDelta = GetMouseDelta();
            // Adjust the camera target (dividing by camera.zoom for consistent movement at
            // different zoom levels)
            camera.target.x -= mouseDelta.x / camera.zoom;
            camera.target.y -= mouseDelta.y / camera.zoom;
        }

        // Zoom in/out using the mouse wheel
        float wheel = GetMouseWheelMove();
        if (wheel != 0)
        {
            camera.zoom += wheel * 0.1f;  // Adjust the zoom sensitivity as needed
            if (camera.zoom < 0.1f)
                camera.zoom = 0.1f;  // Prevent zoom from becoming too small (or negative)
        }

        mouse_pos = GetMousePosition();
        ConvertMouseCoord(mouse_pos);
        AppSettings::appSettings.mousePos = mouse_pos;

        // get data
        selected_circuit = circuitController->getCircuit();

        Controls_Mouse_click();  // also emits the per-frame Move event
        Control_Keyboard_Event();
        Controls_Handle_Continous(selected_circuit);
        InputResolver::resolve();
    }

    Camera2D Controls_get_camera()
    {
        return camera;
    }

    void Controls_Handle_Continous(SP_Circuit circuit)
    {

        // hovering coloring
        CircuitElements::Connection temp;
        bool is_near_wire = Utils::CheckNearWire(circuit, mouse_pos, temp);
        if (is_near_wire)
        {
            Rectangle rec = {mouse_pos.x, mouse_pos.y, 0, 0};
            Vector2 pos = Utils::SnapToNearestGrid(rec);
            circuit->selected_wires.wire_hovering = pos;
        }
       
        
    }

    void Control_Keyboard_Event()
    {
        int key = GetKeyPressed();  // Returns 0 if no key was pressed this frame
        if( key == 0 )
        {
            return; 
        }
        InputEvent event = MakeEvent(InputType::Keyboard);
        event.keyState = KeyboardEvent::KeyPress;
        event.keyCode = key;
        InputResolver::PushEvent(event);
        return; 
    }

    void HandleMouseLeftClick(SP_Circuit circuit, const Vector2& mousePosition)
    {
        (void)circuit;
        InputEvent event = MakeEvent(InputType::Mouse);
        event.mouseState = MouseEventState::LeftClick;
        event.pos = {mousePosition.x, mousePosition.y};
        InputResolver::PushEvent(event);
    }
    void HandleMouseRightClick(SP_Circuit& circuit, const Vector2& mousePosition)
    {
        (void)circuit; 
        InputEvent event = MakeEvent(InputType::Mouse);
        event.mouseState = MouseEventState::RightClick;
        event.pos = {mousePosition.x, mousePosition.y};
        InputResolver::PushEvent(event);
    }
    void HandleMouseDrag(SP_Circuit circuit, const Vector2& mousePosition)
    {
        (void)circuit;
        InputEvent event = MakeEvent(InputType::Mouse);
        event.mouseState = MouseEventState::Down;
        event.pos = {mousePosition.x, mousePosition.y};
        InputResolver::PushEvent(event);
    }

    void HandleMouseRelease(SP_Circuit circuit)
    {
        (void)circuit;

        InputEvent event = MakeEvent(InputType::Mouse);
        event.mouseState = MouseEventState::Release;
        event.pos = {mouse_pos.x, mouse_pos.y};
        InputResolver::PushEvent(event);
    }

    static float holdTime = 0.0f;
    const float delayThreshold = 0.08f;  // Delay in seconds (e.g., 0.5 seconds)
    void Controls_Mouse_click()
    {
        // mouse always moves (hover / wire preview rely on one Move event per frame)
        InputEvent event = MakeEvent(InputType::Mouse);
        event.mouseState = MouseEventState::Move;
        event.pos = {mouse_pos.x, mouse_pos.y};
        InputResolver::PushEvent(event);

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        {
            holdTime = 0.0f;
            HandleMouseLeftClick(selected_circuit, mouse_pos);
        }

        if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
        {
            HandleMouseRightClick(selected_circuit, mouse_pos);
        }

        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
        {
            holdTime += GetFrameTime();  // Accumulate elapsed time
            if (holdTime >= delayThreshold)
            {
                HandleMouseDrag(selected_circuit, mouse_pos);
            }
        }

        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
        {
            holdTime += GetFrameTime();  // Accumulate elapsed time
            if (holdTime >= delayThreshold)
            {
                HandleMouseRelease(selected_circuit);
            }
        }
    }

    Vector2 Generate_straight_lines(const Vector2& start, const Vector2& end)
    {
        Vector2 vec1 = {start.x, start.y};
        if (start.x != end.x && start.y != end.y)
        {
            vec1 = {end.x, start.y};
        }
        return vec1;
    }
}  // namespace Controls
