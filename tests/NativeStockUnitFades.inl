// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's unit fades, on the batch readers' rig (NativeStockBatchReaders.inl): a unit coming in (a
// character's spawn fade, character/sheet/SpawnFade.hpp: held at 0, then eased to 1 and forgotten), going out (the
// client's fade into CM2Model::m_fadeAlpha) and hidden (its alpha 0, its attachments' with it). The native AnimateMT
// makes the model's alpha its base alpha times the fade times the spawn fade's factor; at each alpha a fade passes, the
// native readers draw the unit's batches from 0.0001 and cast its shadow from 0.55 (the client's thresholds): the shadow
// goes before the body and comes back after it. A unit's model, its attachments and a model of base alpha below 1 are
// left to the blended pass, never screen-doored, for the frame (lod/FadeSource.hpp).

#pragma once

    /// What the native readers give a unit at one alpha: its batches drawn, its shadow batches (both lists), the
    /// attachments' among them.
    struct UnitFadeStep
    {
        uint32_t drawn = 0, shadows = 0, childShadows = 0;
    };
    UnitFadeStep UnitAt(BatchRig& r, float alpha)
    {
        namespace nat = wxl_modern_m2::native;
        CM2Model* const model = r.main.model;
        model->m_alpha = alpha;
        for (CM2Model* child = model->m_attachList; child; child = child->m_attachNext)
            child->m_alpha = alpha; // AnimateMT passes the parent's alpha down (alpha2)
        r.lists[0].m_count = r.lists[1].m_count = 0;
        UnitFadeStep s;
        s.drawn = nat::CM2Model_GetNumGeometryBatches(model, nullptr);
        reinterpret_cast<GatherFn>(off::CM2Model::GatherModelBatchesShadowMap)(model, nullptr, r.lists[0], r.lists[1]);
        for (const CModelBatchList& list : {r.lists[0], r.lists[1]})
            for (uint32_t k = 0; k < list.m_count; ++k)
                ++s.shadows, s.childShadows += list.m_batches[k].m_model != model;
        return s;
    }

    void UnitFades()
    {
        namespace spawn = wxl_modern_m2::character::spawnfade;
        namespace source = wxl_modern_m2::lod::fadesource;
        namespace nat = wxl_modern_m2::native;
        stock::Stub(off::CM2Model::AnimateSM, reinterpret_cast<const void*>(&RecordAnimateSM));
        stock::Stub(off::CM2Model::GatherModelBatchesShadowMap, reinterpret_cast<const void*>(&nat::CM2Model_GatherModelBatchesShadowMap));
        BatchRig r;
        r.Children(1);
        CM2Model* const unit = r.main.model;
        CM2Model* const child = unit->m_attachList;
        unit->m_baseAlpha = child->m_baseAlpha = 1.0f;

        // Coming in: the spawn fade's factor below 1 at once, never falling, 1 once held and eased, then forgotten.
        const float unstarted = spawn::Factor(unit);
        spawn::Start(unit);
        const float first = spawn::Factor(unit);
        const UnitFadeStep held = UnitAt(r, unit->m_baseAlpha * first);
        const auto start = std::chrono::steady_clock::now();
        const auto span = std::chrono::milliseconds(static_cast<int>(spawn::kHoldMs + spawn::kFadeMs) + 40);
        float last = first;
        bool rising = true;
        while (std::chrono::steady_clock::now() - start < span)
        {
            const float f = spawn::Factor(unit);
            rising = rising && f >= last && f <= 1.0f;
            last = f;
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        last = spawn::Factor(unit);
        spawn::Start(child);
        spawn::Cancel(child);
        const float cancelled = spawn::Factor(child);
        std::printf("unit fades: spawn factor %.3f at its start (%u batches drawn, %u shadows), 1 after %lld ms: %s\n", first,
                    held.drawn, held.shadows, static_cast<long long>(span.count()), last == 1.0f && rising ? "yes" : "NO");
        Check(unstarted == 1.0f && first >= 0.0f && first < 1.0f && rising && last == 1.0f && cancelled == 1.0f,
              "a unit coming in: the spawn fade's factor below 1 at its start, never falling, 1 once over, 1 when cancelled");

        // Going out and coming in: the alphas a fade passes, high to low (the reverse order gives the same steps).
        const float alphas[] = {1.0f, 0.75f, 0.55f, std::nextafter(0.55f, 0.0f), 0.2f, 0.0001f, std::nextafter(0.0001f, 0.0f)};
        bool ladder = true;
        for (const float alpha : alphas)
        {
            const UnitFadeStep s = UnitAt(r, alpha);
            const bool drawn = !(alpha < 0.0001f), cast = !(alpha < 0.55f);
            ladder = ladder && (s.drawn > 0) == drawn && (s.shadows > 0) == cast && (s.childShadows > 0) == cast;
            if (std::getenv("WXL_STOCK_VERBOSE"))
                std::printf("  unit fades: alpha %.6f: %u batches drawn, %u shadows (%u the attachment's)\n", alpha, s.drawn,
                            s.shadows, s.childShadows);
        }
        Check(ladder, "a unit going out or coming in: drawn from alpha 0.0001, its shadow and its attachment's cast from 0.55");

        // Hidden: nothing drawn or cast, the attachments' neither; the spawn fade's hold the same.
        const UnitFadeStep hidden = UnitAt(r, 0.0f);
        Check(hidden.drawn == 0 && hidden.shadows == 0 && held.shadows == 0 && (first > 0.0f || held.drawn == 0),
              "a hidden unit (alpha 0, its spawn fade held): no batch drawn, no shadow cast, its attachment's neither");

        // The blended pass: a doodad at its full alpha is screen-doored; a unit's model (by its path or its base alpha
        // below 1) and its attachment are not, and a mark carried to the attachment lasts the frame.
        source::NewFrame();
        std::snprintf(r.main.shared->m_fileName, sizeof r.main.shared->m_fileName, "world\\invented\\lamp.m2");
        const bool doodad = !source::UnitFaded(unit) && !source::UnitFaded(child) && source::ScreenDoor(source::UnitFaded(child), true);
        unit->m_baseAlpha = 0.5f;
        const bool faded = source::UnitFaded(unit) && source::UnitFaded(child) && !source::ScreenDoor(source::UnitFaded(child), true);
        source::Propagate(unit);
        unit->m_baseAlpha = 1.0f;
        const bool carried = !source::UnitFaded(unit) && source::UnitFaded(child);
        source::NewFrame();
        const bool cleared = !source::UnitFaded(child);
        std::snprintf(r.main.shared->m_fileName, sizeof r.main.shared->m_fileName, "creature\\invented\\unit.m2");
        const bool creature = source::UnitFaded(unit) && source::UnitFaded(child);
        Check(doodad && faded && carried && cleared && creature,
              "a unit's model and its attachment left to the blended pass (by path, base alpha or a mark of the frame), a "
              "doodad screen-doored");
        source::NewFrame();

        stock::Unstub(off::CM2Model::GatherModelBatchesShadowMap);
        stock::Unstub(off::CM2Model::AnimateSM);
    }
