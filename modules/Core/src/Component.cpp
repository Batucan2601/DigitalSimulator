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
    InputResolver::handlers;  // I do not really know what thefuck that is about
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
    bool isCol = RaylibExt::CheckCollisionPointRecWithMargin(pos, this->bd);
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
            circuit->active_wire->getInstance()->is_registered = true;
            circuit->active_wire->getInstance()->start = pos;
            circuit->active_wire->getInstance()->end = pos;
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
    // check if a connection already selected.
    if( InputResolver::getSelectedHandler().size() != 1 )
    {
        return;
    }
    if(!InputResolver::getSelectedHandler()[0].lock() )
    {
        return;
    }
    if (auto handler =
            dynamic_cast<CircuitElements::Connection*>(InputResolver::getSelectedHandler()[0].lock().get()))
    {
        if (this->is_connection_clicked(pos, possibleConnection))
        {

            // the source should be output
            // the target should be an input
            bool is_output = false;
            bool is_input = false;
            for (size_t i = 0; i < handler->sourceGate->outputs.size(); i++)
            {
                if (handler->sourceGate->outputs[i].name == handler->sourceLogic)
                {
                    is_output = true;
                    break;
                }
            }
            for (size_t i = 0; i < possibleConnection.sourceGate->inputs.size(); i++)
            {
                if (possibleConnection.sourceGate->inputs[i].name ==
                    possibleConnection.sourceLogic)
                {
                    is_input = true;
                    break;
                }
            }
            if (is_output != is_input)  // if one is true one is false
            {
                return;
            }
            handler->targetGate = possibleConnection.sourceGate;
            handler->targetLogic = possibleConnection.sourceLogic;
            handler->is_connected = true;
            if (!is_output && !is_input)
            {
                std::shared_ptr<Component> temp_ptr = std::static_pointer_cast<Component>(handler->sourceGate);
                handler->sourceGate = handler->targetGate;
                handler->targetGate = temp_ptr;

                std::string temp_str = handler->sourceLogic;
                handler->sourceLogic = handler->targetLogic;
                handler->targetLogic = temp_str;
            }
            InputResolver::RegisterHandler(circuit->connections[circuit->connections.size() - 1]);
        }
    }
    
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
Vector2 dif;

void UpdateConnection(Component* gate)
{
    (void) gate; 
    auto controller = CircuitController::getInstance();
    auto circuit = CircuitController::getInstance()->getCircuit();

    std::vector<int> toBeDeletedIndices; //delete problematic indices
    for (size_t i = 0; i < circuit->connections.size(); i++)
    {
        CircuitElements::Connection* c = circuit->connections[i].get();
        if( c->sourceGate == nullptr || c->targetGate == nullptr)
        {
            toBeDeletedIndices.push_back(i);        
            continue; 
        }
        int outputIndex = c->sourceGate->getOutputByName(c->sourceLogic);
        int inputIndex = c->targetGate->getInputByName(c->targetLogic);
        if( outputIndex == -1 || inputIndex == -1 )
        {
            toBeDeletedIndices.push_back(i);        
            continue; 
        }
        Vector2 posStart = c->sourceGate->outputs[outputIndex].pos;
        Vector2 posEnd = c->targetGate->inputs[inputIndex].pos;
        Vector2 pos  = Controls::Generate_straight_lines(posStart , posEnd);
        c->physCon.wires = std::vector<Vector2>{posStart , pos , posEnd};
    }
    for (int i = toBeDeletedIndices.size()-1; i > 0; i--)
    {
        circuit->removeConnection(circuit->connections[toBeDeletedIndices[i]].get());
    }
    
}
void ReducePhysicalWires(Component* gate)
{
    auto controller = CircuitController::getInstance();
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
        this->setPosition(rec.x, rec.y);
        if (isFirst)
        {
            posBeforeDrag = {rec.x, rec.y};
            isFirst = false;
        }
        // check the connections and their endpoints
        UpdateConnection(this);
        ReducePhysicalWires(this);
    }
}

void Component::OnRelease(const InputEvent& event)
{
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
            Vector2 v = Utils::SnapToNearestGrid(rec);
            CircuitController::getInstance()->moveComponent( shared_from_this(), posBeforeDrag, v);
        }
        isFirst = true;
        isDragging = false;
        ReducePhysicalWires(this);
    }
}
void Component::OnMove(const InputEvent& event)
{
    Vector2 mouse_pos = {(float)event.pos.x, (float)event.pos.y};
    CircuitElements::Connection temp;
    if (CheckMouseOnInOut(mouse_pos, temp))
    {
        // this should change the input color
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
    
    
    if(!InputResolver::getSelectedHandler()[0].lock() )
    {
        return; 
    }
    if (this == InputResolver::getSelectedHandler()[0].lock().get() &&
        InputResolver::getSelectedHandler().size() == 1 )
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

bool Component::CheckMouseOnInOut(const Vector2& mousePosition,
                                    CircuitElements::Connection& connection)
{
    std::shared_ptr<Component> itself = shared_from_this();
    Rectangle rec;
    for (size_t i = 0; i < inputs.size(); i++)
    {
        rec.x = inputs[i].pos.x - AppSettings::appSettings.IN_OUT_RECT_WIDTH;
        rec.y = inputs[i].pos.y - AppSettings::appSettings.IN_OUT_RECT_WIDTH;
        rec.width = AppSettings::appSettings.IN_OUT_INTERACTION;
        rec.height = AppSettings::appSettings.IN_OUT_INTERACTION;
        if (RaylibExt::CheckCollisionPointRecWithMargin(mousePosition, rec))
        {
            connection.sourceGate = itself;
            connection.sourceLogic = inputs[i].name;
            Vector2 pos = {rec.x, rec.y};
            connection.physCon.wires.push_back(pos);
            return true;
        }
    }
    for (size_t i = 0; i < outputs.size(); i++)
    {
        rec.x = outputs[i].pos.x - AppSettings::appSettings.IN_OUT_RECT_WIDTH;
        rec.y = outputs[i].pos.y - AppSettings::appSettings.IN_OUT_RECT_WIDTH;
        rec.width = AppSettings::appSettings.IN_OUT_INTERACTION;
        rec.height = AppSettings::appSettings.IN_OUT_INTERACTION;
        if (RaylibExt::CheckCollisionPointRecWithMargin(mousePosition, rec))
        {
            connection.sourceGate = itself;
            connection.sourceLogic = outputs[i].name;
            Vector2 pos = {rec.x, rec.y};
            connection.physCon.wires.push_back(pos);
            return true;
        }
    }
    return false;
}

const Texture2D& Component::getTexture() const 
{
    return m_texture;
}