// SPDX-License-Identifier: GPL-3.0-or-later
// Wide indices: submesh starts past 65535 read as (level << 16) | indexStart, filled, drawn and picked.

// Index fills past 65535: the client reads indexStart as 16 bits; the wide start ((level << 16) | indexStart)
// is used only when it lands inside the skin's triangle array (wxl-modern-m2-skin-layout).

#include "WideIndices.hpp"
#include "wide/Wide.hpp"

#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/M2ModelOptGeo.hpp"

using namespace wxl;

namespace
{
    namespace off = offsets;
    using namespace wxl_modern_m2::wide;

    Hook<off::CM2Model::SetIndicesFn>   g_origSetModelIndices;
    Hook<off::CM2Shared::SetIndicesFn>  g_origSharedSetIndices;
    Hook<off::CM2Shared::SetVerticesFn> g_origSharedSetVertices;

    M2SkinProfile* SkinOf(void* model)
    {
        return model ? *At<M2SkinProfile*>(model, off::CM2Shared::fields::m_skinData) : nullptr;
    }

    // The original runs first in every fill hook: it creates and sizes the buffer. Its dirty flags are read
    // before, as it clears them: only a real rebuild is refilled.
    uint32_t __fastcall hkSetModelIndices(void* instance, void* edx)
    {
        void* model = instance ? *At<void*>(instance, off::CM2Model::fields::m_shared) : nullptr;
        M2SkinProfile* skin = SkinOf(model);
        void* geo = instance ? *At<void*>(instance, off::CM2Model::fields::m_optGeo) : nullptr;
        const bool rebuilding = geo && !BufferHolds(*At<void*>(geo, off::M2ModelOptGeo::fields::m_indexBuf));

        const uint32_t result = g_origSetModelIndices(instance, edx);
        if (!result || !rebuilding || !UsesWideStarts(skin)) return result;
        NoteWideSkin(skin);
        RefillInstanceIndices(instance, *skin, UsesGlobalIndices(model));
        return result;
    }

    uint32_t __fastcall hkSharedSetIndices(void* model, void* edx)
    {
        M2SkinProfile* skin = SkinOf(model);
        const bool rebuilding = model && !BufferHolds(*At<void*>(model, off::CM2Shared::fields::m_indexBuf));

        const uint32_t result = g_origSharedSetIndices(model, edx);
        if (!result || !rebuilding || !UsesWideStarts(skin)) return result;
        NoteWideSkin(skin);
        RefillSharedIndices(model, *skin, UsesGlobalIndices(model));
        return result;
    }

    uint32_t __fastcall hkSharedSetVertices(void* model, void* edx, int texCoordSet)
    {
        M2SkinProfile* skin = SkinOf(model);
        const bool rebuilding = model && !BufferHolds(*At<void*>(model, off::CM2Shared::fields::m_vertexBuf));

        const uint32_t result = g_origSharedSetVertices(model, edx, texCoordSet);
        if (!result || !rebuilding || !NeedsWideVertices(skin)) return result;
        RefillWideVertices(model, *skin);
        return result;
    }
}

void wxl_modern_m2::StopWideIndices() { DetachRoutedDraws(); }

bool wxl_modern_m2::InstallWideIndices()
{
    if (!g_origSetModelIndices.Attach("CM2Model::SetIndices", &hkSetModelIndices)) return false;
    if (!g_origSharedSetIndices.Attach("CM2Shared::SetIndices", &hkSharedSetIndices)) return false;
    if (!AttachDrawHooks()) return false;
    if (!g_origSharedSetVertices.Attach("CM2Shared::SetVertices", &hkSharedSetVertices)) return false;
    if (!AttachPickingHook()) return false;
    Log::Info("m2native-indices: submesh triangle starts read and drawn as "
              "(level << 16) | indexStart; a model past a 16-bit vertex address is filled and "
              "drawn one submesh window at a time");
    return true;
}
