#pragma once
#include <string>

namespace LexFST
{
    bool IsInteger(const std::string& s);
    bool IsString(const std::string& s);
    bool IsFunction(const std::string& s);
    bool IsDeclare(const std::string& s);
    bool IsReturn(const std::string& s);
    bool IsPrint(const std::string& s);
    bool IsRead(const std::string& s);
    bool IsMain(const std::string& s);
    bool IsIdentifier(const std::string& s);
    bool IsIntLiteral(const std::string& s, int base);
    bool IsStrLiteral(const std::string& s);
    bool IsChar(char s, char c);
}
