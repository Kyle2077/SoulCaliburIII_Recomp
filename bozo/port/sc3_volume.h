#pragma once

#include <algorithm>
#include <cerrno>
#include <cstdlib>

namespace sc3::options
{
    inline bool parseVolume(const char *text, int &percent)
    {
        if (!text)
            return false;
        char *end = nullptr;
        errno = 0;
        const long value = std::strtol(text, &end, 10);
        if (end == text || errno == ERANGE)
            return false;
        while (*end == ' ' || *end == '\t')
            ++end;
        if (*end != '\0')
            return false;
        percent = static_cast<int>(std::clamp(value, 0l, 100l));
        return true;
    }
}
