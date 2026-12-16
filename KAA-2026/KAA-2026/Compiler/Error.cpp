#include "Error.h"
#include <cstring>
#include <cstdio>

namespace Error
{
    static const ERROR_ errors[] = {
        ERROR_ENTRY(0, "Недопустимый код ошибки"),
        ERROR_ENTRY(1, "Системный сбой"),
        ERROR_ENTRY(100, "Параметр -in должен быть задан"),
        ERROR_ENTRY(104, "Недопустимый параметр"),
        ERROR_ENTRY(110, "Ошибка открытия исходного файла (-in)"),
        ERROR_ENTRY(111, "Недопустимый символ в исходном файле (-in)"),
        ERROR_ENTRY(112, "Ошибка записи файла протокола (-log)"),
        ERROR_ENTRY(113, "Превышен максимальный размер исходного файла"),
        ERROR_ENTRY(114, "Ошибка записи JavaScript"),
        ERROR_ENTRY(115, "Не удалось найти или скопировать KAA2026Lib.cjs"),
        ERROR_ENTRY(120, "Нераспознанная лексема"),
        ERROR_ENTRY(121, "Незакрытый символьный литерал"),
        ERROR_ENTRY(122, "Неверная длина символьного литерала"),
        ERROR_ENTRY(123, "Целочисленный литерал выходит за границы диапазона integer"),
        ERROR_ENTRY(124, "Недопустимый идентификатор"),
        ERROR_ENTRY(125, "Переполнение таблицы лексем"),
        ERROR_ENTRY(126, "Переполнение таблицы идентификаторов"),
        ERROR_ENTRY(130, "Необъявленный идентификатор"),
        ERROR_ENTRY(131, "Повторное объявление идентификатора в той же области видимости"),
        ERROR_ENTRY(132, "Отсутствует точка входа main"),
        ERROR_ENTRY(133, "Повторное определение точки входа main"),
        ERROR_ENTRY(600, "Неожиданная лексема"),
        ERROR_ENTRY(601, "Ожидался тип"),
        ERROR_ENTRY(602, "Отсутствует return"),
        ERROR_ENTRY(603, "Неизвестная инструкция"),
        ERROR_ENTRY(604, "Ожидался операнд"),
        ERROR_ENTRY(605, "Выражение слишком глубокое"),
        ERROR_ENTRY(606, "Ошибка в заголовке функции"),
        ERROR_ENTRY(607, "Ошибка в границах блока"),
        ERROR_ENTRY(608, "Ошибка в аргументах функции"),
        ERROR_ENTRY(609, "Ожидается точка с запятой"),
        ERROR_ENTRY(610, "Ожидается знак присваивания"),
        ERROR_ENTRY(611, "Ожидается идентификатор"),
        ERROR_ENTRY(612, "Ожидается двоеточие в условном выражении"),
        ERROR_ENTRY(613, "Ожидается закрывающая круглая скобка"),
        ERROR_ENTRY(700, "Ошибка преобразования в ПОЛИЗ"),
        ERROR_ENTRY(701, "Несовместимые типы"),
        ERROR_ENTRY(702, "Неизвестная функция"),
        ERROR_ENTRY(703, "Неверное количество аргументов")
    };

    ERROR_ geterror(int id)
    {
        for (const ERROR_& error : errors)
            if (error.id == id)
                return error;
        return errors[0];
    }

    ERROR_ geterrorin(int id, int line, int col)
    {
        ERROR_ err = geterror(id);
        err.next.line = line;
        err.next.col = col;
        return err;
    }

    void Fail(int code, Position position, const std::string& message)
    {
        ERROR_ error = position.line ? geterrorin(code, position.line, position.column) : geterror(code);
        std::snprintf(error.message, sizeof(error.message), "%s", message.c_str());
        throw error;
    }

    std::string Format(const ERROR_& error)
    {
        std::string text = "KAA-" + std::to_string(error.id);
        if (error.next.line >= 0)
        {
            text += " (" + std::to_string(error.next.line) +
                "," + std::to_string(error.next.col) + ")";
        }
        return text + ": " + error.message;
    }
}
