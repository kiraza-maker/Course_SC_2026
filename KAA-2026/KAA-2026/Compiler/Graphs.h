#pragma once
#include "FST.h"

namespace Graphs
{
    inline FST::NODE Edge(char c, short target)
    {
        return FST::NODE{{c, target}};
    }

    inline FST::NODE Range(char first, char last)
    {
        FST::NODE node(static_cast<short>(last - first + 1));
        for (int c = first; c <= last; ++c)
            node.relations[c - first] = FST::RELATION(static_cast<char>(c), 1);
        return node;
    }

    inline FST::NODE LiteralBody()
    {
        FST::NODE node(223);
        int i = 0;
        for (int c = 32; c <= 255; ++c)
            if (c != 127)
                node.relations[i++] = FST::RELATION(static_cast<char>(c), c == 39 ? 2 : 1);
        return node;
    }
}

#define KAA_IDENTIFIER {Graphs::Range('a','z'), Graphs::Range('a','z')}
#define KAA_NUMBER(last) {Graphs::Range('0',last), Graphs::Range('0',last)}
#define KAA_CHARACTER {Graphs::Edge(39,1), Graphs::LiteralBody(), FST::NODE()}
#define KAA_INTEGER {Graphs::Edge('i',1), Graphs::Edge('n',2), Graphs::Edge('t',3), Graphs::Edge('e',4), Graphs::Edge('g',5), Graphs::Edge('e',6), Graphs::Edge('r',7), FST::NODE()}
#define KAA_STRING {Graphs::Edge('s',1), Graphs::Edge('t',2), Graphs::Edge('r',3), Graphs::Edge('i',4), Graphs::Edge('n',5), Graphs::Edge('g',6), FST::NODE()}
#define KAA_FUNCTION {Graphs::Edge('f',1), Graphs::Edge('u',2), Graphs::Edge('n',3), Graphs::Edge('c',4), Graphs::Edge('t',5), Graphs::Edge('i',6), Graphs::Edge('o',7), Graphs::Edge('n',8), FST::NODE()}
#define KAA_DECLARE {Graphs::Edge('d',1), Graphs::Edge('e',2), Graphs::Edge('c',3), Graphs::Edge('l',4), Graphs::Edge('a',5), Graphs::Edge('r',6), Graphs::Edge('e',7), FST::NODE()}
#define KAA_RETURN {Graphs::Edge('r',1), Graphs::Edge('e',2), Graphs::Edge('t',3), Graphs::Edge('u',4), Graphs::Edge('r',5), Graphs::Edge('n',6), FST::NODE()}
#define KAA_PRINT {Graphs::Edge('p',1), Graphs::Edge('r',2), Graphs::Edge('i',3), Graphs::Edge('n',4), Graphs::Edge('t',5), FST::NODE()}
#define KAA_READ {Graphs::Edge('r',1), Graphs::Edge('e',2), Graphs::Edge('a',3), Graphs::Edge('d',4), FST::NODE()}
#define KAA_MAIN {Graphs::Edge('m',1), Graphs::Edge('a',2), Graphs::Edge('i',3), Graphs::Edge('n',4), FST::NODE()}
