#pragma once

#include <string>
#include <string_view>

namespace sc3::options
{
    inline constexpr const char *kLanguageCodes[] = {"en", "fr", "de", "es", "it"};

    inline bool languageCode(std::string_view code)
    {
        for (const char *known : kLanguageCodes)
            if (code == known)
                return true;
        return false;
    }

    inline std::string chosenLanguage(const char *variable, std::string_view saved, const char *fallback, bool european)
    {
        if (variable && *variable)
            return variable;
        if (!european)
            return {};
        if (languageCode(saved))
            return std::string(saved);
        return fallback && languageCode(fallback) ? fallback : "";
    }
}
