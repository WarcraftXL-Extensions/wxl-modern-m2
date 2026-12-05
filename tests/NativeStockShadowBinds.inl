// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's shadow batch draw: the buffers each pass draws from (CM2Model_RenderBatchShadowMap on the rig
// of NativeStockShadowBatch.inl, the device holding another model's buffers at first). A batch of several instances
// drawn in several passes (one instance a pass from 38 bones, three from 19 to 25) binds the shared model's index and vertex
// buffers once, before its first pass, and every pass draws from them, the last pass of one instance too. A batch of
// one instance draws from what its caller bound, and not at all where the device holds no index buffer, no vertex
// stream, another model's (its base vertex past the shared model's vertices) or one of no item size (the device's base
// vertex a division by zero); nor does a batch of several instances whose buffers the shared model cannot make.
// Wow.exe draws in each of these cases, from whatever the device holds.

#pragma once

    /// An outcome's draws: how many, how many from the shared model's buffers, the buffer binds (before and after the
    /// first draw).
    struct ShadowDraws
    {
        uint32_t draws = 0, own = 0, binds = 0, bindsAfterDraw = 0;
    };
    ShadowDraws DrawsOf(const ShadowRig& r, const ShadowOutcome& o)
    {
        char own[40];
        std::snprintf(own, sizeof own, " ib %08X vb %08X", AddressOf(&r.buffers[0]), AddressOf(&r.buffers[1]));
        ShadowDraws d;
        for (const std::string& call : o.calls)
        {
            const bool bind = call.rfind("indices ", 0) == 0 || call.rfind("vertices ", 0) == 0;
            d.binds += bind;
            d.bindsAfterDraw += bind && d.draws;
            if (call.rfind("draw ", 0) == 0)
                ++d.draws, d.own += call.find(own) != std::string::npos;
        }
        return d;
    }

    void ShadowBinds(ShadowRig& r)
    {
        const CGxDevice& gx = *reinterpret_cast<const CGxDevice*>(r.device.get());
        Check(gx.m_caps.m_streamOffset == 0, "the invented device derives the base vertex from its stream (no stream offsets)");
        M2SkinSection* const s0 = &r.sections[0];
        M2SkinSection* const s1 = &r.sections[1];
        M2SkinSection* forty = r.Copy(9, 1);
        forty->m_boneCount = 40;
        M2SkinSection* twenty = r.Copy(10, 1);
        twenty->m_boneCount = 20;
        int printed = 0;

        // Several passes of one co-instanced batch, another model's buffers bound before it.
        const ShadowDraws one = DrawsOf(r, r.Run(false, {.total = 5, .section = forty, .prev = s1}));
        const ShadowDraws three = DrawsOf(r, r.Run(false, {.total = 7, .section = twenty, .prev = s1}));
        std::printf("shadow binds: 5 instances of 40 bones in %u passes (%u from the shared model's buffers), 7 of 20 bones in "
                    "%u (%u), %u and %u binds\n", one.draws, one.own, three.draws, three.own, one.binds, three.binds);
        Check(one.draws == 5 && one.own == 5 && one.binds == 2 && one.bindsAfterDraw == 0 && three.draws == 3 &&
                  three.own == 3 && three.binds == 2 && three.bindsAfterDraw == 0,
              "a co-instanced shadow batch drawn in several passes: the shared model's buffers bound once before the "
              "first pass, every pass (the last one of one instance too) drawing from them");
        const ShadowCase single{.total = 4, .maxInstances = 1, .section = s1, .prev = s1};
        const bool sameSingle = SameShadow(r, single, "one instance a pass", printed);
        const ShadowDraws wowSingle = DrawsOf(r, r.Run(true, single));
        Check(sameSingle && wowSingle.draws == 4 && wowSingle.own == 4,
              "a co-instanced shadow batch of one instance a pass (a buffer of one): Wow.exe's passes, all from the "
              "shared model's buffers");

        // One instance: the caller's buffers drawn as Wow.exe draws them; none drawn from another model's stream (its
        // base vertex past the buffer), a stream of no item size, no stream.
        const bool sameCaller = SameShadow(r, {.untextured = 1, .section = s0}, "the caller's buffers", printed);
        uint32_t wowDraws = 0, wowForeign = 0, nativeDraws = 0;
        for (const ShadowHeld held : {ShadowHeld::kForeign, ShadowHeld::kZeroStride, ShadowHeld::kNone})
        {
            const ShadowCase c{.untextured = 1, .section = s0, .held = held};
            const ShadowOutcome wow = r.Run(true, c);
            wowDraws += DrawsOf(r, wow).draws;
            nativeDraws += DrawsOf(r, r.Run(false, c)).draws;
            for (const std::string& call : wow.calls)
                wowForeign += call.rfind("draw ", 0) == 0 &&
                              std::strtoul(call.c_str() + call.find(" vb ") + 4, nullptr, 16) == AddressOf(&r.buffers[3]);
        }
        std::printf("shadow binds: a batch of one instance on buffers not its own: Wow.exe draws %u (%u from another "
                    "model's stream at base vertex 0x%X), the native %u\n",
                    wowDraws, wowForeign, r.buffers[3].m_index / r.buffers[3].m_itemSize, nativeDraws);
        Check(sameCaller, "a shadow batch of one instance on its caller's buffers as Wow.exe draws it");
        Check(wowDraws == 3 && wowForeign == 1 && nativeDraws == 0,
              "a shadow batch of one instance not drawn on another model's vertex stream (a base vertex past its "
              "buffer), a stream of no item size or no buffer, where Wow.exe draws");

        // Several instances whose buffers the shared model cannot make: both asked, nothing drawn.
        g_shadowBindFails = true;
        const ShadowDraws failed = DrawsOf(r, r.Run(false, {.total = 3, .section = s1, .prev = s1}));
        const ShadowDraws wowFailed = DrawsOf(r, r.Run(true, {.total = 3, .section = s1, .prev = s1}));
        g_shadowBindFails = false;
        Check(failed.binds == 2 && failed.draws == 0 && wowFailed.draws > 0 && wowFailed.own == 0,
              "a co-instanced shadow batch whose buffers are not made: not drawn (Wow.exe draws from another model's)");
    }
