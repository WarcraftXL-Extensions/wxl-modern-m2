// SPDX-License-Identifier: GPL-3.0-or-later
// RibbonTrace: what a named model's first ribbon does, once a second, and its sequence changes (CM2Model::AnimateST).

#include "diagnostics/RibbonTrace.hpp"

#include "render/DiagnosticsSettings.hpp"

#include "wxl/Log.hpp"

#include <cctype>
#include <string>

namespace wxl_modern_m2::diagnostics
{
    using namespace wxl_modern_m2::client;

    namespace
    {
        std::string g_parts;
        uint32_t g_lines = 0;
        constexpr uint32_t kMaxLines = 120;

        struct Window
        {
            const CM2Model* model = nullptr;
            uint32_t start = 0, last = 0, frames = 0, drawn = 0, edgesMax = 0, sequence = 0xFFFFFFFF;
            float alphaMin = 1e9f, alphaMax = -1e9f;
        };
        Window g_window;

        bool Named(const char* fileName)
        {
            if (g_parts.empty() || !fileName)
                return false;
            std::string name(fileName);
            for (char& c : name)
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            size_t at = 0;
            while (at <= g_parts.size()) {
                const size_t comma = g_parts.find(',', at);
                const std::string part = g_parts.substr(at, comma == std::string::npos ? std::string::npos : comma - at);
                if (!part.empty() && name.find(part) != std::string::npos)
                    return true;
                if (comma == std::string::npos)
                    break;
                at = comma + 1;
            }
            return false;
        }

        uint32_t AnimOf(const CM2Model* model)
        {
            const M2Data* data = model->m_shared->m_data;
            if (!model->m_bones || !data->m_bones.m_count)
                return 0xFFFFFFFF;
            const uint16_t index = model->m_bones[0].m_sequence.m_sequenceIndex;
            if (index >= data->m_sequences.m_count)
                return 0xFFFFFFFF;
            return reinterpret_cast<const M2Sequence*>(static_cast<uintptr_t>(data->m_sequences.m_offset))[index].m_id;
        }
    }

    bool RibbonTraced(const char* fileName) { return Named(fileName); }

    void SetRibbonTrace(const char* parts)
    {
        std::string lower(parts ? parts : "");
        for (char& c : lower)
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if (lower != g_parts) {
            g_parts = lower;
            g_window = {};
            if (!g_parts.empty())
                wxl::Log::Info("ribbon trace: the first ribbon of the models named {} (RibbonTrace)", g_parts);
        }
    }

    void Configure(const ModernM2DiagnosticsSettings& settings) { SetRibbonTrace(settings.RibbonTrace.c_str()); }

    void TraceRibbon(const CM2Model* model, const CRibbonEmitter* emitter, float alpha)
    {
        if (g_lines >= kMaxLines || !model || !emitter || !model->m_shared || !model->m_shared->m_data || !model->m_scene)
            return;
        const uint32_t now = model->m_scene->m_time;
        // One model at a time: the first named one seen, another once it has not been seen for 2 seconds (freed, hidden).
        if (g_window.model && g_window.model != model && static_cast<int32_t>(now - g_window.last) > 2000)
            g_window = {};
        if (g_window.model != model && (g_window.model || !Named(model->m_shared->m_fileName)))
            return;
        Window& w = g_window;
        const uint32_t anim = AnimOf(model);
        if (!w.model) {
            w = {};
            w.model = model;
            w.start = now;
            w.sequence = anim;
        }
        if (anim != w.sequence) {
            ++g_lines;
            wxl::Log::Info("ribbon trace {}: sequence anim {} -> {}", model->m_shared->m_fileName, w.sequence, anim);
            w.sequence = anim;
        }
        const uint32_t ring = emitter->m_edgeAges.m_count;
        const uint32_t edges = ring ? (emitter->m_writePos + ring - emitter->m_readPos) % ring : 0;
        w.last = now;
        ++w.frames;
        w.drawn += emitter->m_readPos != emitter->m_writePos;
        w.edgesMax = edges > w.edgesMax ? edges : w.edgesMax;
        w.alphaMin = alpha < w.alphaMin ? alpha : w.alphaMin;
        w.alphaMax = alpha > w.alphaMax ? alpha : w.alphaMax;
        if (static_cast<int32_t>(now - w.start) >= 1000) {
            ++g_lines;
            wxl::Log::Info("ribbon trace {}: {} ms, ribbon 0 drawn {} of {} frames, edges up to {} (life {:.2f} s, {:.0f} a second), alpha "
                           "{:.2f}..{:.2f}, sequence anim {}",
                           model->m_shared->m_fileName, now - w.start, w.drawn, w.frames, w.edgesMax, emitter->m_edgeLifetime,
                           emitter->m_edgesPerSec, w.alphaMin, w.alphaMax, anim);
            const CM2Model* keep = w.model;
            w = {};
            w.model = keep;
            w.start = now;
            w.sequence = anim;
        }
    }
}
