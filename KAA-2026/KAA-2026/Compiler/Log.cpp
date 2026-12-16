#include "Log.h"
#include <ctime>
#include <iomanip>

#include "Platform.h"

namespace
{
    std::string To1251(const std::wstring& text)
    {
        const int length = static_cast<int>(text.size());
        const int size = WideCharToMultiByte(1251, WC_NO_BEST_FIT_CHARS,
            text.data(), length, nullptr, 0, nullptr, nullptr);
        if (!size)
            return {};
        std::string result(static_cast<std::size_t>(size), '\0');
        WideCharToMultiByte(1251, WC_NO_BEST_FIT_CHARS, text.data(), length,
            &result[0], size, nullptr, nullptr);
        return result;
    }

    char Kind(IT::IDTYPE kind)
    {
        switch (kind)
        {
        case IT::V: return 'V';
        case IT::F: return 'F';
        case IT::P: return 'P';
        case IT::L: return 'L';
        }
        return '-';
    }

    std::string FileName(const std::wstring& path)
    {
        return To1251(path.substr(path.find_last_of(L"\\/") + 1));
    }
}

namespace Log
{
    std::ofstream getlog(const std::wstring& logfile)
    {
        std::ofstream file(logfile.c_str(), std::ios::binary | std::ios::trunc);

        if (!file)
            throw ERROR_THROW(112);
        return file;
    }

    void WriteLog(std::ostream& log)
    {
        const std::time_t rawtime = std::time(nullptr);
        std::tm timeinfo{};
        char buffer[80]{};
        if (localtime_s(&timeinfo, &rawtime) == 0)
            std::strftime(buffer, sizeof(buffer), "%d.%m.%Y %H:%M:%S", &timeinfo);
        log << "---- Протокол ------ " << buffer << " -----------------\n";
    }

    void WriteParm(std::ostream& log, const Parm::PARM& parm)
    {
        log << "---- Параметры ------\n"
            << "-log: " << FileName(parm.log) << '\n'
            << "-out: " << FileName(parm.out) << '\n'
            << "-in: " << FileName(parm.in) << '\n'
            << "-js: " << FileName(parm.js) << '\n';
    }

    void WriteIn(std::ostream& log, const In::IN_& in)
    {
        log << "---- Исходные данные ------\n"
            << "Количество символов: " << in.size << '\n'
            << "Проигнорировано    : " << in.ignor << '\n'
            << "Количество строк   : " << in.lines << "\n\n";
    }

    void WriteError(std::ostream& log, const Error::ERROR_& error)
    {
        log << "Ошибка " << error.id << ": " << error.message;
        if (error.next.line >= 0)
            log << " (строка " << error.next.line << ", позиция " << error.next.col << ')';
        log << '\n';
    }

    void WriteCompactLT(std::ostream& log, const LT::LexTable& tokens)
    {
        log << "---- Таблица лексем ------";
        int line = 0;
        for (std::size_t i = 0; i < tokens.size; ++i)
        {
            const auto& entry = tokens[i];
            if (entry.lexema[0] == LEX_END) break;
            if (line != entry.sn)
            {
                line = entry.sn;
                log << '\n' << std::setfill('0') << std::setw(2) << line << std::setfill(' ') << ' ';
            }
            log << entry.lexema[0];
        }
        log << '\n';
    }

    void WriteLexTable(std::ostream& log, const LT::LexTable& tokens)
    {
        log << "\nТАБЛИЦА ЛЕКСЕМ\nN\tСтрока,столбец\tКод ТЛ\tТерминал\tЛексема\tЗначение\tТИ\n";
        for (std::size_t i = 0; i < tokens.size; ++i)
        {
            const LT::Entry& entry = tokens[i];
            log << i << '\t' << entry.sn << ',' << entry.pos << '\t'
                << entry.lexema[0] << '\t' << entry.terminal() << '\t'
                << LT::Name(entry.terminal()) << '\t' << entry.display();
            if (entry.terminal() == LEX_CALLMARK) log << '/' << entry.arity;
            log << '\t';
            if (entry.idxTI != LT_TI_NULLIDX)
                log << entry.idxTI;
            log << '\n';
        }
    }

    void WriteIdTable(std::ostream& log, const IT::IdTable& table, std::size_t end)
    {
        log << "---- Таблица идентификаторов ------\n"
            << "   N | id           | тип данных | вид (V,F,P,L) | первое вхождение в ТЛ | значение\n";
        for (std::size_t i = 0; i < table.size; ++i)
        {
            const auto& e = table.table[i];
            std::string name = e.id;
            if (e.prefix[0]) name = std::string(e.prefix) + "." + name;
            const char* type = e.iddatatype == IT::INT ? "INTEGER" : "STRING";
            log << std::right << std::setw(4) << i << " | " << std::left
                << std::setw(12) << name << " | " << std::setw(10) << type << " | "
                << std::setw(13) << Kind(e.idtype) << " | " << std::right
                << std::setw(21) << (e.idxfirstLE == end ? "-" : std::to_string(e.idxfirstLE)) << " | ";
            if (e.idtype != IT::L) log << '-';
            else if (e.iddatatype == IT::INT) log << e.value.vint;
            else log << '\'' << e.value.vstr.str << '\'';
            log << '\n';
        }
        log << '\n';
    }
}
