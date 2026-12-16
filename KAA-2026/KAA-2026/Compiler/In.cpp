#include "In.h"
#include "Error.h"
#include <fstream>

#include "Platform.h"

namespace In
{
    IN_ getin(const std::wstring& infile)
    {
        IN_ in;
        std::ifstream file(infile.c_str(), std::ios::binary);

        if (!file.is_open())
            throw ERROR_THROW(110);

        std::string source;
        char raw;
        while (file.get(raw))
        {
            if (source.size() >= IN_MAX_LEN_TEXT)
                throw ERROR_THROW(113);
            source.push_back(raw);
        }
        if (!file.eof() || file.bad())
            Error::Fail(110, {}, "не удалось прочитать исходный файл");

        // Исходный текст KAA хранится в Windows-1251 без метки BOM.
        if (source.compare(0, 3, "\xef\xbb\xbf") == 0 ||
            source.compare(0, 2, "\xff\xfe") == 0 ||
            source.compare(0, 2, "\xfe\xff") == 0)
            Error::Fail(111, {1, 1}, "сохраните файл .kaa в Windows-1251 без BOM");

        in.text.reserve(source.size());
        in.col.reserve(source.size());
        int line = 0;
        int col = 1;
        for (std::size_t offset = 0; offset < source.size(); ++offset)
        {
            const unsigned char ch = static_cast<unsigned char>(source[offset]);
            const int action = in.code[ch];
            if (ch == '\r' && offset + 1 < source.size() && source[offset + 1] == '\n')
            {
                ++in.ignor;
                continue;
            }
            if (action == IN_CODE_ENDL)
            {
                in.text.push_back(IN_CODE_ENDL);
                in.col.push_back(col);
                ++line;
                col = 1;
                continue;
            }

            in.text.push_back(static_cast<char>(ch));
            in.col.push_back(col);
            ++col;
        }

        in.size = static_cast<int>(in.text.size());
        in.lines = in.size == 0 ? 0 : line + 1;
        in.endColumn = col;
        return in;
    }
}
