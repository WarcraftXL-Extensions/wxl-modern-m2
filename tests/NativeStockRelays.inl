// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's relays: a wrapper laid over its own client function, the client's entry (or the stand-in of a
// client function the laid image cannot run) given back for the call.

#pragma once

    /// Lays `with` at `at` again when it goes out of scope.
    struct LaidAgain
    {
        uintptr_t at;
        const void* with;
        ~LaidAgain() { stock::Stub(at, with); }
    };

    /// `call` with the client's entry `at` given back to the client, then `with` laid over it again: a wrapper laid
    /// over its own client function calls the client's code there (else it would call itself).
    template <class F>
    decltype(auto) Unstubbed(uintptr_t at, const void* with, F&& call)
    {
        stock::Unstub(at);
        const LaidAgain again{at, with};
        return call();
    }

    /// `call` with the stand-in `standIn` laid at the client's entry `at`, then `with` laid over it again: the client
    /// function there runs its C runtime, not set up in a laid image.
    template <class F>
    decltype(auto) StoodIn(uintptr_t at, const void* standIn, const void* with, F&& call)
    {
        stock::Stub(at, standIn);
        const LaidAgain again{at, with};
        return call();
    }

    /// "<base>NN.skin" and "<base>NNNN-VV.anim", as the client names a skin and a sequence key file (its own functions
    /// use its C runtime).
    void __cdecl SkinName(const char* fileName, uint32_t profile, char* out)
    {
        std::string base = fileName;
        const size_t dot = base.find_last_of('.');
        if (dot != std::string::npos)
            base.resize(dot);
        std::snprintf(out, 260, "%s%02u.skin", base.c_str(), profile);
    }
    void __cdecl AnimName(const char* fileName, uint32_t id, uint32_t variation, char* out)
    {
        std::string base = fileName;
        const size_t dot = base.find_last_of('.');
        if (dot != std::string::npos)
            base.resize(dot);
        std::snprintf(out, 260, "%s%04u-%02u.anim", base.c_str(), id, variation);
    }

    // The wrappers as laid over their client functions.
    int32_t __fastcall LoadRelay(CM2Shared* self, void* edx, SFileImpl* file, int32_t flags, CAaBox* boundingBox)
    {
        return Unstubbed(off::CM2Shared::Load, reinterpret_cast<const void*>(&LoadRelay),
                         [&] { return wxl_modern_m2::native::CM2Shared_Load(self, edx, file, flags, boundingBox); });
    }
    int32_t __fastcall FinishLoadingRelay(CM2Shared* self, void* edx)
    {
        return Unstubbed(off::CM2Shared::FinishLoading, reinterpret_cast<const void*>(&FinishLoadingRelay),
                         [&] { return wxl_modern_m2::native::CM2Shared_FinishLoading(self, edx); });
    }
    void __fastcall DtorRelay(CM2Shared* self, void* edx)
    {
        Unstubbed(off::CM2Shared::CancelAllDeferredSequences::CM2Shared::dtor, reinterpret_cast<const void*>(&DtorRelay),
                  [&] { wxl_modern_m2::native::CM2Shared_dtor(self, edx); });
    }
    void __fastcall SimpleShadersRelay(CM2Shared* self, void* edx)
    {
        Unstubbed(off::CM2Shared::SubstituteSimpleShaders, reinterpret_cast<const void*>(&SimpleShadersRelay),
                  [&] { wxl_modern_m2::native::CM2Shared_SubstituteSimpleShaders(self, edx); });
    }
    int32_t __fastcall FinishSequenceRelay(CM2Shared* self, void* edx, uint32_t sequenceIndex, uint8_t* buffer, uint32_t size)
    {
        return Unstubbed(off::CM2Shared::FinishLoadingLowPrioritySequence, reinterpret_cast<const void*>(&FinishSequenceRelay), [&] {
            return wxl_modern_m2::native::CM2Shared_FinishLoadingLowPrioritySequence(self, edx, sequenceIndex, buffer, size);
        });
    }
    void __fastcall PrimarySequenceRelay(CM2Model* model, void* edx, uint16_t sequenceIndex, uint16_t boneIndex, M2SequenceFallback fallback,
                                         uint32_t time, float speed, int32_t blend)
    {
        Unstubbed(off::CM2Model::SetPrimaryBoneSequence, reinterpret_cast<const void*>(&PrimarySequenceRelay), [&] {
            wxl_modern_m2::native::CM2Model_SetPrimaryBoneSequence(model, edx, sequenceIndex, boneIndex, fallback, time, speed, blend);
        });
    }
    void __cdecl SkinNameRelay(const char* modelName, uint32_t profile, char* out)
    {
        StoodIn(off::MakeSkinFileName, reinterpret_cast<const void*>(&SkinName), reinterpret_cast<const void*>(&SkinNameRelay),
                [&] { wxl_modern_m2::native::MakeSkinFileName(modelName, profile, out); });
    }
    void __cdecl AnimNameRelay(const char* modelName, uint32_t id, uint32_t variation, char* out)
    {
        StoodIn(off::MakeAnimFileName, reinterpret_cast<const void*>(&AnimName), reinterpret_cast<const void*>(&AnimNameRelay),
                [&] { wxl_modern_m2::native::MakeAnimFileName(modelName, id, variation, out); });
    }
