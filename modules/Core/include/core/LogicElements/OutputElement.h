#pragma once
#include <core/Component.h>
#include <core/JsonSerializer.h>

// Output probe ("LED"): one input pin, no outputs. Shows the value on its input, so the
// result of a circuit can be read without following wires.
class OutputElement : public Component
{
  public:
    OutputElement(const std::string& logger_name);
    void onInputChanged() override;
    nlohmann::json serialize() const override;
    SignalVal getValue() const;  // first bit of the input; Z while nothing drives it

  private:
    void setInOutPositions() override;
};
