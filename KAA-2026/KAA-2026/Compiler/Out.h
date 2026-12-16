#pragma once
#include "Parm.h"
#include "In.h"

namespace Out
{
    struct Library
    {
        std::wstring source;
        std::wstring destination;
    };

    Library ResolveLibrary(const Parm::PARM& parm);
    void WriteSource(const std::wstring& path, const In::IN_& in);
    std::size_t WriteJavaScript(const std::string& code, const std::wstring& path, const Library& library);
}
