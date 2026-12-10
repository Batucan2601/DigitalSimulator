#include <core/Component.h>
#include <core/Util/RaylibExtensions.h>
#include <core/Commands.h>
#include <core/appSettings.h>
#include <core/LogicElements/LogicElements.h>
#include <core/Util/Utils.h>
#include <core/Controls.h>
#include <core/Application.h>
// Define static members.
std::queue<InputEvent> InputResolver::queue;
std::list<std::weak_ptr<IInputHandler>>
    InputResolver::handlers;
std::vector<std::weak_ptr<IInputHandler>> InputResolver::selectedHandler;
bool InputResolver::m_blocked = false;
void InputResolver::Init()
{
    queue = std::queue<InputEvent>();
    m_blocked = false;
    setDragMode(DragMode::Normal);
}
void InputResolver::PushEvent(const InputEvent& event)
{
    queue.push(event);
}
void InputResolver::RegisterHandler(std::weak_ptr<IInputHandler> handler)
{
    // Optionally check if the handler is already registered.
    handlers.push_back(handler);
    
}

void InputResolver::UnregisterHandler(std::weak_ptr<IInputHandler> handler)
{
    // Remove handler from the vector.
    handlers.remove_if([&](const std::weak_ptr<IInputHandler>& w) {
    return !w.expired() && !handler.expired() &&
           w.lock().get() == handler.lock().get();});
}
bool InputResolver::isStillRegistered(std::weak_ptr<IInputHandler> handler)
{
// return std::find(handlers.begin(),handlers.end() , handler) != handlers.end();
 bool isRegistered =  std::find_if(handlers.begin(), handlers.end(),
    [&](const std::weak_ptr<IInputHandler>& w) {
        return !w.owner_before(handler) && !handler.owner_before(w);
    }) != handlers.end();
 return  isRegistered;
}
std::vector<std::weak_ptr<IInputHandler>> InputResolver::getSelectedHandler()
{
    return selectedHandler;
}

void InputResolver::setSelectedHandler(std::vector<std::weak_ptr<IInputHandler>> handler)
{
    selectedHandler = handler;
}

DragMode InputResolver::getDragMode()
{
    return dragMode; 
}
void InputResolver::setDragMode(DragMode dMode)
{
    dragMode = dMode; 
}

void InputResolver::resolve()
{
    while (!queue.empty())
    {
        InputEvent event = queue.front();
        queue.pop();
        auto snapshot = handlers; 
        // Dispatch the event to all registered handlers.
        for (auto handler : snapshot)
        {
            if(isStillRegistered(handler) && !m_blocked && handler.lock())
            {
                handler.lock().get()->OnInputEvent(event);
            }
        }
    }
}
void Component::setPosition(float x, float y)
{
    this->bd.x = x;
    this->bd.y = y;
    this->setInOutPositions();
};  // TODO: Implement this

Vector2 Component::getPosition() const
{
    return {bd.x, bd.y};
}

CircuitElements::ComponentType Component::getType() const
{
    return m_type;
}

void Component::setInput(const std::string& name, std::vector<SignalVal>  value)
{
    for (auto& I : this->inputs)
    {
        if (I.name == name)
        {
            I.val = value;
            notifyObservers();
        }
    }
}

std::vector<SignalVal> Component::getOutput(const std::string& name) const
{
    for (auto& it : this->outputs)
    {
        if (it.name == name)
        {
            return it.val;
        }
    }
    return std::vector<SignalVal>() = { SignalVal::SIGNAL_X };  // Return false if the output is not found
}
void Component::addObserver(LogicElements::GateObserver* observer)
{
    observers.insert(observer);
}

void Component::removeObserver(LogicElements::GateObserver* observer)
{
    observers.erase(observer);
}

void Component::notifyObservers()
{
    for (auto observer : observers)
    {
        observer->onInputChanged();
    }
}

const std::vector<Signal>& Component::getInputs() const
{
    return inputs;
}
const std::vector<Signal>& Component::getOutputs() const
{
    return outputs;
}

void Component::setEvaluationFunction(std::function<void(Component&)> evalFunc)
{
    evaluateFunction = evalFunc;
}

void Component::evaluate()
{
    if (evaluateFunction)
    {
        evaluateFunction(*this);
    }
}

int Component::getInputByName(std::string name) const
{
    for (size_t i = 0; i < inputs.size(); i++)
    {
        if (inputs[i].name == name)
        {
            return i;
        }
    }
    return -1;  // Return -1 if the input is not found
}

int Component::getOutputByName(std::string name) const
{
    for (size_t i = 0; i < outputs.size(); i++)
    {
        if (outputs[i].name == name)
        {
            return i;
        }
    }
    return -1;  // Return -1 if the input is not found
}

int Component::getID() const
{
    return id;
}

void Component::OnInputEvent(InputEvent& event)
    {
        if (event.type == InputType::Mouse)
        {
            if (event.mouseState == MouseEventState::LeftClick)
            {
                OnLeftClick(event);
            }
            if (event.mouseState == MouseEventState::Release)
            {
                OnRelease(event);
            }
            if (event.mouseState == MouseEventState::RightClick)
            {
                OnRightClick(event);
            }
            if (event.mouseState == MouseEventState::Down)
            {
                OnDown(event);
            }
            if (event.mouseState == MouseEventState::Move)
            {
                OnMove(event);
            }
            if (event.mouseState == MouseEventState::Enter)
            {
                OnEnter(event);
            }
            if (event.mouseState == MouseEventState::Leave)
            {
                OnExit(event);
            }
        }

        if (event.type == InputType::Keyboard)
        {
            if (event.keyState == KeyboardEvent::KeyPress)
            {
                OnKeyPress(event);
            }
            if (event.keyState == KeyboardEvent::KeyRelease)
            {
                // OnKeyRelease(event);
            }
            if (event.keyState == KeyboardEvent::KeyRepeat)
            {
                // OnKeyRepeat(event);
            }
        }
}
bool Component::is_connection_clicked(const Vector2& mousePos,
                                        CircuitElements::Connection& possibleConnection)
{
    if (this->CheckMouseOnInOut(mousePos, possibleConnection))
    {
        return true;
    }
    return false;
}
void Component::OnLeftClick(const InputEvent& event)
{
    // check bb
    Vector2 pos = {(float)event.pos.x, (float)event.pos.y};
    // Pins sit on the edge of the body (an input element's on its corner), so half of a pin
    // lies outside bd: a click there still belongs to this component.
    bool pinIsOutput = false;
    int pinIndex = -1;
    bool isCol = RaylibExt::CheckCollisionPointRecWithMargin(pos, this->bd) ||
                 this->findPinAt(pos, pinIsOutput, pinIndex);
    if (!isCol)
    {
        //check yourself, 
        //and clear it 
        //this block unselects itself.
        std::vector<std::weak_ptr<IInputHandler>> activeHandlers = InputResolver::getSelectedHandler(); 
        for (size_t i = 0; i < activeHandlers.size(); i++)
        {
            
            if( activeHandlers[i].lock() && activeHandlers[i].lock().get() == this)
            {
                activeHandlers.erase(activeHandlers.begin() + i );
                break; 
            }
        }
        InputResolver::setSelectedHandler(activeHandlers);
        return;
    }
    // ok first look at the selected handler, check if it is a logic gate
    CircuitElements::Connection possibleConnection;
    
    auto controller = CircuitController::getInstance();
    auto circuit = CircuitController::getInstance()->getCircuit();
    if (!circuit->active_wire->getInstance()->is_registered)  // we are not building a connection
    {
        // it cannot be a connection end
        // it can be a connection start, or gate select
        if (this->is_connection_clicked(pos, possibleConnection))
        {
            // if hits select it
            // possibleConnection.circuit = this->circuit;
            controller->addConnection(possibleConnection.sourceGate, possibleConnection.targetGate,
                possibleConnection.sourceLogic, possibleConnection.targetLogic);
            /*circuit->addConnection(
                possibleConnection.sourceGate, possibleConnection.sourceLogic,
                possibleConnection.targetGate, possibleConnection.targetLogic);*/
            const Vector2 pinPos = possibleConnection.physCon.wires.back();
            circuit->active_wire->getInstance()->is_registered = true;
            circuit->active_wire->getInstance()->start = pinPos;
            circuit->active_wire->getInstance()->end = pinPos;
            InputResolver::RegisterHandler((circuit->active_wire->getInstance()));
            std::vector<std::weak_ptr<IInputHandler>>  handler = {circuit->connections[circuit->connections.size() - 1]};
             
            InputResolver::setSelectedHandler(handler);
        }
        else  // select the gate
        {
            std::vector<std::weak_ptr<IInputHandler>>  handler = {shared_from_this()};
            InputResolver::setSelectedHandler(handler);
        }
        return;
    }
    // A wire is being drawn: a click on one of our pins completes it.
    this->completeActiveWire(pos);
}
// Completes the wire being drawn (the selected, half-built connection) on the pin of this
// component at `pos`. Used by a click on the pin and by releasing a drag over it.
bool Component::completeActiveWire(const Vector2& pos)
{
    auto selected = InputResolver::getSelectedHandler();
    if (selected.size() != 1 || !selected[0].lock())
    {
        return false;
    }
    auto handler = dynamic_cast<CircuitElements::Connection*>(selected[0].lock().get());
    if (!handler || handler->is_connected || !handler->sourceGate)
    {
        return false;
    }
    CircuitElements::Connection possibleConnection;
    if (!this->is_connection_clicked(pos, possibleConnection))
    {
        return false;
    }
    if (possibleConnection.sourceGate == handler->sourceGate &&
        possibleConnection.sourceLogic == handler->sourceLogic)
    {
        return false;  // back on the pin the wire started from
    }
    // the source should be output
    // the target should be an input
    bool is_output = handler->sourceGate->getOutputByName(handler->sourceLogic) >= 0;
    bool is_input = possibleConnection.sourceGate->getInputByName(possibleConnection.sourceLogic) >= 0;
    if (is_output != is_input)  // output->output or input->input
    {
        return false;
    }
    handler->targetGate = possibleConnection.sourceGate;
    handler->targetLogic = possibleConnection.sourceLogic;
    handler->is_connected = true;
    // The active wire (handled after the components) draws its last segment to `end`:
    // make that the pin, not the snapped mouse position.
    CircuitElements::ActiveWire::getInstance()->end = possibleConnection.physCon.wires.back();
    if (!is_output && !is_input)  // started on an input, ended on an output: flip direction
    {
        std::swap(handler->sourceGate, handler->targetGate);
        std::swap(handler->sourceLogic, handler->targetLogic);
    }
    InputResolver::RegisterHandler(handler->shared_from_this());
    return true;
}
void Component::OnRightClick(const InputEvent& event)
{
    (void)event;

    // check bb
    Vector2 pos = {(float)event.pos.x, (float)event.pos.y};
    bool isCol = RaylibExt::CheckCollisionPointRecWithMargin(pos, this->bd);
    if (!isCol)
    {
        //InputResolver::setSelectedHandler(nullptr);
        return;
    }
    std::vector<std::weak_ptr<IInputHandler>> handler = {shared_from_this()}; 
    InputResolver::setSelectedHandler(handler);
    Application::Show(GUIWindowType::ContextMenu);

}
static Vector2 posBeforeDrag;
static bool isFirst = true;
static bool isDragging = false;
static Vector2 dif;

static void UpdateConnection(Component* gate)
{
    auto circuit = CircuitController::getInstance()->getCircuit();

    // Re-route only the wires attached to the moved gate: the others keep their (possibly
    // hand-made) paths. Iterate backwards so removing a broken connection by index doesn't
    // shift the indices still to be visited.
    for (int i = static_cast<int>(circuit->connections.size()) - 1; i >= 0; i--)
    {
        const auto& c = circuit->connections[i];
        if (c->sourceGate.get() != gate && c->targetGate.get() != gate)
        {
            continue;
        }
        if (!CircuitElements::rerouteConnection(*c))
        {
            circuit->removeConnection(i);
        }
    }

}
static void ReducePhysicalWires(Component* gate)
{
    auto circuit = CircuitController::getInstance()->getCircuit();
    for (size_t i = 0; i < circuit->connections.size(); i++)
    {
        CircuitElements::Connection* c = circuit->connections[i].get();
        if (c->sourceGate.get() == gate || c->targetGate.get() == gate)
        {
            std::vector<unsigned int> indices_destroyed;
            for (int j = c->physCon.wires.size() - 1; j > 1; j--)
            {
                // Vector2 end = c->physCon.wires[j];
                Vector2 mid = c->physCon.wires[j - 1];
                Vector2 start = c->physCon.wires[j - 2];

                if (mid.x == start.x && mid.y == start.y)
                {
                    indices_destroyed.push_back(j - 1);
                }
            }
            for (size_t j = 0; j < indices_destroyed.size(); j++)
            {
                c->physCon.wires.erase(c->physCon.wires.begin() + indices_destroyed[j]);
            }
            indices_destroyed.clear();
            for (int j = c->physCon.wires.size() - 1; j > 1; j--)
            {
                Vector2 end = c->physCon.wires[j];
                Vector2 mid = c->physCon.wires[j - 1];
                Vector2 start = c->physCon.wires[j - 2];
                if ((mid.y == start.y && mid.y == end.y) ||
                    (mid.x == start.x && mid.x == end.x))
                {
                    indices_destroyed.push_back(j - 1);
                }
            }
            for (size_t j = 0; j < indices_destroyed.size(); j++)
            {
                c->physCon.wires.erase(c->physCon.wires.begin() + indices_destroyed[j]);
            }
        }
    }
}
void Component::OnDown(InputEvent& event)
{
    if(InputResolver::getSelectedHandler().size() != 1 )
    {
        return; 
    }
    if(!InputResolver::getSelectedHandler()[0].lock() )
    {
        return;
    }
    if (this == InputResolver::getSelectedHandler()[0].lock().get() && InputResolver::getDragMode() != DragMode::MarqueeSelecting)
    {
        Vector2 mousePos = {(float)event.pos.x, (float)event.pos.y};
        if (!isDragging)
        {
            if (RaylibExt::CheckCollisionPointRecWithMargin(mousePos, this->bd))
            {
                isDragging = true;
                dif = {this->bd.x - event.pos.x, this->bd.y - event.pos.y};
            }
            else
            {
                return;
            }
        }
        InputResolver::setDragMode(DragMode::DraggingSelection);
        event.consumed = true;
        Rectangle rec = {event.pos.x + dif.x, event.pos.y + dif.y, 0, 0};
        if (isFirst)
        {
            posBeforeDrag = {this->bd.x, this->bd.y};
            isFirst = false;
        }
        // A click without movement (e.g. toggling an input) must not touch any wire.
        if (rec.x != this->bd.x || rec.y != this->bd.y)
        {
            this->setPosition(rec.x, rec.y);
            UpdateConnection(this);
            ReducePhysicalWires(this);
        }
    }
}

void Component::OnRelease(const InputEvent& event)
{
    // Drag-to-connect: pressing on a pin starts a wire, releasing over another pin ends it.
    if (CircuitElements::ActiveWire::getInstance()->is_registered)
    {
        this->completeActiveWire({(float)event.pos.x, (float)event.pos.y});
        return;
    }
    // if only one selected. 
    if( InputResolver::getSelectedHandler().size() != 1)
    {
        return; 
    }
    if( !InputResolver::getSelectedHandler()[0].lock())
    {
        return; 
    }
    if (this == InputResolver::getSelectedHandler()[0].lock().get() )
    {
        if (!isDragging)
        {
            return;
        }
        InputResolver::setDragMode(DragMode::Normal);
        Rectangle rec = {(float)event.pos.x, (float)event.pos.y, 0, 0};
        Vector2 v = Utils::SnapToNearestGrid(rec);
        bool is_other_gate_exist = false;
        for (auto val : InputResolver::handlers)
        {
            if( !val.lock())
            {
                continue; 
            }
            if (auto handler = dynamic_cast<Component*>(val.lock().get()))
            {
                if (handler == this)
                {
                    continue;
                }
                // Check for overlap between the new gate's bounding box and the existing gate's
                // bounding box
                if (CheckCollisionRecs(this->bd, handler->bd))
                {
                    is_other_gate_exist = true;  // Overlap detected, grid is occupied
                    break;
                }
            }
        }
        if (is_other_gate_exist)
        {
            this->setPosition(posBeforeDrag.x, posBeforeDrag.y);
            UpdateConnection(this);
        }
        else
        {
            rec.x = v.x + dif.x;
            rec.y = v.y + dif.y;
            Vector2 snapped = Utils::SnapToNearestGrid(rec);
            if (snapped.x != posBeforeDrag.x || snapped.y != posBeforeDrag.y)
            {
                CircuitController::getInstance()->moveComponent(shared_from_this(), posBeforeDrag, snapped);
            }
            else
            {
                this->setPosition(posBeforeDrag.x, posBeforeDrag.y);  // a click: nothing moved
            }
        }
        isFirst = true;
        isDragging = false;
        ReducePhysicalWires(this);
    }
}
void Component::OnMove(const InputEvent& event)
{
    Vector2 mouse_pos = {(float)event.pos.x, (float)event.pos.y};
    if (!this->findPinAt(mouse_pos, this->hoveredPinIsOutput, this->hoveredPin))
    {
        this->hoveredPin = -1;
    }
    bool currently_hovered = RaylibExt::CheckCollisionPointRecWithMargin(mouse_pos, this->bd);
    if (currently_hovered && !this->is_hovered)
    {
        this->is_hovered = true;
    }
    else if (!currently_hovered && this->is_hovered)
    {
        this->is_hovered = false;
    }
}

void Component::OnEnter(const InputEvent& event)
{
    // update the circuit->hoveredGate with this object
    (void)event;
    const auto selected = InputResolver::getSelectedHandler();
    if (selected.size() != 1)
    {
        return;
    }
    if (this == selected[0].lock().get())
    {
        CircuitController::getInstance()->getCircuit()->hoveredGate = shared_from_this();
    }
}
void Component::OnExit(const InputEvent& event)
{
    (void)event;
    // update the circuit->hoveredGate with nullptr
}

void Component::OnKeyPress(const InputEvent& event)
{
    if (event.keyCode == KeyboardKey::KEY_DELETE)
    {
        std::vector<std::weak_ptr<IInputHandler>> handlers = InputResolver::getSelectedHandler(); 
        for (size_t i = 0; i < handlers.size(); i++)
        {
            if (this == handlers[i].lock().get())
            {
                this->m_mark_for_deletion = true; 
            }
        }
        CircuitController::getInstance()->removeComponent(this->shared_from_this());
    }
}

bool Component::findPinAt(const Vector2& point, bool& isOutput, int& index) const
{
    // Same reach as before (half of IN_OUT_INTERACTION plus the collision margin), but
    // measured from the pin centre and the nearest pin wins.
    const float reach = AppSettings::appSettings.IN_OUT_INTERACTION / 2 + RaylibExt::DEFAULT_COLLISION_MARGIN;
    float best = reach * reach;
    index = -1;
    auto consider = [&](const std::vector<Signal>& pins, bool outputs) {
        for (size_t i = 0; i < pins.size(); i++)
        {
            const float dx = point.x - pins[i].pos.x;
            const float dy = point.y - pins[i].pos.y;
            const float d2 = dx * dx + dy * dy;
            if (d2 <= best)
            {
                best = d2;
                index = static_cast<int>(i);
                isOutput = outputs;
            }
        }
    };
    consider(inputs, false);
    consider(outputs, true);
    return index >= 0;
}

bool Component::CheckMouseOnInOut(const Vector2& mousePosition,
                                    CircuitElements::Connection& connection)
{
    bool isOutput = false;
    int index = -1;
    if (!findPinAt(mousePosition, isOutput, index))
    {
        return false;
    }
    const Signal& pin = isOutput ? outputs[index] : inputs[index];
    connection.sourceGate = shared_from_this();
    connection.sourceLogic = pin.name;
    connection.physCon.wires.push_back(pin.pos);  // the pin itself: wires start/end on it
    return true;
}

const Texture2D& Component::getTexture() const 
{
    return m_texture;
}