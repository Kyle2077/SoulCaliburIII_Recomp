// Cheats, switched while playing from the Cheats tab of the settings window (F2), per side of the fight; the environment
// gives their values at launch (SC3_NO_AI, SC3_INFINITE_HEALTH, SC3_ONE_HIT_KO, SC3_SEND_BACK). Off by default, never in the
// game's save.
//
// What the game keeps, from its own code:
// - The two fighters at Fighters and Fighters + 0x1D780 (the fight's frame, 0x1A3F20, runs both while Scene is 8).
// - A fighter's side at + 0x20C0 (byte, 0 or 1: the per-side table at 0x4F6BF4; its pad is + 0x20C2), who plays it at
//   + 0x2118 (FighterInput: below 2 a pad, 0x40 a branch of its own, the rest the computer).
// - Its input words for the frame at + 0x20D8 to + 0x20E7: FighterInput copies a pad's in, leaves the AI's for the
//   computer, then turns them into the moves' (+ 0x20E8 on).
// - Its health, a float at + 0x37E4 of a full bar at + 0x37E0 (the HUD's bar is health / 240, 0x1A44A8): the life block at
//   + 0x37D0 that the hits' damage (0x1E3E70, 0x1D8C98) is taken from; two more copies at + 0x37E8 and + 0x37F0 (the
//   gauge's, going down after).
// - How it is out of the round, a word at + 0x37CC: 0 still in, 1 knocked out, 3 out of the ring; the game deals no
//   more blows to one that is out (0x1D9650).
//
// The Chronicle's map (scene 0x2C; found in R-AE's code and memory):
// - A blow on the map, 0x2D0098 (a0: the unit, a1: the health it loses), through 0x2D0040 (health plus a1, at least 0)
//   and 0x2CFFF8 (its setter). The unit's + 0x48 not 0: one of the player's (its health by its character at + 0x36,
//   0x2C1D00); else the enemy's (at + 0x38, 0x2C6FF8).
// - The fortresses: a table from 0x539394, 0x4C each: + 0 its id (a pointer, 0x1Axxxxx), + 4 its size (1 to 4), + 8 its
//   durability, + 0xC its most (250 to 400), + 0x28 its side (0 none; the player's number changes from one chronicle to
//   another: taken at each map's start as the side holding the fewest fortresses).
#include "sc3_memory.h"
#include "sc3_chronicle.h"
#include "sc3_draw.h"
#include "sc3_port.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace sc3::cheats
{
    namespace
    {
        constexpr uint32_t kFighterSize = 0x1D780u;
        constexpr uint32_t kSide = 0x20C0u, kPlayedBy = 0x2118u, kInput = 0x20D8u, kInputBytes = 0x10u;
        constexpr uint32_t kHealthFull = 0x37E0u, kHealth = 0x37E4u, kOut = 0x37CCu;
        constexpr uint32_t kHealthCopies[3] = {0x37E4u, 0x37E8u, 0x37F0u};
        constexpr uint32_t kFightScene = 8u, kPlayedByOwnBranch = 0x40u;
        constexpr float kOneHit = 1.0f;

        std::atomic<bool> g_noAi{false};
        std::atomic<uint32_t> g_infiniteHealth{0u}, g_oneHitKo{0u}, g_sendBack{0u}; // one bit per side (bit 0: 1P)
        std::atomic<float> g_health[kSides] = {-1.0f, -1.0f};       // for the tab: < 0 not in a fight
        std::atomic<bool> g_computer[kSides] = {false, false};
        bool g_log = false;

        template <typename T>
        T get(const uint8_t *rdram, uint32_t address)
        {
            T v;
            std::memcpy(&v, sc3::memory::at(rdram, address & 0x1FFFFFFu, sizeof(T)), sizeof(T));
            return v;
        }
        template <typename T>
        void put(uint8_t *rdram, uint32_t address, T v)
        {
            std::memcpy(sc3::memory::at(rdram, address & 0x1FFFFFFu, sizeof(T)), &v, sizeof(T));
        }

        bool computer(const uint8_t *rdram, uint32_t fighter)
        {
            const uint32_t by = get<uint32_t>(rdram, fighter + kPlayedBy);
            return by >= 2u && by != kPlayedByOwnBranch;
        }

        // Digits 1 and 2 name the sides (SC3_INFINITE_HEALTH=12: both), any other value but 0 both.
        uint32_t envSides(const char *name)
        {
            const char *value = std::getenv(name);
            if (!value || !*value || std::string(value).find_first_not_of('0') == std::string::npos)
                return 0u;
            uint32_t mask = 0u;
            for (const char *c = value; *c; ++c)
            {
                if (*c < '1' || *c > '0' + static_cast<int>(kSides))
                    return kAllSides;
                mask |= 1u << (*c - '1');
            }
            return mask;
        }

        std::atomic<uint32_t> g_chronicleUnits{0u}, g_chronicleForts{0u}; // bit 0 the player's, bit 1 the enemy's
        uint32_t g_chronicleSide = 0u; // the player's army on the current map (0: not known yet; the game's thread only)
        constexpr uint32_t kChronicleMap = 0x2Cu, kMapDamage = 0x002D0098u; // sc3_rae.cpp registers it


        // A blow on the map: none for the player's units, a million for the enemy's (one blow ends any of them).
        void mapDamage(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
        {
            const uint32_t which = g_chronicleUnits.load(std::memory_order_relaxed);
            const uint32_t unit = getRegU32(ctx, 4);
            const int32_t lost = static_cast<int32_t>(getRegU32(ctx, 5));
            if (which && get<uint32_t>(rdram, addr::Scene) == kChronicleMap && lost > 0 && chronicle::validUnit(unit))
                setRegU32(ctx, 5, static_cast<uint32_t>(chronicle::blowLoss(get<uint32_t>(rdram, unit + 0x48u) != 0u, lost, which)));
            static const RecompiledFunction original = guestFunction(kMapDamage);
            original(rdram, ctx, runtime);
        }

        void chronicleForts(uint8_t *rdram)
        {
            constexpr uint32_t kFirst = 0x539394u, kStride = 0x4Cu, kMost = 64u;
            uint32_t &playerSide = g_chronicleSide;
            const uint32_t scene = get<uint32_t>(rdram, addr::Scene);
            // Taken again at a new map (0x29, the chronicle's screens between its maps) or out of the mode (0x6, 0x7); an
            // event in the middle of a map (0x11) keeps it.
            if (scene == 0x29u || scene == 0x6u || scene == 0x7u)
                playerSide = 0u;
            const uint32_t which = g_chronicleForts.load(std::memory_order_relaxed);
            if (scene != kChronicleMap || (!which && playerSide))
                return;
            auto valid = [&](uint32_t at)
            {
                const uint32_t id = get<uint32_t>(rdram, at), size = get<uint32_t>(rdram, at + 4u);
                const int32_t now = get<int32_t>(rdram, at + 8u), most = get<int32_t>(rdram, at + 0xCu);
                return id >= 0x1000000u && id < 0x2000000u && size != 0u && size <= 8u && most > 0 && most <= 5000 && now <= most;
            };
            std::vector<chronicle::Fortress> forts;
            for (uint32_t i = 0; i < kMost && valid(kFirst + i * kStride); ++i)
            {
                const uint32_t at = kFirst + i * kStride;
                forts.push_back({get<uint32_t>(rdram, at + 0x28u), get<int32_t>(rdram, at + 8u), get<int32_t>(rdram, at + 0xCu)});
            }
            if (playerSide == 0u)
            {
                playerSide = chronicle::playerSide(forts);
                if (playerSide == 0u)
                    return; // one side only: not known yet
                if (g_log)
                    std::fprintf(stderr, "[sc3:cheats] chronicle: the player's side %u\n", playerSide);
            }
            if (!which)
                return;
            for (uint32_t i = 0; i < forts.size(); ++i)
                if (const int32_t held = chronicle::heldDurability(forts[i], playerSide, which); held != forts[i].now)
                    put<int32_t>(rdram, kFirst + i * kStride + 8u, held);
        }

        void fighterInput(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
        {
            const uint32_t fighter = getRegU32(ctx, 4);
            if (g_noAi.load(std::memory_order_relaxed) && computer(rdram, fighter))
                std::memset(sc3::memory::at(rdram, (fighter + kInput) & 0x1FFFFFFu, kInputBytes), 0, kInputBytes);
            fn::FighterInput(rdram, ctx, runtime);
        }
    }

    bool noAi() { return g_noAi.load(std::memory_order_relaxed); }
    void setNoAi(bool on) { g_noAi.store(on, std::memory_order_relaxed); }
    uint32_t infiniteHealth() { return g_infiniteHealth.load(std::memory_order_relaxed); }
    void setInfiniteHealth(uint32_t sides) { g_infiniteHealth.store(sides & kAllSides, std::memory_order_relaxed); }
    uint32_t oneHitKo() { return g_oneHitKo.load(std::memory_order_relaxed); }
    void setOneHitKo(uint32_t sides) { g_oneHitKo.store(sides & kAllSides, std::memory_order_relaxed); }
    uint32_t sendBack() { return g_sendBack.load(std::memory_order_relaxed); }
    void setSendBack(uint32_t sides) { g_sendBack.store(sides & kAllSides, std::memory_order_relaxed); }
    uint32_t chronicleUnits() { return g_chronicleUnits.load(std::memory_order_relaxed); }
    void setChronicleUnits(uint32_t which) { g_chronicleUnits.store(which & 3u, std::memory_order_relaxed); }
    uint32_t chronicleForts() { return g_chronicleForts.load(std::memory_order_relaxed); }
    void setChronicleForts(uint32_t which) { g_chronicleForts.store(which & 3u, std::memory_order_relaxed); }
    float health(uint32_t side) { return g_health[side].load(std::memory_order_relaxed); }
    bool computerSide(uint32_t side) { return g_computer[side].load(std::memory_order_relaxed); }

    void frame(uint8_t *rdram)
    {
#ifdef SC3_RAE
        chronicleForts(rdram);
#endif
        const bool fight = get<uint32_t>(rdram, addr::Scene) == kFightScene;
        const uint32_t infinite = g_infiniteHealth.load(std::memory_order_relaxed), oneHit = g_oneHitKo.load(std::memory_order_relaxed);
        static float s_logged[kSides] = {-1.0f, -1.0f};
        // Send back: what would end a side's round ends its opponent's. Its ring out is made the opponent's; a hit it takes
        // knocks the opponent out, its own bar filled again. Before the health rules below (a hit is a fall from the
        // health of the last frame end).
        const uint32_t back = g_sendBack.load(std::memory_order_relaxed);
        static float s_before[kSides] = {-1.0f, -1.0f};
        static uint32_t s_given[kSides] = {};
        uint32_t bySide[kSides] = {};
        for (uint32_t i = 0; i < kSides; ++i)
        {
            const uint32_t fighter = addr::Fighters + i * kFighterSize;
            bySide[get<uint8_t>(rdram, fighter + kSide) & 1u] = fighter;
        }
        for (uint32_t side = 0; side < kSides && fight && back; ++side)
        {
            if (!(back >> side & 1u))
                continue;
            const uint32_t own = bySide[side], other = bySide[side ^ 1u];
            if (!own || !other)
                continue;
            const uint32_t ownOut = get<uint32_t>(rdram, own + kOut), otherOut = get<uint32_t>(rdram, other + kOut);
            if (ownOut != 0u && ownOut <= 8u && otherOut == 0u && ownOut != s_given[side])
            {
                put(rdram, own + kOut, 0u);
                put(rdram, other + kOut, ownOut);
                s_given[side ^ 1u] = ownOut;
                if (g_log)
                    std::fprintf(stderr, "[sc3:cheats] frame %u: %uP out (%u), made %uP's\n", get<uint32_t>(rdram, addr::FrameNumber), side + 1,
                                 ownOut, (side ^ 1u) + 1);
            }
            const float full = get<float>(rdram, own + kHealthFull), now = get<float>(rdram, own + kHealth);
            if (full > 0.0f && now > 0.0f && s_before[side] > 0.0f && now < s_before[side])
            {
                for (const uint32_t copy : kHealthCopies)
                    put(rdram, own + copy, full);
                if (get<uint32_t>(rdram, other + kOut) == 0u)
                {
                    for (const uint32_t copy : kHealthCopies)
                        put(rdram, other + copy, 0.0f);
                    put(rdram, other + kOut, 1u);
                    s_given[side ^ 1u] = 1u;
                    if (g_log)
                        std::fprintf(stderr, "[sc3:cheats] frame %u: %uP hit, %uP knocked out\n", get<uint32_t>(rdram, addr::FrameNumber), side + 1,
                                     (side ^ 1u) + 1);
                }
            }
        }
        for (uint32_t side = 0; side < kSides; ++side)
        {
            s_before[side] = fight && bySide[side] ? get<float>(rdram, bySide[side] + kHealth) : -1.0f;
            if (!fight || !bySide[side] || get<uint32_t>(rdram, bySide[side] + kOut) == 0u)
                s_given[side] = 0u;
        }
        bool changed = false;
        for (uint32_t i = 0; i < kSides; ++i)
        {
            const uint32_t fighter = addr::Fighters + i * kFighterSize;
            const uint32_t side = get<uint8_t>(rdram, fighter + kSide) & 1u;
            const float full = get<float>(rdram, fighter + kHealthFull);
            const float found = get<float>(rdram, fighter + kHealth);
            float now = found;
            if (fight && full > 0.0f && now > 0.0f)
            {
                // Held while standing: a fighter already down is left to the game's round.
                if ((infinite >> side & 1u) && now < full)
                    put(rdram, fighter + kHealth, now = full);
                else if ((oneHit >> side & 1u) && !(infinite >> side & 1u) && now > kOneHit)
                    put(rdram, fighter + kHealth, now = kOneHit);
            }
            g_health[side].store(fight && full > 0.0f ? now : -1.0f, std::memory_order_relaxed);
            g_computer[side].store(fight && computer(rdram, fighter), std::memory_order_relaxed);
            changed |= fight && found != s_logged[side];
            s_logged[side] = fight ? found : -1.0f;
        }
        if (g_log && changed)
            std::fprintf(stderr, "[sc3:cheats] frame %u: 1P %s health %.1f, 2P %s health %.1f\n", get<uint32_t>(rdram, addr::FrameNumber),
                         computerSide(0) ? "computer" : "pad", s_logged[0], computerSide(1) ? "computer" : "pad", s_logged[1]);
    }

    void resetChronicleSide() { g_chronicleSide = 0; }

    void chronicleMapDamage(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime) { mapDamage(rdram, ctx, runtime); }

    void install(Registry &runtime)
    {
        const char *noAiValue = std::getenv("SC3_NO_AI");
        g_noAi.store(noAiValue && *noAiValue && *noAiValue != '0');
        g_infiniteHealth.store(envSides("SC3_INFINITE_HEALTH"));
        g_oneHitKo.store(envSides("SC3_ONE_HIT_KO"));
        g_sendBack.store(envSides("SC3_SEND_BACK"));
        const char *log = std::getenv("SC3_CHEATS_LOG");
        g_log = log && *log && *log != '0';
        runtime.registerFunction(addr::FighterInput, &fighterInput);
#ifdef SC3_RAE
        g_chronicleUnits.store(envSides("SC3_CHRONICLE_UNITS"));
        g_chronicleForts.store(envSides("SC3_CHRONICLE_FORTS"));
#endif
    }
}
