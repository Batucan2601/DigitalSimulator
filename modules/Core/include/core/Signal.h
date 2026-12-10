#pragma once
#include "raylib.h"
#include <string>
#include <vector>
enum class SignalVal
{
    SIGNAL_0,
    SIGNAL_1,
    SIGNAL_X,
    SIGNAL_Z
};
enum class SignalType
{
    INPUT,
    OUTPUT,
    INTERNAL
};

inline void signal_leftshift(std::vector<SignalVal>& a  )
{
    a.push_back(SignalVal::SIGNAL_0);
}
inline void signal_rightshift(std::vector<SignalVal>& a  )
{
    a.insert(a.begin(),SignalVal::SIGNAL_0 );
}
inline SignalVal signal_and(SignalVal a, SignalVal b )
{
    if( a == SignalVal::SIGNAL_Z ||  b == SignalVal::SIGNAL_Z) return SignalVal::SIGNAL_Z;
    if( a == SignalVal::SIGNAL_X ||  b == SignalVal::SIGNAL_X ) return SignalVal::SIGNAL_X;
    if( a == SignalVal::SIGNAL_0 ||  b == SignalVal::SIGNAL_0) return SignalVal::SIGNAL_0;
    return SignalVal::SIGNAL_1;
}
inline SignalVal signal_or(SignalVal a, SignalVal b )
{
    if( a == SignalVal::SIGNAL_Z ||  b == SignalVal::SIGNAL_Z) return SignalVal::SIGNAL_Z;
    if( a == SignalVal::SIGNAL_X ||  b == SignalVal::SIGNAL_X ) return SignalVal::SIGNAL_X;
    if( a == SignalVal::SIGNAL_1 ||  b == SignalVal::SIGNAL_1) return SignalVal::SIGNAL_1;
    return SignalVal::SIGNAL_0;
}
inline SignalVal signal_not(SignalVal a)
{
    if( a == SignalVal::SIGNAL_Z ) return SignalVal::SIGNAL_Z;
    if( a == SignalVal::SIGNAL_X  ) return SignalVal::SIGNAL_X;
    if( a == SignalVal::SIGNAL_1 ) return SignalVal::SIGNAL_0;
    return SignalVal::SIGNAL_1;
}
inline SignalVal signal_xor(SignalVal a, SignalVal b )
{
    if( a == SignalVal::SIGNAL_Z ||  b == SignalVal::SIGNAL_Z) return SignalVal::SIGNAL_Z;
    if( a == SignalVal::SIGNAL_X ||  b == SignalVal::SIGNAL_X ) return SignalVal::SIGNAL_X;
    if( a ==  b) return SignalVal::SIGNAL_0;
    return SignalVal::SIGNAL_1;
}
inline SignalVal signal_xnor(SignalVal a, SignalVal b )
{
    if( a == SignalVal::SIGNAL_Z ||  b == SignalVal::SIGNAL_Z) return SignalVal::SIGNAL_Z;
    if( a == SignalVal::SIGNAL_X ||  b == SignalVal::SIGNAL_X ) return SignalVal::SIGNAL_X;
    if( a ==  b) return SignalVal::SIGNAL_1;
    return SignalVal::SIGNAL_0;
}

// Applies a bitwise operation to two buses. If the bus widths differ the result has the
// width of `a` and missing bits of `b` are treated as unknown (X).
template<typename Op>
inline std::vector<SignalVal> signal_bitwise(const std::vector<SignalVal>& a,
                                             const std::vector<SignalVal>& b, Op op)
{
    std::vector<SignalVal> result(a.size(), SignalVal::SIGNAL_X);
    for (size_t i = 0; i < a.size(); i++)
    {
        result[i] = op(a[i], i < b.size() ? b[i] : SignalVal::SIGNAL_X);
    }
    return result;
}

inline std::vector<SignalVal> signal_and(const std::vector<SignalVal>& a, const std::vector<SignalVal>& b)
{
    return signal_bitwise(a, b, [](SignalVal x, SignalVal y) { return signal_and(x, y); });
}

inline std::vector<SignalVal> signal_or(const std::vector<SignalVal>& a, const std::vector<SignalVal>& b)
{
    return signal_bitwise(a, b, [](SignalVal x, SignalVal y) { return signal_or(x, y); });
}

inline std::vector<SignalVal> signal_not(const std::vector<SignalVal>& a)
{
    std::vector<SignalVal> result(a.size(), SignalVal::SIGNAL_Z);
    for (size_t i = 0; i < a.size(); i++)
    {
        result[i] = signal_not(a[i]);
    }
    return result;
}

inline std::vector<SignalVal> signal_xor(const std::vector<SignalVal>& a, const std::vector<SignalVal>& b)
{
    return signal_bitwise(a, b, [](SignalVal x, SignalVal y) { return signal_xor(x, y); });
}

inline std::vector<SignalVal> signal_xnor(const std::vector<SignalVal>& a, const std::vector<SignalVal>& b)
{
    return signal_bitwise(a, b, [](SignalVal x, SignalVal y) { return signal_xnor(x, y); });
}

struct Signal
{
    std::string name;
    Vector2 pos{0.0f, 0.0f};
    std::vector<SignalVal> val;
    SignalType type = SignalType::INTERNAL;

    Signal(const std::string& n = "", SignalVal l = SignalVal::SIGNAL_Z)
        : name(n), val{l}
    {
    }

    bool operator==(const Signal& other) const
    {
        return name == other.name && val == other.val;
    }

    std::string toString() const
    {
        std::string result = "";
        for (const auto& v : val)
        {
            switch (v)
            {
                case SignalVal::SIGNAL_0: result += "0 "; break;
                case SignalVal::SIGNAL_1: result += "1 "; break;
                case SignalVal::SIGNAL_X: result += "X "; break;
                case SignalVal::SIGNAL_Z: result += "Z "; break;
            }
        }
        return result;
    }
};


