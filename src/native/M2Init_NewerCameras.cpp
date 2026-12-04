// SPDX-License-Identifier: GPL-3.0-or-later
// M2Init<M2Camera> for newer cameras: 0x74 records and their tracks.

// baseline: gen/M2Init_00839EF0.gen.cpp 0x56a302e69c9526a5

#include "format/Newer.hpp"
#include "gen/Types.gen.hpp"
#include "native/Natives.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/free/M.hpp"
#include "wxl/offsets/free/S.hpp"

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::gen;

    namespace
    {
        namespace stock
        {
            inline const auto M2Init_00836AD0 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_M2Array_unsignedint &)>(::wxl::offsets::M2Init_836AD0);
            inline const auto M2Init_00837130 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_M2Array_M2SplineKey_C3Vector &)>(::wxl::offsets::M2Init_837130);
            inline auto& s_sequenceIndex = *reinterpret_cast<uint32_t*>(::wxl::offsets::s_sequenceIndex);
            inline auto& s_sequenceData = *reinterpret_cast<uint8_t **>(::wxl::offsets::s_sequenceData);
            inline const auto M2Init_008371C0 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_M2Array_M2SplineKey_float &)>(::wxl::offsets::M2Init_8371C0);
        }
    }

    // M2Array<M2Camera>::Set, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2Array_M2Camera_Set(M2Array_M2Camera* self, const M2Camera * data)
    {
        using T [[maybe_unused]] = M2Camera;
        self->m_offset = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(data));
    }

    // M2Array<M2Camera>::Relocate, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2Array_M2Camera_Relocate(M2Array_M2Camera* self, const void * base)
    {
        using T [[maybe_unused]] = M2Camera;
        M2Array_M2Camera_Set(self, self->m_count ? reinterpret_cast<const T*>(static_cast<const uint8_t*>(base) + self->m_offset) : nullptr);
    }

    // M2Array<M2Array<unsigned int>>::Set, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2Array_M2Array_Set(M2Array_M2Array_unsignedint* self, const M2Array_unsignedint * data)
    {
        using T [[maybe_unused]] = M2Array_unsignedint;
        self->m_offset = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(data));
    }

    // M2Array<M2Array<unsigned int>>::Relocate, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2Array_M2Array_Relocate(M2Array_M2Array_unsignedint* self, const void * base)
    {
        using T [[maybe_unused]] = M2Array_unsignedint;
        M2Array_M2Array_Set(self, self->m_count ? reinterpret_cast<const M2Array_unsignedint*>(static_cast<const uint8_t*>(base) + self->m_offset) : nullptr);
    }

    // M2Array<unsigned int>::Set, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2Array_unsigned_int_Set(M2Array_unsignedint* self, const unsigned int * data)
    {
        using T [[maybe_unused]] = unsigned int;
        self->m_offset = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(data));
    }

    // M2Array<unsigned int>::Relocate, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2Array_unsigned_int_Relocate(M2Array_unsignedint* self, const void * base)
    {
        using T [[maybe_unused]] = unsigned int;
        M2Array_unsigned_int_Set(self, self->m_count ? reinterpret_cast<const T*>(static_cast<const uint8_t*>(base) + self->m_offset) : nullptr);
    }

    // M2Array<M2Array<M2SplineKey<C3Vector>>>::Set, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2Array_M2Array_Set(M2Array_M2Array_M2SplineKey_C3Vector* self, const M2Array_M2SplineKey_C3Vector * data)
    {
        using T [[maybe_unused]] = M2Array_M2SplineKey_C3Vector;
        self->m_offset = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(data));
    }

    // M2Array<M2Array<M2SplineKey<C3Vector>>>::Relocate, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2Array_M2Array_Relocate(M2Array_M2Array_M2SplineKey_C3Vector* self, const void * base)
    {
        using T [[maybe_unused]] = M2Array_M2SplineKey_C3Vector;
        M2Array_M2Array_Set(self, self->m_count ? reinterpret_cast<const M2Array_M2SplineKey_C3Vector*>(static_cast<const uint8_t*>(base) + self->m_offset) : nullptr);
    }

    // M2Array<M2SplineKey<C3Vector>>::Set, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2Array_M2SplineKey_Set(M2Array_M2SplineKey_C3Vector* self, const M2SplineKey_C3Vector * data)
    {
        using T [[maybe_unused]] = M2SplineKey_C3Vector;
        self->m_offset = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(data));
    }

    // M2Array<M2SplineKey<C3Vector>>::Relocate, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2Array_M2SplineKey_Relocate(M2Array_M2SplineKey_C3Vector* self, const void * base)
    {
        using T [[maybe_unused]] = M2SplineKey_C3Vector;
        M2Array_M2SplineKey_Set(self, self->m_count ? reinterpret_cast<const M2SplineKey_C3Vector*>(static_cast<const uint8_t*>(base) + self->m_offset) : nullptr);
    }

    // M2Array<M2Sequence>::Data, inlined in Wow.exe: a function of its own here.
    static M2Sequence * __cdecl M2Array_M2Sequence_Data(M2Array_M2Sequence* self)
    {
        using T [[maybe_unused]] = M2Sequence;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Sequence>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Sequence & __cdecl M2Array_M2Sequence_operator(M2Array_M2Sequence* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Sequence;
        return M2Array_M2Sequence_Data(const_cast<M2Array_M2Sequence*>(self))[index];
    }

    // M2Array<M2Array<unsigned int>>::Data, inlined in Wow.exe: a function of its own here.
    static M2Array_unsignedint * __cdecl M2Array_M2Array_Data(M2Array_M2Array_unsignedint* self)
    {
        using T [[maybe_unused]] = M2Array_unsignedint;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Array<unsigned int>>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Array_unsignedint & __cdecl M2Array_M2Array_operator(M2Array_M2Array_unsignedint* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Array_unsignedint;
        return M2Array_M2Array_Data(const_cast<M2Array_M2Array_unsignedint*>(self))[index];
    }

    // M2Array<M2Array<M2SplineKey<C3Vector>>>::Data, inlined in Wow.exe: a function of its own here.
    static M2Array_M2SplineKey_C3Vector * __cdecl M2Array_M2Array_Data(M2Array_M2Array_M2SplineKey_C3Vector* self)
    {
        using T [[maybe_unused]] = M2Array_M2SplineKey_C3Vector;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Array<M2SplineKey<C3Vector>>>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Array_M2SplineKey_C3Vector & __cdecl M2Array_M2Array_operator(M2Array_M2Array_M2SplineKey_C3Vector* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Array_M2SplineKey_C3Vector;
        return M2Array_M2Array_Data(const_cast<M2Array_M2Array_M2SplineKey_C3Vector*>(self))[index];
    }

    // M2Init, inlined in Wow.exe: a function of its own here.
    static int32_t __cdecl M2Init(uint8_t * base, uint32_t size, const M2Data & data, M2Track_M2SplineKey_C3Vector & track)
    {
        if (stock::s_sequenceIndex == 0xFFFFFFFF) {
            if (track.m_loopIndex == 0xFFFF) {
                M2Array_M2Array_Relocate(&(track.m_sequenceTimes), base);

                for (uint32_t i = 0; i < track.m_sequenceTimes.m_count; i++) {
                    if (M2Array_M2Sequence_operator(const_cast<M2Array_M2Sequence*>(&(data.m_sequences)), i).m_flags & 0x20) {
                        M2Array_unsigned_int_Relocate(&(M2Array_M2Array_operator(&(track.m_sequenceTimes), i)), base);
                    }
                }
            } else if (!stock::M2Init_00836AD0(base, size, data, track.m_sequenceTimes)) {
                return 0;
            }

            if (track.m_loopIndex == 0xFFFF) {
                M2Array_M2Array_Relocate(&(track.m_sequenceKeys), base);

                for (uint32_t i = 0; i < track.m_sequenceTimes.m_count; i++) {
                    if (M2Array_M2Sequence_operator(const_cast<M2Array_M2Sequence*>(&(data.m_sequences)), i).m_flags & 0x20) {
                        M2Array_M2SplineKey_Relocate(&(M2Array_M2Array_operator(&(track.m_sequenceKeys), i)), base);
                    }
                }
            } else if (!stock::M2Init_00837130(base, size, data, track.m_sequenceKeys)) {
                return 0;
            }
        } else {
            if (stock::s_sequenceIndex < track.m_sequenceTimes.m_count) {
                M2Array_unsigned_int_Relocate(&(M2Array_M2Array_operator(&(track.m_sequenceTimes), stock::s_sequenceIndex)), stock::s_sequenceData);
            }

            if (stock::s_sequenceIndex < track.m_sequenceKeys.m_count) {
                M2Array_M2SplineKey_Relocate(&(M2Array_M2Array_operator(&(track.m_sequenceKeys), stock::s_sequenceIndex)), stock::s_sequenceData);
            }
        }

        return 1;
    }

    // M2Array<M2Array<M2SplineKey<float>>>::Set, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2Array_M2Array_Set(M2Array_M2Array_M2SplineKey_float* self, const M2Array_M2SplineKey_float * data)
    {
        using T [[maybe_unused]] = M2Array_M2SplineKey_float;
        self->m_offset = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(data));
    }

    // M2Array<M2Array<M2SplineKey<float>>>::Relocate, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2Array_M2Array_Relocate(M2Array_M2Array_M2SplineKey_float* self, const void * base)
    {
        using T [[maybe_unused]] = M2Array_M2SplineKey_float;
        M2Array_M2Array_Set(self, self->m_count ? reinterpret_cast<const M2Array_M2SplineKey_float*>(static_cast<const uint8_t*>(base) + self->m_offset) : nullptr);
    }

    // M2Array<M2SplineKey<float>>::Set, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2Array_M2SplineKey_Set(M2Array_M2SplineKey_float* self, const M2SplineKey_float * data)
    {
        using T [[maybe_unused]] = M2SplineKey_float;
        self->m_offset = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(data));
    }

    // M2Array<M2SplineKey<float>>::Relocate, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2Array_M2SplineKey_Relocate(M2Array_M2SplineKey_float* self, const void * base)
    {
        using T [[maybe_unused]] = M2SplineKey_float;
        M2Array_M2SplineKey_Set(self, self->m_count ? reinterpret_cast<const M2SplineKey_float*>(static_cast<const uint8_t*>(base) + self->m_offset) : nullptr);
    }

    // M2Array<M2Array<M2SplineKey<float>>>::Data, inlined in Wow.exe: a function of its own here.
    static M2Array_M2SplineKey_float * __cdecl M2Array_M2Array_Data(M2Array_M2Array_M2SplineKey_float* self)
    {
        using T [[maybe_unused]] = M2Array_M2SplineKey_float;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Array<M2SplineKey<float>>>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Array_M2SplineKey_float & __cdecl M2Array_M2Array_operator(M2Array_M2Array_M2SplineKey_float* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Array_M2SplineKey_float;
        return M2Array_M2Array_Data(const_cast<M2Array_M2Array_M2SplineKey_float*>(self))[index];
    }

    // M2Init, inlined in Wow.exe: a function of its own here.
    static int32_t __cdecl M2Init(uint8_t * base, uint32_t size, const M2Data & data, M2Track_M2SplineKey_float & track)
    {
        if (stock::s_sequenceIndex == 0xFFFFFFFF) {
            if (track.m_loopIndex == 0xFFFF) {
                M2Array_M2Array_Relocate(&(track.m_sequenceTimes), base);

                for (uint32_t i = 0; i < track.m_sequenceTimes.m_count; i++) {
                    if (M2Array_M2Sequence_operator(const_cast<M2Array_M2Sequence*>(&(data.m_sequences)), i).m_flags & 0x20) {
                        M2Array_unsigned_int_Relocate(&(M2Array_M2Array_operator(&(track.m_sequenceTimes), i)), base);
                    }
                }
            } else if (!stock::M2Init_00836AD0(base, size, data, track.m_sequenceTimes)) {
                return 0;
            }

            if (track.m_loopIndex == 0xFFFF) {
                M2Array_M2Array_Relocate(&(track.m_sequenceKeys), base);

                for (uint32_t i = 0; i < track.m_sequenceTimes.m_count; i++) {
                    if (M2Array_M2Sequence_operator(const_cast<M2Array_M2Sequence*>(&(data.m_sequences)), i).m_flags & 0x20) {
                        M2Array_M2SplineKey_Relocate(&(M2Array_M2Array_operator(&(track.m_sequenceKeys), i)), base);
                    }
                }
            } else if (!stock::M2Init_008371C0(base, size, data, track.m_sequenceKeys)) {
                return 0;
            }
        } else {
            if (stock::s_sequenceIndex < track.m_sequenceTimes.m_count) {
                M2Array_unsigned_int_Relocate(&(M2Array_M2Array_operator(&(track.m_sequenceTimes), stock::s_sequenceIndex)), stock::s_sequenceData);
            }

            if (stock::s_sequenceIndex < track.m_sequenceKeys.m_count) {
                M2Array_M2SplineKey_Relocate(&(M2Array_M2Array_operator(&(track.m_sequenceKeys), stock::s_sequenceIndex)), stock::s_sequenceData);
            }
        }

        return 1;
    }

    // M2Array<M2Camera>::Data, inlined in Wow.exe: a function of its own here.
    static M2Camera * __cdecl M2Array_M2Camera_Data(M2Array_M2Camera* self)
    {
        using T [[maybe_unused]] = M2Camera;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Camera>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Camera & __cdecl M2Array_M2Camera_operator(M2Array_M2Camera* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Camera;
        return M2Array_M2Camera_Data(const_cast<M2Array_M2Camera*>(self))[index];
    }

    // M2Init<M2Camera>, Wow.exe 0x00839EF0 (cdecl).
    int32_t __cdecl M2Init_NewerCameras(uint8_t * base, uint32_t size, const M2Data & data, M2Array_M2Camera & array)
    {
        if (stock::s_sequenceIndex == 0xFFFFFFFF) {
            if (array.m_offset > size || (size - array.m_offset) / format::kCameraStride < array.m_count) {
                return 0;
            }

            M2Array_M2Camera_Relocate(&(array), base);
        }

        for (uint32_t i = 0; i < array.m_count; i++) {
            uint8_t* camera = reinterpret_cast<uint8_t*>(M2Array_M2Camera_Data(&(array))) + format::kCameraStride * i;
            auto track = [&](uint32_t at) -> M2Track_M2SplineKey_C3Vector& { return *reinterpret_cast<M2Track_M2SplineKey_C3Vector*>(camera + at); };
            auto scalar = [&](uint32_t at) -> M2Track_M2SplineKey_float& { return *reinterpret_cast<M2Track_M2SplineKey_float*>(camera + at); };

            if (!M2Init(base, size, data, track(format::kCameraTracks[0])) || !M2Init(base, size, data, track(format::kCameraTracks[1])) ||
                !M2Init(base, size, data, scalar(format::kCameraTracks[2])) || !M2Init(base, size, data, scalar(format::kCameraFovTrack))) {
                return 0;
            }
        }

        return 1;
    }
}
