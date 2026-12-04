// SPDX-License-Identifier: GPL-3.0-or-later
// The settings of the animation ids past the client's 505 (animate/RetailAnimIds.hpp).

#pragma once

#include <wxl/Annotate.hpp>

struct WXL_SETTINGS("ModernM2") ModernM2AnimateSettings
{
    /// A unit's animation past the client's 505 (retail's AnimationData ids: a guard at rest 1240, leaning 1260,
    /// scrubbing 1272...) kept when its model has the sequence, on the ground: a state emote (UNIT_NPC_EMOTESTATE) of such
    /// an animation loops on it, a one-shot emote (SMSG_EMOTE) of one plays. Off: the client's, which plays its tier's
    /// default (Stand) for a state and nothing for a one-shot. The log's "retail animation ids" lines tell each model and
    /// id the first time, and a summary each minute. Followed live.
    WXL_SETTING() bool RetailAnimationIds = true;
};
