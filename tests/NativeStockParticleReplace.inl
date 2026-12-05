// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's particle replacements, on invented models through Wow.exe's entry points (its own
// function, then the native laid over it): CM2Model::ReplaceParticleColor's emitter calls and deferred calls, and
// CM2Model::ReplaceTexture's handles, emitter calls, flags and deferred calls; then what a newer model's records give
// the natives alone.

#pragma once

    // ---- CM2Model::ReplaceParticleColor ----

    void __fastcall RecordColors(CParticleEmitter2* e, void*, const CImVector& c0, const CImVector& c1, const CImVector& c2)
    {
        Note("colors %p %08X %08X %08X", static_cast<const void*>(e), Bits(c0), Bits(c1), Bits(c2));
    }

    using ColorsFn = void(__fastcall*)(CM2Model*, void*, uint32_t, CImVector, CImVector, CImVector);

    /// The emitter calls and the deferred calls of `ids` asked in turn, from the arena's `start`.
    std::vector<std::string> ReplaceColors(Invented& m, const std::vector<uint8_t>& start, bool native, std::initializer_list<uint32_t> ids)
    {
        m.arena.Restore(start);
        g_partCalls.clear();
        const CImVector c0{0x01, 0x02, 0x03, 0x04}, c1{0x15, 0x26, 0x37, 0x48}, c2{0xA9, 0xBA, 0xCB, 0xDC};
        for (uint32_t id : ids)
            Through<ColorsFn>(off::CM2Model::ReplaceParticleColor,
                              native ? reinterpret_cast<const void*>(&wxl_modern_m2::native::CM2Model_ReplaceParticleColor) : nullptr,
                              m.model, nullptr, id, c0, c1, c2);
        std::vector<std::string> out = g_partCalls;
        for (std::string& line : TakeQueue(m, 4))
            out.push_back(std::move(line));
        return out;
    }

    void ColorTests()
    {
        stock::Stub(off::CParticleEmitter2::SetParticleColors, reinterpret_cast<const void*>(&RecordColors));
        int same = 0, cases = 0;
        auto alike = [&](Invented& m, std::initializer_list<uint32_t> ids, size_t expected, const char* what) {
            const std::vector<uint8_t> start = m.arena.Save();
            const auto a = ReplaceColors(m, start, false, ids);
            const auto b = ReplaceColors(m, start, true, ids);
            ++cases;
            same += a == b && a.size() == expected;
            if (a != b || a.size() != expected)
                std::printf("  particle colours %s: %zu lines from Wow.exe, %zu from the native (expected %zu)\n", what, a.size(), b.size(),
                            expected);
        };

        Invented empty(0, kClientStride);
        alike(empty, {11}, 1, "of a model without particles");
        Invented three(3, kClientStride);
        three.Record(0).m_colorIndex = 11;
        three.Record(1).m_colorIndex = 12;
        three.Record(2).m_colorIndex = 11;
        alike(three, {11}, 3, "of index 11 on particles 0 and 2");
        alike(three, {13}, 1, "of an index no particle has");
        alike(three, {0x1000B}, 1, "of an index past 16 bits");
        Invented loading(3, kClientStride);
        loading.Loading(0);
        alike(loading, {11}, 2, "on a loading model");
        alike(loading, {11, 12}, 3, "twice on a loading model");
        Invented queued(3, kClientStride);
        queued.Loading(1);
        alike(queued, {12}, 3, "on a loading model with a call queued");
        Check(same == cases, "CM2Model::ReplaceParticleColor: Wow.exe's emitter calls and deferred calls, in every case");

        // A newer model: index 11 on particle 1 alone, read at 0x1EC (the 16 bytes past each record hold 11s).
        Invented newer(3, kNewerStride);
        for (uint32_t i = 0; i < 3; ++i)
        {
            newer.Record(i).m_colorIndex = i == 1 ? 11 : 12;
            uint16_t* tail = reinterpret_cast<uint16_t*>(reinterpret_cast<uint8_t*>(&newer.Record(i)) + kClientStride);
            std::fill(tail, tail + 8, uint16_t{11});
        }
        const auto n = ReplaceColors(newer, newer.arena.Save(), true, {11});
        char want[64];
        std::snprintf(want, sizeof want, "colors %p 04030201 48372615 DCCBBAA9", static_cast<const void*>(newer.model->m_particleEmitters[1]));
        Check(n.size() == 2 && n[0] == want, "a newer model's colour index read at its 0x1EC stride: emitter 1 alone");
        stock::Unstub(off::CParticleEmitter2::SetParticleColors);
    }

    // ---- CM2Model::ReplaceTexture ----

    CTexture* __cdecl RecordDuplicate(CTexture* t)
    {
        Note("duplicate %p", static_cast<const void*>(t));
        return reinterpret_cast<CTexture*>(reinterpret_cast<uintptr_t>(t) + 0x10);
    }
    void __cdecl RecordClose(CTexture* t) { Note("close %p", static_cast<const void*>(t)); }
    bool g_gxReady = true;
    void* __cdecl RecordGxTex(CTexture* t, int32_t wait, CStatus* status)
    {
        Note("gx %p %d %p", static_cast<const void*>(t), wait, static_cast<const void*>(status));
        return g_gxReady ? reinterpret_cast<void*>(0x5000) : nullptr;
    }
    int32_t __fastcall RecordRibbonTexture(CRibbonEmitter* e, void*, uint32_t type, CTexture* t)
    {
        Note("ribbon %p %u %p", static_cast<const void*>(e), type, static_cast<const void*>(t));
        return 1;
    }
    void __fastcall RecordSetTexture(CParticleEmitter2* e, void*, CTexture* t)
    {
        Note("texture %p %p", static_cast<const void*>(e), static_cast<const void*>(t));
    }

    using TextureFn = void(__fastcall*)(CM2Model*, void*, uint32_t, CTexture*);
    CTexture* const kNewTexture = reinterpret_cast<CTexture*>(0x7000);

    /// A model of three textures (types 1, 2, 1; handles 0x1000, none, 0x3000), two ribbons, and three particles drawing
    /// textures `t0`, `t1`, `t2`; its flags 0x13 (initialized, drawable, 0x10).
    void TexturedModel(Invented& m, uint16_t t0, uint16_t t1, uint16_t t2)
    {
        auto* textures = m.arena.New<M2Texture>(3);
        textures[0].m_type = 1, textures[1].m_type = 2, textures[2].m_type = 1;
        m.data->m_textures = {3, AddressOf(textures)};
        m.data->m_ribbons = {2, AddressOf(m.arena.New<M2Ribbon>(2))};
        m.model->m_textures = m.arena.New<CTexture*>(3);
        m.model->m_textures[0] = reinterpret_cast<CTexture*>(0x1000);
        m.model->m_textures[2] = reinterpret_cast<CTexture*>(0x3000);
        m.model->m_ribbonEmitters = m.arena.New<CRibbonEmitter*>(2);
        m.model->m_ribbonEmitters[0] = reinterpret_cast<CRibbonEmitter*>(0x8100);
        m.model->m_ribbonEmitters[1] = reinterpret_cast<CRibbonEmitter*>(0x8200);
        m.Record(0).m_textureIndex = t0;
        m.Record(1).m_textureIndex = t1;
        m.Record(2).m_textureIndex = t2;
        m.model->m_fFlags = 0x13;
    }

    /// The calls, the model's handles and flags, and the deferred calls of one replacement, from the arena's `start`.
    std::vector<std::string> ReplaceTextures(Invented& m, const std::vector<uint8_t>& start, bool native, uint32_t type, CTexture* texture)
    {
        m.arena.Restore(start);
        g_partCalls.clear();
        Through<TextureFn>(off::CM2Model::ReplaceTexture,
                           native ? reinterpret_cast<const void*>(&wxl_modern_m2::native::CM2Model_ReplaceTexture) : nullptr, m.model,
                           nullptr, type, texture);
        if (m.model->m_textures)
            for (uint32_t i = 0; i < 3; ++i)
                Note("handle %u %p", i, static_cast<const void*>(m.model->m_textures[i]));
        Note("flags %08X", m.model->m_fFlags);
        std::vector<std::string> out = g_partCalls;
        for (std::string& line : TakeQueue(m, 2))
            out.push_back(std::move(line));
        return out;
    }

    void TextureTests()
    {
        stock::Stub(off::HandleDuplicate, reinterpret_cast<const void*>(&RecordDuplicate));
        stock::Stub(off::HandleClose, reinterpret_cast<const void*>(&RecordClose));
        stock::Stub(off::TextureGetGxTex, reinterpret_cast<const void*>(&RecordGxTex));
        stock::Stub(off::CRibbonEmitter::ReplaceTexture, reinterpret_cast<const void*>(&RecordRibbonTexture));
        stock::Stub(off::CParticleEmitter2::SetTexture, reinterpret_cast<const void*>(&RecordSetTexture));
        int same = 0, cases = 0;
        auto alike = [&](Invented& m, uint32_t type, CTexture* texture, const char* what) {
            const std::vector<uint8_t> start = m.arena.Save();
            const auto a = ReplaceTextures(m, start, false, type, texture);
            const auto b = ReplaceTextures(m, start, true, type, texture);
            ++cases;
            same += a == b;
            if (a != b)
            {
                std::printf("  textures %s differ:\n", what);
                for (size_t i = 0; i < std::max(a.size(), b.size()); ++i)
                    std::printf("    %s | %s\n", i < a.size() ? a[i].c_str() : "", i < b.size() ? b[i].c_str() : "");
            }
        };

        Invented m(3, kClientStride);
        TexturedModel(m, 0, 1, 2);
        for (uint32_t type : {0u, 1u, 2u})
            alike(m, type, kNewTexture, ("of type " + std::to_string(type)).c_str());
        alike(m, 1, nullptr, "of type 1 taken off");
        g_gxReady = false;
        alike(m, 1, kNewTexture, "of type 1 not ready on the device");
        alike(m, 2, kNewTexture, "of type 2 not ready on the device");
        g_gxReady = true;
        Invented loading(3, kClientStride);
        TexturedModel(loading, 0, 1, 2);
        loading.Loading(0);
        loading.model->m_fFlags = 0x12;
        alike(loading, 2, kNewTexture, "on a loading model");
        alike(loading, 2, nullptr, "taken off a loading model");
        Invented queued(3, kClientStride);
        TexturedModel(queued, 0, 1, 2);
        queued.Loading(1);
        queued.model->m_fFlags = 0x12;
        alike(queued, 1, kNewTexture, "on a loading model with a call queued");
        Check(same == cases, "CM2Model::ReplaceTexture: Wow.exe's handles, calls, flags and deferred calls, in every case");

        // A newer model: particle 0 draws texture 1 (type 2), 1 is multi-texture 0x0441 (its first: 1, type 2), 2 names
        // texture 7 of 3 (taken as 0, type 1); each record read at 0x1EC.
        Invented newer(3, kNewerStride);
        TexturedModel(newer, 1, 0x0441, 7);
        newer.Record(1).m_flags = 0x10000000;
        newer.Side();
        auto particleCalls = [&](uint32_t type) {
            std::vector<std::string> out;
            for (const std::string& line : ReplaceTextures(newer, newer.arena.Save(), true, type, kNewTexture))
                if (line.rfind("texture ", 0) == 0)
                    out.push_back(line);
            return out;
        };
        auto call = [&](uint32_t i) {
            char line[64];
            std::snprintf(line, sizeof line, "texture %p %p", static_cast<const void*>(newer.model->m_particleEmitters[i]),
                          static_cast<const void*>(kNewTexture));
            return std::string(line);
        };
        Check(particleCalls(2) == std::vector<std::string>{call(0), call(1)} && particleCalls(1) == std::vector<std::string>{call(2)},
              "a newer model's particles given the texture they draw: at their stride, multi-texture by its first, past the textures 0");

        stock::Unstub(off::CParticleEmitter2::SetTexture);
        stock::Unstub(off::CRibbonEmitter::ReplaceTexture);
        stock::Unstub(off::TextureGetGxTex);
        stock::Stub(off::HandleClose, reinterpret_cast<const void*>(&NoClose)); // the harness's own
        stock::Unstub(off::HandleDuplicate);
    }
