#pragma once

#include <string>

#define PARM_IN L"-in:"
#define PARM_OUT L"-out:"
#define PARM_LOG L"-log:"
#define PARM_JS L"-js:"

namespace Parm
{
    struct PARM
    {
        std::wstring in;
        std::wstring out;    // out.txt
        std::wstring js;
        std::wstring tree;
        std::wstring log;
        bool trace = false;
        bool rpn = false;
    };

    bool SameFile(const std::wstring& a, const std::wstring& b);
    PARM getparm(int argc, wchar_t* argv[]);
}
