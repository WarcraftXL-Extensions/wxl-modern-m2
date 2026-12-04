// SPDX-License-Identifier: GPL-3.0-or-later
// FileDataID -> the canonical name the client opens, through the wxl.fdid service.

#pragma once

#include "wxl/abi/Fdid.h"

#include <cstdint>

namespace wxl_modern_m2::bind
{
    /// Room for any name NameOf writes.
    inline constexpr uint32_t kNameSize = 260;

    /// The name of a FileDataID as the client's file layer opens it: the path wxl.fdid gives, else the fallback
    /// "fdid\<id>.<extension>". False (and the fallback written) when no pack names it or the service is absent
    /// (logged once).
    bool NameOf(uint32_t fileDataId, const char* extension, char (&out)[kNameSize]);

    /// The texture file of a MaterialResourcesID (TextureFileData, usage 0) as the client's file layer opens it, or null
    /// when no pack names it or the service is absent.
    const char* MaterialTexture(uint32_t materialResourcesId);

    /// The table NameOf asks instead of the published service (a harness hands its own; null: the service).
    void UseNames(const WXL_FdidApi* table);
}
