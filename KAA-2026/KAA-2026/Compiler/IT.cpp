#include "IT.h"
#include "Error.h"
#include <cstring>

namespace IT
{
    IdTable Create(std::size_t size)
    {
        if (size == 0 || size > TI_MAXSIZE)
            throw ERROR_THROW(126);
        IdTable it;
        it.maxsize = size;
        it.size = 0;
        it.table = std::make_unique<Entry[]>(size);
        return it;
    }

    int Add(IdTable& idtable, const Entry& entry)
    {
        if (!idtable.table || idtable.size >= idtable.maxsize)
            throw ERROR_THROW(126);
        const int index = static_cast<int>(idtable.size);
        idtable.table[idtable.size++] = entry;
        return index;
    }

    const Entry& GetEntry(const IdTable& idtable, int n)
    {
        if (n < 0 || static_cast<std::size_t>(n) >= idtable.size)
            throw ERROR_THROW(1);
        return idtable.table[n];
    }

    int IsId(const IdTable& idtable, const char* id, const char* prefix)
    {
        for (std::size_t i = 0; i < idtable.size; ++i)
        {
            if (idtable.table[i].idtype != L &&
                std::strncmp(idtable.table[i].id, id, ID_MAXSIZE) == 0 &&
                std::strncmp(idtable.table[i].prefix, prefix, ID_MAXSIZE) == 0)
                return static_cast<int>(i);
        }
        return TI_NULLIDX;
    }

    const char* TypeName(IDDATATYPE type)
    {
        return type == INT ? "integer" : "string";
    }
}
