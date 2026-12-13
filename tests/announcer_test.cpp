#include "../bozo/sound/sc3_announcer.h"
#include <cassert>

int main()
{
    using sc3::audio::announcer::restore;
    constexpr uint32_t size = 7120;
    uint8_t live[size]{}, boot[size]{};
    boot[2] = 0x32;
    assert(!restore(live, boot, size));
    live[16] = 0xff;
    assert(!restore(live, boot, size)); // even a matching length cannot identify the clip
    assert(!restore(live, boot, 2432));
    std::fill_n(live, size, 'V');
    assert(restore(live, boot, size));
    assert(!restore(live, boot, size - 1));
    boot[2] = 0;
    assert(!restore(live, boot, size));
    boot[0] = 0xff;
    assert(!restore(live, boot, size));
}
