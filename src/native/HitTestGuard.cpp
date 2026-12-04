// SPDX-License-Identifier: GPL-3.0-or-later
// The mouse's sphere test of a scene's models (CM2Scene::SphereTestModels, Wow.exe 0x0081CFF0) kept off a model whose
// shared data cannot answer it.
//
// For each model of the scene's hit-test list the client reads the bounds of its current sequence,
// data->m_sequences[bone 0's sequence index].m_bounds (or the collision bounds in mode 3), with no check: a model whose
// shared data has lost its sequences (the array's pointer null) faults there (a crash at 0x0081D0C2 reading 0x38: a
// doodad of world\expansion10\doodads\goblin\11go_goblin_pipe02.m2, one sequence in its file, its shared data's
// sequence pointer read as 0). Here, before the client's loop, each model it would test is checked; one that fails is
// taken out of the list (the client's loop takes every model out of it anyway) and logged with what its shared model
// and data hold, so the log tells who changed them. The client's function then runs on the rest.

#include "native/HitTestGuard.hpp"

#include "bind/ModelSide.hpp"
#include "client/Types.hpp"
#include "native/NativeSettings.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/offsets/CM2Scene.hpp"

#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstring>

namespace wxl_modern_m2::native
{
    namespace
    {
        using namespace client;
        namespace off = wxl::offsets;

        constexpr uint32_t kMagicMD20 = 0x3032444D; // 'MD20'
        constexpr uint32_t kLoggedMax = 16;          // models logged in full; the rest counted

        wxl::Hook<off::CM2Scene::SphereTestModelsFn> g_sphereTest;
        bool g_enabled = true;
        long g_refused = 0;
        uint32_t g_logged = 0;
        const void* g_loggedShared[kLoggedMax] = {};

        /// What a refused model and its shared model hold, read under a fault guard (the memory may be freed).
        struct Snapshot
        {
            const char* why = nullptr;
            uint32_t mode = 0, fFlags = 0, modelRef = 0, frameStamp = 0;
            const CM2Shared* shared = nullptr;
            uint32_t sharedRef = 0, sharedFlags = 0, freeTime = 0, fileSize = 0, nameHash = 0;
            const void* freePrev = nullptr;
            const M2Data* data = nullptr;
            uint32_t magic = 0, version = 0, sequences = 0, sequencesAt = 0, bones = 0, bonesAt = 0, vertices = 0;
            uint32_t sequenceIndex = 0xFFFFFFFF;
            char name[96] = {};
            uint8_t head[0x40] = {};
            bool headRead = false;
        };

        /// The model's check, as the client's loop would read it; false with `s.why` when it would fault. No C++ object
        /// lives in this function (the fault guard).
        bool Check(const CM2Model* model, Snapshot& s)
        {
            __try {
                s.mode = model->m_hitTestMode;
                s.fFlags = model->m_fFlags;
                s.modelRef = model->m_refCount;
                s.frameStamp = model->m_frameStamp;
                s.shared = model->m_shared;
                if (!s.shared) {
                    s.why = "no shared model";
                    return false;
                }
                s.sharedRef = s.shared->m_refCount;
                s.sharedFlags = s.shared->m_flags;
                s.freePrev = s.shared->m_freePrev;
                s.freeTime = s.shared->m_freeTime;
                s.fileSize = s.shared->m_fileSize;
                s.nameHash = s.shared->m_fileNameHash;
                for (uint32_t i = 0; i + 1 < sizeof s.name; ++i) {
                    const char c = s.shared->m_fileName[i];
                    if (!c)
                        break;
                    s.name[i] = (c >= 0x20 && c < 0x7F) ? c : '?';
                }
                s.data = s.shared->m_data;
                if (!s.data) {
                    s.why = "its shared model holds no data";
                    return false;
                }
                std::memcpy(s.head, s.data, sizeof s.head);
                s.headRead = true;
                s.magic = s.data->m_magic;
                s.version = s.data->m_version;
                s.sequences = s.data->m_sequences.m_count;
                s.sequencesAt = s.data->m_sequences.m_offset;
                s.bones = s.data->m_bones.m_count;
                s.bonesAt = s.data->m_bones.m_offset;
                s.vertices = s.data->m_vertices.m_count;
                if (s.magic != kMagicMD20) {
                    s.why = "its shared data does not start with MD20";
                    return false;
                }
                if (s.mode == 3)
                    return true; // the collision bounds, in the data's header
                if (!model->m_bones) {
                    s.why = "no bones";
                    return false;
                }
                s.sequenceIndex = model->m_bones->m_sequence.m_sequenceIndex;
                if (!s.sequencesAt) {
                    s.why = "its shared data's sequence array is null";
                    return false;
                }
                if (s.sequenceIndex >= s.sequences) {
                    s.why = "its sequence index is past its shared data's sequences";
                    return false;
                }
                return true;
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                s.why = "its model, shared model or data cannot be read";
                return false;
            }
        }

        /// The same check as Check, in the same order, without the snapshot: what every model of every test pays (the
        /// ~300-byte snapshot was cleared and its name and first bytes copied for each model, every test). A model it
        /// fails is checked again by Check for the log; one Check then passes stays in the list.
        bool Sound(const CM2Model* model)
        {
            __try {
                const CM2Shared* shared = model->m_shared;
                if (!shared)
                    return false;
                const M2Data* data = shared->m_data;
                if (!data || data->m_magic != kMagicMD20)
                    return false;
                if (model->m_hitTestMode == 3)
                    return true;
                if (!model->m_bones || !data->m_sequences.m_offset)
                    return false;
                return model->m_bones->m_sequence.m_sequenceIndex < data->m_sequences.m_count;
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                return false;
            }
        }

        void Report(const CM2Scene* scene, const CM2Model* model, const Snapshot& s)
        {
            ++g_refused;
            for (uint32_t i = 0; i < g_logged; ++i)
                if (g_loggedShared[i] == s.shared)
                    return;
            if (g_logged >= kLoggedMax)
                return;
            g_loggedShared[g_logged++] = s.shared;

            // The table of newer models: a newer model's block lies 16 bytes into the buffer the load made.
            const bind::ModelSide* side = bind::FindModel(s.shared);
            const void* expected = side && side->base ? side->base + 16 : nullptr;

            char head[0x40 * 3 + 1] = {};
            if (s.headRead)
                for (uint32_t i = 0; i < sizeof s.head; ++i)
                    std::snprintf(head + 3 * i, 4, "%02X ", s.head[i]);
            wxl::Log::Warn(
                "hit test: a model left out of the mouse's sphere test (CM2Scene::SphereTestModels): {}; model {} (scene {}, "
                "mode {}, flags 0x{:X}, refs {}, frame {} of the scene's {}), sequence index {}; shared model {} '{}' (refs {}, "
                "flags 0x{:X}, on the free list {} since {}, file size {}, name hash 0x{:X}), {}; data {} (magic 0x{:08X}, "
                "version {}, sequences {} at 0x{:08X}, bones {} at 0x{:08X}, vertices {}); its first bytes {}",
                s.why, static_cast<const void*>(model), static_cast<const void*>(scene), s.mode, s.fFlags, s.modelRef,
                s.frameStamp, scene->m_frameStamp, s.sequenceIndex, static_cast<const void*>(s.shared), s.name, s.sharedRef,
                s.sharedFlags, s.freePrev ? "yes" : "no", s.freeTime, s.fileSize, s.nameHash,
                side ? (expected == s.data ? "a newer model, its data where its load put it"
                                           : "a newer model, its data NOT where its load put it")
                     : "not in the newer models' table",
                static_cast<const void*>(s.data), s.magic, s.version, s.sequences, s.sequencesAt, s.bones, s.bonesAt,
                s.vertices, s.headRead ? head : "(not read)");
        }

        /// CM2Scene::SphereTestModels(const C3Vector& start, const C3Vector& dir, float length, int frameCheck), thiscall.
        uint32_t __fastcall hkSphereTestModels(void* scene, void* edx, uint32_t start, uint32_t dir, uint32_t length,
                                               uint32_t frameCheck)
        {
            auto* self = static_cast<CM2Scene*>(scene);
            if (g_enabled && self) {
                CM2Model** link = &self->m_hitTestList;
                while (CM2Model* model = *link) {
                    // The client's own skips (its loop's first tests): such a model is not read.
                    const bool skipped = !(model->m_fFlags & 1) || model->m_frameStamp == 0xFFFFFFFF ||
                                         (frameCheck && model->m_frameStamp != self->m_frameStamp &&
                                          (model->m_hitTestMode != 3 || model->m_attachParent));
                    if (skipped || Sound(model)) {
                        link = &model->m_hitTestNext;
                        continue;
                    }
                    Snapshot s;
                    if (Check(model, s)) {
                        link = &model->m_hitTestNext;
                        continue;
                    }
                    // Out of the list as the client's loop takes a model out: its link cleared, the next one moved up.
                    CM2Model* next = model->m_hitTestNext;
                    *link = next;
                    if (next)
                        next->m_hitTestPrev = link;
                    model->m_hitTestPrev = nullptr;
                    model->m_hitTestNext = nullptr;
                    Report(self, model, s);
                }
            }
            return g_sphereTest(scene, edx, start, dir, length, frameCheck);
        }
    }

    bool InstallHitTestGuard(const ModernM2NativeSettings& settings)
    {
        const bool enabled = settings.HitTestGuard;
        g_enabled = enabled;
        if (!g_sphereTest.Attach("CM2Scene::SphereTestModels", off::CM2Scene::SphereTestModels, &hkSphereTestModels)) {
            wxl::Log::Warn("hit test: CM2Scene::SphereTestModels not hooked: a model whose shared data lost its sequences "
                           "still faults the mouse's test");
            return false;
        }
        wxl::Log::Info("hit test: the mouse's sphere test {} (HitTestGuard)",
                       enabled ? "leaves out, and logs, a model whose shared data cannot answer it"
                               : "reads every model as the client does");
        return true;
    }

    void SetHitTestGuard(bool enabled)
    {
        if (g_enabled == enabled)
            return;
        g_enabled = enabled;
        wxl::Log::Info("hit test: guard {}", enabled ? "on" : "off");
    }

    long HitTestRefused() { return g_refused; }
}
