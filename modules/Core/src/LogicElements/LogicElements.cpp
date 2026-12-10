#include <core/LogicElements/LogicElements.h>
#include <algorithm>
#include <core/Util/RaylibExtensions.h>

#include <core/Controls.h>
#include <core/Util/Utils.h>
#include <core/Application.h>
#include <core/LogicElements/Clock.h>

namespace CircuitElements
{
    bool rerouteConnection(Connection& c)
    {
        if (!c.sourceGate || !c.targetGate)
        {
            return false;
        }
        int outputIndex = c.sourceGate->getOutputByName(c.sourceLogic);
        int inputIndex = c.targetGate->getInputByName(c.targetLogic);
        if (outputIndex < 0 || inputIndex < 0)
        {
            return false;
        }
        Vector2 posStart = c.sourceGate->outputs[outputIndex].pos;
        Vector2 posEnd = c.targetGate->inputs[inputIndex].pos;
        Vector2 corner = Controls::Generate_straight_lines(posStart, posEnd);
        c.physCon.wires = std::vector<Vector2>{posStart, corner, posEnd};
        return true;
    }

    void Circuit::addGate(std::shared_ptr<Component> gate)
    {
        this->m_logger.info("Gate added to the circuit.");
        gate->id = this->giveNewId();  // Assign a unique ID
        gates.push_back(gate);
    }

    void Circuit::addConnection(std::shared_ptr<Component> sourceGate,
                                const std::string& sourceOutput,
                                std::shared_ptr<Component> targetGate,
                                const std::string& targetInput)
    {
        this->m_logger.info("Connection added to the circuit.");
        std::shared_ptr<Connection> c = std::make_shared<Connection>();
        c->sourceGate = sourceGate;
        c->sourceLogic = sourceOutput;
        c->targetGate = targetGate;
        c->targetLogic = targetInput;
        c->circuit = this;


        this->connections.push_back(c);
    }
    void Circuit::removeComponent()
    {
        for (size_t i = 0; i < this->gates.size(); ++i)
        {
            if (this->gates[i]->m_mark_for_deletion)
            {
                // Remove associated connections
                for (size_t j = 0; j < this->connections.size(); ++j)
                {
                    if (this->connections[j].get()->sourceGate == this->gates[i] ||
                        this->connections[j].get()->targetGate == this->gates[i])
                    {
                        this->connections.erase(this->connections.begin() + j);
                        j--;
                    }
                }

                // Remove from gates
                InputResolver::UnregisterHandler(this->gates[i]);
                this->gates.erase(this->gates.begin() + i);
                i--;
            }
        }
    }
    bool Circuit::removeConnection(int index)
    {
        if( index >= (int)this->connections.size())
        {
            return false; 
        }
        std::shared_ptr<Connection> con =   this->connections[index];
        // The input is no longer driven: don't let it (and e.g. an output probe) keep
        // showing the last value it received over this wire.
        if (con->is_connected && con->targetGate)
        {
            int inputIndex = con->targetGate->getInputByName(con->targetLogic);
            if (inputIndex >= 0)
            {
                auto& val = con->targetGate->inputs[inputIndex].val;
                val.assign(std::max<size_t>(val.size(), 1), SignalVal::SIGNAL_Z);
            }
        }
        InputResolver::UnregisterHandler(con);
        this->connections.erase(this->connections.begin() + index );
        return true; 
    }
    bool Circuit::removeConnection(Connection* con)
    {
        for (int i = 0; i < (int)this->connections.size(); i++)
        {
            if (this->connections[i].get() == con)
            {
                return removeConnection(i);
            }
        }
        return false;
    }
    void Circuit::evaluate()
    {
        // Clocks are driven by wall time: advance them once per evaluation.
        for (auto& component : gates)
        {
            if (auto clock = std::dynamic_pointer_cast<Clock>(component))
            {
                clock->evaluate();
            }
        }

        // Propagate until nothing changes (combinational settling). A circuit with a
        // combinational loop (e.g. a NOT gate feeding itself) never settles; in that
        // case we stop after maxIterations and keep the last state instead of aborting.
        const int maxIterations = 100;
        bool stabilized = false;
        for (int iteration = 0; iteration < maxIterations && !stabilized; iteration++)
        {
            stabilized = true;
            for (auto& conn : connections)
            {
                if (!conn->sourceGate || !conn->targetGate || conn->targetLogic.empty())
                {
                    continue;  // half-built connection
                }
                std::vector<SignalVal> sourceValue = conn->sourceGate->getOutput(conn->sourceLogic);
                int inputIndex = conn->targetGate->getInputByName(conn->targetLogic);
                if (inputIndex >= 0 && conn->targetGate->inputs[inputIndex].val != sourceValue)
                {
                    conn->targetGate->setInput(conn->targetLogic, sourceValue);
                    stabilized = false;
                }
            }
            for (auto& gate : gates)
            {
                if (std::dynamic_pointer_cast<Clock>(gate))
                {
                    continue;
                }
                auto previousOutputs = gate->getOutputs();
                gate->evaluate();
                if (gate->getOutputs() != previousOutputs)
                {
                    stabilized = false;
                }
            }
        }
        if (!stabilized && !m_reportedUnstable)
        {
            m_logger.warning("Circuit evaluation did not stabilize (combinational loop?).");
        }
        m_reportedUnstable = !stabilized;

        this->removeComponent();  // Clean up gates marked for deletion
    }
    int Circuit::giveNewId()
    {
        int ret_id = this->id; 
        this->id++;
        return ret_id;
    }
    void Connection::OnInputEvent(InputEvent& event)
    {
        if (event.type == InputType::Mouse)
        {
            if (event.mouseState == MouseEventState::LeftClick)
            {
                OnLeftClick(event);
            }
            if (event.mouseState == MouseEventState::RightClick)
            {
                OnRightClick(event);
            }
            if (event.mouseState == MouseEventState::Move)
            {
                OnMove(event);
            }
        }
    }
    void Connection::OnLeftClick(const InputEvent& event)
    {
        // if hovering, create a new wire
        if (!this->sourceGate || !this->targetGate || !this->circuit)
        {
            return;  // half-built connection: nothing to branch from yet
        }
        Connection temp;
        bool isOnOut = this->sourceGate->CheckMouseOnInOut(event.pos ,temp );
        bool isOnIn = this->targetGate->CheckMouseOnInOut(event.pos ,temp );
        if (hovering.is_hovering && !this->circuit->active_wire->getInstance()->is_registered
        && !isOnIn && !isOnOut)
        {
            CircuitElements::Connection possibleConnection;
            possibleConnection.sourceGate = this->sourceGate;
            possibleConnection.sourceLogic = this->sourceLogic;
            CircuitController::getInstance()->addConnection(
                possibleConnection.sourceGate,possibleConnection.targetGate,
                 possibleConnection.sourceLogic,possibleConnection.targetLogic);
            this->circuit->active_wire->getInstance()->is_registered = true;
            this->circuit->active_wire->getInstance()->start = hovering.pos;
            this->circuit->active_wire->getInstance()->end = hovering.pos; 
            InputResolver::RegisterHandler((circuit->active_wire->getInstance()));
            
            std::vector<std::weak_ptr<IInputHandler>> handler = {circuit->connections[circuit->connections.size() - 1]};
            InputResolver::setSelectedHandler(handler);
        }
    }
    void Connection::OnRightClick(const InputEvent& event)
    {
        // check bb
        Vector2 pos = {(float)event.pos.x, (float)event.pos.y};
        for (int i = 0; i < (int)this->physCon.wires.size()-1; i++)
        {
            Vector2 start = this->physCon.wires[i];
            Vector2 end = this->physCon.wires[i+1];
            Rectangle bd = { std::min(start.x , end.x) , std::min(start.y , end.y) , 
            std::abs(start.x - end.x) + 5 , std::abs(start.y - end.y) + 5 };
            bool isCol = RaylibExt::CheckCollisionPointRecWithMargin(pos, bd);
            if (isCol)
            {
                 std::vector<std::weak_ptr<IInputHandler>> handlers = {shared_from_this()};
                 InputResolver::setSelectedHandler(handlers);
                 Application::Show(GUIWindowType::ContextMenu);
                 return;
            }
        }
        InputResolver::setSelectedHandler(std::vector<std::weak_ptr<IInputHandler>>());
    }
    void Connection::OnMove(const InputEvent& event)
    {
        // check collision with physcons
        size_t wireCount = this->physCon.wires.size();
        if (wireCount < 1) return;  // Nothing to loop over 
        hovering.is_hovering = false;
        for (size_t j = 0; j < this->physCon.wires.size() - 1; j++)
        {
            Vector2 start = this->physCon.wires[j];
            Vector2 end = this->physCon.wires[j + 1];
            Rectangle col = {0, 0, 0, 0};
            float minx = std::min(start.x, end.x);
            float maxx = std::max(start.x, end.x);
            float miny = std::min(start.y, end.y);
            float maxy = std::max(start.y, end.y);
            start = {minx, miny};
            end = {maxx, maxy};
            if (std::abs(end.x - start.x) < AppSettings::appSettings.SPACING_SIZE)
            {
                col = {start.x - AppSettings::appSettings.MOUSE_SELECTION_OFFSET, start.y,
                       (float)(AppSettings::appSettings.SPACING_SIZE + AppSettings::appSettings.MOUSE_SELECTION_OFFSET),
                       std::abs(end.y - start.y)};
            }
            else if (std::abs(end.y - start.y) < AppSettings::appSettings.SPACING_SIZE)
            {
                col = {start.x, start.y + -AppSettings::appSettings.MOUSE_SELECTION_OFFSET,
                       std::abs(end.x - start.x),
                       (float)(AppSettings::appSettings.SPACING_SIZE + AppSettings::appSettings.MOUSE_SELECTION_OFFSET)};
            }
            Vector2 pos = {(float)event.pos.x, (float)event.pos.y};
            if (RaylibExt::CheckCollisionPointRecWithMargin(pos, col))
            {
                hovering.is_hovering = true;
                Rectangle rec = {pos.x, pos.y, 0, 0};
                hovering.pos = Utils::SnapToNearestGrid(rec);
            }
        }
    }
    void ActiveWire::OnInputEvent(InputEvent& event)
    {
        if (event.type == InputType::Mouse )
        {
            if (event.mouseState == MouseEventState::Move)
            {
                OnMove(event);
            }
            if (event.mouseState == MouseEventState::LeftClick)
            {
                OnLeftClick(event);
            }
            if (event.mouseState == MouseEventState::RightClick)
            {
                OnRightClick(event);
            }
            if (event.mouseState == MouseEventState::Release)
            {
                // A drag released over a pin completed the connection (components see the
                // release first): draw the last segment and stop, as a click would.
                auto selected = InputResolver::getSelectedHandler();
                auto* con = selected.size() == 1 && selected[0].lock()
                                ? dynamic_cast<Connection*>(selected[0].lock().get())
                                : nullptr;
                if (con && con->is_connected)
                {
                    OnLeftClick(event);
                }
            }
        }
    }
    void ActiveWire::OnMove(const InputEvent& event)
    {
        Rectangle pos_rec = {(float)event.pos.x, (float)event.pos.y, 0, 0};
        this->end = Utils::SnapToNearestGrid(pos_rec);
    }

    void ActiveWire::OnLeftClick(const InputEvent& event)
    {
        (void)event;
        
        if( InputResolver::getSelectedHandler().size() !=  1 )
        {
            return; 
        }
        if( !InputResolver::getSelectedHandler()[0].lock())
        {
            return; 
        }
        IInputHandler* selectedHandler = (InputResolver::getSelectedHandler()[0].lock().get());
        if (Connection* d1 = dynamic_cast<Connection*>(selectedHandler))
        {
            if (this->start.x != this->end.x || this->start.y != this->end.y)
            {
                if (d1->physCon.wires.size() == 0)
                {
                    d1->physCon.wires.push_back({this->start.x, this->start.y});
                }
                Vector2 straight_line = Controls::Generate_straight_lines(this->start, this->end);
                if (!(this->start.x == straight_line.x && this->start.y == straight_line.y))
                {
                    d1->physCon.wires.push_back(straight_line);
                }
                d1->physCon.wires.push_back({this->end.x, this->end.y});
                // Next segment starts where this one ended (a pin is not on the grid, so
                // don't snap it away).
                this->start = this->end;
            }
            else if (d1->physCon.wires.size() < 2)
            {
                // Clicked on the start pin itself: nothing to add yet.
                if (!d1->is_connected)
                {
                    return;
                }
            }
            // Finish once a pin completed the connection, also when the last corner was
            // already on that pin (start == end).
            if (d1->is_connected)
            {
                this->is_registered = false;
                InputResolver::UnregisterHandler(shared_from_this());
                InputResolver::setSelectedHandler(std::vector<std::weak_ptr<IInputHandler>>());
            }
        }
    }
    void ActiveWire::OnRightClick(const InputEvent& event)
    {
        if (this->is_registered)
        {
            this->is_registered = false;
            InputResolver::UnregisterHandler(shared_from_this());
        }
        //destroy every half baked connection
        std::vector<std::shared_ptr<Connection>> cons = CircuitController::getInstance()->getCircuit()->connections;   
        for (size_t i = 0; i < cons.size(); i++)
        {
            if(cons[i].get()->sourceGate == nullptr ||  cons[i].get()->targetGate == nullptr )
            {
                CircuitController::getInstance()->getCircuit()->removeConnection(cons[i].get());
            }
        }
        
        (void)event;
        if( InputResolver::getSelectedHandler().size() != 1)
        {
            return; 
        }
        if(!InputResolver::getSelectedHandler()[0].lock() )
        {
            return;
        }
        IInputHandler* selectedHandler = (InputResolver::getSelectedHandler()[0].lock().get());
        if (Connection* d1 = dynamic_cast<Connection*>(selectedHandler))
        {
            d1->physCon.wires.clear();
        }
        
    }
}  // namespace CircuitElements
