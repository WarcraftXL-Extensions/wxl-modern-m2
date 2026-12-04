// SPDX-License-Identifier: GPL-3.0-or-later
// Where a model's alpha comes from. The LOD's screen door (lod/FadeAlpha.hpp) was written for a doodad's fade by size and
// distance (CWorldScene::AddDoodadDefModelToModelScene, Wow.exe 0x00791CB0), but it also caught a unit's alpha: every
// frame CGUnit_C::ApplyAlpha (0x0071AC30) writes the unit's aura alpha and its fade in/out into CM2Model::m_fadeAlpha
// (Unit_C.cpp:6581 in the client's source). A unit made invisible was then drawn opaque with a few of its pixels kept:
// "speckled" instead of faded. A unit seen at alpha < 1 this frame is remembered here and left to the client's own
// blended pass; the levels' cross-fade (a different role, lod/Fade.hpp) is untouched.

#pragma once

#include <cstddef>
#include <cstdint>

namespace wxl_modern_m2::lod::fadesource
{
    /// Installs the observer of CGUnit_C::ApplyAlpha. False when the client's function could not be hooked.
    bool Install();

    /// The set of units seen faded is for one frame only.
    void NewFrame();

    /// True when a model has been given a unit's alpha this frame (and a screen door must not take it).
    bool UnitFaded(const void* model);

    /// One opaque batch of such a model left blended instead of screen-doored.
    void NoteBlended();

    /// An attached child gets its alpha from its parent: CM2Model::AnimateAttachmentsMT (0x0082E550) calls the child's
    /// AnimateMT with `alpha = parent.m_effectiveAlpha` and `alpha2 = parent.m_alpha` (M2Model.cpp:4925-4927). Its own
    /// m_fadeAlpha can stay 1 while the whole piece is transparent, so it must inherit the parent's unit-fade mark.
    /// Called once a root has been animated (its attachment list is then complete).
    void Propagate(const void* root);

    /// A line in the log with the frames' and the session's counts, at a world's leave.
    void Summary();

    /// Developer trace: comma-separated parts of file names (empty: none). One `fade source decision` line per world
    /// batch of a named model, at most 200 a world, so an intermittent screen door can be told from a missing mark.
    void ConfigureTrace(const char* parts);

    /// Called at the screen-door decision of a batch; `role` is the level role before it is changed.
    void NoteDecision(const void* model, float alpha, uint32_t role, float mix, bool screenDoor);

    /// The rule without the hook, so it can be held to a test: a screen door only when the setting is off or the model's
    /// alpha is not the unit's own.
    inline bool ScreenDoor(bool unitFaded, bool settingOn) { return !(settingOn && unitFaded); }

    /// True for a model path that is never a map doodad's distance fade (creatures, characters, items, spells).
    inline bool NonDoodadPath(const char* path)
    {
        if (!path)
            return false;
        while (*path == '\\' || *path == '/')
            ++path;
        auto starts = [&](const char* prefix, size_t n) {
            for (size_t i = 0; i < n; ++i) {
                char c = path[i];
                if (c >= 'A' && c <= 'Z')
                    c = static_cast<char>(c - 'A' + 'a');
                if (c != prefix[i])
                    return false;
            }
            return path[n] == '\\' || path[n] == '/';
        };
        return starts("creature", 8) || starts("character", 9) || starts("item", 4) || starts("spells", 6);
    }
}
