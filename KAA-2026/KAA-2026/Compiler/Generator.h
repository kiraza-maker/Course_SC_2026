#pragma once
#include "LT.h"
#include "IT.h"
#include <string>
namespace Gen
{
    std::string JavaScript(const LT::LexTable& tokens, const IT::IdTable& ids);
}
