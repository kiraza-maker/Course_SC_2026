#include "LexAnalyzer.h"
#include "LexFST.h"
#include "IT.h"
#include <cstdint>
#include <cstring>
#include <cstdio>

namespace LA
{
    static bool isLower(char c)
    {
        return c >= 'a' && c <= 'z';
    }

    static bool isDigit(char c)
    {
        return c >= '0' && c <= '9';
    }

    int Analyze(const In::IN_& in, LT::LexTable& lt, IT::IdTable& it,
        std::vector<Error::ERROR_>& errors)
    {
        const char* text = in.text.data();
        const int n = in.size;
        int line = 1;

        auto err = [&](int id, int ln, int col)
            {
                errors.push_back(Error::geterrorin(id, ln, col));
            };

        auto emit = [&](char code, int col, const std::string& value, char detail = 0)
        {
            LT::Entry e;
            e.lexema[0] = code;
            e.sn = line;
            e.pos = col;
            e.detail = detail;
            e.text = value;
            if (detail == LT::CharLiteral)
                e.spelling = "'" + value + "'";
            LT::Add(lt, e);
        };

        try
        {
            int i = 0;

            while (i < n)
            {
                const char c = text[i];
                const int action = in.code[static_cast<unsigned char>(c)];

                if (action == IN_CODE_ENDL)
                {
                    ++line;
                    ++i;
                    continue;
                }

                if (action == In::IN_::I)
                {
                    ++i;
                    continue;
                }

                const int col = in.col[i];

                if (action != In::IN_::T)
                {
                    err(111, line, col);
                    ++i;
                    continue;
                }

                if (c == '\'')
                {
                    int j = i + 1;

                    while (j < n && text[j] != '\'' && text[j] != IN_CODE_ENDL)
                        ++j;

                    if (j >= n || text[j] != '\'')
                    {
                        err(121, line, col);
                        i = j;
                        continue;
                    }

                    const int len = j - i + 1;
                    bool allowed = true;

                    for (int k = i + 1; k < j; ++k)
                    {
                        const auto byte = static_cast<unsigned char>(text[k]);

                        if (in.code[byte] == In::IN_::F || byte == '\t')
                        {
                            err(111, line, in.col[k]);
                            allowed = false;
                            break;
                        }
                    }

                    if (allowed)
                    {
                        if (len != 3) // две кавычки и один байт Windows-1251
                            err(122, line, col);
                        else if (LexFST::IsStrLiteral(std::string(text + i, len)))
                            emit(LEX_LITERAL, col, std::string(text + i + 1, len - 2), LT::CharLiteral);
                        else
                            err(120, line, col);
                    }

                    i = j + 1;
                    continue;
                }

                if (isDigit(c))
                {
                    int j = i;

                    while (j < n && (isDigit(text[j]) || isLower(text[j])))
                        ++j;

                    const std::string chunk(text + i, j - i);
                    const int base = chunk.size() > 1 && chunk[0] == '0' ? 8 : 10;

                    if (!LexFST::IsIntLiteral(chunk, base))
                    {
                        auto diagnostic = Error::geterrorin(120, line, col);

                        std::snprintf(
                            diagnostic.message,
                            sizeof(diagnostic.message),
                            "%s",
                            base == 8 ? "неверная цифра восьмеричного литерала"
                            : "неверный десятичный литерал"
                        );

                        errors.push_back(diagnostic);
                    }
                    else
                    {
                        std::int64_t value = 0;

                        for (const char digit : chunk)
                        {
                            value = value * base + (digit - '0');

                            if (value > 2147483648LL)
                                break;
                        }

                        if (value > 2147483648LL)
                            err(123, line, col);
                        else
                        {
                            emit(LEX_LITERAL, col, std::to_string(value));
                            lt[lt.size - 1].spelling = chunk;
                        }
                    }

                    i = j;
                    continue;
                }

                if (isLower(c))
                {
                    int j = i;

                    while (j < n && (isDigit(text[j]) || isLower(text[j])))
                        ++j;

                    const std::string word(text + i, j - i);
                    i = j;

                    if (LexFST::IsInteger(word))
                        emit(LEX_INTEGER, col, word);
                    else if (LexFST::IsString(word))
                        emit(LEX_STRING, col, word, LT::StringType);
                    else if (LexFST::IsFunction(word))
                        emit(LEX_FUNCTION, col, word);
                    else if (LexFST::IsDeclare(word))
                        emit(LEX_DECLARE, col, word);
                    else if (LexFST::IsReturn(word))
                        emit(LEX_RETURN, col, word);
                    else if (LexFST::IsPrint(word))
                        emit(LEX_PRINT, col, word);
                    else if (LexFST::IsRead(word))
                        emit(LEX_READ, col, word);
                    else if (LexFST::IsMain(word))
                        emit(LEX_MAIN, col, word);
                    else if (word.size() <= ID_MAXSIZE && LexFST::IsIdentifier(word))
                        emit(LEX_ID, col, word);
                    else
                        err(124, line, col);

                    continue;
                }

                // Для группы v запоминаем, какой знак встретился в тексте.
                static const struct { char symbol, code; } signs[] = {
                    { '+', LEX_PLUS }, { '-', LEX_MINUS }, { '*', LEX_STAR },
                    { '/', LEX_DIRSLASH }, { '%', LEX_REMAINDER },
                    { ';', LEX_SEMICOLON }, { ',', LEX_COMMA },
                    { '{', LEX_LEFTBRACE }, { '}', LEX_BRACELET },
                    { '(', LEX_LEFTHESIS }, { ')', LEX_RIGHTHESIS },
                    { '=', LEX_EQUALS }, { '?', LEX_QUESTION }, { ':', LEX_COLON }
                };

                bool found = false;
                for (const auto& sign : signs)
                {
                    if (LexFST::IsChar(c, sign.symbol))
                    {
                        const char detail = sign.code == c ? 0 : c;
                        emit(sign.code, col, std::string(1, c), detail);
                        found = true;
                        break;
                    }
                }
                if (!found)
                    err(111, line, col);

                ++i;
            }

            emit(LEX_END, in.endColumn, "");
        }
        catch (const Error::ERROR_& e)
        {
            errors.push_back(e);
        }

        // Предварительная таблица объявлений и литералов. Проверки типов выполняет Sem.
        if (errors.empty())
        {
            try
            {
                std::string scope;
                bool parameters = false;
                int literal = 0;

                for (std::size_t k = 0; k < lt.size; ++k)
                {
                    auto& token = lt[k];
                    IT::Entry entry{};

                    entry.idxfirstLE = k;

                    std::string name = token.text, prefix;

                    if (token.terminal() == LEX_MAIN ||
                        (token.terminal() == LEX_ID &&
                            k >= 2 &&
                            lt[k - 1].terminal() == LEX_FUNCTION))
                    {
                        scope = name;
                        parameters = token.terminal() != LEX_MAIN;

                        entry.idtype = IT::F;
                        entry.iddatatype = (k >= 2 && lt[k - 2].terminal() == LT::StringType)
                            ? IT::STR : IT::INT;
                    }
                    else if (token.terminal() == LEX_LEFTBRACE)
                    {
                        parameters = false;
                        continue;
                    }
                    else if (token.terminal() == LEX_BRACELET)
                    {
                        scope.clear();
                        continue;
                    }
                    else if (token.terminal() == LEX_ID &&
                        k >= 1 &&
                        lt[k - 1].lexema[0] == LEX_INTEGER) // общий код t для обоих типов
                    {
                        entry.idtype = parameters ? IT::P : IT::V;
                        entry.iddatatype = lt[k - 1].terminal() == LT::StringType
                            ? IT::STR : IT::INT;

                        prefix = scope;
                    }
                    else if (token.lexema[0] == LEX_LITERAL)
                    {
                        entry.idtype = IT::L;
                        entry.iddatatype = token.terminal() == LEX_LITERAL
                            ? IT::INT : IT::STR;

                        if (entry.iddatatype == IT::INT)
                        {
                            long long n = std::stoll(name);

                            if (k >= 1 &&
                                lt[k - 1].terminal() == '-' &&
                                (k < 2 ||
                                    (lt[k - 2].lexema[0] != LEX_LITERAL &&
                                        lt[k - 2].terminal() != LEX_ID &&
                                        lt[k - 2].terminal() != LEX_RIGHTHESIS)))
                                n = -n;

                            if (n > 2147483647LL)
                                continue;

                            entry.value.vint = static_cast<int>(n);
                        }
                        else
                        {
                            entry.value.vstr.len = static_cast<unsigned char>(name.size());

                            std::memcpy(
                                entry.value.vstr.str,
                                name.c_str(),
                                name.size() + 1
                            );
                        }

                        for (std::size_t j = 0; j < it.size; ++j)
                        {
                            const auto& old = it.table[j];

                            if (old.idtype != IT::L ||
                                old.iddatatype != entry.iddatatype)
                                continue;

                            if ((entry.iddatatype == IT::INT &&
                                old.value.vint == entry.value.vint) ||
                                (entry.iddatatype == IT::STR &&
                                    old.value.vstr.len == entry.value.vstr.len &&
                                    std::memcmp(
                                        old.value.vstr.str,
                                        entry.value.vstr.str,
                                        entry.value.vstr.len
                                    ) == 0))
                            {
                                token.idxTI = static_cast<int>(j);
                                break;
                            }
                        }

                        if (token.idxTI != LT_TI_NULLIDX)
                            continue;

                        name = "L" + std::to_string(literal++);
                    }
                    else
                        continue;

                    if (entry.idtype != IT::L &&
                        IT::IsId(it, name.c_str(), prefix.c_str()) != TI_NULLIDX)
                        continue;

                    std::memcpy(entry.id, name.c_str(), name.size() + 1);
                    std::memcpy(entry.prefix, prefix.c_str(), prefix.size() + 1);

                    token.idxTI = IT::Add(it, entry);
                }

                scope.clear();

                for (std::size_t k = 0; k < lt.size; ++k)
                {
                    auto& token = lt[k];

                    if (token.terminal() == LEX_MAIN ||
                        (token.terminal() == LEX_ID &&
                            k > 0 &&
                            lt[k - 1].terminal() == LEX_FUNCTION))
                        scope = token.text;

                    if (token.terminal() == LEX_BRACELET)
                        scope.clear();

                    if (token.terminal() != LEX_ID ||
                        token.idxTI != LT_TI_NULLIDX)
                        continue;

                    const bool call = k + 1 < lt.size &&
                        lt[k + 1].terminal() == LEX_LEFTHESIS;

                    const int index = IT::IsId(
                        it,
                        token.text.c_str(),
                        call ? "" : scope.c_str()
                    );

                    if (index != TI_NULLIDX &&
                        (call || it.table[index].idxfirstLE < k))
                        token.idxTI = index;
                }
            }
            catch (const Error::ERROR_& e)
            {
                errors.push_back(e);
            }
        }
        return static_cast<int>(errors.size());
    }
}
