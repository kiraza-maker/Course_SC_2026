#include "FST.h"
#include <algorithm>

namespace FST
{
    NODE::NODE(short count) : n_relation(count), relations(new RELATION[count]) {}

    NODE::NODE(std::initializer_list<RELATION> edges)
        : NODE(static_cast<short>(edges.size()))
    {
        std::copy(edges.begin(), edges.end(), relations.get());
    }

    NODE::NODE(const NODE& node) : NODE(node.n_relation)
    {
        if (n_relation) std::copy_n(node.relations.get(), n_relation, relations.get());
    }

    NODE& NODE::operator=(const NODE& node)
    {
        if (this != &node)
        {
            NODE copy(node);
            relations.swap(copy.relations);
            n_relation = node.n_relation;
        }
        return *this;
    }

    FST::FST(const std::string& text, std::initializer_list<NODE> graph)
        : string(text.c_str()), length(static_cast<int>(text.size())),
          nstates(static_cast<short>(graph.size())), nodes(new NODE[nstates]),
          rstates(new int[nstates])
    {
        std::copy(graph.begin(), graph.end(), nodes.get());
    }

    bool execute(FST& fst)
    {
        if (!fst.nstates) return false;
        // Метка состояния равна длине распознанного префикса.
        std::unique_ptr<int[]> next(new int[fst.nstates]);
        std::fill_n(fst.rstates.get(), fst.nstates, -1);
        fst.rstates[0] = 0;
        for (fst.position = 0; fst.position < fst.length; ++fst.position)
        {
            std::fill_n(next.get(), fst.nstates, -1);
            bool matched = false;
            for (short i = 0; i < fst.nstates; ++i)
            {
                if (fst.rstates[i] != fst.position) continue;
                const NODE& node = fst.nodes[i];
                for (short j = 0; j < node.n_relation; ++j)
                {
                    const RELATION& edge = node.relations[j];
                    if (edge.symbol != fst.string[fst.position]) continue;
                    if (edge.nnode < 0 || edge.nnode >= fst.nstates) return false;
                    next[edge.nnode] = fst.position + 1;
                    matched = true;
                }
            }
            if (!matched) return false;
            fst.rstates.swap(next);
        }
        return fst.rstates[fst.nstates - 1] == fst.length;
    }
}
