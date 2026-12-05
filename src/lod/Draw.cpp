// SPDX-License-Identifier: GPL-3.0-or-later
// A batch listed at a level of detail or in a cross-fade (lod/Models.hpp) drawn by the client's own CM2SceneRender::
// DrawBatch, or with the other models at its level by DrawBatchDoodad: the level's skin, sections, buffers and instancing
// in the shared model's fields for that call (lod/Levels.hpp), the fade's row in the pixel constants, and the client's
// index, vertex and bone binding made again whenever the level drawn changes. The draws counted for the summary.

#include "lod/Draw.hpp"

#include "lod/FadeAlpha.hpp"
#include "lod/Levels.hpp"
#include "lod/Models.hpp"
#include "render/DrawTag.hpp"
#include "render/InstanceLights.hpp"
#include "render/LateFog.hpp"
#include "render/Programs.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/offsets/free/G.hpp"

#include <cstdint>
#include <unordered_set>

namespace wxl_modern_m2::lod
{
    using namespace wxl_modern_m2::client;

    namespace
    {
        namespace off = ::wxl::offsets;

        using DrawBatchFn = void(__fastcall*)(CM2SceneRender* self, void* edx);
        using DrawBatchDoodadFn = void(__fastcall*)(CM2SceneRender* self, void* edx, M2Element* elements, uint32_t* indices);
        wxl::Hook<DrawBatchFn> g_drawBatch;
        wxl::Hook<DrawBatchDoodadFn> g_drawBatchDoodad;

        // The level the last batch drew: the client binds a shared model's buffers again only when the element type or the
        // shared model changes, and sends a model's bones again only when the type, the model or the section's bone lookup
        // start changes (CM2SceneRender::DrawBatch, SetBatchVertices: Wow.exe 0x008203B0, 0x0081F700). A change of level
        // alone is told to it as a change of type (m_prevType, which nothing else of the draw reads, made no type's).
        uint32_t g_boundLevel = 0;

        // Diagnostic only: a batch whose level was freed since listing returns below before the client's
        // DrawBatch, leaving its cur fields zero for the client's Draw loop to copy into prev. Tell that skip and the
        // following batch once per (shared model, level), so a reproduction shows the state the next batch starts from.
        // Nothing here changes a draw: these functions only read the renderer and write log lines.
        constexpr uint32_t kDiagMaxLines = 200;
        std::unordered_set<uint64_t> g_diagSeen;
        uint32_t g_diagLines = 0;
        bool g_diagSkipLogged = false;

        uint64_t DiagKey(const CM2Shared* shared, uint32_t level)
        {
            return (static_cast<uint64_t>(reinterpret_cast<uintptr_t>(shared)) << 24) ^ (level + 1u);
        }

        void DiagState(const CM2SceneRender* self, uint32_t level, const char* what)
        {
            if (g_diagLines >= kDiagMaxLines)
                return;
            ++g_diagLines;
            const CM2Shared* shared = self->m_curShared;
            wxl::Log::Info("lod skip trace: {}: level {} bound {} self 0x{:X} type {}/{} model 0x{:X}/0x{:X} "
                           "skin 0x{:X}/0x{:X} material 0x{:X}/0x{:X} {}",
                           what, level, g_boundLevel, reinterpret_cast<uintptr_t>(self),
                           self->m_curType, self->m_prevType,
                           reinterpret_cast<uintptr_t>(self->m_curModel), reinterpret_cast<uintptr_t>(self->m_prevModel),
                           reinterpret_cast<uintptr_t>(self->m_curSkinSection), reinterpret_cast<uintptr_t>(self->m_prevSkinSection),
                           reinterpret_cast<uintptr_t>(self->m_curMaterial), reinterpret_cast<uintptr_t>(self->m_prevMaterial),
                           shared && shared->m_fileName ? shared->m_fileName : "?");
        }

        void DiagSkip(const CM2SceneRender* self, uint32_t level)
        {
            g_diagSkipLogged = g_diagLines < kDiagMaxLines && g_diagSeen.insert(DiagKey(self->m_curShared, level)).second;
            if (g_diagSkipLogged)
                DiagState(self, level, "skip");
        }

        void DiagNext(const CM2SceneRender* self, uint32_t level)
        {
            if (!g_diagSkipLogged)
                return;
            g_diagSkipLogged = false;
            DiagState(self, level, "next");
        }

        void PixelRow(const float (&row)[4])
        {
            void* device = *reinterpret_cast<void**>(off::g_theGxDevicePtr);
            if (!device)
                return;
            reinterpret_cast<void(__fastcall*)(void*, void*, EGxShTarget, uint32_t, const float*, uint32_t)>(
                (*reinterpret_cast<void* const* const*>(device))[70])(device, nullptr, GxSh_Pixel, programs::kFadeRegister, row, 1);
        }

        /// The level of a mesh batch (its element's index, render/DrawTag.hpp), the binding told when it changes.
        uint32_t Enter(CM2SceneRender* self, const M2Element* element)
        {
            const uint32_t level = element ? wxl::m2::drawtag::LevelOfIndex(static_cast<uint32_t>(element->m_index)) : 0;
            DiagNext(self, level);   // before the guard: the state the client's Draw loop handed this batch
            if (level != g_boundLevel)
                self->m_prevType = -1;
            g_boundLevel = level;
            return level;
        }

        void __fastcall DrawBatch(CM2SceneRender* self, void* edx)
        {
            const M2Element* element = self->m_curElement;
            const uint32_t level = Enter(self, element);
            const render::drawtag::Tagged tag = render::drawtag::Untag(element ? element->m_doodadKey : 0);
            CM2Shared* shared = self->m_curShared;
            if (tag.role != render::drawtag::Role::kNone) {
                // A model fading by its alpha too keeps that share of its pixels on the same threshold (lod/FadeAlpha.hpp).
                const fade::Row row = tag.alpha < 1.0f ? fade::RowOfAlpha(tag.role, tag.mix, tag.mirrored, tag.alpha)
                                                       : fade::RowOf(tag.role, tag.mix, tag.mirrored);
                const float values[4] = {row.x, row.y, row.z, row.w};
                PixelRow(values);
            }
            NoteDrawn(self->m_scene, 1, level);
            const render::latefog::Kind kind = tag.role != render::drawtag::Role::kNone ? render::latefog::Kind::kFade : level ? render::latefog::Kind::kLevel : render::latefog::Kind::kBase;
            if (!level) {
                g_drawBatch(self, edx);
                render::latefog::NoteDraw(self, kind, 1, 0);
                return;
            }
            Level* drawn = shared ? ReadyLevel(shared, level) : nullptr;
            if (!drawn) {
                DiagSkip(self, level);
                return;   // listed this frame, freed since: nothing of it is drawn rather than the profile's arrays misread
            }
            {
                const Bound bound(shared, *drawn);
                g_drawBatch(self, edx);
            }
            render::latefog::NoteDraw(self, kind, 1, 0);
        }

        /// The models of a run lit by another model's sun or shadow state than the run's first (render/InstanceLights.hpp,
        /// SameZone): the run's single SetupLighting is its first model's.
        uint32_t ForeignZone(const M2Element* first, const M2Element* elements, const uint32_t* indices, uint32_t total)
        {
            if (!first || !first->m_model || !elements || !indices)
                return 0;
            const CM2Lighting* lighting = first->m_model->m_currentLighting;
            uint32_t n = 0;
            for (uint32_t k = 1; k < total; ++k) {
                const M2Element& e = elements[indices[k]];
                n += e.m_model && !render::instancelights::SameZone(e.m_model->m_currentLighting, lighting);
            }
            return n;
        }

        /// The device draws of a run of `total` models by instances of `instances` (the client's loop, DrawBatchDoodad).
        uint32_t Runs(uint32_t total, uint32_t instances) { return instances ? (total + instances - 1) / instances : total; }

        void __fastcall DrawBatchDoodad(CM2SceneRender* self, void* edx, M2Element* elements, uint32_t* indices)
        {
            const M2Element* element = self->m_curElement;
            const uint32_t level = Enter(self, element);
            const uint32_t total = element ? element->m_count : 0;
            CM2Shared* shared = self->m_curShared;
            const uint32_t foreign = ForeignZone(element, elements, indices, total);
            if (!level) {
                g_drawBatchDoodad(self, edx, elements, indices);
                if (shared)
                    NoteDrawn(self->m_scene, Runs(total, shared->m_instances), 0);
                render::latefog::NoteDraw(self, render::latefog::Kind::kBase, total, foreign);
                return;
            }
            Level* drawn = shared ? ReadyLevel(shared, level) : nullptr;
            if (!drawn) {
                DiagSkip(self, level);
                return;
            }
            {
                const Bound bound(shared, *drawn);
                g_drawBatchDoodad(self, edx, elements, indices);
                NoteDrawn(self->m_scene, Runs(total, shared->m_instances), level);
            }
            render::latefog::NoteDraw(self, render::latefog::Kind::kLevel, total, foreign);
        }
    }

    bool InstallDraw()
    {
        // Ahead of the wide-index draw hook (render/wide/DrawWiden.cpp): it reads the skin of the batch it is handed from the
        // shared model, which then holds the level's.
        return g_drawBatch.Attach("CM2SceneRender::DrawBatch", &DrawBatch, -10) &&
               g_drawBatchDoodad.Attach("CM2SceneRender::DrawBatchDoodad", &DrawBatchDoodad, -10);
    }
}
