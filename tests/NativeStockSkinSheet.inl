// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's skin sheet texture: a retail sheet through a device reset and the model's streaming state bits.

#pragma once

    void SkinSheetUpload()
    {
        // A retail skin sheet's texture through a device reset, as CGxDeviceD3d drives it: ITexUpload (0x006A2D80) a Lock,
        // a Latch per level, an Unlock; ITexForceRecreation (0x006A2AA0) a Recreate; ITexUpload again. Every Latch hands
        // the CPU copy's level and its stride (UpdateBaseTexture's rule); the Recreate composes nothing and reads no file.
        namespace skin = wxl_modern_m2::character::skin;
        alignas(16) static uint8_t component[0x530] = {};
        for (const uint32_t format : {0u, 1u, 2u})
        {
            Check(skin::AdoptForTest(component, 2048, 1024, format), "a 2048x1024 sheet adopted");
            auto upload = [&](std::vector<const void*>& seen, std::vector<uint32_t>& strides) {
                uint32_t stride = 0;
                const void* texels = nullptr;
                skin::UpdateSheetTexture(0, 2048, 1024, 0, 0, component, stride, texels);
                for (uint32_t level = 0, w = 2048, h = 1024; level < 12; ++level, w = std::max(w / 2, 1u), h = std::max(h / 2, 1u))
                {
                    texels = nullptr;
                    skin::UpdateSheetTexture(1, w, h, 0, level, component, stride, texels);
                    seen.push_back(texels);
                    strides.push_back(stride);
                }
                skin::UpdateSheetTexture(2, 2048, 1024, 0, 0, component, stride, texels);
            };
            const skin::Counters before = skin::Seen();
            std::vector<const void*> first, second;
            std::vector<uint32_t> s1, s2;
            upload(first, s1);
            uint32_t stride = 0;
            const void* texels = nullptr;
            skin::UpdateSheetTexture(3, 2048, 1024, 0, 0, component, stride, texels); // Recreate
            upload(second, s2);
            const skin::Counters after = skin::Seen();
            const uint32_t block = format == 0 ? 0 : format == 1 ? 8 : 16;
            bool levels = true;
            for (uint32_t level = 0, w = 2048; level < 12; ++level, w = std::max(w / 2, 1u))
                levels = levels && first[level] && s1[level] == (block ? std::max(block * (w >> 2), block) : 4 * w);
            Check(levels && first == second && s1 == s2, "every Latch hands its level of the CPU copy, the same after a Recreate");
            Check(after.recreates == before.recreates + 1 && after.composed == before.composed && after.fileReads == before.fileReads &&
                      after.latches == before.latches + 24,
                  "a Recreate composes nothing and reads no file");
            texels = nullptr;
            skin::UpdateSheetTexture(1, 4096, 4096, 0, 12, component, stride, texels);
            Check(!texels, "a level past the sheet's: no texels (ITexUpload skips it)");
            skin::ForgetForTest(component);
            texels = &stride;
            skin::UpdateSheetTexture(1, 2048, 1024, 0, 0, component, stride, texels);
            Check(!texels, "a component gone: no texels, nothing read through its address");
        }
        // A model hidden before its first sheet by the bits UpdateModelStreamingState (0x004E6AE0) clears, then shown
        // again with only the bits it had.
        alignas(16) static uint8_t model[0x400] = {};
        auto flags = [&]() -> uint32_t& { return *reinterpret_cast<uint32_t*>(model + 0x10); };
        flags() = 0x10008u | 0x4u;
        const uint32_t cleared = skin::HideModel(model);
        Check(cleared == 0x10008u && flags() == 0x4u, "a model hidden: 0x8 and 0x10000 cleared, the rest kept");
        skin::ShowModel(model, cleared);
        Check(flags() == 0x1000Cu, "shown again: the same bits");
        *reinterpret_cast<void**>(model + 0x48) = model; // attached to a parent
        flags() = 0x20080u | 0x8u;
        Check(skin::HideModel(model) == 0x20080u && flags() == 0x8u, "an attached model: 0x80 and 0x20000 cleared");
    }
