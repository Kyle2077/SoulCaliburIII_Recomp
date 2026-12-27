// SC3's texture pack at the game's per-part hooks: which upload lists the frame being built has CALLed, from the game's own
// command list, and where the game read them from ROOT.OLK. Nothing is uploaded: a part's draw takes its texture from here.
#include "sc3_memory.h"
#include "sc3_draw.h"
#include "sc3_loaded_reads.h"
#include "sc3_meshes.h"
#include "sc3_pcsx2.h"
#include "sc3_textures.h"
#include "sc3_texture_dump.h"
#include "sc3_recolour.h"

#include "bozo/render/texture_replace.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace sc3::textures
{
    static void io(bozo::state::Archive &a, Read &read) { bozo::state::fields(a, read.end, read.olk); }

    namespace
    {
        constexpr uint32_t kModelCopyMin = 0x1000u;
        constexpr uint32_t kSector = 2048u;

        struct Group
        {
            const TextureKeys::Entry *entry = nullptr;
            uint32_t target = 0;
            uint32_t vifList = 0;
            TextureKeys::GameData game;
        };

        std::optional<TextureKeys> g_packOwner{std::in_place};
        TextureKeys &g_pack = *g_packOwner;
        bool g_ready = false;
        uint8_t *g_rdram = nullptr;
        int64_t g_olkLbn = -1;
        uint32_t g_requestDest = 0, g_requestPos = 0;
        bool g_requestPending = false;
        Reads g_reads;
        std::vector<Group> g_building;
        uint64_t g_frames = 0, g_upload = 0;
        uint64_t g_calls = 0, g_packed = 0, g_inModels = 0;
        std::map<uint32_t, uint64_t> g_unknownCalls;

        uint32_t peek32(uint32_t address)
        {
            uint32_t value = 0;
            std::memcpy(&value, sc3::memory::at(g_rdram, address & 0x01FFFFFFu & ~3u, 4), 4);
            return value;
        }

        // A target no read covers, in a model the mesh side found where the game put it (a copy of a loaded leaf's model,
        // made at character select and in creation: the mesh side binds those).
        const TextureKeys::Entry *entryInModel(uint32_t address, TextureKeys::GameData *game)
        {
            uint64_t olk = 0, leaf = 0;
            uint32_t lo = 0, hi = 0;
            if (!meshes::leafBytesAt(address, olk, lo, hi))
                return nullptr;
            const TextureKeys::Entry *entry = g_pack.entryAt(olk, &leaf);
            if (entry && game)
            {
                game->rdram = g_rdram;
                game->leaf = address - static_cast<uint32_t>(olk - leaf);
                game->lo = lo;
                game->hi = hi;
            }
            if (entry)
                ++g_inModels;
            return entry;
        }

        // The pack entry a texture CALL's target is: the ROOT.OLK bytes the game read where it sits, in a packed leaf.
        // `game` gets where the game holds that leaf: the reads around it that continue it in RDRAM and in ROOT.OLK.
        const TextureKeys::Entry *entryAt(uint32_t address, TextureKeys::GameData *game = nullptr)
        {
            auto read = g_reads.upper_bound(address);
            if (read == g_reads.begin() || address >= std::prev(read)->second.end)
                return entryInModel(address, game);
            --read;
            const uint64_t olk = read->second.olk + (address - read->first);
            uint64_t leaf = 0;
            const TextureKeys::Entry *entry = g_pack.entryAt(olk, &leaf);
            if (!entry)
                return entryInModel(address, game); // what was read there may have been overwritten since
            if (game)
            {
                game->rdram = g_rdram;
                game->leaf = address - static_cast<uint32_t>(olk - leaf);
                game->lo = read->first;
                game->hi = read->second.end;
                for (auto before = read; before != g_reads.begin();)
                {
                    const auto prev = std::prev(before);
                    if (prev->second.end != before->first || prev->second.olk + (before->first - prev->first) != before->second.olk)
                        break;
                    game->lo = prev->first;
                    before = prev;
                }
                for (auto after = std::next(read), last = read; after != g_reads.end(); last = after++)
                {
                    if (last->second.end != after->first || last->second.olk + (after->first - last->first) != after->second.olk)
                        break;
                    game->hi = after->second.end;
                }
            }
            return entry;
        }

        uint32_t callTarget(R5900Context *ctx, uint32_t ra)
        {
            const uint32_t command = getRegU32(ctx, 20);
            if (ra == addr::TextureCall)
                return peek32(command - 8u);
            if (ra == addr::TextureCallOt)
                return peek32(command - 4u);
            const uint32_t table = peek32(command + 4u);
            const uint32_t frame = peek32(peek32(command + 8u));
            return peek32(table + static_cast<uint32_t>(fp::ps2FpuCvtWS(fp::flt(frame))) * 4u);
        }

        void noteCall(R5900Context *ctx, uint32_t ra)
        {
            const uint32_t target = callTarget(ctx, ra);
            Group group;
            group.target = target;
            group.vifList = ot::selectedVif(g_rdram);
            group.entry = entryAt(target, &group.game);
            group.game.upload = ++g_upload;
            group.game.frame = g_frames;
            g_building.push_back(group);
            ++g_calls;
            if (group.entry)
                ++g_packed;
            else
                ++g_unknownCalls[target];
        }

        // 0x10F808: a texture CALL appended to the GIF list by 0x104AF0's commands 2 and 20.
        void gifPacketClose(uint8_t *rdram, R5900Context *ctx, Runtime *runtime)
        {
            g_rdram = rdram;
            const uint32_t ra = getRegU32(ctx, 31);
            if (ra == addr::TextureCall || ra == addr::AnimatedTextureCall)
                noteCall(ctx, ra);
            fn::GifPacketClose(rdram, ctx, runtime);
        }
    }

    bool ready() { return g_ready; }

    void noteDepthLink(R5900Context *ctx)
    {
        const uint32_t ra = getRegU32(ctx, 31);
        if (g_ready && (ra == addr::TextureCallOt || ra == addr::AnimatedTextureCallOt))
            noteCall(ctx, ra);
    }

    void noteRequest(R5900Context *ctx)
    {
        if (getRegU32(ctx, 5) == 1u && g_olkLbn < 0)
        {
            g_requestDest = getRegU32(ctx, 8);
            g_requestPos = getRegU32(ctx, 6);
            g_requestPending = true;
        }
    }

    void noteReadBefore(uint8_t *rdram, R5900Context *ctx)
    {
        g_rdram = rdram;
        const uint32_t lbn = getRegU32(ctx, 4), sectors = getRegU32(ctx, 5), buffer = getRegU32(ctx, 6) & kRamMask;
        if (g_olkLbn < 0 && g_requestPending && buffer == (g_requestDest & kRamMask) && (g_requestPos % kSector) == 0u)
            g_olkLbn = static_cast<int64_t>(lbn) - g_requestPos / kSector;
        if (g_olkLbn >= 0 && lbn >= g_olkLbn && sectors != 0u)
            noteRead(g_reads, buffer, buffer + sectors * kSector, static_cast<uint64_t>(lbn - g_olkLbn) * kSector);
    }

    void noteCopy(uint8_t *rdram, R5900Context *ctx)
    {
        g_rdram = rdram;
        const uint32_t to = getRegU32(ctx, 4) & kRamMask, from = getRegU32(ctx, 5) & kRamMask, size = getRegU32(ctx, 6);
        if (size >= kModelCopyMin && size < 0x2000000u)
        {
            auto read = g_reads.upper_bound(from);
            if (read != g_reads.begin() && from + size <= (--read)->second.end)
                noteRead(g_reads, to, to + size, read->second.olk + (from - read->first));
        }
    }

    void frameDone()
    {
        if (!g_ready)
            return;
        g_building.clear();
        if (++g_frames % 250u != 0u)
            return;
        statsLine("[sc3:textures] 250 frames: %llu upload lists called, %llu in the pack (%llu found in models the mesh side bound), %zu not;\n",
                  static_cast<unsigned long long>(g_calls), static_cast<unsigned long long>(g_packed), static_cast<unsigned long long>(g_inModels),
                  g_unknownCalls.size());
        g_calls = g_packed = g_inModels = 0;
        g_unknownCalls.clear();
    }

    // Two CALLed lists can fill the same GS pages, one for the parts of each VIF1 list.
    TexturePtr atHook(uint64_t tex0, uint32_t width, uint32_t height, uint32_t part)
    {
        const uint32_t list = g_rdram ? ot::selectedVif(g_rdram) : 0u;
        const auto priority = [part, list](const Group &group) {
            const bool own = part && part >= group.game.lo && part < group.game.hi;
            return (own ? 0 : 2) + (group.vifList == list ? 0 : 1);
        };
        // Try every explicit key before considering one inferred from another model.
        for (const auto match : {TextureKeys::Match::Material, TextureKeys::Match::Inferred})
        {
            std::vector<TexturePtr> layers;
            size_t end = g_building.size();
            for (int rank = part ? 0 : 2; rank < 4 && end; ++rank)
            {
                for (size_t g = end; g-- > 0;)
                {
                    Group &group = g_building[g];
                    if (!group.entry || priority(group) != rank)
                        continue;
                    if (auto texture = g_pack.texture(*group.entry, tex0, width, height, &group.game, match))
                    {
                        if (layers.empty())
                            return texture;
                        layers.push_back(texture);
                        end = 0;
                        break;
                    }
                    if (match == TextureKeys::Match::Material && ((tex0 >> 20) & 63) == bozo::render::packs::PSMT4)
                        if (auto partial = g_pack.texture(*group.entry, tex0, width, height, &group.game, TextureKeys::Match::Partial))
                        {
                            layers.push_back(partial);
                            end = g;
                        }
                }
            }
            if (!layers.empty())
            {
                auto result = layers.back();
                for (size_t i = layers.size() - 1; i-- > 0;)
                    result = pcsx2::overPrevious(layers[i], result);
                return result;
            }
        }
        return nullptr;
    }

    void state(bozo::state::Archive &a, uint8_t *rdram)
    {
        bozo::state::fields(a, g_olkLbn, g_requestDest, g_requestPos, g_requestPending, g_reads, g_frames);
        if (!a.loading())
            return;
        g_rdram = rdram;
        g_building.clear();
        if (g_packOwner)
            g_pack.forgetLive();
    }

    void install(Registry &runtime)
    {
        if (g_ready)
            return;
        // SC3_TEXTURE_CACHE_GB=<n>: the texture replacements kept decoded in memory, up to n GB (BozoEngine keeps 512 MB and
        // reads again from the disk a replacement it dropped). Taken only as replacements are loaded.
        if (const char *cache = std::getenv("SC3_TEXTURE_CACHE_GB"); cache && *cache)
        {
            const double gb = std::atof(cache);
            if (gb > 0.0)
            {
                bozo::render::TextureReplacements::instance().setBudget(static_cast<size_t>(gb * 1024.0 * 1024.0 * 1024.0));
                std::fprintf(stderr, "[sc3:textures] texture replacements kept in memory up to %.1f GB\n", gb);
            }
        }
        const char *path = std::getenv("SC3_TEXTURE_PACK");
        if (!path || !*path)
        {
            std::fprintf(stderr, "[sc3:textures] no SC3_TEXTURE_PACK\n");
            return;
        }
        if (!g_pack.open(path))
            return;
        std::fprintf(stderr, "[sc3:textures] %s, %zu upload lists, %zu entries, %zu records\n", path, g_pack.lists(), g_pack.entries(), g_pack.records());
        g_ready = true;
        recolour::install();
        runtime.registerFunction(addr::GifPacketClose, &gifPacketClose);
        texture_dump::startExport("the 3D texture pack", "3d", [] { g_pack.exportAll(); });
    }

    void shutdown()
    {
        texture_dump::stopExports();
        g_ready = false;
        g_building.clear();
        pcsx2::clearSources();
        g_packOwner.reset();
    }
}
