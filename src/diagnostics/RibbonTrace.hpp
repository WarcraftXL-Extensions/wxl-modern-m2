// SPDX-License-Identifier: GPL-3.0-or-later
// RibbonTrace (debug): a named model's first ribbon, once a second: the frames it was drawn in, its edges, its alpha and
// the model's sequence; and each change of sequence. 120 lines at most.

#pragma once

#include "client/Types.hpp"

struct ModernM2DiagnosticsSettings;

namespace wxl_modern_m2::diagnostics
{
    /// The comma-separated parts of the file names traced (any case); empty: none.
    void SetRibbonTrace(const char* parts);

    /// Takes RibbonTrace (render/DiagnosticsSettings.hpp), at start and while the game runs.
    void Configure(const ModernM2DiagnosticsSettings& settings);

    /// Whether a model is one of RibbonTrace's.
    bool RibbonTraced(const char* fileName);

    /// One frame of a model's first ribbon, after its update (CM2Model::AnimateST, the main thread): `alpha` its alpha.
    void TraceRibbon(const client::CM2Model* model, const client::CRibbonEmitter* emitter, float alpha);
}
