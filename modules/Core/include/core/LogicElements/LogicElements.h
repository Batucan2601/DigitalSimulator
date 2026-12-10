#ifndef LOGIC_ELEMENTS_H
#define LOGIC_ELEMENTS_H

#include <core/ClassLogger.h>
#include <core/LogicElements/LogicElementBase.h>
#include <core/appSettings.h>
#include "raylib.h"

#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace CircuitElements
{
    struct HoveringWire
    {
        bool is_hovering;
        Vector2 pos;
    };
    struct PhysicalConnection
    {
        std::vector<Vector2> wires;
    };
    class Connection : public IInputHandler , public std::enable_shared_from_this<Connection>
    {
      public:
        std::shared_ptr<Component> sourceGate;
        std::string sourceLogic;
        std::shared_ptr<Component> targetGate;
        std::string targetLogic;
        PhysicalConnection physCon;
        HoveringWire hovering{
            false,
            {0.0f, 0.0f}};  // when this variable is uninitialized, it
                            // causes a crash when rendering the is_hovering wires in the circuit
        Circuit* circuit = nullptr;
        bool is_connected = false;
        void OnInputEvent(InputEvent& event) override;
        void OnLeftClick(const InputEvent& event);
        void OnRightClick(const InputEvent& event);
        void OnMove(const InputEvent& event);
    };
    class ActiveWire : public IInputHandler, public std::enable_shared_from_this<ActiveWire>
    {
      public:
          Vector2 start{0.0f, 0.0f};
          Vector2 end{0.0f, 0.0f};
          bool is_registered = false;

          void OnInputEvent(InputEvent& event) override;

          static std::shared_ptr<ActiveWire> getInstance() {
              static std::shared_ptr<ActiveWire> instance(new ActiveWire());
              return instance;
          }

      private:
          ActiveWire() = default;  // force singleton usage
          void OnMove(const InputEvent& event);
          void OnLeftClick(const InputEvent& event);
          void OnRightClick(const InputEvent& event);
    };
    struct SelectedWires
    {
        std::vector<Vector2> selected_wires;
        Vector2 wire_hovering;
    };
    // Recomputes the wire path of a connection from its source output to its target input.
    // Returns false if the connection is broken (missing gate or pin).
    bool rerouteConnection(Connection& connection);

    class Circuit
    {
      public:
        Circuit(std::string& logger_name) : m_logger(logger_name)
        {
            this->hoveredGate = nullptr;
            this->connections.reserve(1000);
            this->active_wire = ActiveWire::getInstance();
        }
        void addGate(std::shared_ptr<Component> gate);
        void addConnection(std::shared_ptr<Component> sourceGate,
                           const std::string& sourceOutput,
                           std::shared_ptr<Component> targetGate,
                           const std::string& targetInput);

        void evaluate();
        int giveNewId();
        bool removeConnection(int index);
        bool removeConnection(Connection* con);
        ClassLogger m_logger;

        std::vector<std::shared_ptr<Component>> gates;
        // std::shared_ptr<std::vector<LogicElements::LogicGate> gates;
        std::vector<std::shared_ptr<Connection>> connections;
        // TODO
        // this might be moved to a better data structure
        std::shared_ptr<ActiveWire> active_wire;
        SelectedWires selected_wires;

        bool is_GUIdragdropped = false;
        bool is_GUIdragdragging = false;
        std::shared_ptr<Component> hoveredGate;
        std::string file_path; 
        int id = 0;  // next id handed out by giveNewId()
        private:
        void removeComponent();
        bool m_reportedUnstable = false;
    };

}  // namespace CircuitElements

#endif  // LOGIC_ELEMENTS_H
