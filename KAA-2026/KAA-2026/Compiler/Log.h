#pragma once

#include "LT.h"
#include "IT.h"
#include "In.h"
#include "Parm.h"
#include <fstream>
#include <string>

namespace Log
{
    std::ofstream getlog(const std::wstring& logfile);
    void WriteLog(std::ostream& log);
    void WriteParm(std::ostream& log, const Parm::PARM& parm);
    void WriteIn(std::ostream& log, const In::IN_& in);
    void WriteError(std::ostream& log, const Error::ERROR_& error);
    void WriteCompactLT(std::ostream& log, const LT::LexTable& tokens);
    void WriteLexTable(std::ostream& log, const LT::LexTable& tokens);
    void WriteIdTable(std::ostream& log, const IT::IdTable& table, std::size_t end);
}
