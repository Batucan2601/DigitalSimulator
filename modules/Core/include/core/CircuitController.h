#pragma once
#include <core/LogicElements/LogicElements.h>
#include <core/Commands.h>
#include <core/SelectionHandler.h>
class CircuitController : public IInputHandler, public std::enable_shared_from_this<CircuitController>{
    public:

    static std::shared_ptr<CircuitController> getInstance(std::string logger_name = "circuit") {
        static std::shared_ptr<CircuitController> instance{new CircuitController(logger_name)};
            static bool initialized = false;

            if (!initialized) {
                instance->postInit();
                initialized = true;
            }

            return instance;
        }
        void postInit() {
        InputResolver::RegisterHandler(shared_from_this());
        InputResolver::RegisterHandler(multiSelection);
        }
        SP_Circuit getCircuit() const;
        std::shared_ptr<SelectionTool> getMultiSelector() const;
        void setCircuit(SP_Circuit circuit);
        void addComponent(std::shared_ptr<Component> component);
        void removeComponent(std::shared_ptr<Component> component);
        void removeConnection( std::shared_ptr<CircuitElements::Connection> component);
        void moveComponent(std::shared_ptr<Component> component , Vector2 oldPosition,
        Vector2 newPosition);
        void setLoadedCircuit(SP_Circuit loadedCircuit);
        void addConnection( std::shared_ptr<Component> srcComp,
        std::shared_ptr<Component> targetComp, std::string sourceString , std::string targetString);
    protected:
        CircuitController(std::string logger_name = "circuit");
        virtual void OnKeyPress(const InputEvent& event);
        void OnInputEvent( InputEvent& event) override;
    private:
    SP_Circuit circuit;
    std::unique_ptr<Command::UndoManager> undoManager;
    std::shared_ptr<SelectionTool> multiSelection; 
};