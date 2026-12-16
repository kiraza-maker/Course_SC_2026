#pragma once
#include "LT.h"
#include <vector>
#include <initializer_list>

namespace GRB
{
    using GRBALPHABET = short;

    struct Rule
    {
        struct Chain
        {
            short size = 0;
            std::vector<GRBALPHABET> nt;
            Chain() = default;
            template<class... Symbols>
            Chain(short count, Symbols... symbols) : size(count), nt{ symbols... }
            {
                if (nt.size() != static_cast<std::size_t>(size))
                    Error::Fail(1, {}, "неверная длина цепочки");
            }
            static GRBALPHABET T(int t) { return static_cast<short>(t); }
            static GRBALPHABET N(char n) { return static_cast<short>(-n); }
            static bool isT(short s) { return s > 0; }
            static bool isN(short s) { return s < 0; }
            static char alphabet_to_char(short s);
            static std::string name(short s);
            std::string getCChain() const;
        };

        short nn = 0;
        int iderror = 600;
        short size = 0;
        std::vector<Chain> chains;
        Rule() = default;
        Rule(short left, int error, short count, std::initializer_list<Chain> right);
        std::string getCRule(short number) const;
        short getNextChain(short token, Chain& result, short j = 0) const;
    };

    struct Greibach
    {
        short startN = 0, stbottomT = 0, size = 0;
        std::vector<Rule> rules;
        Greibach() = default;
        Greibach(short start, short bottom, short count, std::initializer_list<Rule> grammar);
        short getRule(short symbol, Rule& result) const;
        const Rule& getRule(short number) const;
        short find(short symbol) const;
    };
    const Greibach& getGreibach();
}
