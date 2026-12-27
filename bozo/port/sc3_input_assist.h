// Move-specific input checks for SLUS-21216 1.01. The pad history is read-only.
// A fighter's primary action is at +0x310 (id at +2, animation frame at +8).
// The 320 input entries at +0x2888 are 12 bytes each: held, newly pressed,
// and other input data. A/B/K/G use bits 0..3. +0x2880 indexes this frame.
#pragma once

#include "sc3_memory.h"
#include <atomic>
#include <cstdint>
#include <cstring>

namespace sc3::assist
{
    inline std::atomic<bool> enabled{false};
    // The UI and state loader can invalidate transient presses without writing
    // to the game thread's history or changing the save-state format.
    inline std::atomic<uint32_t> generation{0};

    template <class T> T read(const uint8_t *ram, uint32_t at)
    {
        T x;
        std::memcpy(&x, sc3::memory::at(ram, at, sizeof x), sizeof x);
        return x;
    }

    constexpr uint32_t player1 = 0x4b2740, player2 = player1 + 0x1d780;
    constexpr uint32_t frameNumber = 0x46e608;
    inline bool human(const uint8_t *ram, uint32_t p, uint16_t style)
    {
        return read<uint32_t>(ram, p + 0x2118) < 2 && read<uint16_t>(ram, p + 0x2120) == style &&
               read<uint16_t>(ram, p + 0x2122) == style;
    }

    namespace mitsurugi
    {
        constexpr int early = 30, vanillaStart = 41, vanillaEnd = 46, late = 50;
        constexpr unsigned bButton = 2;

        // Read fresh presses in the PS2 input ring, never held state. No external
        // latch to leak across rounds, players, pause, or a save-state restore.
        inline bool bufferedB(const uint8_t *ram, uint32_t p)
        {
            unsigned pos = read<uint32_t>(ram, p + 0x2880);
            if (pos >= 320)
                return false;
            for (int back = 1; back <= vanillaStart - early; ++back)
            {
                pos = pos ? pos - 1 : 319;
                const auto edge = read<uint16_t>(ram, p + 0x2888 + pos * 12 + 2);
                if ((edge & 0xf) == bButton)
                    return true;
            }
            return false;
        }

        // On entry, the native command history can be cleared at +3, even if
        // the stance already accepted A at +2. Keep the stance's A edges until
        // the ring can take over. One bit per frame, scoped to the player and
        // the exact frame at which this 214A started.
        struct StanceInput
        {
            uint32_t start = 0;
            uint32_t taps = 0, epoch = 0;
        };
        inline thread_local StanceInput stance[2];

        inline void noteStance(const uint8_t *ram, uint32_t p, int t)
        {
            auto &s = stance[p == player2];
            const uint32_t start = read<uint32_t>(ram, frameNumber) - t;
            const auto epoch = generation.load(std::memory_order_relaxed);
            if (t == 1 || s.start != start || s.epoch != epoch)
                s = {start, 0, epoch};
            if (t >= 2 && (read<uint16_t>(ram, p + 0x20ec) & 0xf) == 1)
                s.taps |= 1u << t;
        }

        // The ring points to the current frame. Check only previous presses,
        // never the stance key or held buttons. An edge seen in both sources
        // counts exactly once. The native test still handles on-time presses.
        inline bool moonTaps(const uint8_t *ram, uint32_t p, int elapsed, int required)
        {
            unsigned pos = read<uint32_t>(ram, p + 0x2880);
            if (pos >= 320)
                return false;
            const auto &s = stance[p == player2];
            const bool current = s.epoch == generation.load(std::memory_order_relaxed) &&
                                 read<uint32_t>(ram, frameNumber) - elapsed == s.start;
            const uint32_t taps = current ? s.taps : 0;
            for (int offset = elapsed - 1; offset >= 2; --offset)
            {
                pos = pos ? pos - 1 : 319;
                const auto edge = read<uint16_t>(ram, p + 0x2888 + pos * 12 + 2);
                const bool early = offset <= 24 && (taps & (1u << offset));
                if ((early || (edge & 0xf) == 1) && --required == 0)
                    return true;
            }
            return false;
        }

        inline int adjust(const uint8_t *ram, uint32_t p, uint32_t n, uint32_t args)
        {
            const auto op = read<uint16_t>(ram, args);
            const auto param = read<uint16_t>(ram, args + 2);
            const bool press = n == 2 && op == 6 && param == bButton;
            const bool pressA = n == 2 && op == 6 && param == 1;
            const bool range = n == 3 && op == 8;
            const bool baHeld = n == 2 && op == 5 && (param == bButton || param == 0x300);
            if (!press && !pressA && !range && !baHeld)
                return -1;
            const auto action = p + 0x310;
            const auto move = read<uint16_t>(ram, action + 2);
            const float t = read<float>(ram, action + 8);

            if (pressA)
            {
                if (move == 0x1c7 && t >= 1 && t <= 24)
                    noteStance(ram, p, int(t));
                // Only answer the A check at the opening of each native window.
                // The game still decides whether a hit advances to the next action.
                if (move == 0x1cd && t == 5 && moonTaps(ram, p, 45 + 5, 2))
                    return 1;
                if (move == 0x1cf && t == 8 && moonTaps(ram, p, 65 + 8, 3))
                    return 1;
                return -1;
            }

            // In the opening B only, let a fresh A slide over a held B. Check
            // both masks so simultaneous A+B, a re-press of B and K/G stay native.
            // At frame 1 the A+B shortcut runs before the b:A release test.
            if (baHeld)
            {
                if (move != 0xcf || !(t >= 1 && t <= 7))
                    return -1;
                const unsigned edges = read<uint16_t>(ram, p + 0x20ec) & 0xf;
                const unsigned buttons = read<uint16_t>(ram, p + 0x20e8) & 0xf;
                if (edges == 1 && buttons == 3 && (param == bButton || (param == 0x300 && t == 1)))
                    return 0;
                return -1;
            }
            // The later attack-throw action retains its distance and hit tests.
            if (range && (move == 0xcf || move == 0xd3))
            {
                const auto end = read<uint16_t>(ram, args + 4);
                const auto pressed = read<uint16_t>(ram, p + 0x20ec);
                if (move == 0xcf && param == 1 && end == 2 && t > 2 && t <= 7 && (pressed & 0xf) == 1)
                    return 1; // b:A. The ordinary bA still owns frame 8.
                // Other 0..1 tests on 6B handle button chords. Never extend
                // those combinations when A, K or G is held.
                const auto held = read<uint16_t>(ram, p + 0x20e8);
                if (move == 0xd3 && param == 0 && end == 1 && t > 1 && t <= 8 && (pressed & 0x1000) && !(held & 0xd))
                    return 1; // 6B:2. The ordinary 6B2 keeps frames 9 and 10.
            }
            if (move != 0x120)
                return -1;
            // The action changes from 0x11f to 0x120 at frame 35. Deliver early
            // presses on frame 41, without synthesizing any button input.
            if (press)
                return t == vanillaStart && bufferedB(ram, p) ? 1 : -1;
            if (!range)
                return -1;
            const auto end = read<uint16_t>(ram, args + 4);
            if (param == 33 && end == 40 && t >= early && t <= 40 && (read<uint16_t>(ram, p + 0x20ec) & 0xf) == bButton)
                return 0; // B would otherwise select the alternate second strike.
            if (param == vanillaStart && end == vanillaEnd && t > vanillaEnd && t <= late)
                return 1;
            return -1;
        }
    }

    namespace taki
    {
        // Taki 66B records the follow-up when A is pressed. Its own script
        // consumes that choice at frame 20 and handles hit and miss as before.
        inline int followup(const uint8_t *ram, uint32_t p, uint32_t n, uint32_t args)
        {
            if (read<uint16_t>(ram, args) != 8 || read<uint16_t>(ram, p + 0x312) != 0xdc ||
                (read<uint16_t>(ram, p + 0x20ec) & 0xf) != 1)
                return -1;
            const float t = read<float>(ram, p + 0x318);
            if (!(t >= 3 && t <= 19))
                return -1;
            const bool precise = t >= 13 && t <= 17;
            const auto first = read<uint16_t>(ram, args + 2);
            if (n == 2)
                return first == 16 ? int(precise) : -1;
            const auto last = read<uint16_t>(ram, args + 4);
            if (first == 1 && last == 15)
                return 0;
            if (first == 17 && last == 19)
                return int(!precise);
            return -1;
        }
    }

    namespace siegfried
    {
        inline int adjust(const uint8_t *ram, uint32_t p, uint32_t n, uint32_t args)
        {
            if (n != 3 || read<uint16_t>(ram, args) != 8)
                return -1;
            const auto move = read<uint16_t>(ram, p + 0x312);
            const auto first = read<uint16_t>(ram, args + 2);
            const auto last = read<uint16_t>(ram, args + 4);
            const float t = read<float>(ram, p + 0x318);
            const auto edge = read<uint16_t>(ram, p + 0x20ec);
            const auto held = read<uint16_t>(ram, p + 0x20e8);
            // The B script checks back relative to facing before its just-frame
            // test. Leave simultaneous 4B, button chords and the 7-8F branch alone.
            if (move == 0xd0 && first == 0 && last == 1 && t >= 2 && t <= 6 && (edge & 0xc00) && !(held & 0x300d))
                return 1;
            // After a fresh neutral A, skip only the early AA branch. The original
            // 1..17 test then queues the same follow-up used by frames 16 and 17.
            if (move == 0xcf && first == 1 && last == 15 && t >= 5 && t <= 15 && (edge & 0xf) == 1 && !(held & 0x3c0e))
                return 0;
            return -1;
        }
    }

    // Each script tests a condition with two or three halfwords. Return -1 to keep its answer.
    inline int adjust(const uint8_t *ram, uint32_t p, uint32_t n, uint32_t args)
    {
        if (!enabled.load(std::memory_order_relaxed) || (p != player1 && p != player2) || (n != 2 && n != 3) ||
            args > 0x2000000u - 2 * n || read<uint32_t>(ram, p + 0x4014) != p + 0x310)
            return -1;
        const auto style = read<uint16_t>(ram, p + 0x2120);
        if (!human(ram, p, style))
            return -1;
        switch (style)
        {
        case 1:
            return mitsurugi::adjust(ram, p, n, args);
        case 3:
            return taki::followup(ram, p, n, args);
        case 7:
            return siegfried::adjust(ram, p, n, args);
        default:
            return -1;
        }
    }

    // Siegfried's Quick Backspin Slash (agA).
    namespace backspin
    {
        constexpr uint16_t neutralA = 0xcf, earlyCancel = 0x135, lateCancel = 0x136;
        constexpr uint16_t precise = 0x146, normal = 0x147, idle = 0xffff;
        constexpr unsigned perfectEnd = 12, windowEnd = 16;
        struct Cancel
        {
            uint32_t frame, pos, first, epoch;
        };

        // Called before the native action setup reads the requested animation.
        // Record only a real standing A cancelled by G. Do not extend recovery,
        // replay a button, or create an action when the game chose to guard.
        inline uint64_t select(const uint8_t *ram, uint32_t p, uint32_t layer, uint64_t id)
        {
            if (layer != 1 || (p != player1 && p != player2))
                return id;
            static thread_local Cancel pending[2]{};
            auto &slot = pending[p == player2];
            const auto prev = slot;
            slot = {}; // Any new primary action consumes or invalidates the cancel.
            if (!enabled.load(std::memory_order_relaxed) || !human(ram, p, 7))
                return id;

            const auto epoch = generation.load(std::memory_order_relaxed);
            const auto frame = read<uint32_t>(ram, frameNumber);
            const auto pos = read<uint32_t>(ram, p + 0x2880);
            if (pos >= 320)
                return id;
            auto entry = [&](unsigned back) { return p + 0x2888 + (pos + 320 - back) % 320 * 12; };
            auto edge = [&](unsigned back) { return read<uint16_t>(ram, entry(back) + 2) & 0xf; };
            const auto action = read<uint16_t>(ram, p + 0x312);
            const auto held = read<uint16_t>(ram, p + 0x20e8) & 0x3c0f;
            if (action == neutralA && (id == earlyCancel || id == lateCancel) && (held & ~1u) == 8 && edge(0) == 8)
            {
                const float t = read<float>(ram, p + 0x318);
                if (t >= 1 && t <= windowEnd && t == unsigned(t) && edge(unsigned(t)) == 1)
                    slot = {frame, pos, unsigned(t), epoch};
                return id;
            }

            const bool cancelling = action == earlyCancel || action == lateCancel;
            const bool native = cancelling && (id == normal || id == precise);
            const bool standing = (action == idle || cancelling) && id == neutralA;
            const unsigned elapsed = frame - prev.frame;
            if ((!native && !standing) || !prev.first || prev.epoch != epoch || elapsed < 1 ||
                elapsed > windowEnd + 1 || (held & 0x3c06) ||
                (prev.pos + elapsed) % 320 != pos || edge(elapsed) != 8 || edge(elapsed + prev.first) != 1)
                return id;

            // If A overlapped a held guard, the engine may queue the standing A
            // until G is released on the next frame. Count the actual A edge.
            const bool buffered =
                standing && elapsed > 1 && edge(0) == 0 && !(held & 8) && (read<uint16_t>(ram, entry(1)) & 0x3c0f) == 9;
            const unsigned delay = buffered ? 1 : 0;
            const unsigned second = elapsed - delay;
            if (second > windowEnd || edge(delay) != 1)
                return id;
            // Reject another command or movement between G and the final A.
            for (unsigned back = delay + 1; back < elapsed; ++back)
                if (edge(back) || (read<uint16_t>(ram, entry(back)) & 0x3c00))
                    return id;
            return prev.first <= perfectEnd && second <= perfectEnd ? precise : normal;
        }
    }
}
