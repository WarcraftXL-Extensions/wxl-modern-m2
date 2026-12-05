// SPDX-License-Identifier: GPL-3.0-or-later
// The client's functions the wrappers call (native/Natives.hpp), at their entry points until the hooks are in.

#include "native/Natives.hpp"

#include "wxl/offsets/CCharacterComponent.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/free/M.hpp"

namespace wxl_modern_m2::native
{
    namespace off = wxl::offsets;

    Originals g_original = {
        .sharedDtor = reinterpret_cast<decltype(Originals::sharedDtor)>(off::CM2Shared::CancelAllDeferredSequences::CM2Shared::dtor),
        .initialize = reinterpret_cast<decltype(Originals::initialize)>(off::CM2Shared::Initialize),
        .substituteSimpleShaders = reinterpret_cast<decltype(Originals::substituteSimpleShaders)>(off::CM2Shared::SubstituteSimpleShaders),
        .makeSkinFileName = reinterpret_cast<decltype(Originals::makeSkinFileName)>(off::MakeSkinFileName),
        .makeAnimFileName = reinterpret_cast<decltype(Originals::makeAnimFileName)>(off::MakeAnimFileName),
        .setPrimaryBoneSequence = reinterpret_cast<decltype(Originals::setPrimaryBoneSequence)>(off::CM2Model::SetPrimaryBoneSequence),
        .applyMonsterGeosets = reinterpret_cast<decltype(Originals::applyMonsterGeosets)>(off::CCharacterComponent::ApplyMonsterGeosets),
    };
}
