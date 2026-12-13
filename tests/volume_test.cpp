#include "../bozo/port/sc3_volume.h"
#include <cassert>

int main()
{
    using sc3::options::parseVolume;
    int percent = 100;
    assert(parseVolume("0", percent) && percent == 0);
    assert(parseVolume("35", percent) && percent == 35);
    assert(parseVolume(" 70 ", percent) && percent == 70);
    assert(parseVolume("500", percent) && percent == 100);
    assert(parseVolume("-5", percent) && percent == 0);

    percent = 100;
    for (const char *bad : {"", " ", "half", "on", "0.5", "50%", "5 0", "99999999999999999999"})
        assert(!parseVolume(bad, percent) && percent == 100);
    assert(!parseVolume(nullptr, percent) && percent == 100);
}
