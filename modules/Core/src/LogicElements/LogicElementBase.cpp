#include <core/LogicElements/LogicElementBase.h>
#include <core/Util/RaylibExtensions.h>

#include <core/Component.h>
#include <core/LogicElements/ComponentTextures.h>

#ifndef PROJECT_ROOT_DIR
#define PROJECT_ROOT_DIR "/path/to/project/root"  // Replace with the actual project root directory
#endif
#include <core/appSettings.h>

#include <core/Controls.h>
#include <core/Util/Utils.h>
#include <core/Application.h>
#include <core/JsonSerializer.h>

namespace LogicElements
{
    LogicGate::LogicGate(CircuitElements::ComponentType componentType,const std::string& logger_name)
     :Component(logger_name)
    {
        this->m_type = componentType;
        // type = CircuitElements::ComponentType;
        m_texture = compTexture_getTexture(componentType);
        m_logger.info("LogicGate created as type: " + std::to_string(static_cast<int>(m_type)));
    }

    LogicGate::~LogicGate()
    {
        m_logger.info("LogicGate destroyed.");
        // UnloadTexture(m_texture);
    }

    void LogicGate::setInOutPositions()
    {
        // output
        // int no_of_grid_points = this->bd.width / AppSettings::appSettings.GRID_POINT_SIZE + 1;
        for (size_t i = 0; i < this->inputs.size(); i++)
        {
            float x = this->bd.x;
            float y = this->bd.y + (i * AppSettings::appSettings.SPACING_SIZE);
            this->inputs[i].pos = {x, y};
        }
        if (!this->outputs.empty())
        {
            this->outputs[0].pos = {this->bd.x + this->bd.width, this->bd.y + this->bd.height / 2};
        }
    }


    void LogicGate::onInputChanged()
    {
        this->evaluate();  // Automatically reevaluate when input changes
    }

nlohmann::json LogicGate::serialize() const {
    nlohmann::json j;
    j["id"] = getID();
    j["type"] = getType();
    j["position"] = {{"x", getPosition().x}, {"y", getPosition().y}};
    j["inputs"] = getInputs();
    j["outputs"] = getOutputs();
    return j;
}

}  // namespace LogicElements