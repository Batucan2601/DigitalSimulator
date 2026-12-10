#ifndef Application_H
#define Application_H

#include <core/GUI/GUIManager.h>
#include <core/LogicElements/LogicElements.h>
#include "raylib.h"
#include <core/CircuitController.h>
#include <core/common_types.h>
#include <functional>


class Application
{
  public:
    static void Init(int screenWidth, int screenHeight, int targetFps, const char* title);
    static bool ShouldClose();
    static void BeginFrame();
    static void EndFrame();
    static void Draw2D(const Camera2D& camera, const std::function<void()>& drawFn);
    static void DrawGUI(std::shared_ptr<CircuitController> circuitController);
    static void Update(std::shared_ptr<CircuitController> circuit);
    static void Show(GUIWindowType index);
    static void Hide(GUIWindowType index);
    static void Run();

    static void Close();
    // Ask the main loop to exit at the end of the current frame (e.g. File/Exit).
    static void RequestClose() { s_closeRequested = true; }

    static GUI::BaseWindow* getGUIWindow(const std::string& title)
    {
        for (auto& window : imguiManager->windows)
        {
            if (window->GetTitle() == title)
            {
                return window.get();
            }
        }
        return nullptr;
    }

  private:
    static std::shared_ptr<GUIManager> imguiManager;  // Manages ImGui logic
    static std::shared_ptr<CircuitController> circuitController;
    static inline bool s_closeRequested = false;
    static void SampleCircuit();
};

#endif  // Application_H