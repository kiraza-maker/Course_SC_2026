#pragma once

#include <cstddef>
#include <memory>

#define ID_MAXSIZE       5
#define TI_MAXSIZE       4096
#define TI_INT_DEFAULT   0
#define TI_STR_DEFAULT   '\0'
#define TI_NULLIDX       (-1)
#define TI_STR_MAXSIZE   255

namespace IT
{
    enum IDDATATYPE { INT = 1, STR = 2 };
    enum IDTYPE { V = 1, F = 2, P = 3, L = 4 };

    struct Entry
    {
        std::size_t idxfirstLE;
        char id[ID_MAXSIZE + 1];
        char prefix[ID_MAXSIZE + 1];
        IDDATATYPE iddatatype;
        IDTYPE idtype;
        union
        {
            int vint;
            struct
            {
                unsigned char len;
                char str[TI_STR_MAXSIZE + 1];
            } vstr;
        } value;
    };

    struct IdTable
    {
        std::size_t maxsize;
        std::size_t size;
        std::unique_ptr<Entry[]> table;
    };

    IdTable Create(std::size_t size);
    int Add(IdTable& idtable, const Entry& entry);
    const Entry& GetEntry(const IdTable& idtable, int n);
    int IsId(const IdTable& idtable, const char* id, const char* prefix);
    const char* TypeName(IDDATATYPE type);
}
