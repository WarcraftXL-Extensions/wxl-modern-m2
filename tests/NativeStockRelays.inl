// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's relays: a wrapper laid over its own client function, the client's entry given back for the call.

#pragma once

    /// `call` with the client's entry `at` given back to the client, then `with` laid over it again: a wrapper laid
    /// over its own client function calls the client's code there (else it would call itself).
    template <class F>
    decltype(auto) Unstubbed(uintptr_t at, const void* with, F&& call)
    {
        struct Again
        {
            uintptr_t at;
            const void* with;
            ~Again() { stock::Stub(at, with); }
        };
        stock::Unstub(at);
        const Again again{at, with};
        return call();
    }

    // The wrappers as laid over their client functions.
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
    void __fastcall PrimarySequenceRelay(CM2Model* model, void* edx, uint16_t sequenceIndex, uint16_t boneIndex, M2SequenceFallback fallback,
                                         uint32_t time, float speed, int32_t blend)
    {
        Unstubbed(off::CM2Model::SetPrimaryBoneSequence, reinterpret_cast<const void*>(&PrimarySequenceRelay), [&] {
            wxl_modern_m2::native::CM2Model_SetPrimaryBoneSequence(model, edx, sequenceIndex, boneIndex, fallback, time, speed, blend);
        });
    }
