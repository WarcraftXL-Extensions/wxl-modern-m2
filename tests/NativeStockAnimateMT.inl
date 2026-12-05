// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's model animation: CM2Model::AnimateMT through Wow.exe's entry point on an invented model, its
// own function, then the native laid over it, from the same arena and under the same x87 control word: the model, its
// loops, its bone states and matrices (the pattern past them included), its colour, weight, light, camera and ribbon
// states, and what the recorders saw (the seven track evaluators, the texture transforms, the particles and the
// attached models), byte for byte. The matrix functions are Wow.exe's own. This part lays the recorders, the invented
// model and one run; NativeStockAnimateMTCases.inl runs the cases.

#pragma once

    // ---- recorders ----

    uint8_t g_shownWrite = 1;                     // the value a visibility evaluation writes
    std::map<const void*, float> g_floatWrites;   // the value a float evaluation writes into these states

    uint32_t ArenaOffsetOf(const void* p)
    {
        return g_named && g_named->arena.Holds(p) ? static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p) - reinterpret_cast<uintptr_t>(g_named->arena.Base()))
                                                  : 0u;
    }

    bool InModelBones(const void* p)
    {
        if (!g_named || !g_named->model->m_bones)
            return false;
        const auto at = reinterpret_cast<uintptr_t>(p), first = reinterpret_cast<uintptr_t>(g_named->model->m_bones);
        return at >= first && at < first + sizeof(M2ModelBone) * g_named->data->m_bones.m_count;
    }

    /// The value an evaluation writes: the bones' tracks the rotation, scale and translation the cases are made for,
    /// any other state a value its place in the arena gives.
    template <class Value>
    Value WrittenValue(uint32_t at, const Value& fallback, bool bone)
    {
        Value v{};
        if constexpr (std::is_same_v<Value, C4Quaternion>)
            v = {0.18257419f, 0.36514837f, 0.54772256f, 0.73029674f}; // (1, 2, 3, 4) / sqrt(30)
        else if constexpr (std::is_same_v<Value, C3Vector>)
        {
            if (bone)
                v = fallback.x == 1.0f ? C3Vector{1.5f, 0.5f, 2.0f} : C3Vector{1.0f, 2.0f, 3.0f};
            else
                v = {0.125f * static_cast<float>(at % 11), 0.5f, -0.25f * static_cast<float>(at % 7)};
        }
        else if constexpr (std::is_same_v<Value, float>)
            v = 0.25f * static_cast<float>(at % 13 + 1);
        else if constexpr (std::is_same_v<Value, uint8_t>)
            v = g_shownWrite;
        else
            v = static_cast<Value>(at);
        return v;
    }

    /// A track evaluator of the client (cdecl, five arguments): its call noted, its state written.
    template <int Kind, class Value>
    void __cdecl RecordAnimTrack(CM2Model* m, M2ModelBone* bone, const void* track, void* state, const Value* fallback)
    {
        static constexpr const char* kKinds[] = {"vector", "fixed16", "float", "byte", "short", "spline-vector", "spline-float", "rotation"};
        Note("%s %s %s %s %s %s", kKinds[Kind], Name(m).c_str(), Name(bone).c_str(), Name(track).c_str(), Name(state).c_str(),
             Hex(fallback, sizeof(Value)).c_str());
        const uint32_t at = ArenaOffsetOf(state);
        const uint32_t keys[2] = {at, at ^ 0x5A5Au};
        Value v = WrittenValue(at, *fallback, InModelBones(state));
        if constexpr (std::is_same_v<Value, float>)
            if (const auto it = g_floatWrites.find(state); it != g_floatWrites.end())
                v = it->second;
        std::memcpy(state, keys, sizeof keys);
        std::memcpy(static_cast<uint8_t*>(state) + sizeof keys, &v, sizeof v);
    }

    /// One of the model's own steps (texture transforms, particles, attachments): the model's stamp and flags as it is called.
    template <int Step>
    void __fastcall RecordModelStep(CM2Model* m, void*)
    {
        static constexpr const char* kSteps[] = {"texture transforms", "particles", "attachments"};
        Note("%s %s stamp %u flags %08X", kSteps[Step], Name(m).c_str(), m->m_frameStamp, m->m_fFlags);
    }

    const Native kAnimateRecorders[] = {
        {off::M2AnimateTrack_C3Vector_C3Vector, reinterpret_cast<const void*>(&RecordAnimTrack<0, C3Vector>)},
        {off::M2AnimateTrack_fixed16_float, reinterpret_cast<const void*>(&RecordAnimTrack<1, float>)},
        {off::M2AnimateTrack_float_float, reinterpret_cast<const void*>(&RecordAnimTrack<2, float>)},
        {off::M2AnimateTrack_uint8_t_uint8_t, reinterpret_cast<const void*>(&RecordAnimTrack<3, uint8_t>)},
        {off::M2AnimateTrack_uint16_t_uint16_t, reinterpret_cast<const void*>(&RecordAnimTrack<4, uint16_t>)},
        {off::M2AnimateSplineTrack_M2SplineKey_C3Vector_C3Vector, reinterpret_cast<const void*>(&RecordAnimTrack<5, C3Vector>)},
        {off::M2AnimateSplineTrack_M2SplineKey_float_float, reinterpret_cast<const void*>(&RecordAnimTrack<6, float>)},
        {off::M2AnimateTrack_M2CompQuat_C4Quaternion, reinterpret_cast<const void*>(&RecordAnimTrack<7, C4Quaternion>)},
        {off::CM2Model::AnimateTextureTransformsMT, reinterpret_cast<const void*>(&RecordModelStep<0>)},
        {off::CM2Model::AnimateParticlesMT, reinterpret_cast<const void*>(&RecordModelStep<1>)},
        {off::CM2Model::AnimateAttachmentsMT, reinterpret_cast<const void*>(&RecordModelStep<2>)},
    };

    // ---- the invented model ----

    constexpr uint32_t kAnimBones = 24, kAnimColors = 5, kAnimLights = 5, kAnimCameras = 2, kAnimRibbons = 3;
    const float kAnimNaN = std::numeric_limits<float>::quiet_NaN();

    /// A track's sequences and keys: 0 none; 1, 2, 3 one sequence of 0, 1, 2 keys; 4 two sequences.
    template <class Track>
    void TrackOf(Invented& m, Track& t, uint32_t kind)
    {
        static constexpr uint32_t kSequences[] = {0, 1, 1, 1, 2}, kKeys[] = {0, 0, 1, 2, 2};
        m.Keys(t, kSequences[kind % 5], kKeys[kind % 5]);
    }

    template <class T, class Array>
    T* RecordsOf(Invented& m, Array& array, uint32_t count)
    {
        T* first = m.arena.New<T>(count + 1);
        array.m_count = count;
        array.m_offset = AddressOf(first);
        return first;
    }

    struct SeqSetup
    {
        uint16_t index;
        uint32_t start, end;
        float speed;
        uint32_t offset;
    };
    // Scene time 4321. Sequences: 0 flags 0, 1 flags 0x1, 2 flags 0x80, 3 flags 0x81 (1000 each); 4 flags 0 and 5 flags
    // 0x81 (duration 0).
    const SeqSetup kSeqs[] = {
        {0, 1000, 0, 1.0f, 0},               // 0 looping
        {1, 4000, 4300, 0.5f, 0},            // 1 bounded, over
        {1, 5000, 6000, 1.0f, 7},            // 2 bounded, not started
        {4, 4000, 9000, 1.0f, 0},            // 3 duration 0
        {0, 3320, 0, 0.5f, 0},               // 4 1001 at half speed: 500
        {0, 3318, 0, 0.5f, 0},               // 5 1003 at half speed: 502
        {0, 1, 0, 1.3f, 0xFFFFFFF0},         // 6
        {0, 4000, 0, -1.0f, 0},              // 7 backwards
        {0, 4000, 0, kAnimNaN, 0xFFFFFFF0},      // 8 not a number
        {3, 4000, 4100, 1.0f, 0xFFFFFFF0},   // 9 over, negative: 0
        {2, 4000, 4200, 1.0f, 0},            // 10 bounded as a secondary only
        {1, 0, 4000, 1.0f, 0},               // 11 over past its duration
        {0, 0, 0, 1e30f, 5},                 // 12 past 64 bits
        {5, 4000, 4100, 1.0f, 0},            // 13 bounded, over, duration 0
        {5, 4000, 9000, 1.0f, 3},            // 14 bounded, running, duration 0
    };

    struct BlendSetup
    {
        uint32_t end;
        float inverse, weight;
    };
    const BlendSetup kBlends[] = {
        {4000, 1.0f / 300.0f, 1.0f},    // 0 over: the secondary ends
        {4500, 1.0f / 300.0f, 1.0f},    // 1 within
        {4400, 0.0f, 1.0f},             // 2 t 0
        {4400, -1.0f, -1.0f},           // 3 t below 0, weight -1: -0
        {4400, kAnimNaN, 0.5f},             // 4 not a number
        {4900, 1.0f / 300.0f, 0.5f},    // 5 t past 1
        {4400, 1.0f / 300.0f, -1.0f},   // 6
        {4321, 1.0f / 300.0f, 1.0f},    // 7 nothing left
        {4400, 1.0f / 300.0f, 1.0f},    // 8
        {4400, -1.0f, std::numeric_limits<float>::infinity()}, // 9 t below 0, infinite weight: NaN
    };

    struct BoneRow
    {
        uint32_t recordFlags, stateFlags;
        uint16_t parent;
        uint8_t rotation, scale, translation;
        int8_t primary, secondary, blend;
        bool procedural;
    };
    constexpr uint16_t kRoot = 0xFFFF, kOutside = kAnimBones;
    const BoneRow kBoneRows[kAnimBones] = {
        {0x000, 0x000, kRoot, 4, 4, 4, 0, 4, 1, false},
        {0x200, 0x000, 0, 2, 2, 2, 1, -1, 8, false},
        {0x200, 0x001, 1, 3, 1, 3, -1, 10, 5, false},
        {0x202, 0x000, 0, 4, 0, 0, 2, 3, 2, false},
        {0x200, 0x004, 2, 0, 4, 4, 4, 5, 3, false},
        {0x206, 0x000, 3, 1, 3, 2, 5, 6, 4, false},
        {0x007, 0x000, 4, 0, 0, 0, 6, -1, 0, false},
        {0x203, 0x000, 9, 4, 2, 1, 7, 8, 6, false},          // a later parent: its former frame
        {0x208, 0x000, 0, 4, 4, 4, 8, 9, 7, false},          // spherical, animated
        {0x008, 0x000, 0, 0, 0, 0, 9, 13, 9, false},         // spherical, not animated
        {0x210, 0x000, 1, 4, 0, 4, 11, 0, 1, false},
        {0x020, 0x000, 0, 0, 0, 0, 12, 14, 1, false},
        {0x240, 0x000, 0, 2, 3, 4, 0, 1, 5, false},
        {0x218, 0x000, 0, 4, 4, 4, 0, 0, 8, false},          // several billboards; equal times
        {0x080, 0x000, 0, 4, 4, 4, 3, -1, 0, true},          // procedural
        {0x080, 0x000, 0, 4, 4, 4, -1, -1, 0, false},        // procedural flag, no matrix
        {0x000, 0x200, kRoot, 4, 4, 4, 0, 2, 1, false},
        {0x400, 0x000, 0, 0, 0, 0, -1, -1, 0, false},        // physics flag (physics off)
        {0x200, 0x000, kOutside, 4, 4, 4, -1, -1, 0, false}, // parent past the array: bone 0's sequences
        {0x007, 0x000, kOutside, 0, 0, 0, -1, -1, 0, false}, // the pattern past the matrices, its parts dropped
        {0x204, 0x000, 0, 4, 4, 4, 0, 0, 8, false},
        {0x207, 0x000, kRoot, 4, 4, 4, 12, -1, 0, false},    // parts dropped of no parent: nothing
        {0x200, 0x000, 0, 4, 4, 4, 13, 10, 9, false},
        {0x260, 0x000, 0, 2, 2, 2, 14, 0, 1, false},
    };

    void SetSequence(M2ModelBoneSeq& s, int8_t setup)
    {
        if (setup < 0)
        {
            s.m_sequenceIndex = 0xFFFF;
            s.m_currentTime = 77;
            s.m_animIndex = 3;
            return;
        }
        const SeqSetup& q = kSeqs[setup];
        s.m_sequenceIndex = q.index;
        s.m_startTime = q.start;
        s.m_endTime = q.end;
        s.m_speed = q.speed;
        s.m_startOffset = q.offset;
    }

    void ViewMatrix(C44Matrix& v)
    {
        const float r[16] = {1.2f, 1.6f, 0.0f, 0.0f, -1.6f, 1.2f, 0.0f, 0.0f, 0.0f, 0.0f, 2.0f, 0.0f, 3.0f, -4.0f, 5.0f, 1.0f};
        std::memcpy(&v, r, sizeof r);
    }

    /// Everything AnimateMT reads, laid in the model's arena: loops, sequences, bones and their matrices (one more, a
    /// pattern), colours, weights, a texture transform, lights, cameras, ribbons and the scene's stamps. Returns a model
    /// of the same arena a case may attach it to (m_attachParent is left null).
    CM2Model* AnimatedModel(Invented& m)
    {
        M2Data* d = m.data;
        CM2Model* model = m.model;
        model->m_scene->m_frameStamp = 7;
        model->m_frameStamp = 6;
        model->m_attachmentId = 3;
        model->m_fadeAlpha = 0.5f;
        model->m_baseAlpha = 0.8f;
        model->m_diffuseTintR = 0.9f, model->m_diffuseTintG = 1.1f, model->m_diffuseTintB = 0.3f;
        model->m_emissiveTintR = 0.05f, model->m_emissiveTintG = 0.15f, model->m_emissiveTintB = 0.7f;
        model->m_loopOrigin = 21;
        Matrix(model->m_worldTransform, 1.1f);

        M2Loop* loops = RecordsOf<M2Loop>(m, d->m_loops, 3);
        loops[0].m_length = 0, loops[1].m_length = 7, loops[2].m_length = 1000;
        model->m_loops = m.arena.New<int32_t>(4);

        M2Sequence* sequences = RecordsOf<M2Sequence>(m, d->m_sequences, 6);
        const uint32_t sequenceFlags[] = {0, 0x1, 0x80, 0x81, 0, 0x81}, durations[] = {1000, 1000, 1000, 1000, 0, 0};
        for (uint32_t s = 0; s < 6; ++s)
            sequences[s].m_flags = sequenceFlags[s], sequences[s].m_duration = durations[s];

        M2CompBone* records = RecordsOf<M2CompBone>(m, d->m_bones, kAnimBones);
        model->m_bones = m.arena.New<M2ModelBone>(kAnimBones);
        model->m_boneMatrices = m.arena.New<C44Matrix>(kAnimBones + 1);
        C44Matrix* procedural = m.arena.New<C44Matrix>();
        Matrix(*procedural, 0.9f);
        for (uint32_t i = 0; i < kAnimBones; ++i)
        {
            const BoneRow& row = kBoneRows[i];
            M2CompBone& r = records[i];
            M2ModelBone& b = model->m_bones[i];
            r.m_flags = row.recordFlags;
            r.m_parentIndex = row.parent;
            r.m_pivot = {0.25f * static_cast<float>(i), -0.125f * static_cast<float>(i), 0.5f + 0.0625f * static_cast<float>(i)};
            TrackOf(m, r.m_rotationTrack, row.rotation);
            TrackOf(m, r.m_scaleTrack, row.scale);
            TrackOf(m, r.m_translationTrack, row.translation);
            b.m_flags = row.stateFlags;
            b.m_rotation.m_currentValue = {0.0f, 0.6f, 0.0f, 0.8f}; // the former frame's
            b.m_scale.m_currentValue = {1.25f, 1.0f, 0.75f};
            b.m_translation.m_currentValue = {-0.5f, 0.25f, 0.125f};
            SetSequence(b.m_sequence, row.primary);
            SetSequence(b.m_secondarySequence, row.secondary);
            const BlendSetup& blend = kBlends[row.blend];
            b.m_blendEndTime = blend.end, b.m_invBlendDuration = blend.inverse, b.m_blendWeightMax = blend.weight;
            b.m_blendFactor = 0.03125f * static_cast<float>(i);
            b.m_proceduralTransform = row.procedural ? procedural : nullptr;
            Matrix(model->m_boneMatrices[i], 1.0f + 0.01f * static_cast<float>(i));
        }
        Matrix(model->m_boneMatrices[kAnimBones], 0.6f); // the pattern past the bones' matrices
        model->m_boneMatrices[kAnimBones].a3 = 0.375f;

        M2Color* colors = RecordsOf<M2Color>(m, d->m_colors, kAnimColors);
        M2TextureWeight* weights = RecordsOf<M2TextureWeight>(m, d->m_textureWeights, kAnimColors);
        model->m_colors = m.arena.New<M2ModelColor>(kAnimColors);
        model->m_textureWeights = m.arena.New<M2ModelTrack_float>(kAnimColors);
        for (uint32_t i = 0; i < kAnimColors; ++i)
        {
            TrackOf(m, colors[i].m_color, i);
            TrackOf(m, colors[i].m_alpha, i + 2);
            TrackOf(m, weights[i].m_weight, i + 1);
        }
        RecordsOf<uint8_t>(m, d->m_textureTransforms, 1);
        model->m_textureTransforms = m.arena.New<M2ModelTextureTransform>(1);

        // Lights: type, bone, enabled, the visibility before the run, then the kinds of the visibility, ambient colour,
        // ambient intensity, diffuse colour, diffuse intensity tracks.
        struct LightRow { uint16_t type, bone; uint32_t enabled; uint8_t shown; uint8_t kinds[5]; };
        const LightRow lightRows[kAnimLights] = {
            {0, 1, 1, 1, {4, 4, 4, 4, 4}},
            {1, 2, 0, 1, {4, 4, 0, 4, 0}}, // disabled; colours animated, intensities not
            {1, 0, 1, 0, {0, 0, 4, 0, 4}}, // no visibility track; intensities animated, colours not
            {0, 5, 1, 1, {2, 3, 3, 3, 3}},
            {1, 3, 1, 1, {1, 2, 1, 2, 1}},
        };
        M2Light* lights = RecordsOf<M2Light>(m, d->m_lights, kAnimLights);
        model->m_lights = m.arena.New<M2ModelLight>(kAnimLights);
        for (uint32_t i = 0; i < kAnimLights; ++i)
        {
            const LightRow& row = lightRows[i];
            M2Light& l = lights[i];
            M2ModelLight& s = model->m_lights[i];
            l.m_type = row.type, l.m_bone = row.bone;
            TrackOf(m, l.m_visibility, row.kinds[0]);
            TrackOf(m, l.m_ambientColor, row.kinds[1]);
            TrackOf(m, l.m_ambientIntensity, row.kinds[2]);
            TrackOf(m, l.m_diffuseColor, row.kinds[3]);
            TrackOf(m, l.m_diffuseIntensity, row.kinds[4]);
            TrackOf(m, l.m_attenuationStart, 4);
            TrackOf(m, l.m_attenuationEnd, 4);
            s.m_enabled = row.enabled;
            s.m_visibilityTrack.m_currentValue = row.shown;
            s.m_ambientIntensityTrack.m_currentValue = 0.375f;
            s.m_diffuseIntensityTrack.m_currentValue = 1.5f;
            s.m_ambientColorTrack.m_currentValue = {0.5f, 0.25f, 0.125f};
            s.m_diffuseColorTrack.m_currentValue = {1.0f, 0.5f, 0.75f};
            s.m_light.m_constantAttenuation = 0.0f, s.m_light.m_linearAttenuation = 0.7f, s.m_light.m_quadraticAttenuation = 0.03f;
        }

        M2Camera* cameras = RecordsOf<M2Camera>(m, d->m_cameras, kAnimCameras);
        model->m_cameras = m.arena.New<M2ModelCamera>(kAnimCameras);
        for (uint32_t i = 0; i < kAnimCameras; ++i)
        {
            TrackOf(m, cameras[i].m_positions, 4 - i);
            TrackOf(m, cameras[i].m_targetPositions, 3 + i);
            TrackOf(m, cameras[i].m_roll, 2 * i);
        }

        const uint16_t ribbonBones[kAnimRibbons] = {0, 4, 7};
        M2Ribbon* ribbons = RecordsOf<M2Ribbon>(m, d->m_ribbons, kAnimRibbons);
        model->m_ribbons = m.arena.New<M2ModelRibbon>(kAnimRibbons);
        for (uint32_t i = 0; i < kAnimRibbons; ++i)
        {
            M2Ribbon& r = ribbons[i];
            r.m_boneIndex = ribbonBones[i];
            TrackOf(m, r.m_visibilityTrack, i + 2);
            TrackOf(m, r.m_colorTrack, i + 3);
            TrackOf(m, r.m_alphaTrack, i + 4);
            TrackOf(m, r.m_heightAboveTrack, i);
            TrackOf(m, r.m_heightBelowTrack, i + 1);
            TrackOf(m, r.m_textureSlotTrack, 4 - i);
        }

        CM2Model* parent = m.arena.New<CM2Model>();
        parent->m_frameOfReference = m.arena.New<C44Matrix>();
        parent->m_scaleSq = 3.5f;
        return parent;
    }

    // ---- runs ----

    using ModelAnimateFn = void(__fastcall*)(CM2Model*, void*, const C44Matrix*, const C3Vector&, const C3Vector&, float, float);

    struct AnimateInputs
    {
        C3Vector diffuse = {0.5f, 0.25f, 2.0f}, emissive = {0.1f, 0.2f, 0.3f};
        float alpha = 0.75f, alpha2 = 0.5f;
        uint8_t shown = 1;
    };

    /// Each state of the model as a line, then the run's raw arena.
    struct AnimateRun
    {
        std::vector<std::string> lines;
        std::vector<uint8_t> arena;
    };

    AnimateRun Animate(Invented& m, const std::vector<uint8_t>& start, bool native, const C44Matrix& view, const AnimateInputs& in)
    {
        m.arena.Restore(start);
        g_partCalls.clear();
        g_named = &m;
        g_shownWrite = in.shown;
        Through<ModelAnimateFn>(off::CM2Model::AnimateMT,
                                native ? reinterpret_cast<const void*>(&wxl_modern_m2::native::CM2Model_AnimateMT) : nullptr, m.model,
                                nullptr, &view, in.diffuse, in.emissive, in.alpha, in.alpha2);
        const CM2Model* model = m.model;
        Note("model %s", Hex(model, sizeof(CM2Model)).c_str());
        Note("loops %s", Hex(model->m_loops, 4 * m.data->m_loops.m_count).c_str());
        for (uint32_t i = 0; i < m.data->m_bones.m_count; ++i)
            Note("bone %u %s", i, Hex(&model->m_bones[i], sizeof(M2ModelBone)).c_str());
        for (uint32_t i = 0; i <= m.data->m_bones.m_count; ++i)
            Note("matrix %u %s", i, Hex(&model->m_boneMatrices[i], sizeof(C44Matrix)).c_str());
        for (uint32_t i = 0; i < m.data->m_colors.m_count; ++i)
            Note("color %u %s", i, Hex(&model->m_colors[i], sizeof(M2ModelColor)).c_str());
        for (uint32_t i = 0; i < m.data->m_textureWeights.m_count; ++i)
            Note("weight %u %s", i, Hex(&model->m_textureWeights[i], sizeof(M2ModelTrack_float)).c_str());
        for (uint32_t i = 0; i < m.data->m_lights.m_count; ++i)
            Note("light %u %s", i, Hex(&model->m_lights[i], sizeof(M2ModelLight)).c_str());
        for (uint32_t i = 0; i < m.data->m_cameras.m_count; ++i)
            Note("camera %u %s", i, Hex(&model->m_cameras[i], sizeof(M2ModelCamera)).c_str());
        for (uint32_t i = 0; i < m.data->m_ribbons.m_count; ++i)
            Note("ribbon %u %s", i, Hex(&model->m_ribbons[i], sizeof(M2ModelRibbon)).c_str());
        g_named = nullptr;
        return {g_partCalls, m.arena.Save()};
    }

    /// The 32-bit words two runs wrote differently in the model and its bone states and matrices, with their ulp distance.
    void UlpReport(const Invented& m, const AnimateRun& a, const AnimateRun& b)
    {
        auto words = [&](const char* what, const void* p, size_t size) {
            const uint32_t at = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p) - reinterpret_cast<uintptr_t>(m.arena.Base()));
            for (uint32_t w = 0; w + 4 <= size; w += 4)
            {
                float x, y;
                std::memcpy(&x, a.arena.data() + at + w, 4);
                std::memcpy(&y, b.arena.data() + at + w, 4);
                if (Bits(x) != Bits(y))
                    std::printf("    %s +%X: Wow.exe %08X, native %08X (%d ulp)\n", what, w, Bits(x), Bits(y), UlpDistance(x, y));
            }
        };
        words("model", m.model, sizeof(CM2Model));
        words("bones", m.model->m_bones, sizeof(M2ModelBone) * m.data->m_bones.m_count);
        words("matrices", m.model->m_boneMatrices, sizeof(C44Matrix) * (m.data->m_bones.m_count + 1));
    }
