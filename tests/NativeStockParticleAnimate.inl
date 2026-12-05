// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's particle animation, on invented models through Wow.exe's entry points (its own function,
// then the native laid over it): CM2Model::AnimateParticlesMT's track evaluations, states and model flags, and
// CM2Model::AnimateParticleST's emitter writes, placement matrix (bit for bit), update and particle models; then what
// a newer model's records, emitters and extras give the natives alone. The emitters, the track evaluation and the
// emitter's own calls are recorders; the matrix products are Wow.exe's.

#pragma once

    const Invented* g_named = nullptr; // the model whose addresses the recorders name

    /// An address as two runs compare it: a record's field (its index, the offset in it), an offset in the model's arena,
    /// or itself. Records at either stride name alike.
    std::string Name(const void* p)
    {
        char s[48];
        const auto at = reinterpret_cast<uintptr_t>(p);
        if (g_named)
        {
            const uintptr_t records = g_named->data->m_particles.m_offset;
            if (at >= records && at < records + g_named->stride * g_named->data->m_particles.m_count)
                return std::snprintf(s, sizeof s, "rec%u+%X", static_cast<uint32_t>((at - records) / g_named->stride),
                                     static_cast<uint32_t>((at - records) % g_named->stride)), s;
            if (g_named->arena.Holds(p))
                return std::snprintf(s, sizeof s, "@%X", static_cast<uint32_t>(at - reinterpret_cast<uintptr_t>(g_named->arena.Base()))), s;
        }
        return std::snprintf(s, sizeof s, "%p", p), s;
    }

    std::string Hex(const void* p, size_t n)
    {
        static const char kDigits[] = "0123456789ABCDEF";
        std::string s;
        for (size_t i = 0; i < n; ++i)
            s += kDigits[static_cast<const uint8_t*>(p)[i] >> 4], s += kDigits[static_cast<const uint8_t*>(p)[i] & 15];
        return s;
    }

    std::vector<M2Track_float*> FloatTracks(M2Particle& p)
    {
        return {&p.m_speedTrack, &p.m_variationTrack, &p.m_latitudeTrack, &p.m_longitudeTrack, &p.m_gravityTrack,
                &p.m_lifeTrack, &p.m_emissionRateTrack, &p.m_widthTrack, &p.m_lengthTrack, &p.m_zsourceTrack};
    }

    std::vector<M2ModelTrack_float*> FloatStates(M2ModelParticle& s)
    {
        return {&s.m_speedTrack, &s.m_variationTrack, &s.m_latitudeTrack, &s.m_longitudeTrack, &s.m_gravityTrack,
                &s.m_lifeTrack, &s.m_emissionRateTrack, &s.m_widthTrack, &s.m_lengthTrack, &s.m_zsourceTrack};
    }

    /// Two runs' lines side by side.
    void Differ(const char* what, const std::vector<std::string>& a, const std::vector<std::string>& b)
    {
        std::printf("  %s differ:\n", what);
        for (size_t i = 0; i < std::max(a.size(), b.size()); ++i)
            if (i >= a.size() || i >= b.size() || a[i] != b[i])
                std::printf("    %s | %s\n", i < a.size() ? a[i].c_str() : "", i < b.size() ? b[i].c_str() : "");
    }

    // ---- CM2Model::AnimateParticlesMT ----

    std::map<const void*, uint8_t> g_visibility; // the value a state's visibility takes when evaluated
    std::map<const void*, int32_t> g_live;       // what HasLiveParticles says of an emitter

    void __cdecl RecordByteTrack(CM2Model* m, M2ModelBone* bone, const M2Track_unsignedchar* track, M2ModelTrack_unsignedchar* state,
                                 const uint8_t* fallback)
    {
        Note("visibility %s %s %s %s %02X", Name(m).c_str(), Name(bone).c_str(), Name(track).c_str(), Name(state).c_str(), *fallback);
        state->m_currentValue = g_visibility[state];
    }
    void __cdecl RecordFloatTrack(CM2Model* m, M2ModelBone* bone, const M2Track_float* track, M2ModelTrack_float* state, const float* fallback)
    {
        Note("track %s %s %s %s %08X", Name(m).c_str(), Name(bone).c_str(), Name(track).c_str(), Name(state).c_str(), Bits(*fallback));
        state->m_currentValue += 1.0f;
    }
    int32_t __fastcall RecordLive(CParticleEmitter2* e, void*)
    {
        Note("live %s", Name(e).c_str());
        return g_live[e];
    }

    using AnimateMTFn = void(__fastcall*)(CM2Model*, void*);

    /// Six particles of the kinds the evaluation tells apart, on bones 0 to 2.
    void ParticlesToAnimate(Invented& m)
    {
        m.model->m_bones = m.arena.New<M2ModelBone>(3);
        struct Kind
        {
            uint32_t visibility[2], tracks[2]; // sequences, keys
            uint32_t emitterFlags, recordFlags;
            uint8_t shown;                     // the state's visibility before the run
        };
        const Kind kinds[] = {
            {{2, 2}, {2, 2}, 0x2, 0, 0},        // everything animated
            {{1, 1}, {1, 1}, 0x0, 0, 0},        // one key: the first pass only; disabled
            {{1, 2}, {1, 2}, 0x2, 0x100000, 0}, // one sequence of two keys; a refraction particle of the client's
            {{0, 0}, {0, 0}, 0x2, 0, 1},        // nothing animated, shown
            {{2, 1}, {0, 0}, 0x3, 0, 0},        // tracks of 0, 1 and 2 sequences of 1 and 2 keys, below
            {{1, 2}, {2, 1}, 0x0, 0x8000, 1},
        };
        for (uint32_t i = 0; i < 6; ++i)
        {
            const Kind& k = kinds[i];
            M2Particle& r = m.Record(i);
            r.m_flags = k.recordFlags;
            r.m_boneIndex = static_cast<uint16_t>(i % 3);
            m.Keys(r.m_visibilityTrack, k.visibility[0], k.visibility[1]);
            uint32_t t = 0;
            for (M2Track_float* track : FloatTracks(r))
            {
                i == 4 ? m.Keys(*track, t % 3, 1 + t / 5) : m.Keys(*track, k.tracks[0], k.tracks[1]);
                FloatStates(m.model->m_particles[i])[t]->m_currentValue = static_cast<float>(10 * i + t);
                ++t;
            }
            m.model->m_particleEmitters[i]->m_flags = k.emitterFlags;
            m.model->m_particles[i].m_visibilityTrack.m_currentValue = k.shown;
        }
    }

    /// The calls, the model's flags and every state after one evaluation, from the arena's `start`.
    std::vector<std::string> Evaluate(Invented& m, const std::vector<uint8_t>& start, bool native)
    {
        m.arena.Restore(start);
        g_partCalls.clear();
        g_named = &m;
        Through<AnimateMTFn>(off::CM2Model::AnimateParticlesMT,
                             native ? reinterpret_cast<const void*>(&wxl_modern_m2::native::CM2Model_AnimateParticlesMT) : nullptr,
                             m.model, nullptr);
        Note("flags %08X", m.model->m_fFlags);
        for (uint32_t i = 0; i < m.data->m_particles.m_count; ++i)
            Note("state %u %s", i, Hex(&m.model->m_particles[i], sizeof(M2ModelParticle)).c_str());
        g_named = nullptr;
        return g_partCalls;
    }

    void AnimateMTTests()
    {
        stock::Stub(off::M2AnimateTrack_uint8_t_uint8_t, reinterpret_cast<const void*>(&RecordByteTrack));
        stock::Stub(off::M2AnimateTrack_float_float, reinterpret_cast<const void*>(&RecordFloatTrack));
        stock::Stub(off::CParticleEmitter2::HasLiveParticles, reinterpret_cast<const void*>(&RecordLive));
        Invented m(6, kClientStride);
        ParticlesToAnimate(m);
        const std::vector<uint8_t> unanimated = m.arena.Save();
        auto configure = [](Invented& on, uint32_t pass, uint8_t shown, int32_t live, uint32_t flags) {
            on.model->m_uint90 = pass;
            on.model->m_fFlags = flags;
            for (uint32_t i = 0; i < on.data->m_particles.m_count; ++i)
            {
                g_visibility[&on.model->m_particles[i].m_visibilityTrack] = shown;
                g_live[on.model->m_particleEmitters[i]] = live;
            }
        };
        int same = 0, cases = 0;
        for (uint32_t pass : {0u, 1u})
            for (uint8_t shown : {uint8_t{0}, uint8_t{1}})
                for (int32_t live : {0, 1})
                    for (uint32_t flags : {0x1u, 0x401u})
                    {
                        configure(m, pass, shown, live, flags);
                        const std::vector<uint8_t> start = m.arena.Save();
                        const auto a = Evaluate(m, start, false), b = Evaluate(m, start, true);
                        ++cases;
                        same += a == b;
                        if (a != b)
                            Differ(("particle evaluation, pass " + std::to_string(pass) + " shown " + std::to_string(shown) + " live " +
                                    std::to_string(live) + " flags " + std::to_string(flags)).c_str(), a, b);
                    }
        Check(same == cases, "CM2Model::AnimateParticlesMT: Wow.exe's evaluations, states and model flags, in every case");

        // A newer model's records at 0x1EC: what the client's layout gives (the arenas laid alike).
        Invented newer(6, kNewerStride);
        ParticlesToAnimate(newer);
        m.arena.Restore(unanimated); // the client's layout as the newer one starts, before the runs above
        configure(m, 0, 1, 0, 1);
        configure(newer, 0, 1, 0, 1);
        const auto own = Evaluate(m, m.arena.Save(), true);
        Check(Evaluate(newer, newer.arena.Save(), true) == own, "a newer model's particles evaluated at their 0x1EC stride");

        // A missing emitter (EmitterGuard): not emitting, inactive, logged, nothing evaluated.
        {
            const std::vector<uint8_t> start = newer.arena.Save();
            newer.model->m_particleEmitters[1] = nullptr;
            const long missing = wxl_modern_m2::bind::MissingEmitters();
            const auto lines = Evaluate(newer, newer.arena.Save(), true);
            const bool untouched = std::none_of(lines.begin(), lines.end(), [](const std::string& l) {
                return l.rfind("state", 0) != 0 && l.find("rec1+") != std::string::npos;
            });
            Check(wxl_modern_m2::bind::g_switches.emitterGuard && newer.model->m_particles[1].m_emitting == 0 &&
                      newer.model->m_particles[1].m_active == 0 && wxl_modern_m2::bind::MissingEmitters() == missing + 1 && untouched,
                  "a particle without an emitter left inert and logged, none of its tracks evaluated");
            newer.arena.Restore(start);
        }

        // A newer model's refraction particle (2: visible, enabled) does not emit while RefractionParticles is off; its
        // compressed gravity (0) is animated from the extras' keys.
        wxl_modern_m2::bind::ParticleExtra extra[6] = {};
        extra[0].compressedGravity = true;
        wxl_modern_m2::bind::ModelExtras extras{};
        extras.particles = 6;
        extras.particle = extra;
        newer.Side(&extras);
        wxl_modern_m2::bind::g_switches.refractionParticles = false;
        const auto lines = Evaluate(newer, newer.arena.Save(), true);
        const std::string gravity = Name(&extra[0].gravity);
        const bool fromExtras = std::any_of(lines.begin(), lines.end(), [&](const std::string& l) { return l.find(" " + gravity + " ") != std::string::npos; });
        const bool fromRecord = std::any_of(lines.begin(), lines.end(), [](const std::string& l) { return l.find(" rec0+84 ") != std::string::npos; });
        Check(newer.model->m_particles[2].m_emitting == 0 && m.model->m_particles[2].m_emitting == 1,
              "a newer model's refraction particle not emitting (RefractionParticles off), the client's own emitting");
        Check(fromExtras && !fromRecord, "a newer model's compressed gravity animated from its extras' keys, not the record's");
        stock::Unstub(off::CParticleEmitter2::HasLiveParticles);
        stock::Unstub(off::M2AnimateTrack_float_float);
        stock::Unstub(off::M2AnimateTrack_uint8_t_uint8_t);
    }

    // ---- CM2Model::AnimateParticleST ----

    template <int Entry>
    void __fastcall RecordSetter(CParticleEmitter2* e, void*, float v)
    {
        Note("setter %d %s %08X", Entry, Name(e).c_str(), Bits(v));
    }
    void __fastcall RecordZsource(CParticleEmitter2* e, void*, float v) { Note("zsource %s %08X", Name(e).c_str(), Bits(v)); }
    void __fastcall RecordUpdate(CParticleEmitter2* e, void*, float dt, const C44Matrix& placed, const C3Vector& camera,
                                 const C44Matrix* frame)
    {
        Note("update %s %08X %s %s %s", Name(e).c_str(), Bits(dt), Hex(&placed, sizeof placed).c_str(), Name(&camera).c_str(),
             Name(frame).c_str());
    }
    uint32_t g_particleModels = 0;
    CM2Model* g_children = nullptr; // the models an emitter carries
    uint32_t __fastcall RecordModelCount(CParticleEmitter2* e, void*)
    {
        Note("models %s", Name(e).c_str());
        return g_particleModels;
    }
    CM2Model* __fastcall RecordModelAt(CParticleEmitter2* e, void*, uint32_t& k)
    {
        Note("model %s %u", Name(e).c_str(), k);
        const uint32_t asked = k;
        k = 0xDEAD; // what the caller does with it is its own
        return g_children + asked;
    }
    void __fastcall RecordChildMT(CM2Model* m, void*, const C44Matrix* view, const C3Vector& diffuse, const C3Vector& emissive, float alpha,
                                  float alpha2)
    {
        Note("child animate %s %s %s %s %08X %08X", Name(m).c_str(), Name(view).c_str(), Hex(&diffuse, 12).c_str(), Hex(&emissive, 12).c_str(),
             Bits(alpha), Bits(alpha2));
    }
    void __fastcall RecordChildST(CM2Model* m, void*) { Note("child animate after %s", Name(m).c_str()); }

    using AnimateSTFn = void(__fastcall*)(CM2Model*, void*, float, uint32_t);

    void Matrix(C44Matrix& m, float seed)
    {
        const float v[16] = {0.8f * seed, 0.6f, 0.0f, 0.0f, -0.6f, 0.8f * seed, 0.1f, 0.0f, 0.03125f, -0.1f, 1.1f, 0.0f,
                             1.25f * seed, -2.5f, 3.75f + seed, 1.0f};
        std::memcpy(&m, v, sizeof v);
    }

    /// Four particles to place (bones 1 and 0, positions off the bone): continuous with every track animated, a burst of
    /// two-key tracks, continuous with its source height and width animated, a burst of nothing animated; a scene, a
    /// frame of reference, two particle models.
    void ParticlesToPlace(Invented& m)
    {
        C44Matrix* bones = m.arena.New<C44Matrix>(2);
        Matrix(bones[0], 1.0f), Matrix(bones[1], 0.7f);
        m.model->m_boneMatrices = bones;
        Matrix(m.model->m_scene->m_view, 1.3f);
        Matrix(m.model->m_scene->m_viewInv, 0.9f);
        m.model->m_frameOfReference = m.arena.New<C44Matrix>();
        Matrix(*static_cast<C44Matrix*>(m.model->m_frameOfReference), 0.5f);
        m.model->m_currentLighting = reinterpret_cast<CM2Lighting*>(0x6000);
        m.model->m_diffuseColor = {0.25f, 0.5f, 0.75f};
        m.model->m_emissiveColor = {0.125f, 0.0625f, 1.5f};
        m.model->m_alpha = 0.875f;
        m.children = m.arena.New<CM2Model>(2);
        const uint32_t recordFlags[] = {0, 0x8000, 0, 0x8000};
        const uint32_t sequences[] = {2, 1, 0, 0};
        for (uint32_t i = 0; i < 4; ++i)
        {
            M2Particle& r = m.Record(i);
            r.m_flags = recordFlags[i];
            r.m_boneIndex = static_cast<uint16_t>(i % 2 ? 0 : 1);
            r.m_position = {0.25f * static_cast<float>(i + 1), -1.5f, 2.125f};
            for (M2Track_float* t : FloatTracks(r))
                m.Keys(*t, sequences[i], 2);
            for (uint32_t t = 0; t < 10; ++t)
                FloatStates(m.model->m_particles[i])[t]->m_currentValue = 0.5f + static_cast<float>(10 * i + t);
            m.model->m_particleEmitters[i]->m_flags = 0x2 | (i == 3 ? 0x41 : 0);
        }
        m.Keys(m.Record(2).m_zsourceTrack, 2, 1);
        m.Keys(m.Record(2).m_widthTrack, 1, 2);
    }

    /// Every particle's state set alike.
    void SetStates(Invented& m, uint8_t shown, uint8_t emitting, uint8_t active, float rate)
    {
        for (uint32_t i = 0; i < m.data->m_particles.m_count; ++i)
        {
            M2ModelParticle& s = m.model->m_particles[i];
            s.m_visibilityTrack.m_currentValue = shown;
            s.m_emitting = emitting;
            s.m_active = active;
            s.m_emissionRateTrack.m_currentValue = rate;
            s.m_burstFired = static_cast<uint8_t>(i / 2 % 2);
        }
    }

    /// The calls, the emitters, the states and the particle models' lighting after `frames` frames of every particle
    /// (`between` runs before each frame but the first), from the arena's `start`.
    template <class Between>
    std::vector<std::string> Place(Invented& m, const std::vector<uint8_t>& start, bool native, uint32_t frames, Between between)
    {
        m.arena.Restore(start);
        g_partCalls.clear();
        g_named = &m;
        g_children = m.children;
        for (uint32_t f = 0; f < frames; ++f)
        {
            if (f)
                between(f);
            for (uint32_t i = 0; i < m.data->m_particles.m_count; ++i)
            {
                const size_t first = g_partCalls.size();
                Through<AnimateSTFn>(off::CM2Model::AnimateParticleST,
                                     native ? reinterpret_cast<const void*>(&wxl_modern_m2::native::CM2Model_AnimateParticleST) : nullptr,
                                     m.model, nullptr, 0.033f, i);
                // The emitter's writes before its update are in no set order: compared as a set.
                const auto begin = g_partCalls.begin() + static_cast<ptrdiff_t>(first);
                const auto end = std::find_if(begin, g_partCalls.end(), [](const std::string& l) {
                    return l.rfind("update ", 0) == 0 || l.rfind("models ", 0) == 0;
                });
                std::sort(begin, end);
            }
            for (uint32_t i = 0; i < m.data->m_particles.m_count; ++i)
                if (CParticleEmitter2* e = m.model->m_particleEmitters[i])
                    Note("frame %u emitter %u %s burst %u", f, i, Hex(e, sizeof(CParticleEmitter2)).c_str(), m.model->m_particles[i].m_burstFired);
        }
        for (uint32_t k = 0; k < 2; ++k)
            Note("child %u lighting %p", k, static_cast<const void*>(g_children[k].m_currentLighting));
        g_named = nullptr;
        return g_partCalls;
    }
    std::vector<std::string> Place(Invented& m, const std::vector<uint8_t>& start, bool native)
    {
        return Place(m, start, native, 1, [](uint32_t) {});
    }

    void AnimateSTTests()
    {
        void* const setters[] = {reinterpret_cast<void*>(&RecordSetter<6>), reinterpret_cast<void*>(&RecordSetter<7>),
                                 reinterpret_cast<void*>(&RecordSetter<8>), reinterpret_cast<void*>(&RecordSetter<9>),
                                 reinterpret_cast<void*>(&RecordSetter<10>)};
        std::copy(std::begin(setters), std::end(setters), g_emitterTable + 6);
        const Native recorders[] = {
            {off::CParticleEmitter2::SetZsource, reinterpret_cast<const void*>(&RecordZsource)},
            {off::CParticleEmitter2::Update, reinterpret_cast<const void*>(&RecordUpdate)},
            {off::CParticleEmitter2::GetNumParticleModels, reinterpret_cast<const void*>(&RecordModelCount)},
            {off::CParticleEmitter2::GetParticleModelInternal, reinterpret_cast<const void*>(&RecordModelAt)},
            {off::CM2Model::AnimateMT, reinterpret_cast<const void*>(&RecordChildMT)},
            {off::CM2Model::AnimateST, reinterpret_cast<const void*>(&RecordChildST)},
        };
        Lay(recorders, true);
        const float alphas[] = {-0.5f, 0.3f, 1.0f, 2.0f};
        int same = 0, cases = 0;
        auto alike = [&](Invented& m, const std::string& what) {
            const std::vector<uint8_t> start = m.arena.Save();
            const auto a = Place(m, start, false), b = Place(m, start, true);
            ++cases;
            same += a == b;
            if (a != b)
                Differ(what.c_str(), a, b);
        };

        Invented m(4, kClientStride);
        ParticlesToPlace(m);
        uint32_t c = 0;
        for (uint32_t pass : {0u, 1u})
            for (uint8_t shown : {uint8_t{0}, uint8_t{1}})
                for (uint8_t emitting : {uint8_t{0}, uint8_t{1}})
                    for (uint8_t active : {uint8_t{0}, uint8_t{1}})
                        for (float rate : {-1.0f, 0.0f, 2.5f})
                        {
                            m.model->m_fFlags = 1;
                            m.model->m_uint90 = pass;
                            m.model->m_effectiveAlpha = alphas[c % 4];
                            g_particleModels = c / 4 % 2 ? 2 : 0;
                            void* frame = m.model->m_frameOfReference;
                            if (c / 8 % 2)
                                m.model->m_frameOfReference = nullptr;
                            SetStates(m, shown, emitting, active, rate);
                            alike(m, "particle placement " + std::to_string(c));
                            m.model->m_frameOfReference = frame;
                            ++c;
                        }
        m.model->m_fFlags = 0;
        alike(m, "particle placement of a model not initialized");
        // Each track animated alone, then all of them (record 0's), visible, after the first pass.
        Invented tracks(11, kClientStride);
        ParticlesToPlace(tracks);
        for (uint32_t i = 0; i < 11; ++i)
        {
            std::vector<M2Track_float*> all = FloatTracks(tracks.Record(i));
            for (uint32_t t = 0; t < 10; ++t)
                tracks.Keys(*all[t], i == 10 || i == t ? 2 : 0, 2);
            tracks.Record(i).m_boneIndex = 1;
        }
        tracks.model->m_fFlags = 1;
        tracks.model->m_uint90 = 1;
        SetStates(tracks, 1, 1, 1, 2.5f);
        alike(tracks, "each track alone, then all");
        Check(same == cases, "CM2Model::AnimateParticleST: Wow.exe's emitter writes, placement bit for bit, update and particle models");

        // A burst armed two frames (its pending bit taken off between them), disarmed, then armed again.
        m.model->m_fFlags = 1;
        g_particleModels = 0;
        SetStates(m, 1, 0, 0, 2.5f);
        auto between = [&](uint32_t f) {
            for (uint32_t i = 0; i < 4; ++i)
            {
                m.model->m_particleEmitters[i]->m_flags &= ~0x40u;
                m.model->m_particles[i].m_emissionRateTrack.m_currentValue = f == 2 ? 0.0f : 2.5f;
            }
        };
        const std::vector<uint8_t> start = m.arena.Save();
        const auto a = Place(m, start, false, 4, between), b = Place(m, start, true, 4, between);
        if (a != b)
            Differ("a burst over four frames", a, b);
        Check(a == b, "a burst pending once a time it is armed, as Wow.exe's");

        // A newer model's records at 0x1EC: what the client's layout gives (the arenas laid alike).
        Invented newer(4, kNewerStride);
        ParticlesToPlace(newer);
        for (Invented* on : {&m, &newer})
            on->model->m_fFlags = 1, on->model->m_uint90 = 0, on->model->m_effectiveAlpha = 0.3f, SetStates(*on, 1, 1, 1, 2.5f);
        g_particleModels = 2;
        const auto own = Place(m, m.arena.Save(), true);
        Check(Place(newer, newer.arena.Save(), true) == own, "a newer model's particles placed from their 0x1EC records");

        // A missing emitter (EmitterGuard): nothing written, nothing called.
        {
            const std::vector<uint8_t> before = newer.arena.Save();
            newer.model->m_particleEmitters[2] = nullptr;
            const std::vector<uint8_t> missing = newer.arena.Save();
            g_partCalls.clear();
            wxl_modern_m2::native::CM2Model_AnimateParticleST(newer.model, nullptr, 0.033f, 2);
            Check(g_partCalls.empty() && newer.arena.Save() == missing, "a particle without an emitter left alone");
            newer.arena.Restore(before);
        }

        // A newer model's hidden refraction burst (3: visible, positive rate) never armed; a particle whose EXP2 entry
        // gives its source height (2) keeps it.
        wxl_modern_m2::bind::ParticleExtra extra[4] = {};
        extra[2].hasZSource = true;
        wxl_modern_m2::bind::ModelExtras extras{};
        extras.particles = 4;
        extras.particle = extra;
        newer.Record(3).m_flags |= 0x100000;
        newer.model->m_particles[3].m_burstFired = 0;
        newer.model->m_particleEmitters[3]->m_flags = 0x2;
        const std::vector<uint8_t> plain = newer.arena.Save();
        g_named = &newer;
        const std::string zsourceOf2 = "zsource " + Name(newer.model->m_particleEmitters[2]) + " ";
        g_named = nullptr;
        auto zsource = [&](const std::vector<std::string>& lines) {
            return std::any_of(lines.begin(), lines.end(), [&](const std::string& l) { return l.rfind(zsourceOf2, 0) == 0; });
        };
        const bool zWithout = zsource(Place(newer, plain, true));
        const bool burstWithout = (newer.model->m_particleEmitters[3]->m_flags & 0x40) && newer.model->m_particles[3].m_burstFired;
        newer.Side(&extras);
        wxl_modern_m2::bind::g_switches.refractionParticles = false;
        const bool zWith = zsource(Place(newer, plain, true));
        const bool burstWith = (newer.model->m_particleEmitters[3]->m_flags & 0x40) || newer.model->m_particles[3].m_burstFired;
        Check(zWithout && !zWith, "a newer particle's EXP2 source height kept: SetZsource not called");
        Check(burstWithout && !burstWith, "a newer model's hidden refraction burst never pending");
        Lay(recorders, false);
        for (int e = 6; e <= 10; ++e)
            g_emitterTable[e] = nullptr;
    }

    /// The particle record readers beside Wow.exe's own, on invented models.
    void ParticleReaders()
    {
        InitTests();
        ColorTests();
        TextureTests();
        AnimateMTTests();
        AnimateSTTests();
    }
