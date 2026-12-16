#include "Out.h"
#include "Error.h"
#include "Platform.h"
#include <fstream>
#include <cstdio>
#include <sstream>

namespace Out
{
    static std::wstring LibraryPath(const std::wstring& file)
    {
        return file.substr(0, file.find_last_of(L"\\/") + 1) + L"KAA2026Lib.cjs";
    }

    // До открытия журнала исключаем пересечения с обоими экземплярами библиотеки.
    Library ResolveLibrary(const Parm::PARM& parm)
    {
        wchar_t exe[MAX_PATH]{};
        const DWORD length = GetModuleFileNameW(nullptr, exe, MAX_PATH);
        if (!length || length >= MAX_PATH)
            throw ERROR_THROW(115);

        Library library{ LibraryPath(exe), LibraryPath(parm.js) };
        for (const auto* file : { &parm.in, &parm.js, &parm.out, &parm.log, &parm.tree })
            if (Parm::SameFile(*file, library.source) ||
                Parm::SameFile(*file, library.destination) ||
                Parm::SameFile(*file, LibraryPath(*file)))
                Error::Fail(104, {}, "имя KAA2026Lib.cjs зарезервировано для библиотеки");

        return library;
    }

    static void CopyLibrary(const Library& library)
    {
        std::ifstream source(library.source.c_str(), std::ios::binary);
        if (!source || source.peek() == EOF)
            Error::Fail(115, {}, "рядом с компилятором нет доступной KAA2026Lib.cjs");

        if (Parm::SameFile(library.source, library.destination))
            return;

        // Не заменяем чужой файл с тем же именем. Повторный запуск с той же копией разрешён.
        if (CopyFileW(library.source.c_str(), library.destination.c_str(), TRUE))
            return;

        std::ifstream copy(library.destination.c_str(), std::ios::binary);
        if (!copy)
            throw ERROR_THROW(115);
        char a, b;
        while (source.get(a))
            if (!copy.get(b) || a != b)
                Error::Fail(115, {}, "в папке результата уже есть другая KAA2026Lib.cjs");
        if (source.bad() || copy.peek() != EOF || copy.bad())
            Error::Fail(115, {}, "не совпадает копия KAA2026Lib.cjs");
    }

    // Литералы в ТЛ записаны в Windows-1251. Node.js читает JavaScript в UTF-8.
    static std::string ToUtf8(const std::string& code)
    {
        if (code.empty()) return {};
        const int length = static_cast<int>(code.size());
        std::wstring wide(code.size(), L'\0');
        const int chars = MultiByteToWideChar(1251, 0, code.data(), length, &wide[0], length);
        if (!chars) throw ERROR_THROW(114);

        const int bytes = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
            wide.data(), chars, nullptr, 0, nullptr, nullptr);
        if (!bytes) throw ERROR_THROW(114);

        std::string utf8(bytes, '\0');
        if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide.data(), chars,
            &utf8[0], bytes, nullptr, nullptr) != bytes)
            throw ERROR_THROW(114);

        return utf8;
    }

    void WriteSource(const std::wstring& path, const In::IN_& in)
    {
        std::istringstream input(in.text);
        std::string line, result;
        while (std::getline(input, line))
        {
            const auto start = line.find_first_not_of(" \t");
            if (start == std::string::npos) continue;
            const auto end = line.find_last_not_of(" \t");
            bool literal = false;
            for (auto i = start; i <= end; ++i)
            {
                const char ch = line[i];
                if (ch == '\'') literal = !literal;
                if (!literal && (ch == ' ' || ch == '\t'))
                {
                    result += ' ';
                    while (i < end && (line[i+1] == ' ' || line[i+1] == '\t')) ++i;
                }
                else result += ch;
            }
            result += '|';
        }
        const auto utf8 = ToUtf8(result);
        std::ofstream file(path.c_str(), std::ios::binary | std::ios::trunc);
        file.write(utf8.data(), static_cast<std::streamsize>(utf8.size()));
        file.close();
        if (!file) Error::Fail(112, {}, "ошибка записи текста программы");
    }

    std::size_t WriteJavaScript(const std::string& code, const std::wstring& path, const Library& library)
    {
        const auto utf8 = ToUtf8(code);
        const auto separator = path.find_last_of(L"\\/");
        const std::wstring directory = path.substr(0, separator + 1);
        wchar_t temporary[MAX_PATH]{};
        if (!GetTempFileNameW(directory.c_str(), L"kaa", 0, temporary))
            Error::Fail(114, {}, "не удалось создать временный файл для JavaScript");

        try
        {
            std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
            file.write(utf8.data(), static_cast<std::streamsize>(utf8.size()));
            file.close();
            if (!file)
                throw ERROR_THROW(114);

            CopyLibrary(library);
            if (!MoveFileExW(temporary, path.c_str(), MOVEFILE_REPLACE_EXISTING))
                throw ERROR_THROW(114);
        }
        catch (...)
        {
            DeleteFileW(temporary);
            throw;
        }
        return utf8.size();
    }
}
