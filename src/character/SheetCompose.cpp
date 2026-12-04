// SPDX-License-Identifier: GPL-3.0-or-later
// The retail character skin sheet composed on the CPU (character/SheetCompose.hpp).

#include "character/SheetCompose.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstring>

namespace wxl_modern_m2::character::sheet
{
    namespace
    {
        uint32_t Rd32(const uint8_t* p) { uint32_t v; std::memcpy(&v, p, 4); return v; }

        constexpr uint32_t A(uint32_t c) { return c >> 24; }
        constexpr uint32_t R(uint32_t c) { return (c >> 16) & 0xFF; }
        constexpr uint32_t G(uint32_t c) { return (c >> 8) & 0xFF; }
        constexpr uint32_t B(uint32_t c) { return c & 0xFF; }
        constexpr uint32_t Pack(uint32_t a, uint32_t r, uint32_t g, uint32_t b) { return a << 24 | r << 16 | g << 8 | b; }

        // BLP2 header (BLPHeader, Engine/Source/BLPFile/Types.h: magic, version, encoding +0x08, alpha size +0x09,
        // preferred format +0x0A, mips +0x0B, size +0x0C, mip offsets +0x14, mip sizes +0x54, palette +0x94).
        constexpr uint32_t kBlp2 = 0x32504C42u;
        constexpr size_t kHeader = 0x94;
        constexpr size_t kPalette = 0x94;
        constexpr size_t kHeaderWithPalette = 0x94 + 0x400;

        uint32_t Rgb565(uint32_t c)
        {
            const uint32_t r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
            return Pack(255, (r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2));
        }
    }

    Rect Intersect(const Rect& a, const Rect& b)
    {
        const uint32_t x0 = std::max(a.x, b.x), y0 = std::max(a.y, b.y);
        const uint32_t x1 = std::min(a.x + a.w, b.x + b.w), y1 = std::min(a.y + a.h, b.y + b.h);
        return x1 > x0 && y1 > y0 ? Rect{x0, y0, x1 - x0, y1 - y0} : Rect{};
    }

    void DecodeDxtBlock(const uint8_t* block, uint32_t format, bool alpha1, uint32_t (&px)[16])
    {
        // format: 0 DXT1, 1 DXT3, 7 DXT5 (the BLP's preferred format); the colour block last, 8 bytes.
        const uint8_t* color = format == 0 ? block : block + 8;
        const uint32_t c0 = color[0] | color[1] << 8, c1 = color[2] | color[3] << 8;
        uint32_t pal[4];
        pal[0] = Rgb565(c0);
        pal[1] = Rgb565(c1);
        if (c0 > c1 || format != 0)
        {
            pal[2] = Pack(255, (2 * R(pal[0]) + R(pal[1]) + 1) / 3, (2 * G(pal[0]) + G(pal[1]) + 1) / 3, (2 * B(pal[0]) + B(pal[1]) + 1) / 3);
            pal[3] = Pack(255, (R(pal[0]) + 2 * R(pal[1]) + 1) / 3, (G(pal[0]) + 2 * G(pal[1]) + 1) / 3, (B(pal[0]) + 2 * B(pal[1]) + 1) / 3);
        }
        else
        {
            pal[2] = Pack(255, (R(pal[0]) + R(pal[1])) / 2, (G(pal[0]) + G(pal[1])) / 2, (B(pal[0]) + B(pal[1])) / 2);
            pal[3] = alpha1 ? 0u : Pack(255, 0, 0, 0);
        }
        const uint32_t bits = Rd32(color + 4);
        for (uint32_t i = 0; i < 16; ++i)
            px[i] = pal[(bits >> (2 * i)) & 3];
        if (format == 1)
        {
            for (uint32_t i = 0; i < 16; ++i)
            {
                const uint32_t a = (block[i / 2] >> ((i & 1) * 4)) & 0xF;
                px[i] = (px[i] & 0x00FFFFFFu) | (a * 17) << 24;
            }
        }
        else if (format == 7)
        {
            const uint32_t a0 = block[0], a1 = block[1];
            uint32_t ap[8] = {a0, a1};
            if (a0 > a1)
                for (uint32_t k = 1; k < 7; ++k)
                    ap[k + 1] = ((7 - k) * a0 + k * a1 + 3) / 7;
            else
            {
                for (uint32_t k = 1; k < 5; ++k)
                    ap[k + 1] = ((5 - k) * a0 + k * a1 + 2) / 5;
                ap[6] = 0, ap[7] = 255;
            }
            uint64_t abits = 0;
            for (uint32_t k = 0; k < 6; ++k)
                abits |= uint64_t{block[2 + k]} << (8 * k);
            for (uint32_t i = 0; i < 16; ++i)
                px[i] = (px[i] & 0x00FFFFFFu) | ap[(abits >> (3 * i)) & 7] << 24;
        }
    }

    bool DecodeBlp(const uint8_t* data, size_t size, uint32_t wantW, uint32_t wantH, Image& out, uint32_t* alphaBits)
    {
        if (!data || size < kHeader || Rd32(data) != kBlp2)
            return false;
        const uint8_t encoding = data[0x08], alpha = data[0x09], preferred = data[0x0A], hasMips = data[0x0B];
        const uint32_t w = Rd32(data + 0x0C), h = Rd32(data + 0x10);
        if (!w || !h || w > 8192 || h > 8192)
            return false;
        if (alphaBits)
            *alphaBits = alpha;
        // The smallest level still at least the size asked (each level present: offset and size inside the file).
        uint32_t level = 0;
        for (uint32_t l = 1; hasMips && l < 16; ++l)
        {
            const uint32_t lw = std::max(w >> l, 1u), lh = std::max(h >> l, 1u);
            const uint32_t o = Rd32(data + 0x14 + 4 * l), s = Rd32(data + 0x54 + 4 * l);
            if (lw < wantW || lh < wantH || !o || !s || size_t{o} + s > size)
                break;
            level = l;
        }
        const uint32_t lw = std::max(w >> level, 1u), lh = std::max(h >> level, 1u);
        const uint32_t off = Rd32(data + 0x14 + 4 * level), len = Rd32(data + 0x54 + 4 * level);
        if (!off || size_t{off} + len > size)
            return false;
        const uint8_t* src = data + off;
        out.Reset(lw, lh, 0);
        const size_t count = size_t{lw} * lh;

        if (encoding == 1)
        {
            if (size < kHeaderWithPalette)
                return false;
            const size_t alphaBytes = alpha == 1 ? (count + 7) / 8 : alpha == 4 ? (count + 1) / 2 : alpha == 8 ? count : 0;
            if (count + alphaBytes > len)
                return false;
            const uint8_t* pal = data + kPalette;
            const uint8_t* am = src + count;
            for (size_t i = 0; i < count; ++i)
            {
                const uint8_t* p = pal + 4 * src[i];
                uint32_t a = 255;
                if (alpha == 1)
                    a = (am[i >> 3] >> (i & 7)) & 1 ? 255 : 0;
                else if (alpha == 4)
                    a = ((am[i >> 1] >> ((i & 1) * 4)) & 0xF) * 17;
                else if (alpha == 8)
                    a = am[i];
                out.px[i] = Pack(a, p[2], p[1], p[0]);
            }
            return true;
        }
        if (encoding == 2)
        {
            const uint32_t format = preferred == 7 ? 7u : preferred == 1 ? 1u : 0u;
            const uint32_t blockBytes = format == 0 ? 8 : 16;
            const uint32_t bw = std::max((lw + 3) / 4, 1u), bh = std::max((lh + 3) / 4, 1u);
            if (size_t{bw} * bh * blockBytes > len)
                return false;
            uint32_t px[16];
            for (uint32_t by = 0; by < bh; ++by)
                for (uint32_t bx = 0; bx < bw; ++bx)
                {
                    DecodeDxtBlock(src + (size_t{by} * bw + bx) * blockBytes, format, alpha != 0, px);
                    for (uint32_t j = 0; j < 4; ++j)
                        for (uint32_t i = 0; i < 4; ++i)
                        {
                            const uint32_t x = bx * 4 + i, y = by * 4 + j;
                            if (x < lw && y < lh)
                                out.px[size_t{y} * lw + x] = px[j * 4 + i];
                        }
                }
            return true;
        }
        if (encoding == 3)
        {
            if (count * 4 > len)
                return false;
            std::memcpy(out.px.data(), src, count * 4);
            if (!alpha)
                for (uint32_t& c : out.px)
                    c |= 0xFF000000u;
            return true;
        }
        return false;
    }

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

    namespace
    {
        uint32_t To565(uint32_t r, uint32_t g, uint32_t b) { return ((r * 31 + 127) / 255) << 11 | ((g * 63 + 127) / 255) << 5 | ((b * 31 + 127) / 255); }
    }

    void EncodeDxt1Block(const uint32_t (&px)[16], uint8_t (&out)[8])
    {
        // Van Waveren's real-time DXT1 (bounding box inset by 1/16, the diagonal chosen by the colours' covariance),
        // four colours, every pixel to its nearest.
        int32_t mn[3] = {255, 255, 255}, mx[3] = {0, 0, 0};
        int32_t mean[3] = {0, 0, 0};
        for (uint32_t c : px)
        {
            const int32_t v[3] = {static_cast<int32_t>(R(c)), static_cast<int32_t>(G(c)), static_cast<int32_t>(B(c))};
            for (int k = 0; k < 3; ++k)
                mn[k] = std::min(mn[k], v[k]), mx[k] = std::max(mx[k], v[k]), mean[k] += v[k];
        }
        for (int k = 0; k < 3; ++k)
            mean[k] = (mean[k] + 8) / 16;
        // The diagonal: green and blue against red.
        int32_t cg = 0, cb = 0;
        for (uint32_t c : px)
        {
            const int32_t dr = static_cast<int32_t>(R(c)) - mean[0];
            cg += dr * (static_cast<int32_t>(G(c)) - mean[1]);
            cb += dr * (static_cast<int32_t>(B(c)) - mean[2]);
        }
        if (cg < 0)
            std::swap(mn[1], mx[1]);
        if (cb < 0)
            std::swap(mn[2], mx[2]);
        for (int k = 0; k < 3; ++k)
        {
            const int32_t inset = (mx[k] - mn[k]) / 16;
            if (mx[k] >= mn[k])
                mx[k] = std::max(mn[k], mx[k] - inset), mn[k] = std::min(mx[k], mn[k] + inset);
            else
                mx[k] = std::min(mn[k], mx[k] + inset), mn[k] = std::max(mx[k], mn[k] - inset);
        }
        uint32_t c0 = To565(mx[0], mx[1], mx[2]), c1 = To565(mn[0], mn[1], mn[2]);
        if (c0 < c1)
            std::swap(c0, c1);
        uint32_t bits = 0;
        if (c0 != c1)
        {
            uint32_t pal[4] = {Rgb565(c0), Rgb565(c1)};
            pal[2] = Pack(255, (2 * R(pal[0]) + R(pal[1]) + 1) / 3, (2 * G(pal[0]) + G(pal[1]) + 1) / 3, (2 * B(pal[0]) + B(pal[1]) + 1) / 3);
            pal[3] = Pack(255, (R(pal[0]) + 2 * R(pal[1]) + 1) / 3, (G(pal[0]) + 2 * G(pal[1]) + 1) / 3, (B(pal[0]) + 2 * B(pal[1]) + 1) / 3);
            for (uint32_t i = 0; i < 16; ++i)
            {
                uint32_t best = 0, bestD = ~0u;
                for (uint32_t k = 0; k < 4; ++k)
                {
                    const int32_t dr = static_cast<int32_t>(R(px[i])) - static_cast<int32_t>(R(pal[k]));
                    const int32_t dg = static_cast<int32_t>(G(px[i])) - static_cast<int32_t>(G(pal[k]));
                    const int32_t db = static_cast<int32_t>(B(px[i])) - static_cast<int32_t>(B(pal[k]));
                    const uint32_t dist = static_cast<uint32_t>(dr * dr + dg * dg + db * db);
                    if (dist < bestD)
                        bestD = dist, best = k;
                }
                bits |= best << (2 * i);
            }
        }
        out[0] = static_cast<uint8_t>(c0), out[1] = static_cast<uint8_t>(c0 >> 8);
        out[2] = static_cast<uint8_t>(c1), out[3] = static_cast<uint8_t>(c1 >> 8);
        std::memcpy(out + 4, &bits, 4);
    }

    void EncodeDxt5AlphaBlock(const uint32_t (&px)[16], uint8_t (&out)[8])
    {
        // The eight-alpha mode (a0 > a1), every pixel to its nearest; one alpha: all index 0.
        uint32_t mn = 255, mx = 0;
        for (uint32_t c : px)
            mn = std::min(mn, A(c)), mx = std::max(mx, A(c));
        out[0] = static_cast<uint8_t>(mx), out[1] = static_cast<uint8_t>(mn);
        uint64_t bits = 0;
        if (mx != mn)
        {
            uint32_t ap[8] = {mx, mn};
            for (uint32_t k = 1; k < 7; ++k)
                ap[k + 1] = ((7 - k) * mx + k * mn + 3) / 7;
            for (uint32_t i = 0; i < 16; ++i)
            {
                uint32_t best = 0, bestD = ~0u;
                for (uint32_t k = 0; k < 8; ++k)
                {
                    const uint32_t dist = A(px[i]) > ap[k] ? A(px[i]) - ap[k] : ap[k] - A(px[i]);
                    if (dist < bestD)
                        bestD = dist, best = k;
                }
                bits |= uint64_t{best} << (3 * i);
            }
        }
        for (uint32_t k = 0; k < 6; ++k)
            out[2 + k] = static_cast<uint8_t>(bits >> (8 * k));
    }

    uint32_t Mips::Stride(uint32_t level) const
    {
        const uint32_t lw = LevelW(level);
        // CCharacterComponent::UpdateBaseTexture (0x004EFDF0): DXT1, TextureGetBytesPerBlock * (width >> 2), at least
        // one block; else 4 * width.
        return format != Argb ? std::max(BlockBytes() * (lw >> 2), BlockBytes()) : 4u * lw;
    }

    size_t Mips::LevelBytes(uint32_t level) const
    {
        const uint32_t lh = LevelH(level);
        return format != Argb ? size_t{Stride(level)} * std::max(lh >> 2, 1u) : size_t{Stride(level)} * lh;
    }

    size_t SheetBytes(uint32_t w, uint32_t h, Mips::Format format)
    {
        Mips m;
        m.format = format, m.w = w, m.h = h;
        size_t total = 0;
        for (uint32_t level = 0; (w >> level) || (h >> level); ++level)
            total += m.LevelBytes(level);
        return total;
    }

    bool BlpSize(const uint8_t* data, size_t size, uint32_t& w, uint32_t& h)
    {
        if (!data || size < kHeader || Rd32(data) != kBlp2)
            return false;
        w = Rd32(data + 0x0C), h = Rd32(data + 0x10);
        return w && h && w <= 8192 && h <= 8192;
    }

    bool SlotRequest(const std::vector<SlotLayer>& layers, Mips::Format format, Request& out)
    {
        uint32_t w = 0, h = 0;
        for (const SlotLayer& layer : layers)
        {
            uint32_t lw = 0, lh = 0;
            if (layer.file && BlpSize(layer.file->data(), layer.file->size(), lw, lh))
                w = std::max(w, lw), h = std::max(h, lh);
        }
        const auto pow2 = [](uint32_t v) { return v && !(v & (v - 1)); };
        if (!pow2(w) || !pow2(h))
            return false;
        out = Request{};
        out.w = w, out.h = h, out.format = format;
        for (const SlotLayer& layer : layers)
            if (layer.file)
                out.layers.push_back({layer.file, BlendOf(layer.blendMode), {0, 0, w, h}});
        return true;
    }

    namespace
    {
        void Down(const Image& src, Image& dst)
        {
            const uint32_t w = std::max(src.w / 2, 1u), h = std::max(src.h / 2, 1u);
            dst.Reset(w, h, 0);
            const uint32_t sx = src.w > 1 ? 2 : 1, sy = src.h > 1 ? 2 : 1;
            for (uint32_t y = 0; y < h; ++y)
                for (uint32_t x = 0; x < w; ++x)
                {
                    const uint32_t x0 = x * sx, y0 = y * sy, x1 = x0 + sx - 1, y1 = y0 + sy - 1;
                    const uint32_t c[4] = {src.px[size_t{y0} * src.w + x0], src.px[size_t{y0} * src.w + x1],
                                           src.px[size_t{y1} * src.w + x0], src.px[size_t{y1} * src.w + x1]};
                    uint32_t out = 0;
                    for (uint32_t shift = 0; shift < 32; shift += 8)
                        out |= ((((c[0] >> shift) & 0xFF) + ((c[1] >> shift) & 0xFF) + ((c[2] >> shift) & 0xFF) + ((c[3] >> shift) & 0xFF) + 2) / 4) << shift;
                    dst.px[size_t{y} * w + x] = out;
                }
        }

        bool Touches(const std::vector<Rect>& dirty, const Rect& r)
        {
            for (const Rect& d : dirty)
                if (!Intersect(d, r).Empty())
                    return true;
            return false;
        }
    }

    std::shared_ptr<Mips> Compose(const Request& rq, Stats* stats)
    {
        const auto start = std::chrono::steady_clock::now();
        Stats local;
        Stats& st = stats ? *stats : local;
        st = Stats{};
        if (!rq.w || !rq.h)
            return nullptr;

        const Mips* prev = rq.previous.get();
        const bool partial = !rq.dirty.empty() && prev && prev->w == rq.w && prev->h == rq.h && prev->format == rq.format && prev->Levels();
        st.partial = partial;
        const Rect whole{0, 0, rq.w, rq.h};
        std::vector<Rect> dirty;
        if (partial)
            for (const Rect& d : rq.dirty)
                if (const Rect c = Intersect(d, whole); !c.Empty())
                    dirty.push_back(c);
        if (!partial)
            dirty = {whole};

        // The base level: the previous sheet's, or black (a cleared canvas, alpha 1).
        Image full;
        full.Reset(rq.w, rq.h, 0xFF000000u);
        if (partial)
        {
            if (prev->format == Mips::Argb)
                std::memcpy(full.px.data(), prev->Level(0), full.px.size() * 4);
            else
            {
                const uint32_t bw = std::max(rq.w / 4, 1u), bh = std::max(rq.h / 4, 1u);
                const uint32_t bb = prev->BlockBytes();
                uint32_t px[16];
                for (uint32_t by = 0; by < bh; ++by)
                    for (uint32_t bx = 0; bx < bw; ++bx)
                    {
                        DecodeDxtBlock(prev->Level(0) + (size_t{by} * bw + bx) * bb, prev->format == Mips::Dxt5 ? 7u : 0u, false, px);
                        for (uint32_t j = 0; j < 4 && by * 4 + j < rq.h; ++j)
                            for (uint32_t i = 0; i < 4 && bx * 4 + i < rq.w; ++i)
                                full.px[size_t{by * 4 + j} * rq.w + bx * 4 + i] = px[j * 4 + i];
                    }
            }
        }

        // The recipe's layers in paint order, each decoded once; then the armour's.
        Image img;
        for (const Layer& layer : rq.layers)
        {
            if (layer.rect.Empty() || !Touches(dirty, layer.rect))
                continue;
            if (!layer.file || !DecodeBlp(layer.file->data(), layer.file->size(), layer.rect.w, layer.rect.h, img))
            {
                ++st.failed;
                continue;
            }
            for (const Rect& d : dirty)
                Paste(full, d, img, layer.rect, layer.blend);
            ++st.layers;
        }
        for (const ItemLayer& item : rq.items)
        {
            if (item.rect.Empty() || !Touches(dirty, item.rect))
                continue;
            uint32_t alphaBits = 0;
            if (!DecodeBlp(item.file.data(), item.file.size(), item.rect.w, item.rect.h, img, &alphaBits))
            {
                ++st.failed;
                continue;
            }
            for (const Rect& d : dirty)
                PasteItem(full, d, img, alphaBits, item.rect);
            ++st.items;
        }

        // Every level, by a 2x2 box.
        auto out = std::make_shared<Mips>();
        out->format = rq.format, out->w = rq.w, out->h = rq.h;
        std::vector<Image> levels;
        levels.push_back(std::move(full));
        while (levels.back().w > 1 || levels.back().h > 1)
        {
            Image next;
            Down(levels.back(), next);
            levels.push_back(std::move(next));
        }
        size_t total = 0;
        for (uint32_t l = 0; l < levels.size(); ++l)
        {
            out->offset.push_back(total);
            total += out->LevelBytes(l);
        }
        out->bytes.resize(total);

        for (uint32_t l = 0; l < levels.size(); ++l)
        {
            const Image& lv = levels[l];
            uint8_t* dst = out->bytes.data() + out->offset[l];
            if (rq.format == Mips::Argb)
            {
                std::memcpy(dst, lv.px.data(), lv.px.size() * 4);
                continue;
            }
            // DXT1 / DXT5: a block whose base-level footprint is out of every dirty rectangle kept as the previous sheet
            // has it.
            const uint32_t bw = std::max(lv.w / 4, 1u), bh = std::max(lv.h / 4, 1u);
            const uint32_t bb = out->BlockBytes();
            const uint32_t fx = rq.w / lv.w, fy = rq.h / lv.h;
            const uint8_t* old = partial ? prev->Level(l) : nullptr;
            for (uint32_t by = 0; by < bh; ++by)
                for (uint32_t bx = 0; bx < bw; ++bx)
                {
                    uint8_t* block = dst + (size_t{by} * bw + bx) * bb;
                    if (old && !Touches(dirty, Rect{bx * 4 * fx, by * 4 * fy, 4 * fx, 4 * fy}))
                    {
                        std::memcpy(block, old + (size_t{by} * bw + bx) * bb, bb);
                        continue;
                    }
                    uint32_t px[16];
                    for (uint32_t j = 0; j < 4; ++j)
                        for (uint32_t i = 0; i < 4; ++i)
                            px[j * 4 + i] = lv.px[size_t{std::min(by * 4 + j, lv.h - 1)} * lv.w + std::min(bx * 4 + i, lv.w - 1)];
                    uint8_t enc[8];
                    if (bb == 16)
                    {
                        EncodeDxt5AlphaBlock(px, enc);
                        std::memcpy(block, enc, 8);
                        block += 8;
                    }
                    EncodeDxt1Block(px, enc);
                    std::memcpy(block, enc, 8);
                }
        }
        st.ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        return out;
    }
}
