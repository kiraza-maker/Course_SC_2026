#include "Generator.h"
#include <ostream>
#include <sstream>
#include <vector>
#include <utility>

namespace
{
    const char* Operation(char token)
    {
        switch (token)
        {
        case '+': return "add";
        case '-': return "sub";
        case '*': return "mul";
        case '/': return "div";
        case '%': return "rem";
        default: return nullptr;
        }
    }

    // Вложенные ветви условного выражения печатаются на один уровень глубже.
    std::string Indent(const std::string& code)
    {
        std::string result;
        for (char c : code)
        {
            result += c;
            if (c == '\n') result += "    ";
        }
        return result;
    }

    class Writer
    {
    public:
        Writer(const LT::LexTable& tokens, const IT::IdTable& ids)
            : tokens_(tokens), ids_(ids)
        {}

        std::string Run()
        {
            out_ << "// KAA-2026\n"
                << "\"use strict\";\n\n"
                << "async function kaaMain() {\n"
                << "    const { default: kaa } = await import(\"./KAA2026Lib.cjs\");\n\n";

            std::size_t pos = 0;

            while (pos < tokens_.size && tokens_[pos].terminal() != LEX_END)
                WriteFunction(pos);
            if (pos != tokens_.size - 1 || pos == 0)
                Error::Fail(1, {}, "некорректная таблица при генерации");

            out_ << "    await kaa.run(f_main);\n"
                << "}\n\n"
                << "kaaMain().catch(error => {\n"
                << "    console.error(error.message);\n"
                << "    process.exitCode = 1;\n"
                << "});\n";

            return out_.str();
        }

    private:
        const LT::LexTable& tokens_;
        const IT::IdTable& ids_;
        std::ostringstream out_;

        void Quote(const std::string& text)
        {
            out_ << '"';

            for (char c : text)
            {
                if (c == '"' || c == '\\')
                    out_ << '\\';

                out_ << c;
            }

            out_ << '"';
        }

        void Position(std::size_t token)
        {
            const Error::Position p = tokens_[token].position();

            out_ << '"' << p.line << ',' << p.column << '"';
        }

        void WriteFunction(std::size_t& pos)
        {
            const bool main = tokens_[pos].terminal() == LEX_MAIN;

            if (!main)
                pos += 2;

            out_ << "    async function f_" << tokens_[pos++].text << '(';

            if (!main)
            {
                ++pos;

                bool first = true;

                while (tokens_[pos].terminal() != LEX_RIGHTHESIS)
                {
                    ++pos;

                    if (!first)
                        out_ << ", ";

                    out_ << "v_" << tokens_[pos++].text;

                    first = false;

                    if (tokens_[pos].terminal() == LEX_COMMA)
                        ++pos;
                }

                ++pos;
            }

            out_ << ") {\n";

            ++pos;

            while (pos < tokens_.size && tokens_[pos].terminal() != LEX_BRACELET)
                WriteStatement(pos);
            if (pos + 1 >= tokens_.size || tokens_[pos + 1].terminal() != LEX_SEMICOLON)
                Error::Fail(607, {}, "нет конца блока при генерации");
            pos += 2;

            out_ << "    }\n\n";
        }

        void WriteStatement(std::size_t& pos)
        {
            auto k = pos++;

            out_ << "        ";

            switch (tokens_[k].terminal())
            {
            case LEX_DECLARE:
                ++pos;

                out_ << "let v_" << tokens_[pos].text
                    << (ids_.table[tokens_[pos].idxTI].iddatatype == IT::INT
                        ? " = 0n"
                        : " = \"\"");

                ++pos;
                break;

            case LEX_READ:
                out_ << "v_" << tokens_[pos].text << " = await kaa.read(";

                Quote(tokens_[pos].text);

                out_ << (ids_.table[tokens_[pos].idxTI].iddatatype == IT::INT
                    ? ", true, "
                    : ", false, ");

                Position(pos++);

                out_ << ')';
                break;

            case LEX_PRINT:
            {
                const auto value = Expression(pos);

                out_ << "kaa.print(" << value << ")";
            }
            break;

            case LEX_RETURN:
            {
                const auto value = Expression(pos);

                out_ << "return " << value;
            }
            break;

            case LEX_ID:
            {
                const auto value = Expression(++pos);

                out_ << "v_" << tokens_[k].text << " = " << value;
                break;
            }
            default:
                Error::Fail(1, tokens_[k].position(), "неизвестная инструкция при генерации");
            }

            while (pos < tokens_.size && tokens_[pos].terminal() != LEX_SEMICOLON)
                ++pos;
            if (pos == tokens_.size)
                Error::Fail(609, tokens_[k].position(), "нет конца инструкции");

            ++pos;

            out_ << ";\n";
        }

        // Каждый фрагмент хранит действия и результат. Ветви ?: остаются
        // раздельными до сборки if, поэтому невыбранная ветвь не выполняется.
        struct Fragment
        {
            std::string code, value;
        };

        std::string Expression(std::size_t start)
        {
            std::vector<Fragment> stack;

            for (std::size_t i = start;
                i < tokens_.size && tokens_[i].terminal() != LEX_SEMICOLON;
                ++i)
            {
                const auto& entry = tokens_[i];
                const char terminal = entry.terminal();

                if (terminal == LEX_FILLER)
                    continue;

                const auto p = entry.position();

                const std::string pos = "\"" + std::to_string(p.line) + "," +
                    std::to_string(p.column) + "\"";

                std::string value, name;
                std::size_t count = 0;

                if (terminal == LEX_CALLMARK)
                {
                    if (entry.arity < 0)
                        Error::Fail(700, p, "нет числа аргументов вызова");

                    name = entry.text;
                    count = static_cast<std::size_t>(entry.arity);
                }
                else if (terminal == LEX_QUESTION)
                    count = 3;
                else if (Operation(terminal))
                    count = 2;

                if (stack.size() < count)
                    Error::Fail(1, p, "некорректный ПОЛИЗ");

                const auto base = stack.size() - count;

                std::vector<std::string> args;
                std::string code;

                for (auto k = base; k < stack.size(); ++k)
                {
                    if (k == base)
                        code = std::move(stack[k].code);
                    else if (terminal != LEX_QUESTION)
                        code += stack[k].code;

                    args.push_back(std::move(stack[k].value));
                }

                const auto temp = "tmp_" + std::to_string(i);

                switch (terminal)
                {
                case LEX_LITERAL:
                    value = std::to_string(IT::GetEntry(ids_, entry.idxTI).value.vint) + "n";
                    break;

                case LT::CharLiteral:
                    value = "\"";

                    for (char c : entry.text)
                    {
                        if (c == '"' || c == '\\')
                            value += '\\';

                        value += c;
                    }

                    value += '"';
                    break;

                case LEX_ID:
                    value = "v_" + entry.text;
                    break;

                case LEX_QUESTION:
                    code += "let " + temp + ";\n        if (" + args[0] + " !== 0n) {\n            ";
                    code += Indent(stack[base + 1].code) + temp + " = " + args[1] + ";\n";
                    code += "        } else {\n            ";
                    code += Indent(stack[base + 2].code) + temp + " = " + args[2] + ";\n";
                    code += "        }\n        ";
                    value = temp;
                    break;

                case LEX_CALLMARK:
                    if (name == "cmp" || name == "pow")
                        value = "kaa." + name + "(";
                    else
                        value = "await f_" + name + "(";

                    for (std::size_t j = 0; j < count; ++j)
                    {
                        if (j) value += ", ";
                        value += args[j];
                    }
                    if (name == "pow") value += ", " + pos;
                    value += ")";
                    break;

                default:
                    const char* op = Operation(terminal);
                    if (!op) Error::Fail(1, p, "неизвестная лексема ПОЛИЗ");
                    value = std::string("kaa.") + op + "(" + args[0] + ", " + args[1] + ", " + pos + ")";
                }

                if (count == 2 || terminal == LEX_CALLMARK)
                {
                    code += "const " + temp + " = " + value + ";\n        ";
                    value = temp;
                }

                stack.resize(base);
                stack.push_back({ std::move(code), std::move(value) });
            }

            if (stack.size() != 1)
                Error::Fail(1, tokens_[start].position(), "некорректный результат ПОЛИЗ");

            out_ << stack.back().code;

            return stack.back().value;
        }
    };
}

namespace Gen
{
    std::string JavaScript(const LT::LexTable& tokens, const IT::IdTable& ids)
    {
        return Writer(tokens, ids).Run();
    }
}
