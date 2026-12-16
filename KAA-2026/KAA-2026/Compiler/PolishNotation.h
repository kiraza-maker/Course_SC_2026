#pragma once
#include "LT.h"
#include "IT.h"
#include <ostream>
namespace Polish
{
    extern std::ostream* out;
    extern std::ostream* console;
    bool PolishNotation(int pos, LT::LexTable& lt, IT::IdTable& it);
    int PolishAll(LT::LexTable& lt, IT::IdTable& it);
}
