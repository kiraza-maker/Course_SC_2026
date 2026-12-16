#include "Semantic.h"
#include <map>
#include <vector>
#include <cstring>

namespace Sem
{
    struct Signature
    {
        IT::IDDATATYPE type;
        int index;
        std::vector<IT::IDDATATYPE> args;
    };

    class Analyzer
    {
        LT::LexTable& lt;
        IT::IdTable& it;
        std::map<std::string, Signature> functions;
        std::map<std::string, int> variables;
        std::size_t pos = 0;

        char Lex() const { return lt[pos].terminal(); }
        IT::IDDATATYPE Type(std::size_t k) const
        {
            return lt[k].terminal() == LEX_INTEGER ? IT::INT : IT::STR;
        }
        void Fail(int code, std::size_t k, const std::string& message)
        {
            Error::Fail(code, lt[k].position(), message);
        }
        void Require(IT::IDDATATYPE actual, IT::IDDATATYPE expected, std::size_t k)
        {
            if (actual != expected) Fail(701, k, "несовместимые типы");
        }
        void Builtin(const char* name, IT::IDDATATYPE arg)
        {
            IT::Entry e{};
            const auto length = std::strlen(name);
            if (length >= sizeof(e.id)) Error::Fail(124, {}, "им€ встроенной функции слишком длинное");
            std::memcpy(e.id, name, length + 1);
            e.idtype = IT::F;
            e.iddatatype = IT::INT;
            e.idxfirstLE = lt.size;
            functions[name] = {IT::INT, IT::Add(it, e), {arg, arg}};
        }
        void Declare(std::size_t k)
        {
            auto& e = lt[k];
            if (variables.count(e.text) || e.text == "cmp" || e.text == "pow")
                Fail(131, k, "повторное объ€вление: " + e.text);
            if (e.idxTI == LT_TI_NULLIDX) Fail(131, k, "повторное объ€вление");
            variables[e.text] = e.idxTI;
        }
        IT::IDDATATYPE Variable(std::size_t k)
        {
            auto& e = lt[k];
            auto found = variables.find(e.text);
            if (found == variables.end()) Fail(130, k, "необъ€вленна€ переменна€: " + e.text);
            e.idxTI = found->second;
            return it.table[e.idxTI].iddatatype;
        }
        void Signatures()
        {
            Builtin("cmp", IT::STR);
            Builtin("pow", IT::INT);
            bool main = false;
            for (std::size_t k = 0; k < lt.size && lt[k].terminal() != LEX_END; )
            {
                bool entry = lt[k].terminal() == LEX_MAIN;
                auto name = entry ? k : k + 2;
                if (entry && main) Fail(133, name, "повторное определение main");
                main = main || entry;
                auto& e = lt[name];
                if (functions.count(e.text)) Fail(131, name, "повторное им€ функции");
                Signature sig{entry ? IT::INT : Type(k), e.idxTI, {}};
                k = name + 1;
                if (!entry)
                {
                    ++k;
                    while (lt[k].terminal() != LEX_RIGHTHESIS)
                    {
                        sig.args.push_back(Type(k));
                        k += 2;
                        if (lt[k].terminal() == LEX_COMMA) ++k;
                    }
                    ++k;
                }
                functions[e.text] = sig;
                while (lt[k].terminal() != LEX_BRACELET) ++k;
                k += 2;
            }
            if (!main) Fail(132, lt.size - 1, "отсутствует main");
        }
        IT::IDDATATYPE Atom(int depth)
        {
            if (depth > 64) Fail(605, pos, "выражение слишком глубокое");
            auto k = pos++;
            const char c = lt[k].terminal();
            if (c == '-' || c == LEX_LITERAL)
            {
                if (c == '-') ++k, ++pos;
                if (lt[k].idxTI == LT_TI_NULLIDX) Fail(123, k, "целый литерал вне диапазона");
                return IT::INT;
            }
            if (c == LT::CharLiteral) return IT::STR;
            if (c == LEX_LEFTHESIS)
            {
                auto type = Expression(depth + 1);
                ++pos;
                return type;
            }
            if (Lex() != LEX_LEFTHESIS) return Variable(k);
            auto found = functions.find(lt[k].text);
            if (found == functions.end()) Fail(702, k, "неизвестна€ функци€: " + lt[k].text);
            const auto& sig = found->second;
            lt[k].idxTI = sig.index;
            auto& symbol = it.table[sig.index];
            if (symbol.idxfirstLE > k) symbol.idxfirstLE = k;
            ++pos;
            std::size_t n = 0;
            while (Lex() != LEX_RIGHTHESIS)
            {
                auto start = pos;
                auto type = Expression(depth + 1);
                if (n >= sig.args.size()) Fail(703, k, "неверное количество аргументов");
                Require(type, sig.args[n++], start);
                if (Lex() != LEX_COMMA) break;
                ++pos;
            }
            if (n != sig.args.size()) Fail(703, k, "неверное количество аргументов");
            ++pos;
            return sig.type;
        }
        IT::IDDATATYPE Product(int depth)
        {
            auto type = Atom(depth);
            while (Lex() == '*' || Lex() == '/' || Lex() == '%')
            {
                auto k = pos++;
                Require(type, IT::INT, k);
                Require(Atom(depth), IT::INT, k);
                type = IT::INT;
            }
            return type;
        }
        IT::IDDATATYPE Expression(int depth)
        {
            auto type = Product(depth);
            while (Lex() == '+' || Lex() == '-')
            {
                auto k = pos++;
                Require(type, IT::INT, k);
                Require(Product(depth), IT::INT, k);
                type = IT::INT;
            }
            if (Lex() == LEX_QUESTION)
            {
                auto k = pos++;
                Require(type, IT::INT, k);
                type = Expression(depth + 1);
                ++pos;
                Require(Expression(depth + 1), type, k);
            }
            return type;
        }
    public:
        Analyzer(LT::LexTable& tokens, IT::IdTable& ids) : lt(tokens), it(ids) {}
        void Run()
        {
            Signatures();
            while (Lex() != LEX_END)
            {
                bool entry = Lex() == LEX_MAIN;
                auto result = entry ? IT::INT : Type(pos);
                if (!entry) pos += 2;
                ++pos;
                variables.clear();
                if (!entry)
                {
                    ++pos;
                    while (Lex() != LEX_RIGHTHESIS)
                    {
                        ++pos;
                        Declare(pos++);
                        if (Lex() == LEX_COMMA) ++pos;
                    }
                    ++pos;
                }
                ++pos;
                while (Lex() != LEX_BRACELET)
                {
                    auto k = pos++;
                    switch (lt[k].terminal())
                    {
                    case LEX_DECLARE: ++pos; Declare(pos++); break;
                    case LEX_READ: Variable(pos++); break;
                    case LEX_PRINT: Expression(1); break;
                    case LEX_RETURN: Require(Expression(1), result, k); break;
                    default:
                        auto type = Variable(k);
                        ++pos;
                        Require(Expression(1), type, k);
                        break;
                    }
                    ++pos;
                }
                pos += 2;
            }
        }
    };
    void Analyze(LT::LexTable& lt, IT::IdTable& it)
    {
        Analyzer(lt, it).Run();
    }
}
