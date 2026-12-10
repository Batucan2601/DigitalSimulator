#ifndef GUIMANAGER_H
#define GUIMANAGER_H

#include <core/GUI/BaseWindow.h>
#include <core/LogicElements/LogicElements.h>
#include <core/CircuitController.h>

enum class GUIWindowType
{
    Settings,
    LogicGateInfo,
    SaveLoad,
    Tools,
    ContextMenu,
};

class GUIManager
{
  public:
    void Init();                    // Initialize ImGui styles and other GUI components
    void Draw(std::shared_ptr<CircuitController> circuit);  // Draw all GUI elements, including menu bar and logic
    void Update(std::shared_ptr<CircuitController> circuit); // Update all GUI elements.

    void Cleanup();                 // Cleanup resources if necessary

    void DrawGUI(std::shared_ptr<CircuitController> circuitController);

    std::vector<std::unique_ptr<GUI::BaseWindow>> windows;
    void Show(GUIWindowType index);
    void Hide(GUIWindowType index);
  private:
    void DrawDemoWindow();
    void DrawDockingSpace();  // Draw the parent screen for the dockspace

  private:
    template<typename T, typename... Args>
    void AddWindow(Args&&... args);  // Add a new window to the GUI
};

#endif  // GUIMANAGER_H
