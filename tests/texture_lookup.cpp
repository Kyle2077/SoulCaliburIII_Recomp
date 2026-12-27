#include "../bozo/port/sc3_texture_pack.h"
#include "../bozo/port/sc3_recolour.h"
#include "bozo/render/png_write.h"
#include "bozo/render/texture_replace.h"

#include "sc3_pcsx2.h"
#include "sc3_dds.h"

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string_view>
#include <thread>

namespace sc3::texture_dump
{
    void write(const bozo::render::Texture &) {}
    bool exportStopping() { return false; }
}

static std::filesystem::path writeTexture(const char *folder, const sc3::TexturePtr &texture, uint32_t colour)
{
    char name[24];
    std::snprintf(name, sizeof(name), "%016llx.png", static_cast<unsigned long long>(bozo::render::textureIdentity(*texture)));
    const uint32_t pixels[] = {colour, colour, colour, colour};
    std::filesystem::create_directories(folder);
    const auto path = std::filesystem::path(folder) / name;
    assert(bozo::render::writePng(path.string(), reinterpret_cast<const uint8_t *>(pixels), 2, 2, true));
    return path;
}

static void writeBc7(std::filesystem::path path)
{
    uint32_t dds[37 + 8] = {};
    dds[0] = 0x20534444;
    dds[1] = 124;
    dds[3] = dds[4] = dds[7] = 2;
    dds[19] = 32;
    dds[20] = 4;
    dds[21] = 0x30315844;
    dds[32] = 98;
    dds[33] = 3;
    dds[35] = 1;
    dds[37] = dds[41] = 0x40; // BC7 mode 6 with zero endpoints at both mip levels.
    std::ofstream out(path.replace_extension(".DDS"), std::ios::binary);
    out.write(reinterpret_cast<const char *>(dds), sizeof(dds));
    assert(out);
}

static sc3::TexturePtr replacement(const sc3::TexturePtr &source)
{
    using namespace std::chrono;
    const auto deadline = steady_clock::now() + seconds(5);
    for (;;)
    {
        bool loading = false;
        auto copy = bozo::render::TextureReplacements::instance().find(source, loading);
        if (!loading)
            return copy;
        assert(steady_clock::now() < deadline);
        std::this_thread::sleep_for(milliseconds(1));
    }
}

static void checkNames()
{
    using namespace bozo::render::packs;
    using namespace sc3::pcsx2;
    uint64_t id;
    assert(!filename("0-00000013.png", id));
    assert(!filename("0123456789abcdef.dds", id));
    assert(!filename("f-0-r2x2-00000013-mip1.png", id));
    assert(!filename("f-0-r2x-00000013.dds", id));
    assert(!filename("f-0-r2x2-00000013.jpg", id));
    const auto check = [&](const Image &image, const char *path) {
        assert(filename(path, id));
        auto ids = aliases(image);
        assert(std::find(ids.begin(), ids.end(), id) != ids.end());
    };
    uint32_t palette[256] = {};
    auto test = [&](unsigned psm, unsigned w, unsigned h, unsigned bits, const char *path) {
        std::vector<uint8_t> data;
        for (unsigned i = 0; i < w * h; ++i)
        {
            uint32_t value = 73 * i + 13;
            if (psm == PSMCT32)
                for (int j = 0; j < 4; ++j)
                    data.push_back(value >> (j * 8));
            else
                data.push_back(value & (psm == PSMT4 ? 15 : 255));
        }
        auto image = std::make_shared<bozo::render::Texture>();
        Record record{psm, w, h, std::move(data)};
        decodeRecord(*image, w, h, psm, record, palette, 0);
        note(image, uint64_t(bits) << 20, record, palette);
        check(image, path);
    };
    test(PSMT4, 32, 16, 0x1154, "539b668bec110cc0-2ffb6918c12c256e-00001154.dds");
    test(PSMT8, 16, 16, 0x1113, "a6edcce773fc2510-de5f15ab6daf7941-00001113.dds");
    test(PSMT8, 16, 48, 0x1913, "f2d85977d30aa037-de5f15ab6daf7941-r0x48-00001913.dds");
    test(PSMT8, 16, 17, 0x1513, "6ed64dccbfecf1cc-de5f15ab6daf7941-r0x17-00001513.dds");
    test(PSMT8, 16, 17, 0x1513, "bad836146fada0e9-de5f15ab6daf7941-r0x17-00001513.dds");
    test(PSMCT32, 8, 8, 0xcc0, "92708b38de6308e1-00000cc0.png");
    auto blank = std::make_shared<bozo::render::Texture>();
    Record clear{PSMCT32, 128, 96, std::vector<uint8_t>(128 * 96 * 4)};
    decode(*blank, 128, 96, clear, palette);
    note(blank, uint64_t{0x1dc0} << 20, clear, palette);
    check(blank, "abfafd04ea2d4800-r0x96-00001dc0.dds");
    auto image = std::make_shared<bozo::render::Texture>();
    image->width = image->height = 1;
    Record record{PSMT4, 1, 1, {0}};
    note(image, uint64_t{0x2a94} << 20, record, palette);
    check(image, "c44bdff4074eecdb-2ffb6918c12c256e-r1x1-00002a94.dds");
    check(image, "c44bdff4074eecdb-2ffb6918c12c256e-r1000000010000-00006a94.DDS");
    auto page = std::make_shared<bozo::render::Texture>();
    Record indices{PSMT4, 2, 2, {1, 2, 3, 0}};
    decodeRecord(*page, 2, 2, PSMT4, indices, palette, 0);
    note(page, uint64_t{0x2a94} << 20, indices, palette);
    auto cropped = std::make_shared<bozo::render::Texture>(*image);
    cropped->rgba = {0};
    crop(cropped, page, 1, 1);
    check(cropped, "c44bdff4074eecdb-2ffb6918c12c256e-r1x1-00002a94.dds");
    auto joined = std::make_shared<bozo::render::Texture>(*image);
    join(joined, image, {image});
    check(joined, "3325230e1f285505-2ffb6918c12c256e-r1x1-00002a94.dds");
}

static void checkPagePadding()
{
    using namespace bozo::render::packs;
    using namespace sc3::pcsx2;
    const auto pixels = [](unsigned count, unsigned step, unsigned start) {
        std::vector<uint8_t> data(count);
        for (unsigned i = 0; i < count; ++i)
            data[i] = static_cast<uint8_t>(i * step + start);
        return data;
    };
    Record front{PSMT8, 16, 17, pixels(16 * 17, 73, 13)};
    Page back{0x40, {PSMT8, 128, 64, pixels(128 * 64, 17, 31)}};
    const uint64_t tex0 = (uint64_t{0x1513} << 20) | (2u << 14) | 0x44;
    uint32_t palette[256] = {};
    auto image = std::make_shared<bozo::render::Texture>();
    decodeRecord(*image, 16, 17, PSMT8, front, palette, 0);
    uint64_t padded, original;
    assert(filename("28beb817f0dd62e9-de5f15ab6daf7941-r0x17-00001513.dds", padded));
    assert(filename("6ed64dccbfecf1cc-de5f15ab6daf7941-r0x17-00001513.dds", original));
    const auto found = [&] {
        setBackgrounds({back});
        note(image, tex0, front, palette);
        return select(image, 0, [&](uint64_t id) { return id == padded; }).base;
    };
    assert(found() == padded);
    assert(select(image, 0, [&](uint64_t id) { return id == padded || id == original; }).base == original);
    back.block = 0x41;
    assert(!found());
    back.block = 0x40;
    palette[6] = 1;
    assert(!found());
    palette[6] = 0;
    auto nibbles = pixels(128 * 128, 17, 31);
    for (auto &value : nibbles)
        value &= 15;
    back.record = {PSMT4, 128, 128, std::move(nibbles)};
    assert(filename("e63eaba065a3bf43-de5f15ab6daf7941-r0x17-00001513.dds", padded));
    assert(found() == padded);
    front.texels = pixels(16 * 17, 73, 14);
    assert(!found());
    setBackgrounds({});
}

static void checkMipReplacements()
{
    using namespace bozo::render;
    using namespace sc3::pcsx2;
    uint32_t palette[256] = {};
    auto make = [&](unsigned side, uint64_t bits) {
        auto image = std::make_shared<Texture>();
        Record record{packs::PSMT4, side, side, std::vector<uint8_t>(side * side)};
        packs::decodeRecord(*image, side, side, record.psm, record, palette, 0);
        note(image, bits << 20, record, palette);
        return image;
    };
    auto base = make(4, 0x2a94), mip = make(2, 0x2654), last = make(1, 0x2214);
    auto joined = std::make_shared<Texture>(*base);
    joined->levels = {mip->rgba, last->rgba};
    join(joined, base, {mip, last});

    const auto folder = std::filesystem::path("stages");
    std::filesystem::create_directories(folder);
    const auto full = folder / "179bf729d80ef336-2ffb6918c12c256e-r4x4-00002a94.png";
    auto lower = folder / "e864e5893a273242-2ffb6918c12c256e-r2x2-00002654.png";
    const auto write = [](const auto &path, uint32_t side, uint32_t colour) {
        const std::vector<uint32_t> pixels(side * side, colour);
        assert(writePng(path.string(), reinterpret_cast<const uint8_t *>(pixels.data()), side, side, true));
    };
    auto &replacements = TextureReplacements::instance();
    const auto single = folder / "d0a66a65c7528968-2ffb6918c12c256e-r4x4-00002a94.png";
    write(single, 4, 0x40404040);
    replacements.setFolder(folder.string());
    assert(replacement(base)->levels.empty());
    assert(replacement(joined)->levels == joined->levels);
    std::filesystem::remove(single);
    assert(replacements.rescan());
    assert(!replacement(joined));
    write(lower, 4, 0x14141414);
    replacements.setFolder(folder.string());
    assert(!replacement(base));
    auto copy = replacement(joined);
    assert(copy && copy->rgba == base->rgba && copy->levels[0] == std::vector<uint32_t>(4, 0x14141414));
    assert(copy->levels[1] == last->rgba);
    write(full, 8, 0x20202020);
    assert(replacements.rescan());
    copy = replacement(joined);
    assert(copy && copy->rgba == std::vector<uint32_t>(64, 0x20202020));
    assert(copy->levels[0] == std::vector<uint32_t>(16, 0x14141414));
    write(full, 64, 0x21212121);
    write(lower, 32, 0x15151515);
    assert(replacements.rescan());
    copy = replacement(joined);
    assert(copy && copy->rgba == std::vector<uint32_t>(64 * 64, 0x21212121));
    assert(copy->levels[0] == std::vector<uint32_t>(32 * 32, 0x15151515));
    write(full, 128, 0x22222222);
    assert(replacements.rescan());
    assert(!replacement(joined));
    write(full, 8, 0x20202020);
    std::filesystem::remove(lower);
    write(lower, 2, 0x30303030);
    assert(replacements.rescan());
    copy = replacement(joined);
    assert(copy && copy->levels[0] == base->rgba);
    write(full, 4, 0x40404040);
    assert(replacements.rescan());
    copy = replacement(joined);
    assert(copy && copy->levels[0] == std::vector<uint32_t>(4, 0x30303030));
    writeBc7(lower);
    assert(replacements.rescan());
    copy = replacement(joined);
    assert(copy && copy->levels[0] == std::vector<uint32_t>(4, 0));
    char native[24];
    std::snprintf(native, sizeof(native), "%016llx.png", static_cast<unsigned long long>(textureIdentity(*joined)));
    write(folder / native, 4, 0x50505050);
    assert(replacements.rescan());
    copy = replacement(joined);
    assert(copy && copy->rgba[0] == 0x50505050 && copy->levels == joined->levels);
}

static void checkPaletteGuides()
{
    using namespace bozo::render;
    using namespace sc3::pcsx2;
    const auto folder = std::filesystem::path("guides");
    std::filesystem::create_directories(folder);
    const auto variant = folder / "5e5764bda317df0f-2ffb6918c12c256e-r2x2-00002a94.png";
    const auto exact = folder / "5e5764bda317df0f-3f80fbbd3c7b93f3-r2x2-00002a94.png";
    uint32_t pixels[16];
    for (unsigned i = 0; i < 16; ++i)
        pixels[i] = ((i / 8) ^ (i / 2 % 2)) ? 0x80ff0000 : 0x80000000;
    assert(writePng(variant.string(), reinterpret_cast<const uint8_t *>(pixels), 4, 4, true));
    auto &pool = TextureReplacements::instance();
    pool.setFolder(folder.string());
    const auto make = [](const char *leaf, uint32_t colour, uint8_t last) {
        uint32_t palette[256] = {colour, 0x8000ff00};
        Record r{packs::PSMT4, 2, 2, {0, 1, 1, last}};
        auto image = std::make_shared<Texture>();
        packs::decodeRecord(*image, 2, 2, r.psm, r, palette, 0);
        note(image, uint64_t{0x2a94} << 20, r, palette, leaf);
        return image;
    };
    assert(!replacement(make("/2/1", 0x800000ff, 0)));
    assert(!replacement(make("/5/1", 0x800000ff, 1)));
    const auto base = make("/5/1", 0x800000ff, 0);
    const auto other = make("/6/1", 0x80000040, 0);
    auto window = std::make_shared<Texture>(*base);
    crop(window, base, 0, 0);
    assert(replacement(window));
    const auto guided = replacement(base);
    assert(guided && guided->width == 4 && guided->height == 4 && guided->levels.at(0) == base->rgba);
    assert(guided->rgba[0] == 0x800000ff && guided->rgba[3] == 0x8000ff00);
    for (auto pixel : guided->rgba)
        assert((pixel & 0xffff0000) == 0x80000000);
    assert(replacement(other)->rgba[0] == 0x80000040);
    assert(replacement(base) == guided);
    std::filesystem::rename(variant, exact);
    assert(pool.rescan());
    assert(replacement(base)->rgba[3] == 0x80ff0000);
    std::filesystem::remove(exact);
    assert(pool.rescan());
    assert(!replacement(base) && !replacement(other));
}

static void checkRegionGuides()
{
    using namespace bozo::render;
    using namespace sc3::pcsx2;
    const auto folder = std::filesystem::path("regions");
    std::filesystem::create_directories(folder);
    const auto path = folder / "abcdef-3f80fbbd3c7b93f3-r2x2-00002a94.png";
    uint32_t palette[256] = {0x800000ff, 0x8000ff00};
    const auto make = [&](std::vector<uint8_t> indices, std::string_view leaf = {}) {
        Record r{packs::PSMT4, 2, 2, std::move(indices)};
        auto image = std::make_shared<Texture>();
        decode(*image, 2, 2, r, palette);
        note(image, uint64_t{0x2a94} << 20, r, palette, leaf);
        return image;
    };
    uint32_t pixels[16];
    for (unsigned i = 0; i < 16; ++i)
        pixels[i] = palette[(i / 8) ^ (i / 2 % 2)] - 0x01000000;
    assert(writePng(path.string(), reinterpret_cast<const uint8_t *>(pixels), 4, 4, true));
    auto &pool = TextureReplacements::instance();
    pool.setFolder(folder.string());
    const auto source = make({0, 1, 1, 0});
    const auto guided = replacement(source);
    assert(guided && guided->levels.at(0) == source->rgba);
    assert(guided->rgba[0] == palette[0] && guided->rgba[3] == palette[1]);
    const auto top = make({0, 1, 128, 129}, "/6/1");
    const auto bottom = make({128, 129, 0, 1});
    assert(top->rgba == bottom->rgba && top->rgba[2] == palette[0] && top->rgba[3] == palette[1]);
    assert(aliases(top).empty() && aliases(bottom).empty());
    const auto partial = replacement(top);
    assert(partial && partial->levels.at(0) == top->rgba);
    const auto combined = overPrevious(top, make({0, 0, 0, 1}));
    auto window = std::make_shared<Texture>(*combined);
    crop(window, combined, 0, 0);
    assert(replacement(window));
    assert(!replacement(bottom));
    assert(replacement(top) == partial);
    assert(!replacement(make({0, 1, 0, 1})));
    const auto rejected = make({1, 0, 0, 1});
    assert(!replacement(rejected));
    pool.setDerived([source](const auto &, bool &) { return source; });
    assert(replacement(rejected) == source);
    pool.setDerived({});
    palette[5] = 1;
    assert(!replacement(make({0, 1, 1, 0})));
    assert(!replacement(make({0, 1, 128, 129}, "/6/1")));
}

static void checkPreviousUpload()
{
    using namespace bozo::render;
    using namespace sc3::pcsx2;
    const auto make = [](std::vector<uint8_t> indices, uint32_t colour, uint64_t bits = 0x2a94) {
        Record record{packs::PSMT4, 2, 2, std::move(indices)};
        uint32_t palette[256] = {0, colour};
        auto image = std::make_shared<Texture>();
        decode(*image, 2, 2, record, palette);
        note(image, bits << 20, record, palette);
        return image;
    };
    const auto front = make({1, 0, 128, 129}, 0x800000ff);
    const auto back = make({0, 1, 1, 0}, 0x80ff0000);
    const auto expected = make({1, 0, 1, 0}, 0x800000ff);
    auto result = overPrevious(front, back);
    assert(result != front && result->rgba == expected->rgba);
    assert(!aliases(result).empty() && aliases(result) == aliases(expected));
    assert(overPrevious(front, back) == result);
    assert(overPrevious(front, make({0, 0, 0, 0}, 0)) != result);
    assert(overPrevious(front, make({0, 0, 0, 0}, 0, 0x2654)) == front);
    assert(overPrevious(front, make({0, 0, 128, 128}, 0)) == front);
    const auto middle = make({128, 128, 1, 0}, 0x80ff0000);
    assert(overPrevious(front, middle)->rgba == expected->rgba);
    const auto incomplete = overPrevious(front, make({0, 128, 1, 128}, 0));
    assert(aliases(incomplete).empty());
    assert(overPrevious(incomplete, back)->rgba == expected->rgba);
    assert(overPrevious(expected, back) == expected);
    assert(aliases(front).empty());
    auto base = std::make_shared<Texture>();
    Record record{packs::PSMT4, 4, 4, std::vector<uint8_t>(16)};
    uint32_t palette[256] = {};
    decode(*base, 4, 4, record, palette);
    note(base, uint64_t{0x2ed4} << 20, record, palette);
    auto joined = std::make_shared<Texture>(*base);
    joined->levels = {result->rgba};
    join(joined, base, {result});
    assert(aliases(joined, 1) == aliases(expected));
}

static void checkDds()
{
    for (unsigned type : {0x31545844u, 0x33545844u, 0x35545844u, 71u, 74u, 77u, 98u})
    {
        const bool dx10 = type < 100;
        uint32_t header[37] = {};
        header[0] = 0x20534444;
        header[1] = 124;
        header[3] = 3;
        header[4] = 5;
        header[19] = 32;
        header[20] = 4;
        header[21] = dx10 ? 0x30315844 : type;
        header[32] = type;
        header[33] = 3;
        header[35] = 1;
        const auto read = [&](unsigned bytes, bool want) {
            uint8_t data[32] = {};
            std::ofstream out("test.dds", std::ios::binary);
            out.write(reinterpret_cast<char *>(header), dx10 ? 148 : 128);
            out.write(reinterpret_cast<char *>(data), bytes);
            out.close();
            std::vector<std::vector<uint8_t>> blocks;
            std::vector<std::vector<uint32_t>> levels;
            std::vector<uint32_t> rgba;
            std::string why;
            uint32_t w, h;
            assert(sc3::readDds("test.dds", w, h, blocks, rgba, levels, why) == want);
            if (want)
                assert(w == 5 && h == 3 && rgba.size() == 15 && blocks.empty() && levels.empty());
        };
        const unsigned bytes = type == 71 || type == 0x31545844 ? 16 : 32;
        read(bytes, true);
        read(bytes - 1, false);
        header[4] = 0xffffffff;
        read(bytes, false);
    }
}

int main(int argc, char **argv)
{
    const bool expectTexelStats = argc == 2 && std::string_view(argv[1]) == "--expect-texel-stats";
    checkNames();
    checkPagePadding();
    checkDds();
    checkPaletteGuides();
    checkRegionGuides();
    checkPreviousUpload();
    checkMipReplacements();
    using namespace bozo::render::packs;
    using sc3::TextureKeys;
    TextureKeys pack;
    TextureKeys::List list;
    std::vector<TextureRecord> records = {{PSMT4, 1, 1, {0}}, {PSMCT32, 16, 1, std::vector<uint8_t>(64)}};
    list.records = &records;
    list.sources.assign(16, 0xffffffffu);
    list.sources[0] = 0;
    list.sources.insert(list.sources.end(), {4, 1});
    auto &key = list.keys.emplace_back();
    key.tex0 = uint64_t{PSMT4} << 20;
    key.width = key.height = 1;
    key.firstEntry = 1u << 31;
    key.paletteEntries = 16;
    key.palette = 1;
    key.runs = 1;
    key.crc = 0xd202ef8d;
    list.byKey.emplace(key.tex0 ^ 2u ^ (1u << 17), 0);
    TextureKeys::Entry entry{&list};
    uint8_t ram[] = {1, 2, 3, 4, 1};
    TextureKeys::GameData game{ram, 0, 0, sizeof(ram), 1, 1};
    auto lookup = [&] { return pack.texture(entry, key.tex0, 1, 1, &game, TextureKeys::Match::Inferred); };
    key.firstEntry = 1u << 30;
    assert(!lookup() && !pack.texture(entry, key.tex0, 1, 1));
    assert(pack.texture(entry, key.tex0, 1, 1, nullptr, TextureKeys::Match::Partial));
    key.firstEntry = 1u << 31;
    assert(!pack.texture(entry, key.tex0, 1, 1, &game));
    assert(!pack.texture(entry, key.tex0 ^ 6u, 2, 1, &game, TextureKeys::Match::Inferred)); // same hash, different texture
    entry.index = 1;
    assert(!lookup());
    entry.index = 0;
    key.palette = 0xffffffffu;
    assert(!lookup());
    key.palette = 1;
    const auto original = lookup();
    assert(original->rgba[0] == 0x04030201 && lookup() == original);
    auto stats = pack.takeLiveStats();
    assert(stats.checked == 1 && stats.palettes == 1 && stats.outside == 0);
    assert(stats.bytes == (expectTexelStats ? 1u : 0u) && stats.texels == stats.bytes);
    ram[0] = 5;
    ++game.upload;
    const auto changed = lookup();
    assert(changed->rgba[0] == 0x04030205 && changed->key != original->key);
    stats = pack.takeLiveStats();
    assert(stats.checked == 1 && stats.bytes == 0 && stats.texels == 0);
    ram[0] = 1;
    ram[4] = 0;
    game.frame = 8;
    ++game.upload;
    assert(lookup() == original);
    stats = pack.takeLiveStats();
    assert(stats.bytes == (expectTexelStats ? 1u : 0u) && stats.texels == 0);
    ram[0] = 6;
    pack.forgetLive();
    assert(lookup()->rgba[0] == 0x04030206);

    const auto base = pack.texture(entry, key.tex0, 1, 1, nullptr, TextureKeys::Match::Inferred);
    const auto source = lookup();
    sc3::recolour::install();
    auto &replacements = bozo::render::TextureReplacements::instance();
    writeTexture("first", base, 0x10101010u);
    const auto path = writeTexture("second", base, 0x20202020u);
    replacements.setFolder("first");
    const auto first = replacement(source);
    assert(first && first->rgba[0] == 0x14131216u);
    assert(first->levels.size() == 1 && first->levels[0] == source->rgba);
    assert(replacement(source) == first);

    replacements.setFolder("second");
    const auto second = replacement(source);
    assert(second && second->rgba[0] == 0x24232226u);
    writeTexture("second", first, 0x40404040u);
    std::filesystem::remove(path);
    assert(replacements.rescan());
    assert(!replacement(source));
    auto addedPath = writeTexture("second", base, 0x30303030u);
    std::filesystem::rename(path, addedPath.replace_extension(".PNG"));
    assert(replacements.rescan());
    const auto added = replacement(source);
    assert(added && added->rgba[0] == 0x34333236u);
    writeBc7(path);
    assert(replacements.rescan());
    const auto dds = replacement(source);
    assert(dds && dds->rgba == std::vector<uint32_t>(4, source->rgba[0]));
    writeTexture("second", source, 0x50505050u);
    assert(replacements.rescan());
    const auto direct = replacement(source);
    assert(direct && direct->rgba[0] == 0x50505050u);

    const auto folder = std::filesystem::path("pcsx2/replacements/costumes");
    std::filesystem::create_directories(folder);
    const auto pcsx = folder / "c44bdff4074eecdb-48d5f35a2f31367d-00000014.png";
    std::filesystem::rename(writeTexture("pcsx2", source, 0x21212121u), pcsx);
    replacements.setFolder("pcsx2");
    assert(replacements.active());
    assert(!replacement(base));
    auto loaded = replacement(source);
    assert(loaded && loaded->rgba[0] == 0x21212121u);
    auto native = writeTexture("pcsx2", source, 0x13131313u);
    assert(replacements.rescan());
    assert(replacement(source)->rgba[0] == 0x13131313u);
    std::filesystem::remove(native);
    assert(replacements.rescan());
    assert(replacement(source)->rgba[0] == 0x21212121u);
    std::filesystem::remove(pcsx);
    assert(replacements.rescan());
    assert(!replacement(source));
}
