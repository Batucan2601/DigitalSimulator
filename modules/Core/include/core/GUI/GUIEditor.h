#ifndef GUIEDITOR_H
#define GUIEDITOR_H
#include <core/Controls.h>
#include <core/LogicElements/LogicElements.h>
#include <core/LogicElementsDraw.h>
#include <core/appSettings.h>
#include "raylib.h"
#include <core/Application.h>

#include <core/GUI/BaseWindow.h>
#include <imgui.h>


namespace GUI
{
    class Editor : public BaseWindow
    {

      public:
        struct EditorWindow
        {
            Rectangle window;
            float borderWidth;
            Vector2 ImageMin;
            Vector2 ImageMax;
        };

        struct EditorRender
        {
            RenderTexture renderTexture;
            EditorWindow window;
        };

        Editor() : BaseWindow("Editor") {}

        void Draw(std::shared_ptr<CircuitController> circuit) override;
        void Update(std::shared_ptr<CircuitController> circuit) override;



        void Init(int width, int height);
        EditorRender m_editor_render;

      private:
        EditorWindow getWindow();
    };

}  // namespace GUI

#endif