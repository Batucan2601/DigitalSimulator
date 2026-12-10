#include <core/JsonSerializer.h>
#include <core/LogicElements/logicElementFactory.h>
#include <core/CircuitController.h>
#include <core/LogicElements/ComponentTextures.h>
#include <core/SubCircuit.h>
#include <core/LogicElements/Clock.h>

namespace
{
    ClassLogger& serializerLogger()
    {
        static ClassLogger logger("JsonSerializer");
        return logger;
    }

    // Replaces a pin list with the one stored in the file (pins can be renamed, added or
    // removed in the properties panel). Pin positions are recomputed by setPosition().
    void loadSignals(const json& array, std::vector<Signal>& pins)
    {
        if (!array.is_array() || array.empty())
        {
            return;  // keep the factory defaults
        }
        pins.clear();
        for (const auto& signalJson : array)
        {
            pins.push_back(signalJson.get<Signal>());
        }
    }

    std::shared_ptr<Component> createFromJson(const json& gateJson)
    {
        auto type = gateJson.at("type").get<CircuitElements::ComponentType>();
        std::string name = gateJson.value("name", std::string("gate"));
        std::shared_ptr<Component> gate;
        if (type == CircuitElements::ComponentType::CLK && gateJson.contains("tickRate"))
        {
            gate = LogicElements::LogicElementFactory::createClock(name, gateJson["tickRate"].get<unsigned int>());
        }
        else
        {
            gate = LogicElements::LogicElementFactory::createComponent(type, name);
        }
        gate->m_name = gateJson.value("name", gate->m_name);
        if (auto input = std::dynamic_pointer_cast<InputElement>(gate))
        {
            // createInput() always starts at 0; restore the saved state (INPUT_0 / INPUT_1).
            if (type == CircuitElements::ComponentType::INPUT_0 || type == CircuitElements::ComponentType::INPUT_1)
            {
                input->m_type = type;
                input->m_texture = LogicElements::compTexture_getTexture(type);
            }
        }
        if (gateJson.contains("inputs"))
        {
            loadSignals(gateJson["inputs"], gate->inputs);
        }
        if (gateJson.contains("outputs"))
        {
            loadSignals(gateJson["outputs"], gate->outputs);
        }
        gate->setPosition(gateJson.at("position").at("x").get<float>(),
                          gateJson.at("position").at("y").get<float>());
        return gate;
    }
}  // namespace

// Builds a new circuit from a file. Does not touch the CircuitController: the caller decides
// whether the result becomes the active circuit or e.g. the inside of a subcircuit.
// Components are registered with the InputResolver by the factory.
SP_Circuit jsonparser_loadCircuit(const std::string& filePath)
{
    std::string logger_name = "LoadedCircuit";
    auto circuit = std::make_shared<CircuitElements::Circuit>(logger_name);

    std::ifstream file(filePath);
    if (!file.is_open())
    {
        serializerLogger().error("Could not open file for loading: " + filePath);
        return circuit;  // empty circuit
    }

    json j;
    try
    {
        file >> j;
    }
    catch (const json::exception& e)
    {
        serializerLogger().error("Invalid circuit file " + filePath + ": " + e.what());
        return circuit;
    }

    circuit->file_path = filePath;
    std::unordered_map<int, std::shared_ptr<Component>> gateMap;  // file id -> component

    try
    {
        for (const char* section : {"gates", "inputs"})
        {
            if (!j.contains(section))
            {
                continue;
            }
            for (const auto& gateJson : j[section])
            {
                auto gate = createFromJson(gateJson);
                gateMap[gateJson.at("id").get<int>()] = gate;
                circuit->addGate(gate);
            }
        }

        if (j.contains("connections"))
        {
            for (const auto& connJson : j["connections"])
            {
                auto source = gateMap.find(connJson.at("sourceGate").get<int>());
                auto target = gateMap.find(connJson.at("targetGate").get<int>());
                if (source == gateMap.end() || target == gateMap.end())
                {
                    serializerLogger().warning("Skipping connection to an unknown component.");
                    continue;
                }
                circuit->addConnection(source->second, connJson.at("sourceLogic").get<std::string>(),
                                       target->second, connJson.at("targetLogic").get<std::string>());
                auto& conn = circuit->connections.back();
                conn->physCon.wires = connJson.value("wires", std::vector<Vector2>{});
                if (conn->physCon.wires.size() < 2)
                {
                    // No drawable path in the file (hand-written or older file): route it
                    // between the pins, as dragging a gate does.
                    CircuitElements::rerouteConnection(*conn);
                }
                conn->is_connected = true;
                InputResolver::RegisterHandler(conn);
            }
        }
    }
    catch (const json::exception& e)
    {
        serializerLogger().error("Malformed circuit file " + filePath + ": " + e.what());
        // Don't leave half-loaded components reacting to input.
        for (const auto& gate : circuit->gates)
        {
            InputResolver::UnregisterHandler(gate);
        }
        for (const auto& con : circuit->connections)
        {
            InputResolver::UnregisterHandler(con);
        }
        return std::make_shared<CircuitElements::Circuit>(logger_name);
    }
    return circuit;
}

void jsonparser_saveCircuit( CircuitElements::Circuit& circuit, const std::string& filePath)
{
    json j;
    json gatesArray = json::array();
    json inputsArray = json::array();
    for (const auto& gate : circuit.gates)
    {
        if (auto inputElem = std::dynamic_pointer_cast<InputElement>(gate))
        {
            json gateJson;
            to_json(gateJson, *inputElem);
            inputsArray.push_back(gateJson);
        }
        else if (std::dynamic_pointer_cast<SubcircuitComponent>(gate))
        {
            serializerLogger().warning("Saving subcircuits is not supported yet; '" + gate->m_name +
                                       "' is not saved.");
        }
        else
        {
            // Logic gates, clocks, muxes: same layout, recreated through the factory by type.
            json gateJson{{"id", gate->getID()},
                          {"type", gate->getType()},
                          {"name", gate->m_name},
                          {"position", {{"x", gate->getPosition().x}, {"y", gate->getPosition().y}}},
                          {"inputs", gate->getInputs()},
                          {"outputs", gate->getOutputs()}};
            if (auto clock = std::dynamic_pointer_cast<Clock>(gate))
            {
                gateJson["tickRate"] = clock->getTickRate();
            }
            gatesArray.push_back(gateJson);
        }
    }

    j["gates"] = gatesArray;
    j["inputs"] = inputsArray;
    json connectionsArray = json::array();
    for (const auto& conn : circuit.connections)
    {
        if (!conn->is_connected || !conn->sourceGate || !conn->targetGate)
        {
            continue;  // wire still being drawn
        }
        json connJson;
        to_json(connJson, *conn);
        connectionsArray.push_back(connJson);
    }
    j["connections"] = connectionsArray;

    std::ofstream file(filePath);
    if (!file.is_open())
    {
        serializerLogger().error("Could not open file for saving: " + filePath);
        return;
    }
    file << j.dump(4);
    circuit.file_path = filePath;
}

void to_json(json& j, const LogicElements::LogicGate& gate)
{
    j = json{{"id", gate.getID()},  // Store ID
                {"type", gate.getType()},
                {"name", gate.m_name},
                {"position", {{"x", gate.getPosition().x}, {"y", gate.getPosition().y}}},
                {"inputs", gate.getInputs()},
                {"outputs", gate.getOutputs()}};
}
void to_json(json& j, const InputElement& gate)
{
    j = json{{"id", gate.getID()},  // Store ID
                {"name", gate.m_name},
                {"type", gate.getType()},
                {"position", {{"x", gate.getPosition().x}, {"y", gate.getPosition().y}}},
                {"outputs", gate.getOutputs()}};
} 

void to_json(json& j, const Vector2& v)
{
    j = json{{"x", v.x}, {"y", v.y}};
}
void from_json(const json& j, Vector2& v)
{
    v.x = j.at("x").get<float>();
    v.y = j.at("y").get<float>();
}
void to_json(json& j, const CircuitElements::Connection& conn)
{
    j = json{
        {"sourceGate", conn.sourceGate ? conn.sourceGate->getID() : -1},  // Save gate ID
        {"sourceLogic", conn.sourceLogic},
        {"targetGate", conn.targetGate ? conn.targetGate->getID() : -1},  // Save gate ID
        {"targetLogic", conn.targetLogic},
        {"wires", conn.physCon.wires}  // Save wire positions
    };
}

void to_json(json& j, const Signal& signal)
{
    j = json{{"name", signal.name},
                {"val", signal.val},
                {"type", signal.type},
                {"position", {{"x", signal.pos.x}, {"y", signal.pos.y}}}};
}

void from_json(const json& j, Signal& signal)
{
    signal.name = j.at("name").get<std::string>();
    signal.val = j.value("val", std::vector<SignalVal>{SignalVal::SIGNAL_Z});
    signal.type = j.value("type", SignalType::INTERNAL);
    // "position" is not read back: pin positions are derived from the owning gate's position
    // (and older files may contain null there).
}
