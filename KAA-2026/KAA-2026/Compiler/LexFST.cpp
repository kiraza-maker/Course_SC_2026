#include "LexFST.h"
#include "Graphs.h"

namespace LexFST
{
    bool IsInteger(const std::string& s) { FST::FST f(s, KAA_INTEGER); return FST::execute(f); }
    bool IsString(const std::string& s) { FST::FST f(s, KAA_STRING); return FST::execute(f); }
    bool IsFunction(const std::string& s) { FST::FST f(s, KAA_FUNCTION); return FST::execute(f); }
    bool IsDeclare(const std::string& s) { FST::FST f(s, KAA_DECLARE); return FST::execute(f); }
    bool IsReturn(const std::string& s) { FST::FST f(s, KAA_RETURN); return FST::execute(f); }
    bool IsPrint(const std::string& s) { FST::FST f(s, KAA_PRINT); return FST::execute(f); }
    bool IsRead(const std::string& s) { FST::FST f(s, KAA_READ); return FST::execute(f); }
    bool IsMain(const std::string& s) { FST::FST f(s, KAA_MAIN); return FST::execute(f); }
    bool IsIdentifier(const std::string& s) { FST::FST f(s, KAA_IDENTIFIER); return FST::execute(f); }
    bool IsIntLiteral(const std::string& s, int base) { FST::FST f(s, KAA_NUMBER(base == 8 ? '7' : '9')); return FST::execute(f); }
    bool IsStrLiteral(const std::string& s) { FST::FST f(s, KAA_CHARACTER); return FST::execute(f); }
    bool IsChar(char s, char c) { const std::string text(1, s); FST::FST f(text, {Graphs::Edge(c, 1), FST::NODE()}); return FST::execute(f); }
}
