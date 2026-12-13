#include "../bozo/sound/sc3_announcer.h"
#include <cassert>

int main()
{
    using sc3::audio::announcer::restore;
    constexpr uint32_t clip = 0x01f7de00, stream = 0x01900000, size = 2432;
    uint8_t live[size]{}, boot[size]{};
    boot[2] = 0x32;
    assert(!restore(clip, live, boot, size));
    live[16] = 0xff;
    assert(restore(clip, live, boot, size));
    assert(!restore(stream, live, boot, size));
    assert(!restore(clip + 16, live, boot, size));
    assert(!restore(clip, live, boot, size - 16));
    assert(!restore(clip, live, boot, size - 1));
    boot[2] = 0;
    assert(!restore(clip, live, boot, size));
    boot[0] = 0xff;
    assert(!restore(clip, live, boot, size));
    boot[0] = 1;
    std::fill_n(live, size, 'V');
    assert(restore(clip, live, boot, size));
    assert(restore(clip + 16, live, boot, size));
}
