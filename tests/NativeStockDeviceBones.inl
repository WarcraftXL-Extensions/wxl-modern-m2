// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's device bone budget (native/DeviceBones.hpp): its values for chosen vertex constant counts, and
// beside Wow.exe's own choice of a skin profile (CM2Shared::Initialize on a made-up client model of four profiles) for
// the same invented device.

#pragma once

    // ---- the device's bone budget ----

    std::vector<uint32_t> g_profilesAsked; // the skin profiles CM2Shared::LoadSkinProfile was asked, in order

    int32_t __fastcall RecordSkinProfile(CM2Shared*, void*, uint32_t profile)
    {
        g_profilesAsked.push_back(profile);
        return 0;
    }

    void DeviceBonesTests(CM2Cache* cache)
    {
        namespace nat = wxl_modern_m2::native;
        auto deviceMemory = std::make_unique<uint8_t[]>(sizeof(CGxDevice));
        std::memset(deviceMemory.get(), 0, sizeof(CGxDevice));
        auto* device = reinterpret_cast<CGxDevice*>(deviceMemory.get());
        CGxDevice*& global = *reinterpret_cast<CGxDevice**>(off::g_theGxDevicePtr);
        CGxDevice* const was = global;
        global = device;

        // The values themselves, on a shared model of the test's cache (vertex programs on).
        auto sharedMemory = std::make_unique<uint8_t[]>(sizeof(CM2Shared));
        std::memset(sharedMemory.get(), 0, sizeof(CM2Shared));
        auto* shared = reinterpret_cast<CM2Shared*>(sharedMemory.get());
        shared->m_cache = cache;
        struct Expected
        {
            uint32_t constants, bones;
        };
        const Expected kExpected[] = {{256, 64}, {192, 53}, {193, 43}, {0, 256}, {31, 256}, {32, 0}, {34, 0}, {35, 1}, {96, 21},
                                      {1024, 256}};
        bool right = true;
        for (const Expected& e : kExpected)
        {
            device->m_caps.m_shaderConstants[0] = e.constants;
            const uint32_t bones = nat::DeviceBones(shared);
            if (bones != e.bones)
                std::printf("  DeviceBones: %u constants give %u bones, not %u\n", e.constants, bones, e.bones);
            right = right && bones == e.bones;
        }
        device->m_caps.m_shaderConstants[0] = 96;
        const int32_t without = WithoutDevice([&] { return static_cast<int32_t>(nat::DeviceBones(shared)); });
        Check(right && without == 256, "DeviceBones: 64 for 256 constants, 53 for 192, 43 for 193, 256 below the reserve, 0 for 32 "
                                       "to 34, 256 past the ceiling or without vertex programs");

        // Wow.exe's own choice of a profile for each device, beside our budget for the same model and device: the same
        // budget leads to the same profile, a larger one never to a later profile.
        std::vector<uint8_t> four = MadeUp(false).first;
        const uint32_t profiles = 4;
        std::memcpy(four.data() + 0x44, &profiles, 4);
        const uint32_t kConstants[] = {0, 31, 32, 35, 96, 192, 193, 256, 1024};
        std::vector<int64_t> picked;
        std::vector<uint32_t> budget;
        for (const uint32_t constants : kConstants)
        {
            device->m_caps.m_shaderConstants[0] = constants;
            Model m(cache, four, "made\\four.m2");
            if (!m.parsed)
                break;
            g_profilesAsked.clear();
            g_textures.clear();
            stock::Stub(off::CM2Shared::LoadSkinProfile, reinterpret_cast<const void*>(&RecordSkinProfile));
            Unstubbed(off::CM2Shared::Initialize, reinterpret_cast<const void*>(&InitializeStub),
                      [&] { return reinterpret_cast<FinishFn>(off::CM2Shared::Initialize)(m.shared, nullptr); });
            stock::Unstub(off::CM2Shared::LoadSkinProfile);
            // No profile asked: the budget fits none, a choice past the last profile.
            picked.push_back(g_profilesAsked.empty() ? int64_t{profiles} : static_cast<int64_t>(g_profilesAsked[0]));
            budget.push_back(nat::DeviceBones(m.shared));
            std::printf("  %u vertex constants: Wow.exe picks profile %lld (%zu asked; 4 is none), DeviceBones %u\n", constants,
                        static_cast<long long>(picked.back()), g_profilesAsked.size(), budget.back());
            m.Destroy();
        }
        global = was;
        bool consistent = picked.size() == std::size(kConstants);
        for (size_t i = 0; consistent && i < picked.size(); ++i)
        {
            for (size_t j = 0; consistent && j < picked.size(); ++j)
                consistent = budget[i] == budget[j] ? picked[i] == picked[j] : budget[i] > budget[j] || picked[i] >= picked[j];
        }
        Check(consistent, "DeviceBones beside Wow.exe's profile choice: the same budget the same profile, a smaller one never an "
                          "earlier profile, none when it fits none (192 and 193 constants included)");
    }
