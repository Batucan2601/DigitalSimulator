#ifndef GUI_MENUBAR_H
#define GUI_MENUBAR_H
#include <core/LogicElements/LogicElements.h>

#include <core/GUI/BaseWindow.h>
#include <core/GUI/include.h>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace GUI
{
    class GUIBaseMenu
    {
      public:
        virtual ~GUIBaseMenu() = default;
        virtual void display() = 0;
        std::vector<std::pair<std::string, std::unique_ptr<GUIBaseMenu>>> items;
        bool is_menu = false;
        std::string title;
    };
    class GUIBarItem : public GUIBaseMenu
    {
      public:
        std::function<void()> action;
        GUIBarItem(const std::string& title, std::function<void()> action = nullptr);
        void display() override;
    };
    class GUIMenu : public GUIBaseMenu
    {
      public:
        GUIMenu(const std::string& menuTitle = "")
        {
            title = menuTitle;
            is_menu = true;  // this is a menu
        }
        void display() override;
    };
    class GUIMenuBar : public BaseWindow
    {
      public:
        GUIMenuBar() : BaseWindow("Toolbar") {};
        std::vector<std::pair<std::string, std::unique_ptr<GUIBaseMenu>>> menuList;
        void Draw(std::shared_ptr<CircuitController> circuit) override;
        void Update(std::shared_ptr<CircuitController> circuit) override;
        SP_Circuit circuit;
        std::unordered_map<std::string, GUI::BaseWindow*> windows;
        void SetWindowList(std::vector<std::unique_ptr<GUI::BaseWindow>>& windows);
        void createMenuItem(std::string path, bool is_menu, std::function<void()> action);
        void Init();
    };

}  // namespace GUI

#endif  // GUIMENUBAR_H