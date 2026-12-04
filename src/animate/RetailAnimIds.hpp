// SPDX-License-Identifier: GPL-3.0-or-later
// A unit's animation past the client's 506 (retail's, AnimationData ids 506 and up) played when its model has it.
//
// The client keeps an animation id only when its AnimationData (506 rows, 0..505) or its fallbacks lead to a sequence
// of the model: CGUnit_C::ResolveAnimForModel (Wow.exe 0x007176F0) walks the id's fallbacks and gives up past 505
// (0x007177F7 `cmp esi, 0x1fa`; CM2Model::HasSequenceFallbackById 0x00826050 returns false for any id past 0x1F9), then
// takes its tier's default (CGUnit_C::FindDefaultAnimForTier 0x00717600: Stand on the ground). A retail model's sequence
// 1240 (a guard at rest) is thus played as Stand, though the model has it. Every animation a unit chooses goes through
// that function: a state emote (UNIT_NPC_EMOTESTATE, CGUnit_C::ChooseEmoteAnim 0x007171C0, no cap) by
// CGUnit_C::PlayBaseAnimation 0x007385C0 (its call at 0x0073876F, skipped when its flags hold 4), and again at the end of every base
// sequence (CGUnit_C::OnBaseAnimEnd 0x0073B510 -> UpdateBaseAnimation(16) 0x0073AC30 -> PlayBaseAnimation) and of every
// key bone's (CGUnit_C::OnKeyBoneAnimEnd 0x00737BD0). Past it nothing refuses an id past 505: PlayBaseAnimation's
// behaviour tests read AnimationData by id within its bounds and give "no behaviour" (506) outside them, and
// CM2Model::SetBoneSequence 0x00832AB0 keeps any id the model has (CM2Model::SequenceFallbackById 0x00826350 returns it
// first when CM2Model_HasSequenceId 0x00825E00 finds it).
//
// A one-shot emote (SMSG_EMOTE) has a cap of its own: CGUnit_C::PlayEmoteAnimation 0x0073AB90 returns for an Emotes
// row's AnimID past 505 (0x0073ABC1 `cmp ecx, 0x1fa`).
//
// Here: ResolveAnimForModel keeps an id past 505 its model has (on the ground tier), and PlayEmoteAnimation plays such
// an emote as the client plays one of its own ids (its tests, then PlayBaseAnimation with flag 4: the resolution
// skipped, its answer known). Anything else is the client's.

#pragma once

#include <cstdint>

struct ModernM2AnimateSettings;

namespace wxl_modern_m2::animate
{
    /// The client's last AnimationData id (0x1F9 = 505, its 506 rows 0..505).
    inline constexpr uint32_t kClientAnimLast = 505;
    /// The client's "no animation" (ANIM_COUNT, 0x1FA): CGUnit_C::ChooseAnimation's answer when nothing is chosen, which
    /// CGUnit_C::OnKeyBoneAnimEnd 0x00737BD0 hands to the resolver as it is (its stock answer: the tier's default). Retail
    /// has an AnimationData row 506 (Emotes 479 ONESHOT_SNIFF plays it): that one is played by the one-shot path only.
    inline constexpr uint32_t kClientAnimNone = 506;

    /// The ids the resolver's hook decides on: past 505, not the client's "no animation", a sequence id (16 bits; -1 is
    /// "none" too).
    constexpr bool ResolverDecides(uint32_t id) { return id > kClientAnimLast && id != kClientAnimNone && id <= 0xFFFF; }

    /// What becomes of an animation id at the client's resolution.
    enum class Verdict : uint8_t
    {
        Stock,      ///< 505 or under: the client's own walk.
        Kept,       ///< past 505, the model has it: kept as it is.
        NotInModel, ///< past 505, the model has no such sequence: the client's walk (its tier's default, Stand).
        OtherTier,  ///< past 505 on another tier than the ground's (swimming, flying): the client's walk (not confirmed).
        NotReady,   ///< past 505, the model not loaded: the client's walk (which then gives the id back as it is).
        Off,        ///< past 505, RetailAnimationIds off: the client's walk.
    };

    /// The rule alone, device-free: an id past 505 is kept when the setting is on, the unit is on the ground tier
    /// (CGUnit_C::m_animTier 0, AnimationData's BehaviorTier of Stand), its model is loaded and has the id.
    constexpr Verdict Decide(bool enabled, uint32_t id, int32_t tier, bool modelReady, bool modelHasId)
    {
        if (id <= kClientAnimLast)
            return Verdict::Stock;
        if (!enabled)
            return Verdict::Off;
        // Another tier's default is the client's choice for a swimming or flying unit (its idle of that tier); a
        // retail id has no tier of its own to map to here (not confirmed: what retail plays there is not read).
        if (tier != 0)
            return Verdict::OtherTier;
        if (!modelReady)
            return Verdict::NotReady;
        return modelHasId ? Verdict::Kept : Verdict::NotInModel;
    }

    /// Hooks CGUnit_C::ResolveAnimForModel and CGUnit_C::PlayEmoteAnimation (both pass through to the client's when
    /// RetailAnimationIds is off); logs what is in.
    bool Install(const ModernM2AnimateSettings& settings);

    /// RetailAnimationIds followed live; logs a change.
    void Configure(const ModernM2AnimateSettings& settings);

    /// Once a frame: a summary line each minute something past 505 was asked.
    void Frame();

    /// The summary at once (world leave), when something was asked since the last.
    void Summary(const char* when);
}
