#include "../bozo/port/sc3_mesh_tracking.h"

#include <cassert>
#include <cstdint>
#include <unordered_set>

int main()
{
    sc3::meshes::MeshTracking tracking;
    constexpr uint32_t file = 42, block = 0x123450;
    const auto first = tracking.beginPart(file, block, 8);
    const auto second = tracking.beginPart(file, block, 8);
    const auto otherBlock = tracking.beginPart(file, block + 16, 8);
    const auto otherFile = tracking.beginPart(file + 1, block, 8);
    std::unordered_set<uint64_t> ids;
    for (auto part : {first, second, otherBlock, otherFile})
    {
        assert(part && (part & 0xffffu) == 0);
        for (unsigned i = 2; i < 8; ++i)
            assert(ids.insert(part | i).second);
    }

    tracking.endFrame();
    assert(tracking.beginPart(file + 1, block, 8) == otherFile);
    assert(tracking.beginPart(file, block, 8) == first);
    assert(tracking.beginPart(file, block, 8) == second);

    assert(!tracking.beginPart(0, 0, 8));
    assert(!tracking.beginPart(32768, block, 8));
    assert(!tracking.beginPart(file, 0x2000000, 8));
    assert(!tracking.beginPart(file, block, 65537));
    for (unsigned i = 0; i < 256; ++i)
    {
        const auto part = tracking.beginPart(32767, 0x1ffffff, 65536);
        assert(part && ids.insert(part | 65535u).second);
    }
    assert(!tracking.beginPart(32767, 0x1ffffff, 65536));
    tracking.endFrame();
    assert(tracking.beginPart(32767, 0x1ffffff, 65536));
}
