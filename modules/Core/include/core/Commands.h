#pragma once
#include <algorithm>
#include <stack>
#include <memory>
#include <core/Component.h>
#include <core/Controls.h>
#include <core/LogicElements/LogicElements.h>
#include <core/common_types.h>

namespace Command
{ 
    struct ICommand {
        virtual void undo() = 0;
        virtual void redo() = 0;
        virtual ~ICommand() = default;
        std::vector<std::shared_ptr<CircuitElements::Connection>> connection;
    };

    class UndoManager {
    public:
        void execute(std::unique_ptr<ICommand> cmd) {
            cmd->redo();  // Do it
            undoStack.push(std::move(cmd));
            clearStack(redoStack);
        }

        void undo() {
            if (!undoStack.empty()) {
                auto cmd = std::move(undoStack.top());
                undoStack.pop();
                cmd->undo();
                redoStack.push(std::move(cmd));
            }
        }

        void redo() {
            if (!redoStack.empty()) {
                auto cmd = std::move(redoStack.top());
                redoStack.pop();
                cmd->redo();
                undoStack.push(std::move(cmd));
            }
        }

        void clear() {
            clearStack(undoStack);
            clearStack(redoStack);
        }

    private:
        std::stack<std::unique_ptr<ICommand>> undoStack;
        std::stack<std::unique_ptr<ICommand>> redoStack;

        void clearStack(std::stack<std::unique_ptr<ICommand>>& stack) {
            while (!stack.empty()) stack.pop();
        }
    };
    class RemoveConnectionCommand : public ICommand
    {
        public:
        RemoveConnectionCommand(SP_Circuit c, std::shared_ptr<CircuitElements::Connection> con)
            : conPtr(std::move(con)), c(std::move(c))
        {
        }
        void redo() override
        {
            if (!conPtr)
            {
                return;
            }
            c->removeConnection(conPtr.get());  // also unregisters the handler
        }

        void undo() override
        {
            if (!conPtr)
            {
                return;
            }
            // Re-insert the very same connection so other commands that refer to it stay valid.
            c->connections.push_back(conPtr);
            InputResolver::RegisterHandler(conPtr);
        }
        private:
        std::shared_ptr<CircuitElements::Connection> conPtr;
        SP_Circuit c;
    };


    class AddConnectionCommand : public ICommand
    {
        public:
        AddConnectionCommand(SP_Circuit c, std::shared_ptr<Component> srcComp,
        std::shared_ptr<Component> targetComp, std::string sourceString , std::string targetString)
            : circuit(c), srcComp(srcComp), targetComp(targetComp), sourceString(sourceString),
            targetString(targetString) {}

        void undo() override
        {
            // Look the connection up by identity: indices shift when other connections are removed.
            if (con)
            {
                circuit->removeConnection(con.get());  // also unregisters the handler
            }
        }

        void redo() override {
            if (!con)
            {
                circuit->addConnection(srcComp, sourceString, targetComp, targetString);
                con = circuit->connections.back();
                return;
            }
            // Redo restores the connection as it was (it may have been completed after creation).
            // A wire that was never completed (drawing cancelled) is not brought back.
            if (!con->is_connected)
            {
                return;
            }
            circuit->connections.push_back(con);
            InputResolver::RegisterHandler(con);
        }

    private:
        SP_Circuit circuit;
        std::shared_ptr<Component> srcComp;
        std::shared_ptr<Component> targetComp;
        std::string sourceString;
        std::string targetString;
        std::shared_ptr<CircuitElements::Connection> con;
    };

    class AddComponentCommand : public ICommand {
    public:
        AddComponentCommand(SP_Circuit c, std::shared_ptr<Component> g)
            : circuit(c), gate(g) {}

        void undo() override
        {
            auto it = std::find(circuit->gates.begin(), circuit->gates.end(), gate);
            if (it != circuit->gates.end())
            {
                InputResolver::UnregisterHandler(gate);
                circuit->gates.erase(it);
            }
        }
        void redo() override {
            circuit->addGate(gate);
            if (!InputResolver::isStillRegistered(gate))
            {
                InputResolver::RegisterHandler(gate);
            }
        }

    private:
        SP_Circuit circuit;
        std::shared_ptr<Component> gate;
    };

    class RemoveComponentCommand : public ICommand {
    public:
        RemoveComponentCommand(SP_Circuit c, std::shared_ptr<Component> g)
            : circuit(c), gate(g)
        {
            // remember the connections attached to the gate so undo can restore them
            for (const auto& con : c->connections)
            {
                if (con->sourceGate == g || con->targetGate == g)
                {
                    this->connection.push_back(con);
                }
            }
        }

        void undo() override
        {
            circuit->addGate(gate);
            InputResolver::RegisterHandler(gate);
            for (const auto& con : this->connection)
            {
                this->circuit->connections.push_back(con);
                if (con->is_connected)
                {
                    InputResolver::RegisterHandler(con);
                }
            }
        }

        void redo() override {
            auto it = std::find(circuit->gates.begin(), circuit->gates.end(), gate);
            if (it != circuit->gates.end())
            {
                circuit->gates.erase(it);
            }
            for (int i = (int)circuit->connections.size() - 1; i >= 0; i--)
            {
                const auto& con = circuit->connections[i];
                if (con->sourceGate == this->gate || con->targetGate == this->gate)
                {
                    circuit->removeConnection(i);
                }
            }

            InputResolver::UnregisterHandler(gate);

            std::vector<std::weak_ptr<IInputHandler>> selectedHandler = InputResolver::getSelectedHandler();
            selectedHandler.erase(std::remove_if(selectedHandler.begin(), selectedHandler.end(),
                                                 [this](const std::weak_ptr<IInputHandler>& h)
                                                 { return h.lock() == gate; }),
                                  selectedHandler.end());
            InputResolver::setSelectedHandler(selectedHandler);
        }

    private:
        SP_Circuit circuit;
        std::shared_ptr<Component> gate;
    };

    class MoveComponentCommand : public ICommand {
    public:
        MoveComponentCommand(SP_Circuit circuit ,std::shared_ptr<Component> g, Vector2 oldPos, Vector2 newPos)
            :circuit(circuit), gate(g), from(oldPos), to(newPos)
        {
            for (const auto& con : this->circuit->connections)
            {
                if (con->sourceGate == gate || con->targetGate == gate)
                {
                    this->connectionsPtr.push_back(con);
                }
            }
        }

        void undo() override
        {
            moveTo(from);
        }

        void redo() override
        {
            moveTo(to);
        }

    private:
        void moveTo(Vector2 pos)
        {
            gate->setPosition(pos.x, pos.y);
            for (const auto& weak : this->connectionsPtr)
            {
                if (auto c = weak.lock())
                {
                    CircuitElements::rerouteConnection(*c);
                }
            }
        }

        SP_Circuit circuit;
        std::shared_ptr<Component> gate;
        std::vector<std::weak_ptr<CircuitElements::Connection>> connectionsPtr; // for connections
        Vector2 from;
        Vector2 to;
    };

}