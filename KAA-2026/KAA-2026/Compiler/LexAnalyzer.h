#pragma once

#include <vector>
#include "In.h"
#include "LT.h"
#include "IT.h"

namespace LA
{
    int Analyze(const In::IN_& in, LT::LexTable& lt, IT::IdTable& it, std::vector<Error::ERROR_>& errors);
}
