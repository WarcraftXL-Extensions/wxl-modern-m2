// SPDX-License-Identifier: GPL-3.0-or-later
// The native model functions' log lines.

#include "native/Newer.hpp"

#include "wxl/Log.hpp"

#include <atomic>
#include <cctype>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace wxl_modern_m2::native
{
    void Refuse(const char* fileName, const char* why) { wxl::Log::Warn("models: {} not loaded: {}", fileName, why); }

    /// Whether this call is the first to set `note` on the side: the bit set by one atomic or (CameraAt notes
    /// from the animation's workers while the main thread notes others, and a plain or could lose a bit or tell twice).
    static bool FirstNote(bind::ModelSide& side, uint16_t note)
    {
        std::atomic_ref<uint16_t> told(side.told);
        if (told.load(std::memory_order_relaxed) & note)
            return false;
        return !(told.fetch_or(note, std::memory_order_relaxed) & note);
    }

    void NoteOnce(bind::ModelSide& side, uint16_t note, const char* fileName, const char* what)
    {
        if (!FirstNote(side, note))
            return;
        wxl::Log::Info("models: {}: {}", fileName, what);
    }

    void NoteSplit(bind::ModelSide& side, const char* fileName, uint32_t sections, uint32_t parts, uint32_t palette,
                   uint32_t bytes)
    {
        if (!FirstNote(side, bind::kNoteSplit))
            return;
        wxl::Log::Info("models: {}: {} skin sections past the device's {}-bone palette drawn as {} parts ({} bytes beside)",
                       fileName, sections, palette, parts, bytes);
    }

    namespace
    {
        std::vector<std::string>        g_hiddenParts; // lower case
        std::unordered_set<std::string> g_hiddenLogged;

        std::string Lower(std::string_view s)
        {
            std::string out(s);
            for (char& c : out)
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            return out;
        }
    }

    void SetHiddenModels(const char* parts)
    {
        g_hiddenParts.clear();
        g_hiddenLogged.clear();
        std::string_view text = parts ? parts : "";
        while (!text.empty())
        {
            const size_t comma = text.find(',');
            std::string_view part = text.substr(0, comma);
            while (!part.empty() && std::isspace(static_cast<unsigned char>(part.front()))) part.remove_prefix(1);
            while (!part.empty() && std::isspace(static_cast<unsigned char>(part.back()))) part.remove_suffix(1);
            if (!part.empty())
                g_hiddenParts.push_back(Lower(part));
            text = comma == std::string_view::npos ? std::string_view{} : text.substr(comma + 1);
        }
        g_switches.hideModels = !g_hiddenParts.empty();
        if (g_switches.hideModels)
            wxl::Log::Info("models: HideModels leaves out the models whose file name holds \"{}\"", parts);
    }

    bool HiddenModel(const char* fileName)
    {
        if (!fileName)
            return false;
        const std::string name = Lower(fileName);
        for (const std::string& part : g_hiddenParts)
        {
            if (name.find(part) == std::string::npos)
                continue;
            if (g_hiddenLogged.insert(name).second)
                wxl::Log::Info("models: {} not drawn: HideModels holds \"{}\"", fileName, part);
            return true;
        }
        return false;
    }

    void NoteDecal(const void* shared, const char* fileName, uint32_t mode)
    {
        bind::ModelSide* side = bind::FindModel(shared);
        if (!side)
            return;
        static constexpr const char* kWhat[] = {
            "projected decal batches not drawn (ProjectedDecals 0)",
            "projected decal batches drawn as their quad, where it lies (ProjectedDecals 1)",
            "projected decal batches projected straight down onto the terrain and map objects under them by the client's projected-texture pass (ProjectedDecals 2)",
        };
        static constexpr uint16_t kNote[] = {bind::kNoteDecalHidden, bind::kNoteDecalQuad, bind::kNoteDecalProjected};
        NoteOnce(*side, kNote[mode < 3 ? mode : 1], fileName, kWhat[mode < 3 ? mode : 1]);
    }

    void NoteCount(bind::ModelSide& side, uint16_t note, const char* fileName, uint32_t count, const char* what)
    {
        if (!FirstNote(side, note))
            return;
        wxl::Log::Info("models: {}: {} {}", fileName, count, what);
    }
    namespace
    {
        std::atomic<long> g_missingEmitters{0};
    }

    void NoteMissingEmitter(const gen::CM2Model* model, uint32_t index)
    {
        const long n = ++g_missingEmitters;
        if (n > 16)
            return;
        const gen::CM2Shared* shared = model->m_shared;
        const gen::M2Data* data = shared ? shared->m_data : nullptr;
        wxl::Log::Warn("models: particle {} of model {:p} has no emitter (its emitters at {:p}, its particles at {:p}, flags 0x{:x}); "
                       "shared {:p} '{}' data {:p} of {} particles: the particle left out, not animated nor drawn (EmitterGuard){}",
                       index, static_cast<const void*>(model), static_cast<const void*>(model->m_particleEmitters),
                       static_cast<const void*>(model->m_particles), model->m_fFlags, static_cast<const void*>(shared),
                       shared ? shared->m_fileName : "", static_cast<const void*>(data), data ? data->m_particles.m_count : 0u,
                       n == 16 ? "; further ones counted only" : "");
    }

    long MissingEmitters() { return g_missingEmitters.load(); }
}
