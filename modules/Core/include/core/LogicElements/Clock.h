#pragma once
#include <core/Component.h>
#include <chrono>
class Clock :  public Component 
{
    public:
        Clock(const std::string& name, unsigned int tickRate );
        //void tick(); // Pure virtual function to be implemented by derived classes
        void reset(); // Pure virtual function to reset the clock
        void evaluate() override; // Override the evaluate function to implement clock behavior
        nlohmann::json serialize() const override;
        void onInputChanged() override;
        unsigned int getTickRate() const { return tick_rate; }

    private:
        unsigned int tick_rate; // The rate at which the clock ticks, in Hz
        unsigned int ns; // nanoseconds to wait
        std::chrono::steady_clock::time_point lastTime; // per-clock, not shared between clocks
        void setInOutPositions() override;
};