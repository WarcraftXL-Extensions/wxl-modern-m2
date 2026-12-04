// SPDX-License-Identifier: GPL-3.0-or-later
// M2Init<M2Particle> at a record's stride.

// baseline: gen/M2Init_0083AF90.gen.cpp 0x3215af9dfa13c446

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
            inline const auto M2Init_00836AD0_2 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_M2Array_float &)>(::wxl::offsets::M2Init_836AD0);
            inline auto& s_sequenceIndex = *reinterpret_cast<uint32_t*>(::wxl::offsets::s_sequenceIndex);
            inline auto& s_sequenceData = *reinterpret_cast<uint8_t **>(::wxl::offsets::s_sequenceData);
            inline const auto M2Init_008370A0 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_M2Array_unsignedchar &)>(::wxl::offsets::M2Init_8370A0);
            inline const auto M2Init_00835B80 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_char &)>(::wxl::offsets::M2Init_char);
            inline const auto M2Init_00835DF0 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_fixed16 &)>(::wxl::offsets::M2Init_unsigned_short);
            inline const auto M2Init_00835BD0 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_C3Vector &)>(::wxl::offsets::M2Init_C3Vector);
            inline const auto M2Init_00835E40 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_C2Vector &)>(::wxl::offsets::M2Init_835E40);
            inline const auto M2Init_00835DF0_2 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_unsignedshort &)>(::wxl::offsets::M2Init_unsigned_short);
        }
    }

    // M2Array<M2Particle>::Set, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2Array_M2Particle_Set(M2Array_M2Particle* self, const M2Particle * data)
    {
        using T [[maybe_unused]] = M2Particle;
        self->m_offset = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(data));
    }

    // M2Array<M2Particle>::Relocate, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2Array_M2Particle_Relocate(M2Array_M2Particle* self, const void * base)
    {
        using T [[maybe_unused]] = M2Particle;
        M2Array_M2Particle_Set(self, self->m_count ? reinterpret_cast<const T*>(static_cast<const uint8_t*>(base) + self->m_offset) : nullptr);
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

    // M2Array<M2Array<float>>::Set, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2Array_M2Array_Set(M2Array_M2Array_float* self, const M2Array_float * data)
    {
        using T [[maybe_unused]] = M2Array_float;
        self->m_offset = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(data));
    }

    // M2Array<M2Array<float>>::Relocate, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2Array_M2Array_Relocate(M2Array_M2Array_float* self, const void * base)
    {
        using T [[maybe_unused]] = M2Array_float;
        M2Array_M2Array_Set(self, self->m_count ? reinterpret_cast<const M2Array_float*>(static_cast<const uint8_t*>(base) + self->m_offset) : nullptr);
    }

    // M2Array<float>::Set, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2Array_float_Set(M2Array_float* self, const float * data)
    {
        using T [[maybe_unused]] = float;
        self->m_offset = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(data));
    }

    // M2Array<float>::Relocate, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2Array_float_Relocate(M2Array_float* self, const void * base)
    {
        using T [[maybe_unused]] = float;
        M2Array_float_Set(self, self->m_count ? reinterpret_cast<const T*>(static_cast<const uint8_t*>(base) + self->m_offset) : nullptr);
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

    // M2Array<M2Array<float>>::Data, inlined in Wow.exe: a function of its own here.
    static M2Array_float * __cdecl M2Array_M2Array_Data(M2Array_M2Array_float* self)
    {
        using T [[maybe_unused]] = M2Array_float;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Array<float>>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Array_float & __cdecl M2Array_M2Array_operator(M2Array_M2Array_float* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Array_float;
        return M2Array_M2Array_Data(const_cast<M2Array_M2Array_float*>(self))[index];
    }

    // M2Init, inlined in Wow.exe: a function of its own here.
    static int32_t __cdecl M2Init(uint8_t * base, uint32_t size, const M2Data & data, M2Track_float & track)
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
                        M2Array_float_Relocate(&(M2Array_M2Array_operator(&(track.m_sequenceKeys), i)), base);
                    }
                }
            } else if (!stock::M2Init_00836AD0_2(base, size, data, track.m_sequenceKeys)) {
                return 0;
            }
        } else {
            if (stock::s_sequenceIndex < track.m_sequenceTimes.m_count) {
                M2Array_unsigned_int_Relocate(&(M2Array_M2Array_operator(&(track.m_sequenceTimes), stock::s_sequenceIndex)), stock::s_sequenceData);
            }

            if (stock::s_sequenceIndex < track.m_sequenceKeys.m_count) {
                M2Array_float_Relocate(&(M2Array_M2Array_operator(&(track.m_sequenceKeys), stock::s_sequenceIndex)), stock::s_sequenceData);
            }
        }

        return 1;
    }

    // M2Array<M2Array<unsigned char>>::Set, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2Array_M2Array_Set(M2Array_M2Array_unsignedchar* self, const M2Array_unsignedchar * data)
    {
        using T [[maybe_unused]] = M2Array_unsignedchar;
        self->m_offset = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(data));
    }

    // M2Array<M2Array<unsigned char>>::Relocate, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2Array_M2Array_Relocate(M2Array_M2Array_unsignedchar* self, const void * base)
    {
        using T [[maybe_unused]] = M2Array_unsignedchar;
        M2Array_M2Array_Set(self, self->m_count ? reinterpret_cast<const M2Array_unsignedchar*>(static_cast<const uint8_t*>(base) + self->m_offset) : nullptr);
    }

    // M2Array<unsigned char>::Set, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2Array_unsigned_char_Set(M2Array_unsignedchar* self, const unsigned char * data)
    {
        using T [[maybe_unused]] = unsigned char;
        self->m_offset = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(data));
    }

    // M2Array<unsigned char>::Relocate, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2Array_unsigned_char_Relocate(M2Array_unsignedchar* self, const void * base)
    {
        using T [[maybe_unused]] = unsigned char;
        M2Array_unsigned_char_Set(self, self->m_count ? reinterpret_cast<const T*>(static_cast<const uint8_t*>(base) + self->m_offset) : nullptr);
    }

    // M2Array<M2Array<unsigned char>>::Data, inlined in Wow.exe: a function of its own here.
    static M2Array_unsignedchar * __cdecl M2Array_M2Array_Data(M2Array_M2Array_unsignedchar* self)
    {
        using T [[maybe_unused]] = M2Array_unsignedchar;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Array<unsigned char>>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Array_unsignedchar & __cdecl M2Array_M2Array_operator(M2Array_M2Array_unsignedchar* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Array_unsignedchar;
        return M2Array_M2Array_Data(const_cast<M2Array_M2Array_unsignedchar*>(self))[index];
    }

    // M2Init, inlined in Wow.exe: a function of its own here.
    static int32_t __cdecl M2Init(uint8_t * base, uint32_t size, const M2Data & data, M2Track_unsignedchar & track)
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
                        M2Array_unsigned_char_Relocate(&(M2Array_M2Array_operator(&(track.m_sequenceKeys), i)), base);
                    }
                }
            } else if (!stock::M2Init_008370A0(base, size, data, track.m_sequenceKeys)) {
                return 0;
            }
        } else {
            if (stock::s_sequenceIndex < track.m_sequenceTimes.m_count) {
                M2Array_unsigned_int_Relocate(&(M2Array_M2Array_operator(&(track.m_sequenceTimes), stock::s_sequenceIndex)), stock::s_sequenceData);
            }

            if (stock::s_sequenceIndex < track.m_sequenceKeys.m_count) {
                M2Array_unsigned_char_Relocate(&(M2Array_M2Array_operator(&(track.m_sequenceKeys), stock::s_sequenceIndex)), stock::s_sequenceData);
            }
        }

        return 1;
    }

    // M2Init, inlined in Wow.exe: a function of its own here.
    static int32_t __cdecl M2Init(uint8_t * base, uint32_t size, const M2Data & data, M2Particle & particle)
    {
        return stock::M2Init_00835B80(base, size, data, particle.m_geometryMdl) && stock::M2Init_00835B80(base, size, data, particle.m_recursionMdl) && M2Init(base, size, data, particle.m_speedTrack) && M2Init(base, size, data, particle.m_variationTrack) && M2Init(base, size, data, particle.m_latitudeTrack) && M2Init(base, size, data, particle.m_longitudeTrack) && M2Init(base, size, data, particle.m_gravityTrack) && M2Init(base, size, data, particle.m_lifeTrack) && M2Init(base, size, data, particle.m_emissionRateTrack) && M2Init(base, size, data, particle.m_widthTrack) && M2Init(base, size, data, particle.m_lengthTrack) && M2Init(base, size, data, particle.m_zsourceTrack) && stock::M2Init_00835DF0(base, size, data, particle.m_colorTrack.m_times) && stock::M2Init_00835BD0(base, size, data, particle.m_colorTrack.m_values) && stock::M2Init_00835DF0(base, size, data, particle.m_alphaTrack.m_times) && stock::M2Init_00835DF0(base, size, data, particle.m_alphaTrack.m_values) && stock::M2Init_00835DF0(base, size, data, particle.m_scaleTrack.m_times) && stock::M2Init_00835E40(base, size, data, particle.m_scaleTrack.m_values) && stock::M2Init_00835DF0(base, size, data, particle.m_headCellTrack.m_times) && stock::M2Init_00835DF0_2(base, size, data, particle.m_headCellTrack.m_values) && stock::M2Init_00835DF0(base, size, data, particle.m_tailCellTrack.m_times) && stock::M2Init_00835DF0_2(base, size, data, particle.m_tailCellTrack.m_values) && stock::M2Init_00835BD0(base, size, data, particle.m_spline) && M2Init(base, size, data, particle.m_visibilityTrack);
    }

    // M2Array<M2Particle>::Data, inlined in Wow.exe: a function of its own here.
    static M2Particle * __cdecl M2Array_M2Particle_Data(M2Array_M2Particle* self)
    {
        using T [[maybe_unused]] = M2Particle;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Particle>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Particle & __cdecl M2Array_M2Particle_operator(M2Array_M2Particle* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Particle;
        return M2Array_M2Particle_Data(const_cast<M2Array_M2Particle*>(self))[index];
    }

    // M2Init<M2Particle>, Wow.exe 0x0083AF90 (cdecl).
    int32_t __cdecl M2Init_StridedParticles(uint8_t * base, uint32_t size, const M2Data & data, M2Array_M2Particle & array,
                                            uint32_t stride)
    {
        if (stock::s_sequenceIndex == 0xFFFFFFFF) {
            if (array.m_offset > size || (size - array.m_offset) / stride < array.m_count) {
                return 0;
            }

            M2Array_M2Particle_Relocate(&(array), base);
        }

        for (uint32_t i = 0; i < array.m_count; i++) {
            M2Particle& particle = *reinterpret_cast<M2Particle*>(reinterpret_cast<uint8_t*>(M2Array_M2Particle_Data(&(array))) + stride * i);

            if (!M2Init(base, size, data, particle)) {
                return 0;
            }
        }

        return 1;
    }
}
