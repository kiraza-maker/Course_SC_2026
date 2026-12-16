#include "PolishNotation.h"
#include <memory>

namespace Polish
{
    std::ostream* out = nullptr;
    std::ostream* console = nullptr;

    enum Kind { Operation, Group, Call, Question };
    struct Item
    {
        LT::Entry entry;
        Kind kind;
        int args;
        int opening;
    };

    static int OpPrio(int c)
    {
        switch (c)
        {
        case LEX_QUESTION: return 1;
        case '+': case '-': return 2;
        case '*': case '/': case '%': return 3;
        default: return -1;
        }
    }

    static int PolishEnd(int pos, const LT::LexTable& lt)
    {
        for (int i = pos; i < static_cast<int>(lt.size); ++i)
            if (lt[i].terminal() == LEX_SEMICOLON) return i;
        return -1;
    }

    // В выражении из n лексем не более n операций и n выходных элементов.
    template<class T> class Buffer
    {
        std::unique_ptr<T[]> data;
        std::size_t used = 0;
    public:
        explicit Buffer(int capacity) : data(new T[capacity]) {}
        bool empty() const { return used == 0; }
        std::size_t size() const { return used; }
        T& back() { return data[used - 1]; }
        void push_back(const T& item) { data[used++] = item; }
        void pop_back() { --used; }
        const T* begin() const { return data.get(); }
        const T* end() const { return data.get() + used; }
    };

    static void PopOps(Buffer<Item>& stack, Buffer<LT::Entry>& result, int priority)
    {
        while (!stack.empty() && stack.back().kind == Operation &&
               OpPrio(stack.back().entry.terminal()) >= priority)
        {
            result.push_back(stack.back().entry);
            stack.pop_back();
        }
    }

    static bool PolishRange(int pos, int end, LT::LexTable& lt, IT::IdTable& it)
    {
        if (end <= pos) return false;
        Buffer<Item> stack(end - pos);
        Buffer<LT::Entry> result(end - pos);
        bool needOperand = true;
        for (int i = pos; i < end; ++i)
        {
            LT::Entry e = lt[i];
            char c = e.terminal();
            if (c == '-' && needOperand && i + 1 < end && lt[i+1].terminal() == LEX_LITERAL)
            {
                e = lt[++i];
                if (e.idxTI < 0 || static_cast<std::size_t>(e.idxTI) >= it.size) return false;
                e.spelling = "-" + e.display();
                e.text = std::to_string(it.table[e.idxTI].value.vint);
                c = LEX_LITERAL;
            }
            switch (c)
            {
            case LEX_ID: case LEX_LITERAL: case LT::CharLiteral:
                if (!needOperand || e.idxTI < 0 || static_cast<std::size_t>(e.idxTI) >= it.size) return false;
                if (c == LEX_ID && i + 1 < end && lt[i+1].terminal() == LEX_LEFTHESIS)
                {
                    ++i;
                    stack.push_back({e, Call, 0, i});
                }
                else
                {
                    result.push_back(e);
                    needOperand = false;
                }
                break;
            case LEX_LEFTHESIS:
                if (!needOperand) return false;
                stack.push_back({e, Group, 0, i});
                break;
            case LEX_RIGHTHESIS:
            {
                PopOps(stack, result, 0);
                if (stack.empty()) return false;
                Item item = stack.back();
                stack.pop_back();
                if (item.kind == Call)
                {
                    int count = i == item.opening + 1 ? 0 : item.args + 1;
                    if (count && needOperand) return false;
                    item.entry.lexema[0] = LEX_CALLMARK;
                    item.entry.arity = count;
                    result.push_back(item.entry);
                }
                else if (item.kind != Group || needOperand) return false;
                needOperand = false;
                break;
            }
            case LEX_COMMA:
                if (needOperand) return false;
                PopOps(stack, result, 0);
                if (stack.empty() || stack.back().kind != Call) return false;
                ++stack.back().args;
                needOperand = true;
                break;
            case LEX_QUESTION:
                if (needOperand) return false;
                PopOps(stack, result, 2);
                stack.push_back({e, Question, 0, i});
                needOperand = true;
                break;
            case LEX_COLON:
                if (needOperand) return false;
                PopOps(stack, result, 0);
                if (stack.empty() || stack.back().kind != Question) return false;
                stack.back().kind = Operation;
                stack.back().entry.text = "?:";
                needOperand = true;
                break;
            case '+': case '-': case '*': case '/': case '%':
                if (needOperand) return false;
                PopOps(stack, result, OpPrio(c));
                stack.push_back({e, Operation, 0, i});
                needOperand = true;
                break;
            default: return false;
            }
        }
        if (needOperand) return false;
        PopOps(stack, result, 0);
        if (!stack.empty() || result.size() > static_cast<std::size_t>(end-pos)) return false;
        for (auto stream : {out, console})
        {
            if (!stream) continue;
            *stream << "Выражение: ";
            for (int i = pos; i < end; ++i) *stream << lt[i].display() << ' ';
            *stream << "\nПОЛИЗ: ";
            for (const auto& e : result)
            {
                *stream << e.display();
                if (e.terminal() == LEX_CALLMARK) *stream << '/' << e.arity;
                *stream << ' ';
            }
            *stream << '\n';
        }
        int i = pos;
        for (const auto& e : result) lt[i++] = e;
        while (i < end)
        {
            LT::Entry filler;
            filler.lexema[0] = LEX_FILLER;
            filler.sn = lt[i].sn;
            filler.pos = lt[i].pos;
            filler.text = "~";
            lt[i++] = filler;
        }
        return true;
    }

    bool PolishNotation(int pos, LT::LexTable& lt, IT::IdTable& it)
    {
        return pos >= 0 && pos < static_cast<int>(lt.size) &&
               PolishRange(pos, PolishEnd(pos, lt), lt, it);
    }

    int PolishAll(LT::LexTable& lt, IT::IdTable& it)
    {
        int count = 0;
        for (int i = 0; i < static_cast<int>(lt.size); ++i)
        {
            const char c = lt[i].terminal();
            if (c != LEX_EQUALS && c != LEX_PRINT && c != LEX_RETURN) continue;
            int start = i + 1;
            if (!PolishNotation(start, lt, it))
                Error::Fail(700, lt[i].position(), "ошибка преобразования в ПОЛИЗ");
            ++count;
            i = PolishEnd(start, lt);
        }
        return count;
    }
}
