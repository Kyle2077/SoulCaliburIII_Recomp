#pragma once

namespace sc3::audio
{
    // GroupFade's target, read by its caller from the level the game keeps for the group: a fade that restarts one still
    // moving that level heads where the running one did, not to the level it has reached.
    inline float fadeTarget(bool running, float runningTarget, float level, float to)
    {
        return running && to == level ? runningTarget : to;
    }
}
