// SPDX-License-Identifier: GPL-3.0-or-later
// The draw path: a submesh's wide triangle start and its vertex window restored on the way to the device.

#include "DeviceDraw.hpp"
#include "Wide.hpp"

#include "bind/Newer.hpp"
#include "bind/SkinSplit.hpp"
#include "format/Newer.hpp"
#include "render/EdgeFade.hpp"
#include "render/Programs.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/CGxBatch.hpp"
#include "wxl/offsets/CGxBuf.hpp"
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CGxDeviceD3d.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/M2Batch.hpp"
#include "wxl/offsets/M2Element.hpp"
#include "wxl/offsets/free/G.hpp"

using namespace wxl;

namespace wxl_modern_m2::wide
{
    namespace
    {
        namespace off = offsets;

        // The draw context CM2SceneRender::DrawBatch hands the device draw (not in the atlas yet).
        struct DrawBatchContext
        {
            uint8_t _pad00[0x50];
            void*   element; // the M2Element being drawn
            uint8_t _pad54[0x0C];
            void*   model;   // the CM2Model instance
            uint8_t _pad64[0x2C];
            void*   section;
        };
        static_assert(offsetof(DrawBatchContext, element) == 0x50 && offsetof(DrawBatchContext, model) == 0x60);

        using DrawBatchFn = void(__fastcall*)(void* ctx, void* edx);
        Hook<DrawBatchFn>                 g_origDrawBatch;
        Hook<off::CGxDeviceD3d::DrawFn>   g_origDeviceDraw;

        void FollowDevice();

        // The submesh and skin of the batch between a draw-batch entry and its device draw; null outside
        // one, which is every draw that is not an M2's.
        const M2SkinSection* g_drawSection = nullptr;
        const M2SkinProfile* g_drawSkin    = nullptr;

        // The edge fade of a newer model's batch, handed to our vertex program through its constant before the batch
        // draws: the record of the model's EDGF chunk the batch takes (the n-th among the skin's batches that have
        // flag 0x8 of their second flags), the older curve for the others while LegacyEdgeFade is on, else none. The
        // n is counted up to the skin batch the drawn one stands for (SkinBatchOf): a character's or creature's batches
        // are its optimized geometry's copies once its geosets are set, in an array of their own.
        void SetEdgeFade(void* element, const void* shared, const M2SkinProfile* skin, const void* model)
        {
            // M2Element::m_batch (0x28), not in the atlas's offsets yet.
            const auto* batch = element ? *At<const off::layout::M2Batch*>(element, 0x28) : nullptr;
            if (!batch || !format::FadeEffect(batch->m_shader) || bind::g_switches.hideFadeEffects) return;
            const bind::ModelSide* side = shared ? bind::FindModel(shared) : nullptr;
            if (!side) return;
            render::edgefade::EdgeFadeParams params;
            if (skin && (batch->m_geosetIndex & 0x8))
            {
                // A batch of neither the skin nor the model's optimized geometry keeps no edge fade.
                const bind::SkinSplit* split = side->split;
                const SkinBatches arrays{model ? *reinterpret_cast<const OptGeoView* const*>(static_cast<const uint8_t*>(model) + kOptGeo) : nullptr,
                                         split ? split->batches : nullptr, split ? split->batchCount : 0, split ? split->origins : nullptr};
                if (const off::layout::M2Batch* own = SkinBatchOf(batch, *skin, arrays))
                {
                    uint32_t ordinal = 0;
                    for (const auto* b = skin->batches; b < own; ++b) ordinal += (b->m_geosetIndex & 0x8) != 0;
                    params = render::edgefade::EdgeFadeOf(bind::ChunkOf(*side, "EDGF"), ordinal);
                }
            }
            else if (bind::g_switches.legacyEdgeFade)
            {
                // No record of its own: the older curve (render/EdgeFade.hpp), logged at the first draw of each effect.
                params                   = render::edgefade::kLegacyEdgeFade;
                static uint64_t s_logged = 0;
                const uint32_t  effect   = batch->m_shader & 0x7FFF;
                if (effect < 64 && !(s_logged & (1ull << effect)))
                {
                    s_logged |= 1ull << effect;
                    wxl::Log::Info("models: first draw of effect {} without an EDGF record, faded edge-on by the older curve "
                                   "saturate(2.7 d^2 - 0.4) (as the record 0.72 / 0.385 / 1.22)",
                                   effect);
                }
            }
            void* const device = *reinterpret_cast<void**>(off::g_theGxDevicePtr);
            if (!device) return;
            const float values[4] = {params.start, params.span, params.exponent, params.enabled};
            using SetFn           = void(__fastcall*)(void*, void*, int32_t, uint32_t, const float*, uint32_t);
            const auto set        = reinterpret_cast<SetFn>((*reinterpret_cast<void***>(device))[off::CGxDeviceD3d::vftable_slot::ShaderConstantsSet]);
            set(device, nullptr, 0, programs::kEdgeFadeRegister, values, 1);
        }

        // Notes the batch's submesh for the device draw. Read off the batch's element, not the context's copy:
        // the context is reused across a pass and refreshed by the original, so at entry it holds the last
        // batch. Saved and restored around the call, in case a batch draw ever nests.
        void __fastcall hkDrawBatch(void* ctx, void* edx)
        {
            const M2SkinSection* prevSection = g_drawSection;
            const M2SkinProfile* prevSkin    = g_drawSkin;
            FollowDevice();

            auto* context = static_cast<DrawBatchContext*>(ctx);
            void* element = context ? context->element : nullptr;
            g_drawSection = element ? *At<M2SkinSection*>(element, off::M2Element::fields::m_skinSection) : nullptr;
            // The context names the instance; the skin hangs off its shared model.
            void* shared = context && context->model ? *At<void*>(context->model, off::CM2Model::fields::m_shared) : nullptr;
            g_drawSkin = shared ? *At<M2SkinProfile*>(shared, off::CM2Shared::fields::m_skinData) : nullptr;

            SetEdgeFade(element, shared, g_drawSkin, context ? context->model : nullptr);

            g_origDrawBatch(ctx, edx);

            g_drawSection = prevSection;
            g_drawSkin    = prevSkin;
        }

        // The M2 draw reads a submesh's start through a 16-bit field; the descriptor's own field is 32 bits
        // and the device passes it through, so this is the first place the wide start fits. A descriptor
        // whose low half is not this section's came by another route and is left alone.
        void WidenTriangleStart(uint32_t* batch)
        {
            const M2SkinSection& s = *g_drawSection;
            uint32_t& startIndex = *At<uint32_t>(batch, off::CGxBatch::fields::m_start);
            if ((startIndex & kShortMax) != s.indexStart) return;
            const uint32_t start = TriangleStart(s, *g_drawSkin);
            if (start != s.indexStart) startIndex = start;
        }

        // The device derives the base vertex by dividing the bound stream's offset by its stride, so the
        // submesh's window is set through that offset. Returns the offset field to restore, or null.
        uint32_t* SetVertexWindow(void* device, uint32_t& savedOffset)
        {
            uint32_t submesh = 0, wideStart = 0;
            if (!SubmeshIndexOf(*g_drawSection, *g_drawSkin, submesh) || !WideVertexStart(*g_drawSkin, submesh, wideStart))
                return nullptr;

            void* stream = *At<void*>(device, off::CGxDevice::fields::m_primVertexFormatBuf);
            const uint32_t mode = *At<uint32_t>(device, off::CGxDevice::fields::m_caps_m_streamOffset);
            const uint32_t stride = stream ? *At<uint32_t>(stream, off::CGxBuf::fields::m_itemSize) : 0;
            if (stream && stride && !mode)
            {
                uint32_t* streamOffset = At<uint32_t>(stream, off::CGxBuf::fields::m_index);
                savedOffset   = *streamOffset;
                *streamOffset = wideStart * stride;
                return streamOffset;
            }
            // Said once: on this branch the device passes a base of zero, so every submesh draws from the front.
            static bool warned = false;
            if (!warned)
            {
                warned = true;
                Log::Warn("m2native-indices: this device derives no base vertex (mode {}, "
                          "stream {}, stride {}), so a model relying on a per-submesh "
                          "window cannot be drawn correctly here",
                          mode, stream, stride);
            }
            return nullptr;
        }

        bool g_inDeviceDraw = false; // one widening per draw, whichever route reached the device

        // The stream offset is shared by everything drawn after: it is restored once the call returns.
        void DrawWidened(DeviceDrawFn original, void* device, void* edx, void* batchArg, int32_t indexed)
        {
            auto* batch = static_cast<uint32_t*>(batchArg);
            const bool m2Draw = !g_inDeviceDraw && indexed && g_drawSection && g_drawSkin;
            if (m2Draw && batch && g_drawSection->level) WidenTriangleStart(batch);

            uint32_t  savedOffset  = 0;
            uint32_t* streamOffset = (m2Draw && NeedsWideVertices(g_drawSkin)) ? SetVertexWindow(device, savedOffset)
                                                                               : nullptr;
            const bool outer = !g_inDeviceDraw;
            g_inDeviceDraw   = true;
            original(device, edx, batch, indexed);
            if (outer) g_inDeviceDraw = false;

            if (streamOffset) *streamOffset = savedOffset;
        }

        void __fastcall hkDeviceDraw(void* device, void* edx, void* batch, int32_t indexed)
        {
            DrawWidened(g_origDeviceDraw.Original(), device, edx, batch, indexed);
        }

        // A device whose vtable does not lead to the D3D9 device's Draw (D3D9Ex's, another renderer's).
        void __fastcall hkRoutedDraw(void* device, void* edx, void* batch, int32_t indexed)
        {
            if (const DeviceDrawFn original = RoutedOriginal(device)) DrawWidened(original, device, edx, batch, indexed);
        }

        // Before each model batch: the live device's Draw routed through the hook when it is not the D3D9 one.
        void FollowDevice()
        {
            void* const device = *reinterpret_cast<void**>(off::g_theGxDevicePtr);
            const Routed routed = RouteDeviceDraw(device, off::CGxDeviceD3d::vftable_slot::Draw, off::CGxDeviceD3d::Draw, &hkRoutedDraw);
            if (routed == Routed::Now)
                Log::Info("m2native-indices: the device's Draw is not the D3D9 device's (its vtable at {}): wide submeshes "
                          "drawn through that vtable",
                          static_cast<void*>(*static_cast<void**>(device)));
            static bool warned = false;
            if (routed == Routed::Failed && !warned)
            {
                warned = true;
                Log::Warn("m2native-indices: the device's Draw could not be routed (its vtable at {}): submeshes past a "
                          "16-bit start draw from the front on this device",
                          static_cast<void*>(*static_cast<void**>(device)));
            }
        }
    }

    ScopedDrawSection::ScopedDrawSection(const void* section, const void* skin)
        : prevSection(g_drawSection), prevSkin(g_drawSkin)
    {
        g_drawSection = static_cast<const M2SkinSection*>(section);
        g_drawSkin    = static_cast<const M2SkinProfile*>(skin);
    }

    ScopedDrawSection::~ScopedDrawSection()
    {
        g_drawSection = static_cast<const M2SkinSection*>(prevSection);
        g_drawSkin    = static_cast<const M2SkinProfile*>(prevSkin);
    }

    void DetachRoutedDraws() { UnrouteDeviceDraws(off::CGxDeviceD3d::vftable_slot::Draw, &hkRoutedDraw); }

    bool AttachDrawHooks()
    {
        return g_origDrawBatch.Attach("CM2SceneRender::DrawBatch", &hkDrawBatch) &&
               g_origDeviceDraw.Attach("CGxDeviceD3d::Draw", &hkDeviceDraw);
    }
}
