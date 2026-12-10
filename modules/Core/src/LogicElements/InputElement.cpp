#include <core/LogicElements/InputElement.h>
#include <core/Util/RaylibExtensions.h>
#include <core/appSettings.h>
#include <core/Util/Utils.h>
#include <core/LogicElements/ComponentTextures.h>
#include <core/Application.h>

static_assert(!std::is_abstract<InputElement>::value, "InputElement is abstract!");

InputElement::InputElement(const std::string& logger_name)// Call base class constructor
:Component(logger_name)
{
    this->m_type = CircuitElements::ComponentType::INPUT_0;  // Set type to INPUT_0
    this->m_texture = LogicElements::compTexture_getTexture(CircuitElements::ComponentType::INPUT_0);
    //this->setPosition(0, 0);  // Initialize position
    //this->setInOutPositions();
}
void InputElement::setInOutPositions()
{
    // output
    // int no_of_grid_points = this->bd.width / AppSettings::appSettings.GRID_POINT_SIZE + 1;
    for (size_t i = 0; i < this->outputs.size(); i++)
    {
        float x = this->bd.x;
        float y = this->bd.y + (i * AppSettings::appSettings.SPACING_SIZE);
        this->outputs[i].pos = {x, y};
    }
}

void InputElement::OnLeftClick(const InputEvent& event)
{
    // Clicking the body toggles the value. Clicking the output pin starts a wire instead, and
    // while a wire is being drawn the click belongs to the wire.
    Vector2 pos = {event.pos.x, event.pos.y};
    bool isCol = RaylibExt::CheckCollisionPointRecWithMargin(pos, this->bd);
    auto activeWire = CircuitElements::ActiveWire::getInstance();
    CircuitElements::Connection probe;
    if (isCol && !activeWire->is_registered && !this->CheckMouseOnInOut(pos, probe))
    {
        bool isOne = this->m_type == CircuitElements::ComponentType::INPUT_1;
        this->m_type = isOne ? CircuitElements::ComponentType::INPUT_0 : CircuitElements::ComponentType::INPUT_1;
        this->m_texture = LogicElements::compTexture_getTexture(this->m_type);
        if (!this->outputs.empty())
        {
            this->outputs[0].val.assign(1, isOne ? SignalVal::SIGNAL_0 : SignalVal::SIGNAL_1);
        }
        this->notifyObservers();
    }
    // Selection, wire start / end: shared with every other component (goes through the
    // CircuitController so it is undoable).
    Component::OnLeftClick(event);
}
void InputElement::onInputChanged()
{
    this->evaluate();  // Automatically reevaluate when input changes
}

nlohmann::json InputElement::serialize() const
{
    nlohmann::json j;
    j["id"] = getID();
    j["type"] = getType();
    j["position"] = {{"x", getPosition().x}, {"y", getPosition().y}};
    j["inputs"] = this->getInputs();
    j["outputs"] = this->getOutputs();
    return j;
}
