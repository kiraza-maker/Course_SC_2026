#include "LT.h"
#include <utility>

namespace LT
{
    LexTable Create(std::size_t size)
    {
        if (size == 0 || size > LT_MAXSIZE)
            throw ERROR_THROW(125);

        LexTable lt;
        lt.maxsize = size;
        // Для конца ленты есть отдельная позиция после последней лексемы.
        lt.table = std::make_unique<Entry[]>(size + 1);
        return lt;
    }

    void Add(LexTable& lextable, Entry entry)
    {
        if (!lextable.table || lextable.size > lextable.maxsize ||
            (lextable.size && lextable[lextable.size - 1].lexema[0] == LEX_END))
            Error::Fail(1, entry.position(), "таблица лексем не создана или уже завершена");

        if (lextable.size >= lextable.maxsize && entry.lexema[0] != LEX_END)
            Error::Fail(125, entry.position(), "превышено " + std::to_string(lextable.maxsize) + " лексем");

        lextable.table[lextable.size++] = std::move(entry);
    }

    const Entry& GetEntry(const LexTable& lextable, std::size_t n)
    {
        if (!lextable.table || n >= lextable.size)
            throw ERROR_THROW(1);
        return lextable.table[n];
    }

    void Delete(LexTable& lextable)
    {
        lextable = LexTable{};
    }

    std::string Name(char terminal)
    {
        switch (terminal)
        {
        case LEX_END: return "конец файла";
        case LEX_INTEGER: return "integer";
        case StringType: return "string";
        case LEX_ID: return "идентификатор";
        case LEX_LITERAL: return "целое";
        case CharLiteral: return "символ";
        case LEX_FUNCTION: return "function";
        case LEX_DECLARE: return "declare";
        case LEX_RETURN: return "return";
        case LEX_PRINT: return "print";
        case LEX_READ: return "read";
        case LEX_MAIN: return "main";
        case LEX_CALLMARK: return "вызов";
        case LEX_FILLER: return "заполнитель";
        default: return std::string(1, terminal);
        }
    }
}
