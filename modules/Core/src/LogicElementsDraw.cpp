#include <core/LogicElementsDraw.h>
#include <core/Util/RaylibExtensions.h>
#include <core/appSettings.h>
#include "raylib.h"

#include <algorithm>
#include <chrono>  // High precision timing
#include <iostream>
#include <core/Util/Utils.h>
#include <core/SubCircuit.h>
#include <core/LogicElements/OutputElement.h>


namespace LogicElementsDraw
{
    void DrawErrorComponent()
    {
        std::shared_ptr<CircuitElements::Circuit> circuit = CircuitController::getInstance()->getCircuit(); 
        for(int i = 0; i < (int)circuit->gates.size() ; i++ )
        {
            bool isUniqueI = Utils::CheckInputUnique(circuit->gates[i].get());
            bool isUniqueN = Utils::CheckNameUnique(circuit->gates[i].get());
            bool isUniqueO = Utils::CheckOutputUnique(circuit->gates[i].get());
            if( !(isUniqueI && isUniqueN && isUniqueO)  )
            {
                DrawRectangleLinesEx(circuit->gates[i]->bd, 1.0f, RED);
            }

        } 
    }
    void DrawSelected()
    {
        const auto handlers = InputResolver::getSelectedHandler();
        if (handlers.empty()) return;

        for ( int i = 0; i < (int)handlers.size(); i++)
        {
            if(!handlers[i].lock())
            {
                continue;
            }
            IInputHandler* h = handlers[i].lock().get();
            // Components (have a Rectangle bd)
            if (auto* comp = dynamic_cast<Component*>(h))
            {
                // Draw with float-safe API
                DrawRectangleLinesEx(comp->bd, 1.0f, GREEN);
                continue;
            }

            // (Optional) highlight wires too
            if (auto* con = dynamic_cast<CircuitElements::Connection*>(h))
            {
                // Example: draw the connection’s wire segments if you want
                for (size_t i = 1; i < con->physCon.wires.size(); ++i)
                {
                    const Vector2 a = con->physCon.wires[i-1];
                    const Vector2 b = con->physCon.wires[i];
                    DrawLineV(a, b, GREEN);
                }
                continue;
            }

            if (auto* aw = dynamic_cast<CircuitElements::ActiveWire*>(h))
            {
                if (aw->is_registered) DrawLineV(aw->start, aw->end, GREEN);
                continue;
            }

            // else: unknown handler type; ignore or log
        }
    }

    void DrawGateElement(const std::shared_ptr<Component> gate)
    {
        const Rectangle& bd = gate->bd;  // Bounding box of the gate
        float bd_width = bd.width;
        float bd_height = bd.height;

        Texture texture = gate->m_texture;

        Rectangle source = {0, 0, (float)texture.width, (float)texture.height};
        Rectangle dest = {bd.x, bd.y, bd_width, bd_height};
        Vector2 origin = {0, 0};  // Top-left corner as origin

        DrawTexturePro(gate->m_texture, source, dest, origin, 0.0f, WHITE);
    }

    // Output probe: a lamp that shows the value on its input (1 green, 0 dark, X purple,
    // ? while nothing drives it).
    static void DrawOutputElement(const OutputElement& output)
    {
        const Rectangle& bd = output.bd;
        const Vector2 center = {bd.x + bd.width / 2, bd.y + bd.height / 2};
        const float radius = std::min(bd.width, bd.height) * 0.3f;

        Color fill = LIGHTGRAY;
        Color textColor = DARKGRAY;
        const char* text = "?";
        switch (output.getValue())
        {
            case SignalVal::SIGNAL_0: fill = DARKGRAY; textColor = WHITE; text = "0"; break;
            case SignalVal::SIGNAL_1: fill = GREEN; textColor = BLACK; text = "1"; break;
            case SignalVal::SIGNAL_X: fill = PURPLE; textColor = WHITE; text = "X"; break;
            case SignalVal::SIGNAL_Z: break;
        }
        // Lead from the input pin to the lamp.
        DrawLineEx({bd.x, center.y}, {center.x - radius, center.y}, 3.0f, BLACK);
        DrawCircleV(center, radius, fill);
        DrawRing(center, radius - 2.0f, radius, 0.0f, 360.0f, 36, BLACK);
        const int fontSize = static_cast<int>(radius);
        DrawText(text, static_cast<int>(center.x) - MeasureText(text, fontSize) / 2,
                 static_cast<int>(center.y) - fontSize / 2, fontSize, textColor);
    }

    void DrawSubCircuit(const std::shared_ptr<SubcircuitComponent> subcircuit)
    {
         const Rectangle& bd = subcircuit->bd;  // Bounding box of the gate
        float bd_width = bd.width;
        float bd_height = bd.height;

        Texture texture = subcircuit->m_texture;

        Rectangle source = {0, 0, (float)texture.width, (float)texture.height};
        Rectangle dest = {bd.x, bd.y, bd_width, bd_height};
        Vector2 origin = {0, 0};  // Top-left corner as origin
        DrawTexturePro(subcircuit->m_texture, source, dest, origin, 0.0f, WHITE);

    }
    void DrawComponentName(std::shared_ptr<Component> comp)
    {
        DrawText(comp->m_name.c_str(), comp->bd.x + comp->bd.width/4, comp->bd.y, 10, BLACK);
        //DrawTextEx(Font font, const char *text, Vector2 position, float fontSize, float spacing, Color tint)    
    }
    static void DrawHoveredPin(const Component& gate);
    void DrawCircuit( std::shared_ptr<CircuitController> circuitController)
    {
        // auto start = std::chrono::high_resolution_clock::now();  // ✅ Start timing
        // auto end = std::chrono::high_resolution_clock::now();  // ✅ End timing
        // double elapsed = std::chrono::duration<double, std::milli>(end - start).count();
        // std::cout << "Time taken to draw gate: " << elapsed << " ms" << std::endl;
        SP_Circuit circuit = circuitController->getCircuit();
        
        DrawSelected();
        circuitController->getMultiSelector()->DrawOverlay();        
        DrawErrorComponent();
        //SP_Circuit circuit = ; 
        // 1 - Draw gates
        for (size_t i = 0; i < circuit->gates.size(); i++)
        {
            const auto& gate = circuit->gates[i];  // Access the gate

            if (AppSettings::appSettings.isDrawingBoundaryBox)
            {
                DrawBoundaryBox(gate);
            }
            if( AppSettings::appSettings.isShownNames)
            {
                DrawComponentName(gate);
            }
            if (auto output = std::dynamic_pointer_cast<OutputElement>(gate))
            {
                DrawOutputElement(*output);
            }
            else
            {
                DrawGateElement(gate);
            }
            DrawInOut(gate);
        }

        // 2 - Draw connections
        for (size_t i = 0; i < circuit->connections.size(); i++)
        {
            if (circuit->connections[i].get()->physCon.wires.size() == 0)
            {
                continue;
            }
            
            for (size_t j = 0; j < circuit->connections[i].get()->physCon.wires.size() - 1; j++)
            {
                Vector2 start = circuit->connections[i].get()->physCon.wires[j];
                Vector2 end = circuit->connections[i].get()->physCon.wires[j + 1];
                // DrawLine();
                if (circuit->connections[i].get()->is_connected)
                {
                    std::vector<SignalVal> val;
                    int outSize = 0;
                    int inSize = 0;
                    for (size_t k = 0; k < circuit->connections[i].get()->sourceGate->outputs.size(); k++)
                    {
                        if (circuit->connections[i].get()->sourceGate->outputs[k].name ==
                            circuit->connections[i].get()->sourceLogic)
                        {
                            val = circuit->connections[i].get()->sourceGate->outputs[k].val;
                            outSize = circuit->connections[i].get()->sourceGate->outputs[k].val.size();
                            break;
                        }
                    }
                    for (size_t k = 0; k < circuit->connections[i].get()->targetGate->inputs.size(); k++)
                    {
                        if (circuit->connections[i].get()->targetGate->inputs[k].name ==
                            circuit->connections[i].get()->targetLogic)
                        {
                            val = circuit->connections[i].get()->targetGate->inputs[k].val;
                            inSize = circuit->connections[i].get()->targetGate->inputs[k].val.size();
                            break;
                        }
                    }
                    
                    Color signalColor = BLUE;  // empty bus (width 0)
                    if (!val.empty())
                    {
                        switch (val[0])
                        {
                            case SignalVal::SIGNAL_0: signalColor = BLACK; break;
                            case SignalVal::SIGNAL_1: signalColor = GREEN; break;
                            case SignalVal::SIGNAL_X: signalColor = PURPLE; break;
                            case SignalVal::SIGNAL_Z: signalColor = YELLOW; break;
                        }
                    }
                    if( outSize != inSize)
                    {
                        signalColor = BLUE;
                    }
                    DrawLineEx(start, end, LINE_THICKNESS, signalColor);                   
                }
                else
                {
                    DrawLineEx(start, end, LINE_THICKNESS, RED);
                }

                // draw their interactable points
                DrawInteractableWirePoints(start, end, BLUE);
            }
        }

        // 3 - Pin under the mouse, on top of everything drawn so far
        for (const auto& gate : circuit->gates)
        {
            DrawHoveredPin(*gate);
        }

        // color green the selected wires
        for (size_t i = 0; i < circuit->connections.size(); i++)
        {
            if (circuit->connections[i].get()->hovering.is_hovering)
            {
                DrawInteractableWirePoints(circuit->connections[i].get()->hovering.pos,
                                           circuit->connections[i].get()->hovering.pos, GREEN);
            }
        }
        if(! (circuit->selected_wires.wire_hovering.x > AppSettings::appSettings.screenWidth ||
        circuit->selected_wires.wire_hovering.x < -AppSettings::appSettings.screenWidth ||
        circuit->selected_wires.wire_hovering.y > AppSettings::appSettings.screenHeight ||
        circuit->selected_wires.wire_hovering.y < -AppSettings::appSettings.screenHeight 
        ))
        {
            DrawInteractableWirePoints(circuit->selected_wires.wire_hovering,
                                       circuit->selected_wires.wire_hovering, GREEN);
        }   
        //DrawInteractableWirePoints(circuit->selected_wires.wire_hovering, circuit->selected_wires.wire_hovering, GREEN);

        // 3 - DrawActiveWire
        if (circuit->active_wire->getInstance()->is_registered)
        {
            Rectangle rec = {circuit->active_wire->getInstance()->start.x, 
            circuit->active_wire->getInstance()->start.y, 0, 0};
            circuit->active_wire->getInstance()->start = Utils::SnapToNearestGrid(rec);
            rec = {circuit->active_wire->getInstance()->end.x, 
            circuit->active_wire->getInstance()->end.y, 0, 0};
            circuit->active_wire->getInstance()->end = Utils::SnapToNearestGrid(rec);

            Vector2 straight_line = Controls::Generate_straight_lines(circuit->active_wire->getInstance()->start,
                                                                      circuit->active_wire->getInstance()->end);
            DrawLine(circuit->active_wire->getInstance()->start.x, circuit->active_wire->getInstance()->start.y,
             straight_line.x,straight_line.y, GREEN);
            DrawLine(straight_line.x, straight_line.y, circuit->active_wire->getInstance()->end.x,
                     circuit->active_wire->getInstance()->end.y, GREEN);

            DrawInteractableWirePoints(circuit->active_wire->getInstance()->start, straight_line, GREEN);
            DrawInteractableWirePoints(straight_line, circuit->active_wire->getInstance()->end, GREEN);
        }

        if (circuit->is_GUIdragdragging)
        {
            DrawRectangleLines(circuit->selected_wires.wire_hovering.x,
                               circuit->selected_wires.wire_hovering.y, AppSettings::appSettings.SLICE_SIZE,
                               AppSettings::appSettings.SLICE_SIZE, BLUE);
        }
        if (circuit->is_GUIdragdropped)
        {
            circuit->is_GUIdragdropped = false;
        }


    }

    void DrawInteractableWirePoints(Vector2 start, Vector2 end, Color color)
    {
        RaylibExt::DrawPointAcross(start, end, WIRE_INTERACT_POINT_SIZE, AppSettings::appSettings.SPACING_SIZE, color);
    }  
    void DrawBoundaryBox(const std::shared_ptr<Component> gate)
    {
        Color color;
        if (gate->m_type == CircuitElements::ComponentType::AND)
        {
            color = GREEN;
        }
        else if (gate->m_type == CircuitElements::ComponentType::OR)
        {
            color = BLUE;
        }
        else if (gate->m_type == CircuitElements::ComponentType::NOT)
        {
            color = RED;
        }
        else if (gate->m_type == CircuitElements::ComponentType::XOR)
        {
            color = YELLOW;
        }
        else if (gate->m_type == CircuitElements::ComponentType::XNOR)
        {
            color = ORANGE;
        }
        else
        {
            color = BLACK;
        }

        DrawRectangleLines(gate->bd.x, gate->bd.y, gate->bd.width, gate->bd.height, color);
    }
    // Pin fill shows the pin's value like a wire does (0 black, 1 green, X purple); a pin that
    // carries no value yet (Z or empty bus) keeps the neutral blue. Pins exported to a
    // subcircuit get an outline: orange for an exported input, red for an exported output.
    static void DrawPin(const Signal& pin)
    {
        const float w = AppSettings::appSettings.IN_OUT_RECT_WIDTH;
        const Rectangle rec = {pin.pos.x - w / 2, pin.pos.y - w / 2, w, w};

        Color fill = BLUE;
        if (!pin.val.empty())
        {
            switch (pin.val[0])
            {
                case SignalVal::SIGNAL_0: fill = BLACK; break;
                case SignalVal::SIGNAL_1: fill = GREEN; break;
                case SignalVal::SIGNAL_X: fill = PURPLE; break;
                case SignalVal::SIGNAL_Z: fill = BLUE; break;
            }
        }
        DrawRectangleRec(rec, fill);

        if (pin.type == SignalType::INPUT)
        {
            DrawRectangleLinesEx(rec, 2.0f, ORANGE);
        }
        else if (pin.type == SignalType::OUTPUT)
        {
            DrawRectangleLinesEx(rec, 2.0f, RED);
        }
    }

    // The pin a click would grab, drawn after the wires so they can't hide it.
    static void DrawHoveredPin(const Component& gate)
    {
        if (gate.hoveredPin < 0)
        {
            return;
        }
        const auto& pins = gate.hoveredPinIsOutput ? gate.outputs : gate.inputs;
        if (gate.hoveredPin >= (int)pins.size())
        {
            return;
        }
        const Vector2 p = pins[gate.hoveredPin].pos;
        const float w = AppSettings::appSettings.IN_OUT_RECT_WIDTH * 2;
        DrawRectangleLinesEx({p.x - w / 2, p.y - w / 2, w, w}, 3.0f, YELLOW);
    }

    void DrawInOut(std::shared_ptr<Component> gate)
    {
        for (const auto& pin : gate->outputs)
        {
            DrawPin(pin);
        }
        for (const auto& pin : gate->inputs)
        {
            DrawPin(pin);
        }
    }
}  // namespace LogicElementsDraw
