// SPDX-License-Identifier: GPL-3.0-or-later
// The retail character skin sheet (2048x1024, CharComponentTextureLayouts) composed on the CPU: the client-free part of
// the native compositor (character/sheet/SkinSheet.hpp). BLP files decoded, the recipe's layers (ChrModelTextureLayer,
// ChrCustomizationMaterial) and the client's armour layers pasted into their sections, the mips built, the sheet
// encoded as the texture's format (A8R8G8B8, DXT1 or DXT5). Nothing here touches the client: a worker thread runs it.

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace wxl_modern_m2::character::sheet
{
    /// A rectangle of the sheet, in its pixels.
    struct Rect
    {
        uint32_t x = 0, y = 0, w = 0, h = 0;
        bool Empty() const { return !w || !h; }
    };
    Rect Intersect(const Rect& a, const Rect& b);

    /// An image in the texture's A8R8G8B8 layout (0xAARRGGBB, B first in memory).
    struct Image
    {
        uint32_t w = 0, h = 0;
        std::vector<uint32_t> px;
        void Reset(uint32_t width, uint32_t height, uint32_t fill)
        {
            w = width, h = height;
            px.assign(size_t{width} * height, fill);
        }
    };

    /// A BLP2 file's level whose size is at least `wantW` x `wantH` (the smallest such, else level 0) decoded:
    /// palette (alpha 0, 1, 4, 8), DXT1 / DXT3 / DXT5 (preferred format 0 / 1 / 7) and A8R8G8B8 (encoding 3). False for
    /// another file (BLP1, JPEG) or one its header says more than it holds.
    bool DecodeBlp(const uint8_t* data, size_t size, uint32_t wantW, uint32_t wantH, Image& out, uint32_t* alphaBits = nullptr);

    /// How a recipe layer paints over what is below (ChrModelTextureLayer.BlendMode). The meanings follow the documented
    /// character material shader: 0 / 1 copied (alpha too), 9 / 15 blended by the layer's
    /// alpha (9 the alpha added as glBlendFuncSeparate(.., ONE, ONE_MINUS_SRC_ALPHA)), 4 multiplied, 6 overlay, 7
    /// screen, each of the last three blended by the layer's alpha; any other blended by its alpha. Not confirmed
    /// for the retail client, except overlay: the retail compositor (compute\texturecompositing.bls, 12.1.7) is read,
    /// its case 6 an overlay the base decides (Overlay), its case 8 the hard light the documented shader draws for 6
    /// (HardLight). That the table's 6 is the compositor's case 6 is not confirmed (the client's mapping is not read):
    /// the choices' swatch colours agree with it, not with case 8.
    enum class Blend : uint32_t
    {
        Copy, Alpha, AlphaAdd, Multiply, Overlay, Screen, HardLight,
    };
    Blend BlendOf(uint32_t blendMode);
    /// Mode 6 as the retail compositor's overlay (true, the default: RetailSkinOverlay) or as the hard light.
    /// Read by BlendOf; set before the first composition.
    void ConfigureOverlay(bool retail);
    bool RetailOverlay();

    /// One recipe layer: its file's bytes, its blend, its rectangle on the sheet (the whole of it stretched there).
    struct Layer
    {
        std::shared_ptr<const std::vector<uint8_t>> file;
        Blend blend = Blend::Copy;
        Rect rect;
    };

    /// One armour layer of the client's component (CCharacterComponent m_section[].m_layerTex: a texture cache entry,
    /// its BLP bytes copied): pasted into its section's rectangle as the client's PasteToSection pastes it (opaque, or
    /// by its alpha with the sheet's alpha kept at 255: CCharacterComponent::PasteTransparent8Bit 0x004E8840).
    struct ItemLayer
    {
        std::vector<uint8_t> file;
        Rect rect;
    };

    /// A composed sheet as the texture takes it: every level down to 1x1, A8R8G8B8 rows or DXT1 / DXT5 blocks.
    struct Mips
    {
        enum Format : uint32_t { Argb, Dxt1, Dxt5 } format = Argb;
        uint32_t BlockBytes() const { return format == Dxt5 ? 16u : 8u; }
        uint32_t w = 0, h = 0;
        std::vector<uint8_t> bytes;
        std::vector<size_t> offset; ///< each level's start in `bytes`
        std::vector<uint8_t> hostRecipe; ///< compact binary recipe ('SKN1') when composed on the 64-bit host
        uint32_t Levels() const { return static_cast<uint32_t>(offset.size()); }
        uint32_t LevelW(uint32_t level) const { return (w >> level) ? (w >> level) : 1; }
        uint32_t LevelH(uint32_t level) const { return (h >> level) ? (h >> level) : 1; }
        /// The bytes of one row (of pixels, or of 4-pixel blocks) of a level, as the device's Latch wants them.
        uint32_t Stride(uint32_t level) const;
        const uint8_t* Level(uint32_t level) const { return level < offset.size() ? bytes.data() + offset[level] : nullptr; }
        size_t LevelBytes(uint32_t level) const;
    };

    /// Everything one composition needs, owned (the worker's copy): the sheet's size and format, the recipe's layers
    /// in paint order, the armour layers, the rectangles to compose (none: the whole sheet) and the sheet they go on
    /// (the one the texture holds; null or of another size or format: composed whole).
    struct Request
    {
        uint32_t w = 0, h = 0;
        Mips::Format format = Mips::Argb;
        std::vector<Layer> layers;
        std::vector<ItemLayer> items;
        std::vector<Rect> dirty;
        std::shared_ptr<const Mips> previous;
    };

    /// What a composition did.
    struct Stats
    {
        double ms = 0.0;       ///< its whole time
        uint32_t layers = 0;   ///< recipe layers pasted (decoded)
        uint32_t items = 0;    ///< armour layers pasted
        uint32_t failed = 0;   ///< files not decoded (left out)
        bool partial = false;  ///< composed over the previous sheet, within the dirty rectangles
    };

    /// Composes a request: the sheet's base level built (black under the first layer, as a plain canvas), every
    /// layer pasted over the dirty rectangles, the levels below built by a 2x2 box, and the whole encoded. A level-0
    /// block or pixel out of every dirty rectangle (and every lower-level block whose footprint is) is the previous
    /// sheet's, unchanged.
    std::shared_ptr<Mips> Compose(const Request& request, Stats* stats = nullptr);

    /// Bytes a sheet of that size and format holds with its levels.
    size_t SheetBytes(uint32_t w, uint32_t h, Mips::Format format);

    /// A BLP2 file's base size, read from its header. False for another file.
    bool BlpSize(const uint8_t* data, size_t size, uint32_t& w, uint32_t& h);

    /// One layer of a texture slot other than the skin sheet (the eyes 19, the jewelry 20): its file and its
    /// ChrModelTextureLayer.BlendMode.
    struct SlotLayer
    {
        std::shared_ptr<const std::vector<uint8_t>> file;
        uint32_t blendMode = 0;
    };

    /// The request that composes a slot's layers in paint order, each over the whole texture (the mask -1 of every such
    /// layer in the deployed tables), at the size of its largest file. Retail sizes the slot by ChrModelMaterial (Width,
    /// Height of its TextureType), which no service gives: the eyes' files and their ChrModelMaterial are both 256x128
    /// (measured for the human man, layout 103); not confirmed beyond. False when no file has a size, or it is no power of two.
    bool SlotRequest(const std::vector<SlotLayer>& layers, Mips::Format format, Request& out);

    // The pieces, for the tests.
    void Paste(Image& dst, const Rect& clip, const Image& src, const Rect& to, Blend blend);
    void PasteItem(Image& dst, const Rect& clip, const Image& src, uint32_t alphaBits, const Rect& to);
    void EncodeDxt1Block(const uint32_t (&px)[16], uint8_t (&out)[8]);
    void EncodeDxt5AlphaBlock(const uint32_t (&px)[16], uint8_t (&out)[8]);
    void DecodeDxtBlock(const uint8_t* block, uint32_t format, bool alpha1, uint32_t (&px)[16]);
}
