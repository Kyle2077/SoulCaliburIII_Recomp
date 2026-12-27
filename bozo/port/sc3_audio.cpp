#include "sc3_memory.h"
#include "sc3_group_fade.h"
#include "sc3_port.h"

#include <cstring>
#include <string_view>

namespace sc3::audio
{
    namespace
    {
        constexpr uint32_t kGroups = 0x20u;
        // In the fade's task: the USA release's starts with it, the later ones keep the fade's start ahead of it.
        constexpr uint32_t kFadeTarget = std::string_view(region::kBootElf) == "SLUS_212.16" ? 0x50u : 0x54u;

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

        void groupFade(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
        {
            const uint32_t group = getRegU32(ctx, 4) & 0xFFu;
            const uint32_t level = getRegU32(ctx, 6);
            if (group >= kGroups || level == 0u)
            {
                fn::GroupFade(rdram, ctx, runtime);
                return;
            }
            const uint32_t slot = addr::GroupFadeTasks + group * 4u;
            const uint32_t task = get<uint32_t>(rdram, slot);
            const float from = ctx->f[12];
            const float runningTarget = task != 0u ? get<float>(rdram, task + kFadeTarget) : 0.0f;
            ctx->f[13] = fadeTarget(task != 0u, runningTarget, get<float>(rdram, level), ctx->f[13]);
            fn::GroupFade(rdram, ctx, runtime);
            if (get<uint32_t>(rdram, slot) != 0u)
                put(rdram, level, from);
        }
    }

    void install(Registry &runtime)
    {
        runtime.registerFunction(addr::GroupFade, &groupFade);
    }
}
