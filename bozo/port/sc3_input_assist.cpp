// Only the verified US build declares these two entry points (see cmake/bozo.cmake).
#ifdef SC3_INPUT_ASSIST
#include "sc3_port.h"
#include "sc3_input_assist.h"

namespace sc3::assist
{
    static_assert(player1 == addr::Fighters && frameNumber == addr::FrameNumber);

    namespace
    {
        void condition(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
        {
            const int result = adjust(ram, getRegU32(ctx, 4), getRegU32(ctx, 5), getRegU32(ctx, 6));
            func_0x189920(ram, ctx, runtime);
            // Preserve the original's side effects and any transfer out of the function.
            if (result >= 0 && !ctx->leaving && ctx->pc == getRegU32(ctx, 31))
                setReturnU64(ctx, result);
        }

        void action(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
        {
            setRegU64(ctx, 6, backspin::select(ram, getRegU32(ctx, 4), getRegU32(ctx, 5), getRegU64(ctx, 6)));
            func_0x1b28c8(ram, ctx, runtime);
        }
    }

    void install(Registry &runtime)
    {
        runtime.registerFunction(0x189920u, &condition);
        runtime.registerFunction(0x1B28C8u, &action);
    }
}
#endif
