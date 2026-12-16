#pragma once

#include <string>

#define ERROR_THROW(id) Error::geterror(id)
#define ERROR_ENTRY(id, m) {id, m, {-1, -1}}
#define ERROR_MAXSIZE_MESSAGE 200

namespace Error
{
    struct Position
    {
        int line = 0;
        int column = 0;
    };

    struct ERROR_
    {
        int id;
        char message[ERROR_MAXSIZE_MESSAGE];
        struct Location
        {
            int line = -1;
            int col = -1;
        } next;
    };

    ERROR_ geterror(int id);
    ERROR_ geterrorin(int id, int line, int col);
    [[noreturn]] void Fail(int code, Position position, const std::string& message);
    std::string Format(const ERROR_& error);
}
