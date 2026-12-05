// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's model animation cases (NativeStockAnimateMT.inl lays the model and the runs): CM2Model::AnimateMT
// beside Wow.exe's own for every input the client's models give (colours and alphas, attach parents, the clock, the
// first pass, the lights' visibility, a model-view matrix of a null axis, the guards); then what the native alone gives:
// a model fading in, a newer model's cameras and point lights, an item's collection following its character's bones;
// and the client's results where nothing of ours applies (a back attachment without a registered cloak, a physics
// bone without a rig).

#pragma once

    /// One case through Wow.exe's function and through the native, from the arena as laid now; the arena laid back.
    bool SameAsClient(Invented& m, const std::vector<uint8_t>& laid, const C44Matrix& view, const std::string& what, const AnimateInputs& in)
    {
        const std::vector<uint8_t> start = m.arena.Save();
        const AnimateRun a = Animate(m, start, false, view, in), b = Animate(m, start, true, view, in);
        const bool equal = a.lines == b.lines && a.arena == b.arena;
        if (!equal)
        {
            Differ(("model animation, " + what).c_str(), a.lines, b.lines);
            UlpReport(m, a, b);
        }
        m.arena.Restore(laid);
        return equal;
    }

    std::vector<std::string> Words(const std::string& line)
    {
        std::vector<std::string> out;
        size_t at = 0;
        while (at < line.size())
        {
            const size_t end = std::min(line.find(' ', at), line.size());
            out.push_back(line.substr(at, end - at));
            at = end + 1;
        }
        return out;
    }

    /// The evaluations a run noted into `state` (the fifth word of a recorder's line).
    size_t EvaluationsInto(const std::vector<std::string>& lines, const std::string& state)
    {
        return static_cast<size_t>(std::count_if(lines.begin(), lines.end(), [&](const std::string& l) {
            const std::vector<std::string> w = Words(l);
            return w.size() == 6 && w[4] == state;
        }));
    }

    /// A newer model's cameras: records of 0x74 bytes, camera 0's three tracks animated, camera 1's none.
    void NewerCameras(Invented& m)
    {
        namespace format = wxl_modern_m2::format;
        uint8_t* records = m.arena.New<uint8_t>(format::kCameraStride * kAnimCameras + 16);
        m.data->m_cameras.m_count = kAnimCameras;
        m.data->m_cameras.m_offset = AddressOf(records);
        for (uint32_t i = 0; i < kAnimCameras; ++i)
        {
            M2Track_M2SplineKey_C3Vector positions{}, targets{};
            M2Track_M2SplineKey_float roll{};
            TrackOf(m, positions, i ? 0 : 4);
            TrackOf(m, targets, i ? 0 : 4);
            TrackOf(m, roll, i ? 0 : 4);
            uint8_t* r = records + format::kCameraStride * i;
            std::memcpy(r + format::kCameraTracks[0], &positions, sizeof positions);
            std::memcpy(r + format::kCameraTracks[1], &targets, sizeof targets);
            std::memcpy(r + format::kCameraTracks[2], &roll, sizeof roll);
        }
    }

    /// What the native alone gives: a model fading in, a newer model's cameras and point lights, an item's collection.
    void NativeOnlyAnimate(Invented& m, const std::vector<uint8_t>& laid, const C44Matrix& view)
    {
        namespace own = wxl_modern_m2;
        // A model fading in: its alphas below the client's, its bones and matrices the client's.
        {
            m.model->m_fFlags = 0x1;
            const std::vector<uint8_t> start = m.arena.Save();
            const AnimateRun client = Animate(m, start, false, view, {});
            const float effective = m.model->m_effectiveAlpha, alpha = m.model->m_alpha;
            own::character::spawnfade::Start(m.model);
            const AnimateRun faded = Animate(m, start, true, view, {});
            own::character::spawnfade::Cancel(m.model);
            bool bonesAlike = true;
            for (size_t i = 0; i < client.lines.size() && i < faded.lines.size(); ++i)
                if (client.lines[i].rfind("bone ", 0) == 0 || client.lines[i].rfind("matrix ", 0) == 0)
                    bonesAlike = bonesAlike && client.lines[i] == faded.lines[i];
            Check(m.model->m_effectiveAlpha < effective && m.model->m_alpha < alpha && m.model->m_fadeAlpha == 0.5f && bonesAlike,
                  "a model fading in (spawnfade): its alphas below the client's, m_fadeAlpha left, its bones the client's");
            m.arena.Restore(laid);
        }

        // A newer model: cameras read at 0x74 into a copy, point lights' attenuation from their tracks.
        Invented newer(1, kClientStride);
        AnimatedModel(newer);
        newer.data->m_version = own::format::kFirstNewer;
        NewerCameras(newer);
        newer.model->m_fFlags = 0x1;
        for (uint32_t i = 0; i < kAnimLights; ++i)
        {
            CM2Light& l = newer.model->m_lights[i].m_light;
            l.m_constantAttenuation = l.m_linearAttenuation = l.m_quadraticAttenuation = 9.0f;
        }
        M2ModelLight* lights = newer.model->m_lights;
        g_floatWrites = {{&lights[1].m_attenuationStartTrack, 2.0f}, {&lights[1].m_attenuationEndTrack, 6.0f},
                         {&lights[2].m_attenuationStartTrack, 0.0f}, {&lights[2].m_attenuationEndTrack, 10.0f},
                         {&lights[4].m_attenuationStartTrack, 5.0f}, {&lights[4].m_attenuationEndTrack, 2.0f}};
        const std::vector<uint8_t> newerStart = newer.arena.Save();
        const M2Light* lightRecords = reinterpret_cast<const M2Light*>(static_cast<uintptr_t>(newer.data->m_lights.m_offset));
        bool& on = own::bind::g_switches.newerLightAttenuation;
        const bool wasOn = on;
        for (bool attenuation : {true, false})
        {
            on = attenuation;
            const AnimateRun run = Animate(newer, newerStart, true, view, {});
            g_named = &newer;
            const M2ModelCamera* cameras = newer.model->m_cameras;
            const std::string states[] = {Name(&cameras[0].m_positionTrack), Name(&cameras[0].m_targetTrack), Name(&cameras[0].m_rollTrack)};
            size_t cameraLines = 0, cameraFromCopy = 0, attenuationLines = 0;
            for (const std::string& l : run.lines)
            {
                const std::vector<std::string> w = Words(l);
                if (w.size() == 6 && w[0].rfind("spline-", 0) == 0)
                    ++cameraLines, cameraFromCopy += w[3][0] != '@' && (w[4] == states[0] || w[4] == states[1] || w[4] == states[2]);
            }
            bool terms = true;
            for (uint32_t i = 0; i < kAnimLights; ++i)
            {
                attenuationLines += EvaluationsInto(run.lines, Name(&lights[i].m_attenuationStartTrack)) +
                                    EvaluationsInto(run.lines, Name(&lights[i].m_attenuationEndTrack));
                own::render::Attenuation expected;
                if (lightRecords[i].m_type != 1)
                    expected.constant = expected.linear = expected.quadratic = 9.0f;
                else if (attenuation)
                    own::render::FileAttenuation(lights[i].m_attenuationStartTrack.m_currentValue, lights[i].m_attenuationEndTrack.m_currentValue,
                                                    expected);
                const CM2Light& l = lights[i].m_light;
                terms = terms && Bits(l.m_constantAttenuation) == Bits(expected.constant) && Bits(l.m_linearAttenuation) == Bits(expected.linear) &&
                        Bits(l.m_quadraticAttenuation) == Bits(expected.quadratic);
            }
            g_named = nullptr;
            const std::string with = attenuation ? " (NewerLightAttenuation on)" : " (NewerLightAttenuation off)";
            Check(cameraLines == 3 && cameraFromCopy == 3, ("a newer model's cameras animated from their 0x74 records, through a copy" + with).c_str());
            Check(attenuationLines == (attenuation ? 6u : 0u) && terms,
                  ("a newer model's point lights: their attenuation tracks and terms, the other lights' terms left" + with).c_str());
        }
        on = wasOn;
        g_floatWrites.clear();

        // An item's collection on its character (skinned::IsItemLink): the character's model-view matrix taken.
        {
            Invented owner(1, kClientStride);
            AnimatedModel(owner);
            owner.model->m_fFlags = 0x1;
            Matrix(owner.model->m_matrixF4, 1.7f);
            owner.shared->m_fileNameHash = 0x5EED0002;
            m.shared->m_fileNameHash = 0x5EED0001;
            m.model->m_fFlags = 0x1;
            m.model->m_attachParent = owner.model;
            m.model->m_attachmentId = own::character::skinned::kItemLinkBase;
            const std::vector<uint8_t> start = m.arena.Save();
            Animate(m, start, false, view, {});
            const bool clientOwn = std::memcmp(&m.model->m_matrixF4, &owner.model->m_matrixF4, sizeof(C44Matrix)) != 0;
            Animate(m, start, true, view, {});
            const bool nativeTaken = std::memcmp(&m.model->m_matrixF4, &owner.model->m_matrixF4, sizeof(C44Matrix)) == 0;
            Check(clientOwn && nativeTaken, "an item's collection takes its character's model-view matrix (skinned::Follow), the client keeps its own");
            m.arena.Restore(laid);
        }
    }

    /// CM2Model::AnimateMT beside Wow.exe's, on an invented model of every kind of bone and track.
    void ModelAnimateTests()
    {
        unsigned int control = 0, unused = 0;
        _controlfp_s(&control, 0, 0);
        _controlfp_s(&unused, _PC_53 | _RC_NEAR, _MCW_PC | _MCW_RC); // the process's own, as the client runs
        wxl_modern_m2::physics::Config physicsOff;
        physicsOff.on = false;
        wxl_modern_m2::physics::Configure(physicsOff);
        Lay(kAnimateRecorders, true);

        Invented m(1, kClientStride);
        CM2Model* parent = AnimatedModel(m);
        const std::vector<uint8_t> laid = m.arena.Save();
        C44Matrix view;
        ViewMatrix(view);
        int same = 0, cases = 0;
        auto alike = [&](const std::string& what, const AnimateInputs& in) {
            ++cases;
            same += SameAsClient(m, laid, view, what, in);
        };
        auto lay = [&](uint32_t pass, uint32_t fFlags, uint32_t dataFlags) {
            m.model->m_uint90 = pass;
            m.model->m_fFlags = fFlags;
            m.data->m_flags = dataFlags;
        };

        // Colours and alphas, every bone and track at both passes.
        for (uint32_t pass : {0u, 1u})
            for (bool nan : {false, true})
                for (uint32_t fFlags : {0x1u, 0x100001u, 0x80001u, 0x180001u})
                    for (uint32_t dataFlags : {0u, 4u})
                    {
                        AnimateInputs in;
                        if (nan)
                            in.alpha = in.alpha2 = kAnimNaN;
                        lay(pass, fFlags, dataFlags);
                        alike("pass " + std::to_string(pass) + (nan ? " NaN alphas" : "") + " flags " + std::to_string(fFlags) + " data flags " +
                                  std::to_string(dataFlags),
                              in);
                    }

        // An attach parent: its drawn and particle bits, its frame of reference, its squared scale or not.
        uint32_t p = 0;
        for (uint32_t parentFlags : {0x8u, 0x10000u, 0x10008u, 0u})
            for (uint32_t parentScale : {0u, 1u})
                for (uint32_t own : {0x1u, 0x20081u})
                {
                    lay(p++ % 2, own, 0);
                    parent->m_fFlags = parentFlags;
                    parent->m_flags = parentScale;
                    m.model->m_attachParent = parent;
                    alike("parent " + std::to_string(parentFlags) + " scale " + std::to_string(parentScale) + " own " + std::to_string(own), {});
                }

        // The clock: frozen since 4000, the scene's clock at 0.
        for (uint32_t last : {0u, 4000u})
            for (uint32_t now : {4321u, 0u})
                for (uint32_t pass : {0u, 1u})
                {
                    lay(pass, 0x1, 0);
                    m.model->m_lastAnimTime = last;
                    m.model->m_scene->m_time = now;
                    alike("last " + std::to_string(last) + " time " + std::to_string(now) + " pass " + std::to_string(pass), {});
                }

        // The lights' visibility as written, after the first pass and not (effective alpha 0.5 and NaN).
        for (uint8_t shown : {uint8_t{0}, uint8_t{1}})
            for (uint32_t pass : {0u, 1u})
                for (bool nan : {false, true})
                {
                    AnimateInputs in;
                    in.shown = shown;
                    in.alpha = nan ? kAnimNaN : in.alpha;
                    lay(pass, nan ? 0x1 : 0x100001, 0);
                    alike("visibility written " + std::to_string(shown) + " pass " + std::to_string(pass) + (nan ? " NaN alpha" : ""), in);
                }

        // The model-view matrix of a null axis, then of one under the threshold.
        for (float a : {0.0f, 0.001f})
        {
            lay(0, 0x1, 0);
            m.model->m_worldTransform.a0 = a, m.model->m_worldTransform.a1 = 0.0f, m.model->m_worldTransform.a2 = 0.0f;
            alike("world axis a " + std::to_string(a), {});
        }

        // Bone 0 without sequences; attached models listed.
        lay(0, 0x1, 0);
        m.model->m_bones[0].m_sequence.m_sequenceIndex = 0xFFFF;
        m.model->m_bones[0].m_secondarySequence.m_sequenceIndex = 0xFFFF;
        alike("bone 0 without sequences", {});
        lay(1, 0x1, 0);
        m.model->m_attachments = reinterpret_cast<M2ModelTrack_unsignedchar*>(m.arena.Base());
        alike("attachments", {});
        lay(1, 0x1, 0);
        m.model->m_attachList = parent;
        alike("attached models", {});

        // The guards: not initialized, already animated this frame.
        lay(0, 0x0, 0);
        alike("not initialized", {});
        lay(0, 0x1, 0);
        m.model->m_frameStamp = 7;
        alike("already animated", {});

        // Nothing of ours applies: a back attachment without a registered cloak, a physics bone without a rig.
        lay(0, 0x1, 0);
        parent->m_fFlags = 0x9;
        m.model->m_attachParent = parent;
        m.model->m_attachmentId = wxl_modern_m2::character::items::collections::kBackAttachment;
        alike("a back attachment, no cloak registered", {});
        wxl_modern_m2::physics::Configure(wxl_modern_m2::physics::Config{});
        lay(0, 0x1, 0);
        alike("physics on, no rig loaded", {});
        wxl_modern_m2::physics::Configure(physicsOff);
        Check(same == cases, "CM2Model::AnimateMT: Wow.exe's model, loops, bones, matrices, track states and calls, byte for byte, in every case");

        {
            lay(0, 0x0, 0);
            const std::vector<uint8_t> start = m.arena.Save();
            const AnimateRun idle = Animate(m, start, true, view, {});
            const size_t stateLines = 2 + kAnimBones + (kAnimBones + 1) + 2 * kAnimColors + kAnimLights + kAnimCameras + kAnimRibbons;
            Check(idle.arena == start && idle.lines.size() == stateLines, "a model not initialized left as it was, nothing called");
            m.arena.Restore(laid);
        }

        NativeOnlyAnimate(m, laid, view);

        Lay(kAnimateRecorders, false);
        wxl_modern_m2::physics::Configure(wxl_modern_m2::physics::Config{});
        _controlfp_s(&unused, control, _MCW_PC | _MCW_RC);
    }
