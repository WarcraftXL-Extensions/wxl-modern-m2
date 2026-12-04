// SPDX-License-Identifier: GPL-3.0-or-later
// The unit-alpha observer behind InvisibilityFadeBlend.

#include "lod/FadeSource.hpp"

#include "bind/Newer.hpp"
#include "client/Types.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/offsets/CGObject_C.hpp"
#include "wxl/offsets/CGUnit_C.hpp"

#include <algorithm>
#include <string>
#include <unordered_set>
#include <vector>

namespace wxl_modern_m2::lod::fadesource
{
    namespace
    {
        namespace off = ::wxl::offsets;
        using client::CM2Model;

        using ApplyAlphaFn = void(__fastcall*)(void*, void*, uint32_t);
        using ObjectModelFn = CM2Model*(__fastcall*)(void*, void*);

        wxl::Hook<ApplyAlphaFn> g_applyAlpha;

        // A handful of units a frame at most: no allocation while the set is empty, and nothing remembered at alpha 1.
        std::unordered_set<const CM2Model*> g_faded;
        std::unordered_set<const CM2Model*> g_logged;
        uint64_t g_frames = 0, g_blended = 0, g_units = 0, g_children = 0, g_forced = 0;
        std::vector<std::string> g_traceParts;
        uint32_t g_traceLines = 0;

        // CGObject_C::m_worldModel, Object_C.h:103 in the client's source. CGUnit_C::ApplyAlpha writes there instead of
        // GetObjectModel() when a spell visual kit's flag 0x400 set m_forceWorldModelAlpha (Unit_C.cpp:21088).
        constexpr uintptr_t kWorldModelAt = off::CGObject_C::fields::m_worldModel;

        void Mark(const CM2Model* model, const char* reason)
        {
            if (!model)
                return;
            if (g_faded.insert(model).second)
                ++g_units;
            if (g_logged.insert(model).second)
                wxl::Log::Info("fade source: {} alpha {:.3f} {} (InvisibilityFadeBlend)",
                               model->m_shared && model->m_shared->m_fileName ? model->m_shared->m_fileName : "<model>",
                               model->m_fadeAlpha, reason);
        }

        void __fastcall ApplyAlpha(void* self, void* edx, uint32_t time)
        {
            g_applyAlpha(self, edx, time);
            if (!self)
                return;
            // GetObjectModel returns m_worldModel unless the unit is mounted, when it returns the mount
            // (CGUnit_C::GetObjectModel 0x006E6F80, Unit_C.cpp:5671-5677). Mark either model the client actually wrote,
            // so a forced world-model alpha is no longer left to the screen door (a first hypothesis: real, but it
            // explains the body when mounted, not the helmet and shoulders).
            if (*reinterpret_cast<const uint8_t*>(static_cast<const uint8_t*>(self) + off::CGUnit_C::fields::m_forceWorldModelAlpha))
            {
                ++g_forced;
                CM2Model* world = *reinterpret_cast<CM2Model**>(static_cast<uint8_t*>(self) + kWorldModelAt);
                if (world && world->m_fadeAlpha < 0.99998999f)
                    Mark(world, "from a spell kit's forced world model, drawn blended");
            }
            const ObjectModelFn modelOf = reinterpret_cast<ObjectModelFn>(off::CGUnit_C::GetObjectModel);
            CM2Model* model = modelOf(self, nullptr);
            if (model && model->m_fadeAlpha < 0.99998999f)
                Mark(model, "from a unit, drawn blended");
        }
    }

    bool Install()
    {
        const bool attached = g_applyAlpha.Attach("CGUnit_C::ApplyAlpha", off::CGUnit_C::ApplyAlpha, &ApplyAlpha);
        if (!attached)
            wxl::Log::Warn("fade source: CGUnit_C::ApplyAlpha is not observed: a unit's alpha keeps the screen door");
        return attached;
    }

    void NewFrame()
    {
        g_faded.clear();
        ++g_frames;
    }

    bool UnitFaded(const void* model)
    {
        const CM2Model* m = static_cast<const CM2Model*>(model);
        if (!m)
            return false;
        // Walk up the attachment chain: an attached item/piece or any creature/character/item/spell model is never a map
        // doodad fading by distance (CWorldScene::AddDoodadDefModelToModelScene 0x00791CB0).
        for (unsigned depth = 0; m && depth <= 16; ++depth, m = m->m_attachParent) {
            if (g_faded.find(m) != g_faded.end())
                return true;
            if (m->m_baseAlpha < 0.99998999f)
                return true;
            if (m->m_shared && NonDoodadPath(m->m_shared->m_fileName))
                return true;
        }
        return false;
    }

    void Propagate(const void* root)
    {
        const CM2Model* parent = static_cast<const CM2Model*>(root);
        if (!parent || !UnitFaded(parent))
            return;
        // An attachment's own m_fadeAlpha stays 1: its alpha is passed by its parent (M2Model.cpp:4925-4927). Mark the
        // whole tree, not just the pieces whose own fade happens to be under 1.
        const auto walk = [](auto&& self, const CM2Model* node, unsigned depth) -> void {
            if (!node || depth > 16)
                return;
            for (const CM2Model* child = node->m_attachList; child; child = child->m_attachNext) {
                if (g_faded.insert(child).second) {
                    ++g_units;
                    ++g_children;
                }
                if (g_logged.insert(child).second)
                    wxl::Log::Info("fade source: {} alpha through its parent, drawn blended (InvisibilityFadeBlend)",
                                   child->m_shared && child->m_shared->m_fileName ? child->m_shared->m_fileName : "<model>");
                self(self, child, depth + 1);
            }
        };
        walk(walk, parent, 0);
    }

    void NoteBlended() { ++g_blended; }

    void ConfigureTrace(const char* parts)
    {
        g_traceParts.clear();
        std::string all = parts ? parts : "";
        std::transform(all.begin(), all.end(), all.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        for (size_t at = 0; at < all.size();) {
            const size_t comma = all.find(',', at);
            const std::string part = all.substr(at, comma == std::string::npos ? std::string::npos : comma - at);
            if (!part.empty())
                g_traceParts.push_back(part);
            if (comma == std::string::npos)
                break;
            at = comma + 1;
        }
    }

    void NoteDecision(const void* model, float alpha, uint32_t role, float mix, bool screenDoor)
    {
        if (g_traceParts.empty() || g_traceLines >= 200 || !model || (alpha >= 0.99998999f && role == 0 && !screenDoor))
            return;
        const CM2Model* m = static_cast<const CM2Model*>(model);
        const char* name = m->m_shared ? m->m_shared->m_fileName : "";
        std::string lower = name;
        std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        const bool traced = std::any_of(g_traceParts.begin(), g_traceParts.end(),
                                        [&](const std::string& part) { return lower.find(part) != std::string::npos; });
        if (!traced)
            return;
        ++g_traceLines;
        wxl::Log::Info("fade source decision: {} alpha {:.3f} marked {} role {} mix {:.3f} screen-door {} (InvisibilityFadeBlend {})",
                       name, alpha, UnitFaded(model) ? 1 : 0, role, mix, screenDoor ? 1 : 0,
                       bind::g_switches.unitAlphaBlend ? "on" : "off");
    }

    void Summary()
    {
        const char* const state = bind::g_switches.unitAlphaBlend ? "blended" : "screen-door";
        wxl::Log::Info("fade source: a unit's alpha drawn {} (InvisibilityFadeBlend): {:.1f} batches blended a frame"
                       " ({} in all), {} models marked a frame ({} of them attached), {} frames, {} forced world models",
                       state, g_frames ? static_cast<double>(g_blended) / static_cast<double>(g_frames) : 0.0, g_blended,
                       g_units, g_children, g_frames, g_forced);
        g_blended = g_units = g_children = g_frames = g_forced = 0;
        g_traceLines = 0;
        g_logged.clear();
    }
}
