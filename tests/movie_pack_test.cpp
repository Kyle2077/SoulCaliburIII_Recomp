#include "../bozo/port/sc3_movie_pack.h"
#include <cassert>

int main()
{
    using namespace sc3::movies;

    assert(packName(0u, 0x6566063bu) == "00_6566063b.mp4");
    assert(packName(21u, 0x00000abcu) == "21_00000abc.mp4");

    assert(packScale(true, 640u, 448u, 640u, 448u) == 1u);
    assert(packScale(true, 640u, 448u, 1280u, 896u) == 1u);
    assert(packScale(true, 640u, 448u, 1920u, 1080u) == 1u);
    assert(packScale(true, 640u, 448u, 2560u, 1792u) == 1u);
    assert(packScale(true, 640u, 448u, 2561u, 1792u) == 0u);
    assert(packScale(true, 640u, 448u, 3840u, 2160u) == 0u);

    assert(packScale(false, 256u, 384u, 256u, 384u) == 1u);
    assert(packScale(false, 256u, 384u, 512u, 768u) == 2u);
    assert(packScale(false, 128u, 192u, 1024u, 1536u) == 8u);
    assert(packScale(false, 128u, 192u, 1152u, 1728u) == 0u);
    assert(packScale(false, 256u, 384u, 600u, 800u) == 0u);
    assert(packScale(false, 256u, 384u, 512u, 384u) == 0u);
    assert(packScale(false, 256u, 384u, 768u, 768u) == 0u);
    assert(packScale(false, 256u, 384u, 128u, 192u) == 0u);
    assert(packScale(false, 0u, 384u, 512u, 768u) == 0u);
    assert(packScale(true, 640u, 448u, 0u, 0u) == 0u);

    const double ntsc = 30000.0 / 1001.0;
    assert(packTimed(ntsc, 243.678, ntsc, 243.677));
    assert(packTimed(ntsc, 61.03, ntsc, 61.23));
    assert(packTimed(30.0, 23.9167, 21600.0 / 721.0, 24.0333));
    assert(packTimed(ntsc, 243.678, 30.0, 243.4));
    assert(packTimed(ntsc, 0.0, ntsc, 243.677));
    assert(packTimed(ntsc, 243.678, ntsc, 0.0));
    assert(!packTimed(ntsc, 243.678, 60.0, 243.683));
    assert(!packTimed(ntsc, 243.678, 25.0, 243.68));
    assert(!packTimed(ntsc, 243.678, ntsc, 60.027));
    assert(!packTimed(ntsc, 243.678, ntsc, 250.0));
    assert(!packTimed(ntsc, 243.678, 0.0, 243.678));
    assert(!packTimed(0.0, 243.678, ntsc, 243.678));
}
