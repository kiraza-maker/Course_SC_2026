#pragma once

#include <string>
#include <vector>

#define IN_MAX_LEN_TEXT (1024 * 1024)
#define IN_CODE_ENDL '\n'

// ¬ Windows-1251 байт 0x98 не определЄн.
// —трока задаЄт старшую шестнадцатеричную цифру байта, столбец Ч младшую.
#define IN_CODE_TABLE { \
/*0*/ IN_::F, IN_::F, IN_::F, IN_::F, IN_::F, IN_::F, IN_::F, IN_::F, IN_::F, IN_::I, IN_CODE_ENDL, IN_::F, IN_::F, IN_CODE_ENDL, IN_::F, IN_::F, \
/*1*/ IN_::F, IN_::F, IN_::F, IN_::F, IN_::F, IN_::F, IN_::F, IN_::F, IN_::F, IN_::F, IN_::F, IN_::F, IN_::F, IN_::F, IN_::F, IN_::F, \
/*2*/ IN_::I, IN_::L, IN_::L, IN_::L, IN_::L, IN_::T, IN_::L, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::L, IN_::T, \
/*3*/ IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::L, IN_::T, IN_::L, IN_::T, \
/*4*/ IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, \
/*5*/ IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, \
/*6*/ IN_::L, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, \
/*7*/ IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::T, IN_::L, IN_::T, IN_::L, IN_::F, \
/*8*/ IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, \
/*9*/ IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::F, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, \
/*A*/ IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, \
/*B*/ IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, \
/*C*/ IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, \
/*D*/ IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, \
/*E*/ IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, \
/*F*/ IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L, IN_::L }

namespace In
{
    struct IN_
    {
        // T Ч знак €зыка, F Ч запрещЄнный байт, I Ч пробел или табул€ци€,
        // L Ч байт, разрешЄнный только внутри символьного литерала.
        enum { T = 1024, F = 2048, I = 4096, L = 8192 };

        int size = 0;
        int lines = 0;
        int ignor = 0;
        std::string text;
        std::vector<int> col;
        int code[256] = IN_CODE_TABLE;
        int endColumn = 1;
    };

    IN_ getin(const std::wstring& infile);
}
