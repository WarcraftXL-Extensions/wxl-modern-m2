// SPDX-License-Identifier: GPL-3.0-or-later
// The blends of the retail character skin sheet composed on the CPU (character/sheet/SheetCompose.hpp): the recipe
// layer blend modes and the paste of a layer or an armour layer into the sheet.

#include "character/sheet/SheetCompose.hpp"
#include "character/sheet/SheetComposeInternal.hpp"

#include <algorithm>
#include <atomic>

namespace wxl_modern_m2::character::sheet
{
    using detail::A;
    using detail::B;
    using detail::G;
    using detail::Pack;
    using detail::R;

    namespace
    {
        std::atomic<bool> g_retailOverlay{true};
    }

    void ConfigureOverlay(bool retail) { g_retailOverlay.store(retail, std::memory_order_relaxed); }
    bool RetailOverlay() { return g_retailOverlay.load(std::memory_order_relaxed); }

    Blend BlendOf(uint32_t blendMode)
    {
        switch (blendMode)
        {
        case 0: case 1: return Blend::Copy;
        case 4: return Blend::Multiply;
        // The retail compositor's overlay (texturecompositing.bls case 6); off, the hard light reading (its case 8).
        case 6: return RetailOverlay() ? Blend::Overlay : Blend::HardLight;
        case 7: return Blend::Screen;
        case 9: return Blend::AlphaAdd;
        default: return Blend::Alpha; // 15, 16 and the modes no known table uses
        }
    }

    namespace
    {
        /// The source texel for a sheet pixel: nearest when the source is larger (GL_NEAREST minification),
        /// bilinear when it is magnified (GL's default GL_LINEAR), clamped (CLAMP_TO_EDGE).
        struct Sampler
        {
            const Image& src;
            const Rect& to;
            bool linear;
            uint32_t sx, sy; // 16.16 steps

            Sampler(const Image& s, const Rect& t)
                : src(s), to(t), linear(s.w <= t.w && s.h <= t.h && (s.w != t.w || s.h != t.h)),
                  sx(static_cast<uint32_t>((uint64_t{s.w} << 16) / t.w)), sy(static_cast<uint32_t>((uint64_t{s.h} << 16) / t.h))
            {
            }

            uint32_t At(uint32_t x, uint32_t y) const
            {
                // The texel centre of the destination pixel, in source texels (16.16).
                const int64_t u = (int64_t{x - to.x} * 2 + 1) * sx / 2;
                const int64_t v = (int64_t{y - to.y} * 2 + 1) * sy / 2;
                if (!linear)
                {
                    const uint32_t ix = std::min<uint32_t>(static_cast<uint32_t>(u >> 16), src.w - 1);
                    const uint32_t iy = std::min<uint32_t>(static_cast<uint32_t>(v >> 16), src.h - 1);
                    return src.px[size_t{iy} * src.w + ix];
                }
                const int64_t uu = std::max<int64_t>(u - 0x8000, 0), vv = std::max<int64_t>(v - 0x8000, 0);
                const uint32_t x0 = std::min<uint32_t>(static_cast<uint32_t>(uu >> 16), src.w - 1);
                const uint32_t y0 = std::min<uint32_t>(static_cast<uint32_t>(vv >> 16), src.h - 1);
                const uint32_t x1 = std::min(x0 + 1, src.w - 1), y1 = std::min(y0 + 1, src.h - 1);
                const uint32_t fx = static_cast<uint32_t>((uu >> 8) & 0xFF), fy = static_cast<uint32_t>((vv >> 8) & 0xFF);
                const uint32_t c00 = src.px[size_t{y0} * src.w + x0], c10 = src.px[size_t{y0} * src.w + x1];
                const uint32_t c01 = src.px[size_t{y1} * src.w + x0], c11 = src.px[size_t{y1} * src.w + x1];
                uint32_t out = 0;
                for (uint32_t shift = 0; shift < 32; shift += 8)
                {
                    const uint32_t a = (c00 >> shift) & 0xFF, b = (c10 >> shift) & 0xFF, c = (c01 >> shift) & 0xFF, d = (c11 >> shift) & 0xFF;
                    const uint32_t top = a * (256 - fx) + b * fx, bottom = c * (256 - fx) + d * fx;
                    out |= ((top * (256 - fy) + bottom * fy + 32768) >> 16) << shift;
                }
                return out;
            }
        };

        uint32_t Mul255(uint32_t a, uint32_t b) { return (a * b + 127) / 255; }
        uint32_t Lerp255(uint32_t d, uint32_t s, uint32_t a) { return (s * a + d * (255 - a) + 127) / 255; }

        uint32_t BlendPixel(uint32_t d, uint32_t s, Blend blend)
        {
            const uint32_t sa = A(s);
            switch (blend)
            {
            case Blend::Copy:
                return s;
            case Blend::Alpha:
                return Pack(Lerp255(A(d), sa, sa), Lerp255(R(d), R(s), sa), Lerp255(G(d), G(s), sa), Lerp255(B(d), B(s), sa));
            case Blend::AlphaAdd:
                return Pack(std::min(255u, sa + Mul255(A(d), 255 - sa)), Lerp255(R(d), R(s), sa), Lerp255(G(d), G(s), sa), Lerp255(B(d), B(s), sa));
            case Blend::Multiply:
            {
                // gl_FragColor = base * blend (alpha too), then SRC_ALPHA / ONE_MINUS_SRC_ALPHA by that alpha.
                const uint32_t fa = Mul255(A(d), sa);
                return Pack(Lerp255(A(d), fa, fa), Lerp255(R(d), Mul255(R(d), R(s)), fa), Lerp255(G(d), Mul255(G(d), G(s)), fa),
                            Lerp255(B(d), Mul255(B(d), B(s)), fa));
            }
            case Blend::Overlay:
            case Blend::HardLight:
            case Blend::Screen:
            {
                auto f = [blend](uint32_t base, uint32_t layer) -> uint32_t {
                    if (blend == Blend::Screen)
                        return 255 - Mul255(255 - base, 255 - layer);
                    // compute\texturecompositing.bls (12.1.7, dx_5_0): case 6, overlay, the BASE's value decides
                    // (lt base, 0.5); case 8, hard light, the layer's (ge 0.5, layer). Either: < 0.5 ? 2 base layer
                    // : 1 - 2 (1 - base) (1 - layer), saturated; then lerped by the layer's alpha (below).
                    const uint32_t decides = blend == Blend::Overlay ? base : layer;
                    return decides < 128 ? std::min(255u, 2 * Mul255(base, layer)) : 255 - std::min(255u, 2 * Mul255(255 - base, 255 - layer));
                };
                return Pack(Lerp255(A(d), sa, sa), Lerp255(R(d), f(R(d), R(s)), sa), Lerp255(G(d), f(G(d), G(s)), sa),
                            Lerp255(B(d), f(B(d), B(s)), sa));
            }
            }
            return s;
        }
    }

    void Paste(Image& dst, const Rect& clip, const Image& src, const Rect& to, Blend blend)
    {
        const Rect r = Intersect(Intersect(clip, to), Rect{0, 0, dst.w, dst.h});
        if (r.Empty() || src.px.empty())
            return;
        const Sampler sample(src, to);
        const bool same = src.w == to.w && src.h == to.h;
        for (uint32_t y = r.y; y < r.y + r.h; ++y)
        {
            uint32_t* row = dst.px.data() + size_t{y} * dst.w;
            for (uint32_t x = r.x; x < r.x + r.w; ++x)
            {
                const uint32_t s = same ? src.px[size_t{y - to.y} * src.w + (x - to.x)] : sample.At(x, y);
                row[x] = BlendPixel(row[x], s, blend);
            }
        }
    }

    void PasteItem(Image& dst, const Rect& clip, const Image& src, uint32_t alphaBits, const Rect& to)
    {
        const Rect r = Intersect(Intersect(clip, to), Rect{0, 0, dst.w, dst.h});
        if (r.Empty() || src.px.empty())
            return;
        const Sampler sample(src, to);
        for (uint32_t y = r.y; y < r.y + r.h; ++y)
        {
            uint32_t* row = dst.px.data() + size_t{y} * dst.w;
            for (uint32_t x = r.x; x < r.x + r.w; ++x)
            {
                const uint32_t s = sample.At(x, y);
                if (!alphaBits)
                {
                    row[x] = s | 0xFF000000u; // PasteOpaque: 0xFF alpha
                    continue;
                }
                // PasteTransparent8Bit (0x004E8840): ((255 - a) * dst + a * src) >> 8, the alpha 0xFF.
                const uint32_t a = A(s), d = row[x];
                row[x] = Pack(255, ((255 - a) * R(d) + a * R(s)) >> 8, ((255 - a) * G(d) + a * G(s)) >> 8, ((255 - a) * B(d) + a * B(s)) >> 8);
            }
        }
    }
}
