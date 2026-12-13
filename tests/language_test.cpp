#include "../bozo/port/sc3_language.h"
#include <cassert>

int main()
{
    using sc3::options::chosenLanguage;
    using sc3::options::languageCode;
    for (const char *code : {"en", "fr", "de", "es", "it"})
        assert(languageCode(code));
    for (const char *code : {"", "EN", "pt", "fra"})
        assert(!languageCode(code));

    assert(chosenLanguage("de", "fr", "it", true) == "de");
    assert(chosenLanguage("xx", "fr", "it", true) == "xx");
    assert(chosenLanguage(nullptr, "fr", "it", true) == "fr");
    assert(chosenLanguage("", "fr", "it", true) == "fr");
    assert(chosenLanguage(nullptr, "", "it", true) == "it");
    assert(chosenLanguage(nullptr, "pt", "it", true) == "it");
    assert(chosenLanguage(nullptr, "", "pt", true).empty());
    assert(chosenLanguage(nullptr, "", nullptr, true).empty());

    assert(chosenLanguage("de", "fr", "it", false) == "de");
    assert(chosenLanguage(nullptr, "fr", "it", false).empty());
    assert(chosenLanguage(nullptr, "", "it", false).empty());
}
