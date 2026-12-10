#include <core/LogicElements/Clock.h>
#include <core/appSettings.h>
#include <chrono>
#include <core/LogicElements/ComponentTextures.h>
Clock::Clock(const std::string& name, unsigned int tickRate)
    : Component(name), tick_rate(tickRate == 0 ? 1 : tickRate),
      lastTime(std::chrono::steady_clock::now())
{
    m_logger.info("Clock created with name: " + name + " and tick rate: " + std::to_string(tickRate));
    ns = 1000000000u / tick_rate;
    Signal Clk("clk", SignalVal::SIGNAL_0);
    this->bd.width = 70; 
    this->bd.height = 120; 
    this->outputs.push_back(Clk); // Add output signal for clock
    Signal Reset("reset", SignalVal::SIGNAL_0);
    this->inputs.push_back(Reset); // Add reset input signal
    this->m_texture = LogicElements::compTexture_getTexture(CircuitElements::ComponentType::CLK);
    this->m_type = CircuitElements::ComponentType::CLK; // Set type to CLK
    setInOutPositions();

}
void Clock::evaluate()
{
    using namespace std::chrono;

    auto currentTime = steady_clock::now();
    auto elapsed = duration_cast<nanoseconds>(currentTime - lastTime);

    if (elapsed.count() >= static_cast<long long>(ns))
    {
        if (!this->outputs.empty())
        {
            this->outputs[0].val = signal_not(this->outputs[0].val); // Toggle signal
        }
        lastTime = currentTime;
    }
}

void Clock::setInOutPositions()
{
    // output
    // int no_of_grid_points = this->bd.width / AppSettings::appSettings.GRID_POINT_SIZE + 1;
    for (size_t i = 0; i < this->outputs.size(); i++)
    {
        float x = this->bd.x;
        float y = this->bd.y + (i * AppSettings::appSettings.SPACING_SIZE);
        this->outputs[i].pos = {x, y};
    }
    //reset
    if (this->inputs.empty())
    {
        return;
    }
    float x = this->bd.x + AppSettings::appSettings.SPACING_SIZE;
    float y = this->bd.y;
    this->inputs[0].pos = {x, y};  // Reset input positions
    
}
void Clock::reset()
{
    std::fill(this->outputs[0].val.begin(), this->outputs[0].val.end(),SignalVal::SIGNAL_0);
}

nlohmann::json Clock::serialize() const {
    nlohmann::json j;
    j["id"] = getID();
    j["type"] = getType();
    j["position"] = {{"x", getPosition().x}, {"y", getPosition().y}};
    //j["inputs"] = getInputs();
    //j["outputs"] = getOutputs();
    return j;
}

void Clock::onInputChanged()
{
    this->evaluate();  // Automatically reevaluate when input changes
}