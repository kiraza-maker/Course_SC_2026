#pragma once

#include "Error.h"
#include <cstddef>
#include <memory>
#include <string>

#define LEXEMA_FIXSIZE 1          // размер кода лексемы в байтах
#define LT_MAXSIZE 4096           // максимальное число лексем исходного текста
#define LT_TI_NULLIDX static_cast<int>(0xffffffffu) // нет ссылки на ТИ (-1 в Win32)

// Типы, имена и литералы KAA-2026
#define LEX_INTEGER 't'           // integer
#define LEX_STRING 't'            // string
#define LEX_ID 'i'                // идентификатор
#define LEX_LITERAL 'l'           // целый или символьный литерал

// Ключевые слова
#define LEX_FUNCTION 'f'          // function
#define LEX_DECLARE 'd'           // declare
#define LEX_RETURN 'r'            // return
#define LEX_MAIN 'm'              // main
#define LEX_PRINT 'p'             // print
#define LEX_READ 'w'              // read

// Разделители, присваивание и условное выражение
#define LEX_SEMICOLON ';'
#define LEX_COMMA ','
#define LEX_LEFTBRACE '{'
#define LEX_BRACELET '}'
#define LEX_LEFTHESIS '('
#define LEX_RIGHTHESIS ')'
#define LEX_EQUALS '='
#define LEX_QUESTION '?'
#define LEX_COLON ':'

// У арифметических операций общий код. Знак хранится в detail.
#define LEX_PLUS 'v'              // +
#define LEX_MINUS 'v'             // -
#define LEX_STAR 'v'              // *
#define LEX_DIRSLASH 'v'          // /
#define LEX_REMAINDER 'v'         // %

// Служебные лексемы
#define LEX_END '$'               // конец входной ленты
#define LEX_CALLMARK '@'          // вызов в ПОЛИЗ
#define LEX_FILLER '~'            // свободная позиция после преобразования

namespace LT
{
    // Уточнения для грамматики. Целый тип и число сохраняют коды t и l.
    constexpr char StringType = 's';
    constexpr char CharLiteral = 'c';

    struct Entry
    {
        char lexema[LEXEMA_FIXSIZE] = { LEX_END };
        int sn = 0;                    // строка в исходном тексте
        int idxTI = LT_TI_NULLIDX;      // индекс в таблице идентификаторов
        int pos = 0;                   // столбец в исходном тексте
        char detail = 0;               // s, c, знак операции или 0
        std::string text;              // значение лексемы
        std::string spelling;          // исходная запись, например 010
        int arity = -1;                // число аргументов вызова в ПОЛИЗ

        char terminal() const { return detail ? detail : lexema[0]; }
        Error::Position position() const { return { sn, pos }; }
        const std::string& display() const { return spelling.empty() ? text : spelling; }
    };

    struct LexTable
    {
        std::size_t maxsize = 0;
        std::size_t size = 0;
        std::unique_ptr<Entry[]> table;

        Entry& operator[](std::size_t n) { return table[n]; }
        const Entry& operator[](std::size_t n) const { return table[n]; }
    };

    LexTable Create(std::size_t size);
    void Add(LexTable& lextable, Entry entry);
    const Entry& GetEntry(const LexTable& lextable, std::size_t n);
    void Delete(LexTable& lextable);
    std::string Name(char terminal);
}
