#pragma once
#include <initializer_list>
#include <memory>
#include <string>

namespace FST
{
    struct RELATION
    {
        char symbol;
        short nnode;
        RELATION(char c = 0, short n = 0) : symbol(c), nnode(n) {}
    };

    struct NODE
    {
        short n_relation = 0;
        std::unique_ptr<RELATION[]> relations;
        NODE() = default;
        explicit NODE(short count);
        NODE(std::initializer_list<RELATION> edges);
        NODE(const NODE& node);
        NODE& operator=(const NODE& node);
    };

    struct FST
    {
        const char* string;
        int length, position = 0;
        short nstates;
        std::unique_ptr<NODE[]> nodes;
        std::unique_ptr<int[]> rstates;
        FST(const std::string& text, std::initializer_list<NODE> graph);
    };
    bool execute(FST& fst);
}
