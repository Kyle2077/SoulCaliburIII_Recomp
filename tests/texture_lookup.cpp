#include "../bozo/port/sc3_texture_pack.h"
#include <cassert>

namespace sc3::texture_dump
{
    void write(const bozo::render::Texture &) {}
    bool exportStopping() { return false; }
}

int main()
{
    using namespace bozo::render::packs;
    using sc3::TextureKeys;
    TextureKeys pack;
    TextureKeys::List list;
    std::vector<TextureRecord> records = {{PSMT4, 1, 1, {0}}, {PSMCT32, 16, 1, std::vector<uint8_t>(64)}};
    list.records = &records;
    list.sources.assign(16, 0xffffffffu);
    list.sources[0] = 0;
    auto &key = list.keys.emplace_back();
    key.tex0 = uint64_t{PSMT4} << 20;
    key.width = key.height = 1;
    key.firstEntry = 1u << 31;
    key.paletteEntries = 16;
    key.palette = 1;
    list.byKey.emplace(key.tex0 ^ 2u ^ (1u << 17), 0);
    TextureKeys::Entry entry{&list};
    uint8_t ram[] = {1, 2, 3, 4};
    TextureKeys::GameData game{ram, 0, 0, 4, 0, 1};
    auto lookup = [&] { return pack.texture(entry, key.tex0, 1, 1, &game, true); };
    assert(!pack.texture(entry, key.tex0, 1, 1, &game));
    assert(!pack.texture(entry, key.tex0 ^ 6u, 2, 1, &game, true)); // same hash, different texture
    entry.index = 1;
    assert(!lookup());
    entry.index = 0;
    key.palette = 0xffffffffu;
    assert(!lookup());
    key.palette = 1;
    assert(lookup()->rgba[0] == 0x04030201);
    ram[0] = 5;
    ++game.upload;
    assert(lookup()->rgba[0] == 0x04030205);
    ram[0] = 6;
    pack.forgetLive();
    assert(lookup()->rgba[0] == 0x04030206);
}
