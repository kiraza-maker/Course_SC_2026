#include "Parm.h"
#include "Error.h"

#include "Platform.h"

namespace
{
    std::wstring FullPath(const std::wstring& path)
    {
        const DWORD size = GetFullPathNameW(path.c_str(), 0, nullptr, nullptr);
        if (!size)
            Error::Fail(104, {}, "некорректный путь");

        std::wstring result(size, L'\0');
        const DWORD written = GetFullPathNameW(path.c_str(), size, &result[0], nullptr);
        if (!written || written >= size)
            Error::Fail(104, {}, "некорректный путь");

        result.resize(written);
        return result;
    }

    bool ExistingIdentity(const std::wstring& path, BY_HANDLE_FILE_INFORMATION& identity)
    {
        const HANDLE file = CreateFileW(path.c_str(), 0,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
            OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
        if (file == INVALID_HANDLE_VALUE)
            return false;

        const BOOL found = GetFileInformationByHandle(file, &identity);
        CloseHandle(file);
        return found != 0;
    }

}

namespace Parm
{
    bool SameFile(const std::wstring& a, const std::wstring& b)
    {
        if (CompareStringOrdinal(a.c_str(), -1, b.c_str(), -1, TRUE) == CSTR_EQUAL)
            return true;

        BY_HANDLE_FILE_INFORMATION left{}, right{};
        return ExistingIdentity(a, left) && ExistingIdentity(b, right) &&
            left.dwVolumeSerialNumber == right.dwVolumeSerialNumber &&
            left.nFileIndexHigh == right.nFileIndexHigh &&
            left.nFileIndexLow == right.nFileIndexLow;
    }

    PARM getparm(int argc, wchar_t* argv[])
    {
        PARM parm;
        for (int i = 1; i < argc; ++i)
        {
            const std::wstring arg = argv[i];
            if (arg == L"-trace" && !parm.trace) { parm.trace = true; continue; }
            if (arg == L"-rpn" && !parm.rpn) { parm.rpn = true; continue; }
            std::wstring* value = nullptr;
            std::size_t offset = 5;
            if (arg.compare(0, 4, PARM_IN) == 0)
            {
                value = &parm.in;
                offset = 4;
            }
            else if (arg.compare(0, 5, PARM_OUT) == 0)
                value = &parm.out;
            else if (arg.compare(0, 4, PARM_JS) == 0)
            {
                value = &parm.js;
                offset = 4;
            }
            else if (arg.compare(0, 5, PARM_LOG) == 0)
                value = &parm.log;

            if (!value || !value->empty() || arg.size() == offset)
                Error::Fail(104, {}, "неизвестный, повторный или пустой параметр");

            *value = arg.substr(offset);
        }

        if (parm.in.empty())
            throw ERROR_THROW(100);
        // Прежняя команда -out:program.js также остаётся рабочей.
        if (!parm.out.empty() && (parm.out.size() < 4 ||
            CompareStringOrdinal(parm.out.c_str() + parm.out.size() - 4, 4, L".txt", 4, TRUE) != CSTR_EQUAL))
        {
            if (!parm.js.empty()) throw ERROR_THROW(104);
            parm.js.swap(parm.out);
        }

        parm.in = FullPath(parm.in);
        const auto inputDir = parm.in.substr(0, parm.in.find_last_of(L"\\/") + 1);
        parm.js = parm.js.empty() ? inputDir + L"program.js" : FullPath(parm.js);
        const auto folder = parm.js.substr(0, parm.js.find_last_of(L"\\/") + 1);
        parm.out = parm.out.empty() ? folder + L"out.txt" : FullPath(parm.out);
        parm.log = parm.log.empty() ? folder + L"log.txt" : FullPath(parm.log);
        parm.tree = folder + L"tree.txt";

        const std::wstring* files[] = { &parm.in, &parm.js, &parm.out, &parm.log, &parm.tree };
        for (int i = 1; i < 5; ++i)
            for (int j = 0; j < i; ++j)
                if (SameFile(*files[i], *files[j]))
                    Error::Fail(104, {}, "имена входного и выходных файлов должны различаться");

        const DWORD attr = GetFileAttributesW(parm.js.c_str());
        if (GetFileAttributesW(folder.c_str()) == INVALID_FILE_ATTRIBUTES ||
            (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY)))
            throw ERROR_THROW(114);
        return parm;
    }
}
