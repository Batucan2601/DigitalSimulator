#include <core/LogicElements/OutputElement.h>
#include <core/LogicElements/ComponentTextures.h>

static_assert(!std::is_abstract<OutputElement>::value, "OutputElement is abstract!");

OutputElement::OutputElement(const std::string& logger_name) : Component(logger_name)
{
    this->m_type = CircuitElements::ComponentType::OUTPUT;
    this->m_texture = LogicElements::compTexture_getTexture(CircuitElements::ComponentType::OUTPUT);
    this->inputs.push_back(Signal("In"));
    setInOutPositions();
}

void OutputElement::setInOutPositions()
{
    // Single input on the middle of the left edge.
    for (size_t i = 0; i < this->inputs.size(); i++)
    {
        this->inputs[i].pos = {this->bd.x, this->bd.y + this->bd.height / 2};
    }
}

SignalVal OutputElement::getValue() const
{
    if (this->inputs.empty() || this->inputs[0].val.empty())
    {
        return SignalVal::SIGNAL_Z;
    }
    return this->inputs[0].val[0];
}

void OutputElement::onInputChanged()
{
    // Nothing to compute: the value is read straight from the input when drawing.
}

nlohmann::json OutputElement::serialize() const
{
    nlohmann::json j;
    j["id"] = getID();
    j["type"] = getType();
    j["name"] = m_name;
    j["position"] = {{"x", getPosition().x}, {"y", getPosition().y}};
    j["inputs"] = this->getInputs();
    return j;
}
