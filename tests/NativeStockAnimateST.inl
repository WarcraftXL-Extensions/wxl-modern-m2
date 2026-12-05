// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's main-thread model pass: CM2Model::AnimateST through Wow.exe's entry point, its own function
// then the native laid over it (the children it animates follow the same one), on an invented model of two lights, two
// cameras, two ribbons, two particles and two attached children. The lights', cameras' and ribbon emitters' setters
// and the particles' pass are recorders noting their arguments bit for bit; the vector and matrix products are
// Wow.exe's. Each case compares the calls and the whole arena (flags, lighting, update time, first pass, light stamps,
// list links, the children's states). Then a newer model's 0x74 camera records give our calls what the client's 0x64
// ones give Wow.exe.

#pragma once

    // ---- CM2Model::AnimateST ----

    void __fastcall RecordLightPosition(CM2Light* l, void*, const C3Vector* v) { Note("light position %s %s", Name(l).c_str(), Hex(v, 12).c_str()); }
    void __fastcall RecordLightDirection(CM2Light* l, void*, const C3Vector* v)
    {
        Note("light direction %s %s", Name(l).c_str(), Hex(v, 12).c_str());
    }
    void __fastcall RecordLightVisible(CM2Light* l, void*, int32_t on) { Note("light visible %s %d", Name(l).c_str(), on); }
    void __cdecl RecordCameraCoord(CCamera* c, int32_t field, const C3Vector* v, int32_t mask)
    {
        Note("coord %s %d %s %d", Name(c).c_str(), field, Hex(v, 12).c_str(), mask);
    }
    void __cdecl RecordCameraFloat(CCamera* c, int32_t field, float v)
    {
        Note("camera float %s %d %08X", Name(c).c_str(), field, Bits(v));
    }
    void __fastcall RecordRibbonColor(CRibbonEmitter* e, void*, float r, float g, float b)
    {
        Note("ribbon color %s %08X %08X %08X", Name(e).c_str(), Bits(r), Bits(g), Bits(b));
    }
    template <int Which> // 0 alpha, 1 above, 2 below
    void __fastcall RecordRibbonFloat(CRibbonEmitter* e, void*, float v)
    {
        Note("ribbon float %d %s %08X", Which, Name(e).c_str(), Bits(v));
    }
    void __fastcall RecordRibbonTexSlot(CRibbonEmitter* e, void*, uint32_t slot) { Note("ribbon slot %s %08X", Name(e).c_str(), slot); }
    void __fastcall RecordRibbonEnabled(CRibbonEmitter* e, void*, int32_t on) { Note("ribbon enabled %s %d", Name(e).c_str(), on); }
    void __fastcall RecordRibbonPos(CRibbonEmitter* e, void*, const C44Matrix* placed, const C3Vector* v, const C44Matrix* frame)
    {
        Note("ribbon pos %s %s %s %s", Name(e).c_str(), Hex(placed, sizeof(C44Matrix)).c_str(), Hex(v, 12).c_str(), Name(frame).c_str());
    }
    void __fastcall RecordRibbonUpdate(CRibbonEmitter* e, void*, float dt, int32_t hidden)
    {
        Note("ribbon update %s %08X %d", Name(e).c_str(), Bits(dt), hidden);
    }
    void __fastcall RecordParticleST(CM2Model* m, void*, float dt, uint32_t i) { Note("particle %s %08X %u", Name(m).c_str(), Bits(dt), i); }

    using ModelSTFn = void(__fastcall*)(CM2Model*, void*);

    /// An invented, initialized model of version 264 (272 with 0x74 camera records) and what AnimateST reads past
    /// Invented's parts: lights, cameras, ribbons and their emitters, bones, an attachment parent, two attached children
    /// (index 0xFFFF and index 1, of a model with nothing of its own), and a model already in the scene's lists.
    struct STModel
    {
        Invented m;
        CM2Model* parent;
        CM2Model* children;
        CM2Lighting* parentLighting;

        explicit STModel(uint32_t cameraStride) : m(2, cameraStride == kNewerCameraStride ? kNewerStride : kClientStride)
        {
            Arena& a = m.arena;
            M2Data& d = *m.data;
            CM2Model& model = *m.model;
            CM2Scene& scene = *model.m_scene;
            model.m_boneMatrices = a.New<C44Matrix>(2);
            Matrix(model.m_boneMatrices[0], 1.0f), Matrix(model.m_boneMatrices[1], 0.7f);
            Matrix(model.m_matrixF4, 1.2f);
            Matrix(scene.m_viewInv, 0.9f);
            scene.m_frameStamp = 77;
            model.m_frameOfReference = a.New<C44Matrix>();
            Matrix(*static_cast<C44Matrix*>(model.m_frameOfReference), 0.5f);

            // A point light on bone 1, another type on bone 0.
            auto* lights = a.New<M2Light>(2);
            lights[0].m_type = 1, lights[0].m_bone = 1, lights[0].m_position = {0.5f, -1.25f, 2.0f};
            lights[1].m_type = 0, lights[1].m_bone = 0, lights[1].m_position = {3.0f, 1.0f, -0.5f};
            d.m_lights.m_count = 2, d.m_lights.m_offset = AddressOf(lights);
            model.m_lights = a.New<M2ModelLight>(2);

            // Two cameras of the same bases at either layout (bases at 0x24 and 0x44, or 0x20 and 0x40), the second
            // without a client camera.
            uint8_t* cameras = a.New<uint8_t>(kNewerCameraStride * 2);
            const bool newer = cameraStride == kNewerCameraStride;
            for (uint32_t i = 0; i < 2; ++i)
            {
                const C3Vector position{1.0f + static_cast<float>(i), 2.5f, -3.0f}, target{-1.0f, 0.5f * static_cast<float>(i), 4.25f};
                const float clips[2] = {500.0f, 0.25f};
                uint8_t* r = cameras + cameraStride * i;
                std::memcpy(r + (newer ? 0x04 : 0x08), clips, sizeof clips);
                std::memcpy(r + (newer ? 0x20 : 0x24), &position, sizeof position);
                std::memcpy(r + (newer ? 0x40 : 0x44), &target, sizeof target);
            }
            d.m_cameras.m_count = 2, d.m_cameras.m_offset = AddressOf(cameras);
            model.m_cameras = a.New<M2ModelCamera>(2);
            for (uint32_t i = 0; i < 2; ++i)
            {
                M2ModelCamera& c = model.m_cameras[i];
                c.m_positionTrack.m_currentValue = {0.125f * static_cast<float>(i + 1), -0.5f, 0.75f};
                c.m_targetTrack.m_currentValue = {2.0f, 0.0625f, -1.5f * static_cast<float>(i + 1)};
                c.m_rollTrack.m_currentValue = 0.3f + static_cast<float>(i);
                c.m_camera = i ? nullptr : reinterpret_cast<CCamera*>(a.New<uint8_t>(16));
            }

            // Two ribbons whose tracks are of 0, 1 (one time, two times) and 2 sequences.
            auto* ribbons = a.New<M2Ribbon>(2);
            ribbons[0].m_boneIndex = 1, ribbons[0].m_position = {0.25f, 0.5f, -0.75f};
            m.Keys(ribbons[0].m_colorTrack, 0, 0);
            m.Keys(ribbons[0].m_heightAboveTrack, 1, 1);
            m.Keys(ribbons[0].m_heightBelowTrack, 1, 2);
            m.Keys(ribbons[0].m_textureSlotTrack, 2, 2);
            ribbons[1].m_boneIndex = 0, ribbons[1].m_position = {-2.0f, 1.5f, 0.125f};
            m.Keys(ribbons[1].m_colorTrack, 1, 2);
            m.Keys(ribbons[1].m_heightAboveTrack, 2, 2);
            m.Keys(ribbons[1].m_heightBelowTrack, 0, 0);
            m.Keys(ribbons[1].m_textureSlotTrack, 1, 1);
            d.m_ribbons.m_count = 2, d.m_ribbons.m_offset = AddressOf(ribbons);
            model.m_ribbons = a.New<M2ModelRibbon>(2);
            model.m_ribbonEmitters = a.New<CRibbonEmitter*>(2);
            for (uint32_t i = 0; i < 2; ++i)
            {
                M2ModelRibbon& r = model.m_ribbons[i];
                const float f = static_cast<float>(i);
                r.m_colorTrack.m_currentValue = {0.1f + f, 0.2f, 0.3f};
                r.m_alphaTrack.m_currentValue = i ? 0.4f : 0.75f;
                r.m_heightAboveTrack.m_currentValue = 1.5f + f;
                r.m_heightBelowTrack.m_currentValue = 2.5f - f;
                r.m_textureSlotTrack.m_currentValue = static_cast<unsigned short>(i ? 0xFFFE : 3);
                model.m_ribbonEmitters[i] = a.New<CRibbonEmitter>();
            }

            // The parent, the children, the scene's lists.
            parent = a.New<CM2Model>();
            parentLighting = a.New<CM2Lighting>();
            model.m_attachments = a.New<M2ModelTrack_unsignedchar>(2);
            CM2Shared* childShared = a.New<CM2Shared>();
            childShared->m_data = a.New<M2Data>();
            childShared->m_data->m_version = 264;
            children = a.New<CM2Model>(2);
            for (uint32_t i = 0; i < 2; ++i)
            {
                CM2Model& c = children[i];
                c.m_shared = childShared;
                c.m_scene = &scene;
                c.m_attachParent = &model;
                c.m_attachmentIndex = i ? 1 : 0xFFFF;
                c.m_effectiveAlpha = i ? 1.0f : 0.5f;
                c.m_lastEmitterTime = 99000;
            }
            model.m_attachList = &children[0];
            children[0].m_attachPrev = &model.m_attachList;
            children[0].m_attachNext = &children[1];
            children[1].m_attachPrev = &children[0].m_attachNext;
            CM2Model* resident = a.New<CM2Model>();
            scene.m_drawList = resident, resident->m_drawPrev = &scene.m_drawList;
            scene.m_particleList = resident, resident->m_particlePrev = &scene.m_particleList;
        }
    };

    /// One case's inputs.
    struct STCase
    {
        uint32_t flags;    ///< the model's m_fFlags
        uint32_t elapsed;  ///< the scene's time less the model's last update
        uint32_t parent;   ///< 0 none; 1 to 4: its creation flag 0x1, its 0x8000, its lighting (3 and 4 none)
        uint32_t pass;     ///< m_uint90
        float alpha;       ///< m_effectiveAlpha
        bool frame;        ///< a frame of reference
        uint32_t children; ///< bit 0: the first child's 0x40000; bit 1: attachment 1 shows
        uint32_t lights;   ///< per light two bits: enabled, visible
        uint32_t ribbons;  ///< per ribbon a bit: visible
    };

    void Configure(STModel& s, const STCase& c, void* frame)
    {
        CM2Model& model = *s.m.model;
        model.m_fFlags = c.flags;
        model.m_scene->m_time = 100000;
        model.m_lastEmitterTime = 100000 - c.elapsed;
        model.m_uint90 = c.pass;
        model.m_effectiveAlpha = c.alpha;
        model.m_frameOfReference = c.frame ? frame : nullptr;
        model.m_attachParent = c.parent ? s.parent : nullptr;
        s.parent->m_flags = c.parent == 2 || c.parent == 4 ? 0x1 : 0;
        s.parent->m_fFlags = c.parent == 2 || c.parent == 3 ? 0x8000 : 0;
        s.parent->m_currentLighting = c.parent >= 3 ? nullptr : s.parentLighting;
        s.children[0].m_fFlags = 0x9 | (c.children & 1 ? 0x40000 : 0);
        s.children[1].m_fFlags = 0x9;
        model.m_attachments[1].m_currentValue = c.children & 2 ? 1 : 0;
        for (uint32_t i = 0; i < 2; ++i)
        {
            model.m_lights[i].m_enabled = c.lights >> (2 * i) & 1;
            model.m_lights[i].m_visibilityTrack.m_currentValue = static_cast<uint8_t>(c.lights >> (2 * i + 1) & 1);
            model.m_ribbons[i].m_visibilityTrack.m_currentValue = static_cast<uint8_t>(c.ribbons >> i & 1);
        }
    }

    struct STRun
    {
        std::vector<std::string> calls;
        std::vector<uint8_t> arena;
    };

    /// One pass of the model from the arena's `start`: Wow.exe's, or ours laid over its entry point.
    STRun RunST(STModel& s, const std::vector<uint8_t>& start, bool native)
    {
        s.m.arena.Restore(start);
        g_partCalls.clear();
        g_named = &s.m;
        Through<ModelSTFn>(off::CM2Model::AnimateST, native ? reinterpret_cast<const void*>(&wxl_modern_m2::native::CM2Model_AnimateST) : nullptr,
                           s.m.model, nullptr);
        g_named = nullptr;
        return {g_partCalls, s.m.arena.Save()};
    }

    void ModelAnimateSTTests()
    {
        const Native recorders[] = {
            {off::CM2Light::SetPosition, reinterpret_cast<const void*>(&RecordLightPosition)},
            {off::CM2Light::SetDirection, reinterpret_cast<const void*>(&RecordLightDirection)},
            {off::CM2Light::SetVisible, reinterpret_cast<const void*>(&RecordLightVisible)},
            {off::CameraSetCoord, reinterpret_cast<const void*>(&RecordCameraCoord)},
            {off::CameraSetFloat, reinterpret_cast<const void*>(&RecordCameraFloat)},
            {off::CRibbonEmitter::SetColor, reinterpret_cast<const void*>(&RecordRibbonColor)},
            {off::CRibbonEmitter::SetAlpha, reinterpret_cast<const void*>(&RecordRibbonFloat<0>)},
            {off::CRibbonEmitter::SetAbove, reinterpret_cast<const void*>(&RecordRibbonFloat<1>)},
            {off::CRibbonEmitter::SetBelow, reinterpret_cast<const void*>(&RecordRibbonFloat<2>)},
            {off::CRibbonEmitter::SetTexSlot, reinterpret_cast<const void*>(&RecordRibbonTexSlot)},
            {off::CRibbonEmitter::SetDataEnabled, reinterpret_cast<const void*>(&RecordRibbonEnabled)},
            {off::CRibbonEmitter::SetPos, reinterpret_cast<const void*>(&RecordRibbonPos)},
            {off::CRibbonEmitter::Update, reinterpret_cast<const void*>(&RecordRibbonUpdate)},
            {off::CM2Model::AnimateParticleST, reinterpret_cast<const void*>(&RecordParticleST)},
        };
        Lay(recorders, true);
        wxl_modern_m2::diagnostics::SetRibbonTrace(""); // no model traced

        STModel s(kClientCameraStride);
        void* const frame = s.m.model->m_frameOfReference;
        int same = 0, cases = 0;
        auto alike = [&](const STCase& c, const std::string& what) {
            Configure(s, c, frame);
            const std::vector<uint8_t> start = s.m.arena.Save();
            const STRun a = RunST(s, start, false), b = RunST(s, start, true);
            ++cases;
            same += a.calls == b.calls && a.arena == b.arena;
            if (a.calls != b.calls)
                Differ(what.c_str(), a.calls, b.calls);
            if (a.arena != b.arena)
                for (size_t i = 0; i < a.arena.size(); ++i)
                    if (a.arena[i] != b.arena[i])
                    {
                        std::printf("  %s: the arena differs first at @%zX (Wow.exe %02X, native %02X)\n", what.c_str(), i, a.arena[i], b.arena[i]);
                        break;
                    }
        };

        // Every value of each input at least once, the flags against each elapsed time.
        const uint32_t flags[] = {0x1, 0x9, 0x401, 0x10001, 0x8001, 0x18409};
        const uint32_t elapsed[] = {0, 1, 33, 1000, 0xFFFFFFFF};
        const float alphas[] = {1.0f, 0.5f, std::nanf("")};
        for (uint32_t c = 0; c < 60; ++c)
        {
            const STCase k{flags[c % 6], elapsed[c % 5], c / 2 % 5, c / 3 % 2, alphas[c / 4 % 3], c / 5 % 2 == 0, c / 6 % 4, c * 7 % 16,
                           c / 7 % 4};
            alike(k, "model pass " + std::to_string(c));
        }
        alike({0x0, 33, 1, 0, 1.0f, true, 3, 15, 3}, "a model not initialized");
        alike({0x18409, 1000, 2, 1, 1.0f, true, 3, 15, 3}, "every list, every child, every light and ribbon shown");
        Check(same == cases, "CM2Model::AnimateST: Wow.exe's calls, bit for bit, and the arena, byte for byte, in every case");

        // A newer model's 0x74 cameras: our calls are Wow.exe's on the same cameras at 0x64; Wow.exe's on them are not.
        STModel newer(kNewerCameraStride);
        const STCase k{0x1, 33, 0, 0, 1.0f, true, 0, 15, 3};
        Configure(s, k, frame);
        Configure(newer, k, newer.m.model->m_frameOfReference);
        auto coords = [](const STRun& run) {
            std::vector<std::string> out;
            for (const std::string& l : run.calls)
                if (l.rfind("coord ", 0) == 0)
                    out.push_back(l);
            return out;
        };
        const std::vector<uint8_t> clientStart = s.m.arena.Save(), newerStart = newer.m.arena.Save();
        const auto wowClient = coords(RunST(s, clientStart, false));
        const auto oursNewer = coords(RunST(newer, newerStart, true));
        const auto wowNewer = coords(RunST(newer, newerStart, false));
        if (oursNewer != wowClient)
            Differ("newer cameras", wowClient, oursNewer);
        Check(wowClient.size() == 4 && oursNewer == wowClient, "a newer model's 0x74 cameras placed as Wow.exe places the same at 0x64");
        Check(wowNewer != wowClient, "Wow.exe on the 0x74 records reads other bases");
        Lay(recorders, false);
    }
