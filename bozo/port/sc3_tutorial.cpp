// The tutorial's first step opens its window every frame until FightPhase is set. The port's instant disc reads reach
// that step about 110 frames before the fight sets it, and past 32 open windows the training menu never opens.
#include "sc3_memory.h"
#include "sc3_port.h"

#include <cstring>

namespace sc3::tutorial
{
    namespace
    {
        void openWindow(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
        {
            int32_t phase;
            std::memcpy(&phase, sc3::memory::at(rdram, addr::FightPhase, sizeof(phase)), sizeof(phase));
            if (getRegU32(ctx, 4) == addr::TutorialWindow && phase <= 0)
            {
                setReturnS32(ctx, -1);
                ctx->pc = getRegU32(ctx, 31);
                return;
            }
            fn::OpenWindow(rdram, ctx, runtime);
        }
    }

    void install(Registry &runtime) { runtime.registerFunction(addr::OpenWindow, &openWindow); }
}
