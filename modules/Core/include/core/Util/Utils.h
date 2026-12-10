#ifndef UTILS_H
#define UTILS_H
#include <core/LogicElements/LogicElements.h>
#include <core/common_types.h>
namespace Utils
{ 
    bool CheckNearWire(SP_Circuit circuit, const Vector2& mousePosition,
                       CircuitElements::Connection& con);
    Vector2 SnapToNearestGrid(const Rectangle& rect);
    int BitsToDecimal(const std::vector<SignalVal>& bits, bool msbFirst = true);

    bool CheckNameUnique(Component* component);
    bool CheckOutputUnique(Component* component);
    bool CheckInputUnique(Component* component);
    
}

#endif