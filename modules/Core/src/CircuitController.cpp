#include <core/CircuitController.h>

CircuitController::CircuitController(std::string logger_name)
    : circuit(std::make_shared<CircuitElements::Circuit>(logger_name)),
      undoManager(std::make_unique<Command::UndoManager>()),
      multiSelection(std::make_shared<SelectionTool>(circuit))
{
}

SP_Circuit CircuitController::getCircuit() const
{
    return circuit;
}
std::shared_ptr<SelectionTool> CircuitController::getMultiSelector() const
{
    return multiSelection;
}
void CircuitController::setCircuit(SP_Circuit newCircuit)
{
    if (this->circuit && this->circuit != newCircuit)
    {
        // The old circuit's gates and wires must stop receiving input events, otherwise they
        // keep reacting to clicks as invisible "ghost" components.
        for (const auto& gate : this->circuit->gates)
        {
            InputResolver::UnregisterHandler(gate);
        }
        for (const auto& con : this->circuit->connections)
        {
            InputResolver::UnregisterHandler(con);
        }
        auto activeWire = CircuitElements::ActiveWire::getInstance();
        if (activeWire->is_registered)
        {
            activeWire->is_registered = false;
            InputResolver::UnregisterHandler(activeWire);
        }
        InputResolver::setSelectedHandler({});
        // Commands hold pointers into the old circuit; they make no sense for the new one.
        undoManager->clear();
    }
    this->circuit = newCircuit;
    multiSelection->setCircuit(newCircuit);
    this->circuit->m_logger.info("Circuit set in CircuitController.");
}


void CircuitController::addComponent(std::shared_ptr<Component> component)
{
    if (component)
    {
        //circuit->addGate(component);
        undoManager->execute(std::make_unique<Command::AddComponentCommand>(circuit, component));
    }
}

void CircuitController::addConnection( std::shared_ptr<Component> srcComp,
        std::shared_ptr<Component> targetComp, std::string sourceString , std::string targetString)
{
    undoManager->execute(std::make_unique<Command::AddConnectionCommand>(circuit , srcComp, targetComp , sourceString,
    targetString));
}
void CircuitController::removeComponent(std::shared_ptr<Component> component)
{
    if (component && component->m_mark_for_deletion)
    {
        undoManager->execute(std::make_unique<Command::RemoveComponentCommand>(circuit, component));
        component->m_mark_for_deletion = false;
    }
}

void CircuitController::removeConnection( std::shared_ptr<CircuitElements::Connection> connection)
{
    if (!connection)
    {
        return;
    }
    auto removeCommand = std::make_unique<Command::RemoveConnectionCommand>(circuit, connection);
    undoManager->execute(std::move(removeCommand));
}


void CircuitController::moveComponent(std::shared_ptr<Component> component, Vector2 oldPosition, Vector2 newPosition)
{
    if (component)
    {
        // Create a command to move the component
        undoManager->execute(
            std::make_unique<Command::MoveComponentCommand>(circuit, component, oldPosition, newPosition));
    }
}

void CircuitController::setLoadedCircuit(SP_Circuit loadedCircuit) 
{
          this->setCircuit(loadedCircuit);
}

void CircuitController::OnKeyPress(const InputEvent& event)
{
    if (event.keyState != KeyboardEvent::KeyPress || !event.ctrl)
    {
        return;
    }
    // Ctrl+Z undo; Ctrl+Y or Ctrl+Shift+Z redo (Cmd instead of Ctrl on macOS).
    bool redo = event.keyCode == KeyboardKey::KEY_Y ||
                (event.keyCode == KeyboardKey::KEY_Z && event.shift);
    if (event.keyCode == KeyboardKey::KEY_Z && !redo)
    {
        undoManager->undo();
        circuit->m_logger.info("Undo last action.");
    }
    else if (redo)
    {
        undoManager->redo();
        circuit->m_logger.info("Redo last action.");
    }
}


void CircuitController::OnInputEvent( InputEvent& event)
{
    if (event.type == InputType::Keyboard)
    {
        OnKeyPress(event);
    }
}
