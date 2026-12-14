// A rewritten builder's GS draw in the Renderer's terms: the registers it computed become a Material, its sprites and lines
// triangles.
#include "sc3_draw.h"
#include "sc3_wide.h"
#include "sc3_port.h"
#include "sc3_texture_dump.h"

#include <cstdlib>

#include <algorithm>
#include <cmath>
#include <deque>
#include <map>
#include <utility>

namespace sc3::draw
{
    using bozo::render::Material;
    using bozo::render::Vertex;

    const float kIdentity[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};

    GsPrim decodePrim(uint32_t bits)
    {
        GsPrim p;
        p.type = static_cast<GSPrimType>(bits & 7u);
        p.iip = (bits >> 3) & 1u;
        p.tme = (bits >> 4) & 1u;
        p.fge = (bits >> 5) & 1u;
        p.abe = (bits >> 6) & 1u;
        p.aa1 = (bits >> 7) & 1u;
        p.fst = (bits >> 8) & 1u;
        p.ctxt = (bits >> 9) & 1u;
        return p;
    }

    GsTex0 decodeTex0(uint64_t v)
    {
        GsTex0 t;
        t.tbp = static_cast<uint32_t>(v & 0x3FFFu);
        t.tbw = static_cast<uint32_t>((v >> 14) & 0x3Fu);
        t.psm = static_cast<uint32_t>((v >> 20) & 0x3Fu);
        t.tw = static_cast<uint32_t>((v >> 26) & 0xFu);
        t.th = static_cast<uint32_t>((v >> 30) & 0xFu);
        t.tcc = static_cast<uint32_t>((v >> 34) & 1u);
        t.tfx = static_cast<uint32_t>((v >> 35) & 3u);
        t.cbp = static_cast<uint32_t>((v >> 37) & 0x3FFFu);
        t.cpsm = static_cast<uint32_t>((v >> 51) & 0xFu);
        t.csm = static_cast<uint32_t>((v >> 55) & 1u);
        t.csa = static_cast<uint32_t>((v >> 56) & 0x1Fu);
        t.cld = static_cast<uint32_t>((v >> 61) & 7u);
        return t;
    }

    namespace
    {
        struct Mapping
        {
            float scaleU = 1.0f, scaleV = 1.0f, offsetU = 0.0f, offsetV = 0.0f;
        };

        Vertex toVertex(const GsVertex &g, const Mapping &map, uint32_t rgba, uint32_t z)
        {
            Vertex v;
            v.x = g.x;
            v.y = g.y;
            v.z = static_cast<float>(z);
            const float q = g.q != 0.0f ? g.q : 1.0f;
            v.u = g.s / q * map.scaleU - map.offsetU;
            v.v = g.t / q * map.scaleV - map.offsetV;
            v.q = q > 0.0f ? q : 1.0f;
            v.rgba = rgba;
            v.fog = g.fog;
            return v;
        }

        void corners(std::vector<Vertex> &out, Vertex a, Vertex b, Vertex c, Vertex d)
        {
            out.push_back(a);
            out.push_back(b);
            out.push_back(c);
            out.push_back(b);
            out.push_back(d);
            out.push_back(c);
        }

        // The GS fills the pixels whose integer coordinate lies in [x0, x1); the Renderer centres pixel i on it (i - 0.5 to i + 0.5).
        float coveredEdge(float edge) { return std::ceil(edge) - 0.5f; }

        // g_exactEdges (the controller buttons in the Modern interface, setExactEdges): the edge where the rules put it, not
        // moved to the next whole pixel (made smaller, a button's edge fell between pixels: moved, its ring was cut).
        bool g_exactEdges = false;
        void toCoveredEdges(float &a, float &b, float &ta, float &tb)
        {
            if (g_exactEdges)
            {
                // Moved as the pixel centres are, its texels with it (read as the rules left them).
                a -= 0.5f, b -= 0.5f;
                return;
            }
            const float a1 = coveredEdge(a), b1 = coveredEdge(b);
            if (a != b)
            {
                const float slope = (tb - ta) / (b - a);
                const float ta1 = ta + (a1 - a) * slope;
                tb += (b1 - b) * slope;
                ta = ta1;
            }
            a = a1;
            b = b1;
        }

        void sprites(const GsVertex *in, uint32_t count, const Mapping &map, std::vector<Vertex> &out)
        {
            for (uint32_t i = 0; i + 1u < count; i += 2u)
            {
                const GsVertex &p = in[i], &q = in[i + 1u];
                const uint32_t rgba = q.rgba, z = q.z;
                Vertex a = toVertex(p, map, rgba, z), d = toVertex(q, map, rgba, z);
                toCoveredEdges(a.x, d.x, a.u, d.u);
                toCoveredEdges(a.y, d.y, a.v, d.v);
                Vertex b = a, c = a;
                b.x = d.x;
                b.u = d.u;
                c.y = d.y;
                c.v = d.v;
                corners(out, a, b, c, d);
            }
        }

        void line(const GsVertex &p, const GsVertex &q, bool shaded, const Mapping &map, std::vector<Vertex> &out)
        {
            Vertex a = toVertex(p, map, shaded ? p.rgba : q.rgba, p.z), d = toVertex(q, map, q.rgba, q.z);
            const float dx = d.x - a.x, dy = d.y - a.y;
            const bool wide = std::fabs(dx) >= std::fabs(dy);
            const float ox = wide ? 0.0f : 0.5f, oy = wide ? 0.5f : 0.0f;
            Vertex a0 = a, a1 = a, d0 = d, d1 = d;
            a0.x -= ox;
            a0.y -= oy;
            a1.x += ox;
            a1.y += oy;
            d0.x -= ox;
            d0.y -= oy;
            d1.x += ox;
            d1.y += oy;
            corners(out, a0, a1, d0, d1);
        }

        void triangle(const GsVertex &a, const GsVertex &b, const GsVertex &c, bool shaded, const Mapping &map, std::vector<Vertex> &out)
        {
            out.push_back(toVertex(a, map, shaded ? a.rgba : c.rgba, a.z));
            out.push_back(toVertex(b, map, shaded ? b.rgba : c.rgba, b.z));
            out.push_back(toVertex(c, map, c.rgba, c.z));
        }

        size_t outputVertices(uint32_t type, uint32_t count)
        {
            switch (type)
            {
            case GS_PRIM_SPRITE:
            case GS_PRIM_LINE: return count / 2u * 6u;
            case GS_PRIM_LINESTRIP: return count > 1u ? (count - 1u) * 6u : 0u;
            case GS_PRIM_TRISTRIP:
            case GS_PRIM_TRIFAN: return count > 2u ? (count - 2u) * 3u : 0u;
            case GS_PRIM_POINT: return 0u;
            default: return count / 3u * 3u;
            }
        }

        struct Window
        {
            uint32_t first = 0, size = 0;
            bool clamp = false;
        };

        // CLAMP's mode and fields along one axis, against the image's size: the texels the draw addresses.
        Window windowOf(uint32_t mode, uint32_t min, uint32_t max, uint32_t size)
        {
            Window w;
            w.size = size;
            if (mode == 3u) // REGION_REPEAT: (u & MIN) | MAX
            {
                w.first = std::min(max, size - 1u);
                w.size = std::min(min + 1u, size - w.first);
            }
            else if (mode == 2u) // REGION_CLAMP: MIN..MAX
            {
                w.first = std::min(min, size - 1u);
                w.size = std::min(max >= min ? max - min + 1u : 1u, size - w.first);
                w.clamp = true;
            }
            else
                w.clamp = mode == 1u;
            return w;
        }

        using TexturePtr = std::shared_ptr<const bozo::render::Texture>;

        // A window smaller than the image is an image of its own: only then does the GPU's wrap do
        // what the GS's addressing does.
        TexturePtr windowImage(const TexturePtr &image, const Window &u, const Window &v, uint64_t clamp)
        {
            static std::map<std::pair<uint64_t, uint64_t>, TexturePtr> windows;
            const std::pair<uint64_t, uint64_t> key{image->key, clamp};
            const auto it = windows.find(key);
            if (it != windows.end())
                return it->second;
            auto out = std::make_shared<bozo::render::Texture>();
            out->width = u.size;
            out->height = v.size;
            out->rgba.resize(static_cast<size_t>(u.size) * v.size);
            for (uint32_t y = 0; y < v.size; ++y)
                for (uint32_t x = 0; x < u.size; ++x)
                    out->rgba[static_cast<size_t>(y) * u.size + x] = image->rgba[static_cast<size_t>(v.first + y) * image->width + u.first + x];
            out->key = (image->key * 0x9E3779B97F4A7C15ull) ^ clamp;
            out->asset = image->asset;
            texture_dump::write(*out);
            // Drop one cache reference per insertion. In-flight draws keep their own.
            static std::deque<std::pair<uint64_t, uint64_t>> order;
            if (order.size() == 4096u)
            {
                windows.erase(order.front());
                order.pop_front();
            }
            order.push_back(key);
            windows.emplace(key, out);
            return out;
        }

        // TEST as the Renderer has it. AFAIL RGB_ONLY with ATST NEVER is a write mask (0x3001): RGB written, not alpha or Z.
        void fromTest(uint64_t test, Material &m)
        {
            const uint32_t ate = static_cast<uint32_t>(test & 1u), atst = static_cast<uint32_t>((test >> 1) & 7u);
            const uint32_t aref = static_cast<uint32_t>((test >> 4) & 0xFFu), afail = static_cast<uint32_t>((test >> 12) & 3u);
            if (ate != 0u && atst == 0u && afail == 3u)
            {
                m.colourMask = 7u;
                m.depthWrite = false;
            }
            else if (ate != 0u && atst != 1u && afail == 0u)
            {
                m.alphaTest = true;
                m.alphaFunc = static_cast<Material::AlphaFunc>(atst);
                m.alphaRef = static_cast<uint8_t>(aref);
            }
            if ((test >> 16) & 1u)
            {
                const uint32_t ztst = static_cast<uint32_t>((test >> 17) & 3u);
                m.depthTest = ztst >= 2u;
                m.depthGreater = ztst == 3u;
            }
        }
    }

    // TEST_2 as the game's builders leave it: those that change it put this back.
    constexpr uint64_t kTest2 = 0x5002Du;

    void toRenderer(GsMaterial &gs, const GsVertex *in, uint32_t count, Material &m, std::vector<Vertex> &out)
    {
        Mapping map;
        m.textured = gs.prim.tme && (gs.texture || gs.frameSource >= 0);
        m.blend = gs.prim.abe ? Material::Blend::Alpha : Material::Blend::Opaque;
        m.alphaBlend = gs.prim.abe;
        if (gs.prim.abe)
        {
            m.gsBlend = true;
            m.blendA = static_cast<uint8_t>(gs.alpha & 3u);
            m.blendB = static_cast<uint8_t>((gs.alpha >> 2) & 3u);
            m.blendC = static_cast<uint8_t>((gs.alpha >> 4) & 3u);
            m.blendD = static_cast<uint8_t>((gs.alpha >> 6) & 3u);
            m.blendFix = static_cast<uint8_t>(gs.alpha >> 32);
        }
        m.useQ = true;
        m.fog = gs.prim.fge;
        m.depthTest = false;
        m.depthWrite = false;
        if (!gs.testFromTarget)
            fromTest(gs.test, m);
        else if (gs.prim.ctxt)
            fromTest(kTest2, m);
        if (m.textured && !gs.texture)
        {
            m.textureFunction = static_cast<Material::TextureFunction>(gs.tex0.tfx);
            // Not CT16's (the knock-out's shock wave reads the frame as the game's 16-bit copy: its alpha bit, set, read as
            // TEXA's 0x80, full; the window's frame keeps another alpha, low: the wave came out faint).
            m.textureAlpha = gs.tex0.tcc != 0u && gs.tex0.psm != 1u && gs.tex0.psm != 2u;
            m.nearest = ((gs.tex1 >> 5) & 1u) == 0u;
            m.clampU = m.clampV = true;
            m.tex0 = 0u;
            if (gs.frameSource == 0)
            {
                m.sampleTarget = true;
                map.scaleU = static_cast<float>(1u << std::min(gs.tex0.tw, 10u));
                map.scaleV = static_cast<float>(1u << std::min(gs.tex0.th, 10u));
            }
            else
            {
                m.fromFrame = 1u;
                m.source = static_cast<uint8_t>(gs.frameSource);
                m.frameWidth = gs.sourceWidth;
                m.frameHeight = gs.sourceHeight;
                map.scaleU = static_cast<float>(1u << std::min(gs.tex0.tw, 10u)) / static_cast<float>(gs.sourceWidth);
                map.scaleV = static_cast<float>(1u << std::min(gs.tex0.th, 10u)) / static_cast<float>(gs.sourceHeight);
            }
        }
        else if (m.textured)
        {
            const TexturePtr image = gs.texture;
            // A movie pack's picture counts `scale` texels for each of the game's: the window in the game's texels.
            const uint32_t scale = std::max(1u, gs.textureScale);
            const uint32_t width = image->width / scale, height = image->height / scale;
            const uint64_t clamp = gs.clamp;
            const Window u = windowOf(static_cast<uint32_t>(clamp & 3u), static_cast<uint32_t>((clamp >> 4) & 0x3FFu), static_cast<uint32_t>((clamp >> 14) & 0x3FFu), width);
            const Window v = windowOf(static_cast<uint32_t>((clamp >> 2) & 3u), static_cast<uint32_t>((clamp >> 24) & 0x3FFu), static_cast<uint32_t>((clamp >> 34) & 0x3FFu), height);
            m.textureFunction = static_cast<Material::TextureFunction>(gs.tex0.tfx);
            m.textureAlpha = gs.tex0.tcc != 0u;
            if (u.size != width || v.size != height)
            {
                Window us = u, vs = v;
                us.first *= scale, us.size *= scale, vs.first *= scale, vs.size *= scale;
                gs.texture = windowImage(image, us, vs, clamp);
            }
            m.tex0 = gs.texture->key;
            if (width != 0u && height != 0u)
            {
                map.scaleU = static_cast<float>(1u << std::min(gs.tex0.tw, 10u)) / static_cast<float>(u.size);
                map.scaleV = static_cast<float>(1u << std::min(gs.tex0.th, 10u)) / static_cast<float>(v.size);
                map.offsetU = static_cast<float>(u.first) / static_cast<float>(u.size);
                map.offsetV = static_cast<float>(v.first) / static_cast<float>(v.size);
            }
            m.nearest = ((gs.tex1 >> 5) & 1u) == 0u;
            if (options::mipmaps())
                m.mipmap = bozo::render::mipmapOf(gs.tex1);
            m.clampU = u.clamp;
            m.clampV = v.clamp;
        }
        out.clear();
        out.reserve(outputVertices(gs.prim.type, count));
        const bool shaded = gs.prim.iip;
        switch (gs.prim.type)
        {
        case GS_PRIM_SPRITE:
            sprites(in, count, map, out);
            break;
        case GS_PRIM_LINE:
            for (uint32_t i = 0; i + 1u < count; i += 2u)
                line(in[i], in[i + 1u], shaded, map, out);
            break;
        case GS_PRIM_LINESTRIP:
            for (uint32_t i = 0; i + 1u < count; ++i)
                line(in[i], in[i + 1u], shaded, map, out);
            break;
        case GS_PRIM_TRISTRIP:
            for (uint32_t i = 0; i + 2u < count; ++i)
                triangle(in[i], in[i + 1u], in[i + 2u], shaded, map, out);
            break;
        case GS_PRIM_TRIFAN:
            for (uint32_t i = 1; i + 1u < count; ++i)
                triangle(in[0], in[i], in[i + 1u], shaded, map, out);
            break;
        case GS_PRIM_POINT:
            break;
        default:
            for (uint32_t i = 0; i + 2u < count; i += 3u)
                triangle(in[i], in[i + 1u], in[i + 2u], shaded, map, out);
            break;
        }
        if (m.textured)
        {
            static const char *const hide = std::getenv("SC3_HIDE_TBP");
            if (hide)
                for (const char *p = hide; *p;)
                {
                    char *end = nullptr;
                    if (std::strtoul(p, &end, 16) == gs.tex0.tbp)
                        out.clear();
                    p = *end ? end + 1 : end;
                }
        }
        // The frame read as CT24 with TCC: its alpha is TEXA.TA0, 0 in the game's TEXA (0x8000008000), so the fragment's
        // alpha is 0 but under HIGHLIGHT (At + Af). HIGHLIGHT2's Af in the colour shows only through a blend not scaled by it.
        if (m.sampleTarget && gs.tex0.psm == 1u && gs.tex0.tcc != 0u && gs.tex0.tfx != 2u &&
            (gs.tex0.tfx != 3u || (gs.prim.abe && ((gs.alpha >> 4) & 3u) == 0u)))
            for (Vertex &v : out)
                v.rgba &= 0x00FFFFFFu;
        // Without a texture the GS's colour is the vertex's, 0xFF being 1.0; the Renderer's is 0x80.
        if (!m.textured)
            for (Vertex &v : out)
                v.rgba = (v.rgba & 0xFF000000u) | ((((v.rgba & 0xFFu) + 1u) >> 1) & 0xFFu) | ((((((v.rgba >> 8) & 0xFFu) + 1u) >> 1) & 0xFFu) << 8) |
                         ((((((v.rgba >> 16) & 0xFFu) + 1u) >> 1) & 0xFFu) << 16);
    }

    void setExactEdges(bool exact) { g_exactEdges = exact; }

    namespace
    {
        std::map<uint64_t, std::vector<KeyedBatch>> g_keyed;
        // The late batches of the frame being drawn, met in its ordering table (the gallery's help band, see drawKeyed).
        std::vector<KeyedBatch> g_late;
        // A film playing (the last frame drawn showed one): its subtitles are drawn over it.
        bool g_film = false;
        bool g_secondDepthMasked = false;

        // Quick saves: a memory card message that only tells (cardMessage) on screen: its box (flat, at 16.19 M) and what
        // is in it (its words, nearer) not drawn, as long as the box is drawn (its place this frame, the last).
        struct CardBox
        {
            float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
            bool any() const { return x1 > x0; }
        };
        bool g_cardTelling = false;
        uint64_t g_cardFrames = 0, g_cardBoxSeen = 0;
        CardBox g_cardBoxNow, g_cardBoxBefore;

        bool cardHidden(const GsMaterial &material, const GsVertex *vertices, uint32_t count)
        {
            if (!g_cardTelling || !options::quickSaves() || count == 0u || material.sceneSpace || material.frameSource >= 0)
                return false;
            float x0 = vertices[0].x, x1 = x0, y0 = vertices[0].y, y1 = y0;
            uint32_t zBack = vertices[0].z, zFront = zBack;
            for (uint32_t i = 1; i < count; ++i)
            {
                x0 = std::min(x0, vertices[i].x), x1 = std::max(x1, vertices[i].x), y0 = std::min(y0, vertices[i].y), y1 = std::max(y1, vertices[i].y);
                zBack = std::min(zBack, vertices[i].z), zFront = std::max(zFront, vertices[i].z);
            }
            const bool box = material.texture == nullptr && zBack >= 16190000u && zFront < 16200000u;
            const auto over = [&](const CardBox &b) { return b.any() && x0 < b.x1 + 4.0f && x1 > b.x0 - 4.0f && y0 < b.y1 + 4.0f && y1 > b.y0 - 4.0f; };
            if (box)
            {
                g_cardBoxNow.x0 = std::min(g_cardBoxNow.x0, x0), g_cardBoxNow.x1 = std::max(g_cardBoxNow.x1, x1);
                g_cardBoxNow.y0 = std::min(g_cardBoxNow.y0, y0), g_cardBoxNow.y1 = std::max(g_cardBoxNow.y1, y1);
                g_cardBoxSeen = g_cardFrames;
                return true;
            }
            return zBack >= 16190000u && (over(g_cardBoxNow) || over(g_cardBoxBefore));
        }

        bool writesDepth(uint64_t test)
        {
            const uint32_t ate = static_cast<uint32_t>(test & 1u), atst = static_cast<uint32_t>((test >> 1) & 7u);
            const uint32_t afail = static_cast<uint32_t>((test >> 12) & 3u), ztst = static_cast<uint32_t>((test >> 17) & 3u);
            return ((test >> 16) & 1u) != 0u && ztst != 0u && !(ate != 0u && atst == 0u && (afail & 1u) != 0u);
        }
    }

    void setSecondDepthMasked(bool masked) { g_secondDepthMasked = masked; }
    bool secondDepthOf(const GsMaterial &gs) { return gs.prim.ctxt && writesDepth(gs.testFromTarget ? kTest2 : gs.test); }
    void keyedPush(uint64_t key, KeyedBatch &&batch) { g_keyed[key].push_back(std::move(batch)); }
    void keyedTouch(uint64_t key) { g_keyed[key]; }
    void latePush(const KeyedBatch &batch) { g_late.push_back(batch); }

    void frameStart()
    {
        g_secondDepthMasked = false;
        standard::wideFrame();
        wide::wideFrame();
        // Quick saves: the message's box seen in the last frames, else the message is over.
        ++g_cardFrames;
        g_cardBoxBefore = g_cardBoxNow, g_cardBoxNow = CardBox{};
        if (g_cardTelling && g_cardFrames > g_cardBoxSeen + 2u)
            g_cardTelling = false;
    }

    float cameraZoom() { return twoD::modernUi() ? wide::cameraZoom() : standard::cameraZoom(); }
    bool dumping2d() { return twoD::modernUi() ? wide::dumping2d() : standard::dumping2d(); }
    bool versusScreen() { return twoD::modernUi() ? wide::versusScreen() : standard::versusScreen(); }

    void drawKeyed(uint64_t key, const GsMaterial &material, const GsVertex *vertices, uint32_t count)
    {
        if (material.dropped || cardHidden(material, vertices, count))
        {
            g_keyed[key];
            return;
        }
        // The Modern interface (an alpha): its own rules and looks (sc3_wide.cpp). Standard: 0.4.2's (sc3_standard.cpp).
        if (twoD::modernUi())
        {
            wide::keyed(key, material, vertices, count);
            return;
        }
        KeyedBatch batch;
        GsMaterial gs = material;
        // A context 2 draw where the game moved context 2's XYOFFSET (the weapon effects' panel at the character select,
        // laid out about its own origin): moved as the GS would, its coordinates minus that offset against the frame's
        // origin (the renderer draws all in context 1's frame: the panel came out 160 pixels right and 94 down, centred on
        // the screen, and the effect icons under the weapon's name sank behind the wall). The context is the game's: the 2D
        // builders' GIF tags set PRIM's CTXT (0x256 the labels and icons, 0x246 the quads, 0x24C the triangles, the strips'
        // and objects' their own), and the GS moves such a draw whatever its Q.
        static std::vector<GsVertex> moved;
        if (material.prim.ctxt && material.frameSource < 0)
        {
            float dx = 0.0f, dy = 0.0f;
            twoD::contextOffset(dx, dy);
            if (dx != 0.0f || dy != 0.0f)
            {
                moved.assign(vertices, vertices + count);
                for (GsVertex &v : moved)
                    v.x -= dx, v.y -= dy;
                vertices = moved.data();
            }
        }
        // 16:9, the character select's 2D in context 1 where the game moved the origin (ScreenOffset with 0x4000: the weapon
        // select, its weapon moved left): moved with it, as the GS would (a weapon's effects, its feathers, sparks and
        // trails, stayed in the middle, away from their weapon).
        if (!material.prim.ctxt && !material.sceneSpace && material.frameSource < 0 && twoD::scene() == 0xBu && twoD::screenWide())
        {
            float ox = 0.0f, oy = 0.0f;
            meshes::gifOffset(ox, oy);
            if (ox != 0.0f || oy != 0.0f)
            {
                moved.assign(vertices, vertices + count);
                for (GsVertex &v : moved)
                    v.x += ox, v.y += oy;
                vertices = moved.data();
            }
        }
        standard::dumpDraw(material, vertices, count);
        // 16:9 (sc3_standard.cpp): the 2D's rules, and whether it is drawn after the frame (drawLate).
        bool late = standard::wideDraw(material, gs, vertices, count);
        // While a film plays, the words (its subtitles): drawn after the film's picture (drawLate), which the window puts
        // over the frame (the film shook otherwise): they were under it, unseen.
        if (g_film && material.texture && material.frameSource < 0 &&
            ((material.texture->key >> 32) == 0x001340efull || (material.texture->key >> 32) == 0x000020dfull))
            late = true;
        toRenderer(gs, vertices, count, batch.material, batch.vertices);
        batch.texture = gs.texture;
        // The controller's buttons as the player's controller has them, in HD (SC3_BUTTONS, sc3_buttons.cpp): the same
        // cells four times larger, each button filling its cell as the game's does (1:1), sampled smoothly (the game's
        // page is sampled texel by texel). Half a texel above its foot: the row under a cell is the next row's top (L1,
        // L2...), sampled smoothly it showed as a line under the triangle and the square.
        constexpr uint64_t kButtonsPage = 0x001341d718000180ull; // the game's button page (circle, cross, triangle, square, R1...)
        if (batch.texture && batch.texture->key == kButtonsPage && !batch.vertices.empty())
            if (std::shared_ptr<const bozo::render::Texture> hd = buttons::page())
            {
                const float dv = 0.5f / static_cast<float>(batch.texture->height);
                float v0 = batch.vertices[0].v, v1 = v0;
                for (const bozo::render::Vertex &v : batch.vertices)
                    v0 = std::min(v0, v.v), v1 = std::max(v1, v.v);
                if (v1 > v0 + dv)
                    for (bozo::render::Vertex &v : batch.vertices)
                        if (v.v == v1)
                            v.v -= dv;
                batch.texture = std::move(hd);
                batch.material.tex0 = batch.texture->key;
                batch.material.nearest = false;
                batch.material.mipmap = {};
            }
        // A d-pad the game writes with its font (the help lines' icon, a QTE's direction: 8 of its characters, each with
        // its lit directions), drawn from the controller's kind as the button page is (SC3_BUTTONS, sc3_buttons.cpp): the
        // HD d-pads are laid out as the font has them, four times larger (scripts/sc3_buttons.py), the font's texels mapped
        // straight onto them (1:1).
        if (batch.texture && batch.texture->key == 0x001340efc0000900ull /* the menus' font */ && batch.vertices.size() == 6u && batch.texture->width == 512u)
            if (std::shared_ptr<const bozo::render::Texture> dpads = buttons::dpads())
            {
                float u0 = 1.0f, u1 = 0.0f, v0 = 1.0f, v1 = 0.0f;
                for (const bozo::render::Vertex &v : batch.vertices)
                    u0 = std::min(u0, v.u), u1 = std::max(u1, v.u), v0 = std::min(v0, v.v), v1 = std::max(v1, v.v);
                const float width = static_cast<float>(batch.texture->width), height = static_cast<float>(batch.texture->height);
                const float cx = (u0 + u1) * 0.5f * width, cy = (v0 + v1) * 0.5f * height;
                const float w = (u1 - u0) * width, h = (v1 - v0) * height;
                // The font's d-pads: a cell every 22 texels (20 wide, 2 empty) from x 68, rows 670 to 693.
                constexpr float kFirstX = 68.0f, kPitch = 22.0f, kTopRow = 670.0f, kRows = 24.0f;
                const int cell = static_cast<int>(std::floor((cx - 67.0f) / kPitch));
                if (cell >= 0 && cell < 8 && cy >= 668.0f && cy <= 696.0f && w <= 26.0f && h <= 30.0f && u1 > u0 && v1 > v0)
                {
                    for (bozo::render::Vertex &v : batch.vertices)
                    {
                        v.u = (v.u * width - kFirstX) / (kPitch * 8.0f);
                        v.v = (v.v * height - kTopRow) / kRows;
                    }
                    batch.texture = std::move(dpads);
                    batch.material.tex0 = batch.texture->key;
                    batch.material.nearest = false;
                    batch.material.mipmap = {};
                    batch.material.clampU = batch.material.clampV = true;
                }
            }
        batch.secondDepth = gs.prim.ctxt && writesDepth(gs.testFromTarget ? kTest2 : gs.test);
        if (late)
            batch.secondDepth = false, batch.late = true;
        g_keyed[key].push_back(std::move(batch));
    }

    void setFilm(bool playing)
    {
        g_film = playing;
        wide::setFilm(playing);
    }

    bool cardTells(uint32_t id)
    {
        constexpr uint32_t kTelling[] = {0x10u, 0x11u, 0x12u, 0x13u, 0x14u, 0x1Au, 0x1Bu, 0x1Cu, 0x1Du, 0x45u, 0x46u};
        return std::find(std::begin(kTelling), std::end(kTelling), id) != std::end(kTelling);
    }

    void cardMessage(uint32_t id, uint32_t)
    {
        // Asked for with every message, not telling what it is: the slot's title, Yes and No.
        if (id == 0x34u || id == 0x35u || id == 0x02u || id == 0x27u || id == 0x28u)
            return;
        g_cardTelling = cardTells(id);
        if (g_cardTelling)
            g_cardBoxSeen = g_cardFrames;
    }

    bool cardHiding() { return g_cardTelling && options::quickSaves(); }

    void drawLate(bozo::render::Renderer &renderer)
    {
        if (twoD::modernUi())
            wide::lateStart();
        // The band first, then its words and buttons over it; with no depth test (a film's picture under them left a
        // depth some of a subtitle's letters failed against: they flickered).
        for (const bool textured : {false, true})
            for (KeyedBatch &b : g_late)
                if (!b.vertices.empty() && (b.texture != nullptr) == textured)
                {
                    b.material.depthTest = false;
                    b.material.depthWrite = false;
                    // A film's words (its subtitles): in the window's overlay, over everything it shows (drawn in the
                    // frame over the film's picture, they were not seen on most frames).
                    if (b.texture && g_film)
                        renderer.drawOverlay(b.material, b.vertices.data(), static_cast<uint32_t>(b.vertices.size()), b.texture);
                    else if (b.texture)
                        renderer.draw(b.material, kIdentity, b.vertices.data(), static_cast<uint32_t>(b.vertices.size()), b.texture);
                    else
                        renderer.draw(b.material, kIdentity, b.vertices.data(), static_cast<uint32_t>(b.vertices.size()));
                }
        g_late.clear();
        // The overlay renewed every frame (empty without a film: the last subtitle does not stay).
        renderer.publishOverlay();
    }

    void discard(uint64_t key) { g_keyed.erase(key); }

    void releaseKeyed() { g_keyed.clear(); g_late.clear(); }

    ot::Draw takeKeyed(uint64_t key)
    {
        const auto it = g_keyed.find(key);
        if (it == g_keyed.end())
            return {};
        auto batches = std::make_shared<std::vector<KeyedBatch>>(std::move(it->second));
        g_keyed.erase(it);
        return [batches](bozo::render::Renderer &renderer)
        {
            for (KeyedBatch &b : *batches)
                if (b.late)
                    g_late.push_back(b);
                else if (!b.vertices.empty())
                {
                    if (b.whenDrawn)
                    {
                        b.whenDrawn(b.vertices);
                        b.whenDrawn = nullptr;
                    }
                    if (b.secondDepth)
                        b.material.depthWrite = !g_secondDepthMasked;
                    if (b.texture)
                        renderer.draw(b.material, kIdentity, b.vertices.data(), static_cast<uint32_t>(b.vertices.size()), b.texture);
                    else
                        renderer.draw(b.material, kIdentity, b.vertices.data(), static_cast<uint32_t>(b.vertices.size()));
                }
        };
    }
}

namespace sc3
{
    RecompiledFunction guestFunction(uint32_t address)
    {
        static const std::map<uint32_t, RecompiledFunction> originals = []
        {
            std::map<uint32_t, RecompiledFunction> table;
            for (size_t i = 0; i < sc3_function_count; ++i)
                table[sc3_function_table[i].address] = sc3_function_table[i].function;
            return table;
        }();
        return originals.at(address);
    }
}

namespace sc3::fp
{
    int32_t ps2FpuCvtWS(float v)
    {
        uint32_t f = 0;
        return static_cast<int32_t>(bozo::ps2f::toInt(bits(v)));
    }
}
