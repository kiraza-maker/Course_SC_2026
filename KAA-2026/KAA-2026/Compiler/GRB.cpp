#include "GRB.h"

#define GRB_ERROR_SERIES 600
#define NS(n) Rule::Chain::N(n)
#define TS(n) Rule::Chain::T(n)

namespace GRB
{
    // На ленте MFST t означает integer, s - string, l - число, c - символ.
    // Вместо общего кода v на ленту попадает конкретный знак операции.
    static const Greibach greibach(NS('S'), TS('$'), 18, {

        // Программа. Единственность main проверяется при семантическом анализе.
        Rule(NS('S'), GRB_ERROR_SERIES + 0, 6, {
            Rule::Chain(2, TS('m'), NS('B')),
            Rule::Chain(3, TS('m'), NS('B'), NS('S')),
            Rule::Chain(2, TS('t'), NS('H')),
            Rule::Chain(2, TS('s'), NS('H')),
            Rule::Chain(3, TS('t'), NS('H'), NS('S')),
            Rule::Chain(3, TS('s'), NS('H'), NS('S'))
        }),

        // Заголовок функции после типа результата.
        Rule(NS('H'), GRB_ERROR_SERIES + 6, 1, {
            Rule::Chain(4, TS('f'), NS('I'), NS('P'), NS('B'))
        }),

        // Скобки с первым параметром и продолжением либо пустые скобки.
        Rule(NS('P'), GRB_ERROR_SERIES + 6, 2, {
            Rule::Chain(4, TS('('), NS('T'), NS('I'), NS('Q')),
            Rule::Chain(2, TS('('), NS('R'))
        }),

        // Следующий параметр или конец заголовка.
        Rule(NS('Q'), GRB_ERROR_SERIES + 6, 2, {
            Rule::Chain(4, TS(','), NS('T'), NS('I'), NS('Q')),
            Rule::Chain(1, TS(')'))
        }),

        // Тело функции или main. После закрывающей скобки требуется точка с запятой.
        Rule(NS('B'), GRB_ERROR_SERIES + 7, 1, {
            Rule::Chain(4, TS('{'), NS('N'), NS('F'), NS('X'))
        }),

        // Объявление, ввод, вывод, присваивание. Блок заканчивается оператором return.
        Rule(NS('N'), GRB_ERROR_SERIES + 3, 5, {
            Rule::Chain(5, TS('d'), NS('T'), NS('I'), NS('X'), NS('N')),
            Rule::Chain(4, TS('w'), NS('I'), NS('X'), NS('N')),
            Rule::Chain(4, TS('p'), NS('E'), NS('X'), NS('N')),
            Rule::Chain(5, TS('i'), NS('D'), NS('E'), NS('X'), NS('N')),
            Rule::Chain(3, TS('r'), NS('E'), NS('X'))
        }),

        // Тип переменной или параметра.
        Rule(NS('T'), GRB_ERROR_SERIES + 1, 2, {
            Rule::Chain(1, TS('t')),
            Rule::Chain(1, TS('s'))
        }),

        // Вызов функции, в том числе cmp и pow.
        Rule(NS('C'), GRB_ERROR_SERIES + 8, 2, {
            Rule::Chain(2, TS('('), NS('R')),
            Rule::Chain(3, TS('('), NS('E'), NS('J'))
        }),

        // Продолжение списка аргументов.
        Rule(NS('J'), GRB_ERROR_SERIES + 8, 2, {
            Rule::Chain(3, TS(','), NS('E'), NS('J')),
            Rule::Chain(1, TS(')'))
        }),

        // Операнд с продолжением или без него. Приоритет учитывается в ПОЛИЗ.
        Rule(NS('E'), GRB_ERROR_SERIES + 4, 12, {
            Rule::Chain(3, TS('-'), NS('L'), NS('G')),
            Rule::Chain(2, TS('-'), NS('L')),
            Rule::Chain(3, TS('i'), NS('C'), NS('G')),
            Rule::Chain(2, TS('i'), NS('C')),
            Rule::Chain(2, TS('i'), NS('G')),
            Rule::Chain(1, TS('i')),
            Rule::Chain(2, TS('l'), NS('G')),
            Rule::Chain(1, TS('l')),
            Rule::Chain(2, TS('c'), NS('G')),
            Rule::Chain(1, TS('c')),
            Rule::Chain(4, TS('('), NS('E'), NS('R'), NS('G')),
            Rule::Chain(3, TS('('), NS('E'), NS('R'))
        }),

        // Арифметическая операция или обе ветви условного выражения.
        Rule(NS('G'), GRB_ERROR_SERIES + 4, 6, {
            Rule::Chain(2, TS('+'), NS('E')),
            Rule::Chain(2, TS('-'), NS('E')),
            Rule::Chain(2, TS('*'), NS('E')),
            Rule::Chain(2, TS('/'), NS('E')),
            Rule::Chain(2, TS('%'), NS('E')),
            Rule::Chain(4, TS('?'), NS('E'), NS('K'), NS('E'))
        }),

        // Идентификатор.
        Rule(NS('I'), GRB_ERROR_SERIES + 11, 1, {
            Rule::Chain(1, TS('i'))
        }),

        // Закрывающая круглая скобка.
        Rule(NS('R'), GRB_ERROR_SERIES + 13, 1, {
            Rule::Chain(1, TS(')'))
        }),

        // Конец блока.
        Rule(NS('F'), GRB_ERROR_SERIES + 7, 1, {
            Rule::Chain(1, TS('}'))
        }),

        // Конец команды.
        Rule(NS('X'), GRB_ERROR_SERIES + 9, 1, {
            Rule::Chain(1, TS(';'))
        }),

        // Знак присваивания.
        Rule(NS('D'), GRB_ERROR_SERIES + 10, 1, {
            Rule::Chain(1, TS('='))
        }),

        // Разделитель ветвей условного выражения.
        Rule(NS('K'), GRB_ERROR_SERIES + 12, 1, {
            Rule::Chain(1, TS(':'))
        }),

        // Целое число после знака минус.
        Rule(NS('L'), GRB_ERROR_SERIES + 4, 1, {
            Rule::Chain(1, TS('l'))
        })
    });

    char Rule::Chain::alphabet_to_char(short s)
    {
        return static_cast<char>(isN(s) ? -s : s);
    }

    std::string Rule::Chain::name(short s)
    {
        return std::string(1, alphabet_to_char(s));
    }

    std::string Rule::Chain::getCChain() const
    {
        std::string text;
        for (auto s : nt) text += name(s);
        return text;
    }

    Rule::Rule(short left, int error, short count, std::initializer_list<Chain> right)
        : nn(left), iderror(error), size(count), chains(right)
    {
        if (size <= 0 || chains.size() != static_cast<std::size_t>(size))
            Error::Fail(1, {}, "неверное количество цепочек");
    }

    std::string Rule::getCRule(short number) const
    {
        return Chain::name(nn) + "->" +
            (number >= 0 && number < size ? chains[number].getCChain() : "?");
    }

    short Rule::getNextChain(short token, Chain& result, short j) const
    {
        for (; j >= 0 && j < size; ++j)
            if (chains[j].nt.front() == token)
            {
                result = chains[j];
                return j;
            }
        return -1;
    }

    Greibach::Greibach(short start, short bottom, short count, std::initializer_list<Rule> grammar)
        : startN(start), stbottomT(bottom), size(count), rules(grammar)
    {
        if (rules.size() != static_cast<std::size_t>(size) || find(startN) < 0)
            Error::Fail(1, {}, "неверный состав грамматики");

        // В форме Грейбах только первый символ цепочки является терминалом.
        for (short n = 0; n < size; ++n)
        {
            const auto& rule = rules[n];
            if (!Rule::Chain::isN(rule.nn) || find(rule.nn) != n)
                Error::Fail(1, {}, "неверный или повторный нетерминал");
            for (const auto& chain : rule.chains)
            {
                if (!chain.size || !Rule::Chain::isT(chain.nt[0]))
                    Error::Fail(1, {}, "цепочка должна начинаться терминалом");
                for (short i = 1; i < chain.size; ++i)
                    if (find(chain.nt[i]) < 0)
                        Error::Fail(1, {}, "не определён нетерминал");
            }
        }
    }

    short Greibach::find(short symbol) const
    {
        for (short i = 0; i < size; ++i)
            if (rules[i].nn == symbol) return i;
        return -1;
    }

    short Greibach::getRule(short symbol, Rule& result) const
    {
        short index = find(symbol);
        if (index >= 0) result = rules[index];
        return index;
    }

    const Rule& Greibach::getRule(short number) const
    {
        return rules.at(number);
    }

    const Greibach& getGreibach() { return greibach; }
}

#undef TS
#undef NS
#undef GRB_ERROR_SERIES
