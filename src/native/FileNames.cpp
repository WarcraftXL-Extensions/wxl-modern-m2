// SPDX-License-Identifier: GPL-3.0-or-later
// The names of a model's skin and streamed sequence key files: a newer model's by the FileDataIDs its SFID and AFID
// give them, the client's own model's by the client's functions.

#include "bind/FileNames.hpp"
#include "bind/Newer.hpp"
#include "bind/Skeleton.hpp"
#include "bind/SkeletonParent.hpp"
#include "client/Types.hpp"
#include "native/Natives.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/SFile.hpp"

#include <cstddef>
#include <cstring>

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::client;

    namespace
    {
        namespace stock
        {
            inline const auto FileExists = reinterpret_cast<int32_t(__stdcall*)(const char*)>(::wxl::offsets::SFile::FileExists);
        }

        /// The shared model a name function is given the name of: its one caller passes its CM2Shared's m_fileName.
        const CM2Shared* SharedOf(const char* modelName)
        {
            return reinterpret_cast<const CM2Shared*>(modelName - offsetof(CM2Shared, m_fileName));
        }

        /// Writes the name of `fileDataId` into a caller's buffer (both callers hold kNameSize bytes), noting once a
        /// FileDataID no pack names.
        void NameInto(bind::ModelSide& side, const char* modelName, uint32_t fileDataId, const char* extension, const char* what,
                      char* out)
        {
            char name[bind::kNameSize];
            if (!bind::NameOf(fileDataId, extension, name))
                bind::NoteOnce(side, bind::kNoteNames, modelName, what);
            std::memcpy(out, name, std::strlen(name) + 1);
        }

        /// Whether the sequence a key file is named for plays its skeleton's parent's keys (bind::PlaysParents). The
        /// client names it by the id and variation of the sequence it streams, an alias taken to its source: the
        /// model's first sequence of that id and variation that is not an alias (flag 0x40).
        bool ParentsSequence(const CM2Shared& shared, const bind::Skeleton* skeleton, uint32_t id, uint32_t variation)
        {
            if (!skeleton || !skeleton->ownSequences)
                return false;
            const M2Data& data = *shared.m_data;
            const auto* sequences = reinterpret_cast<const M2Sequence*>(static_cast<uintptr_t>(data.m_sequences.m_offset));
            for (uint32_t i = 0; i < data.m_sequences.m_count; ++i)
                if (!(sequences[i].m_flags & 0x40) && sequences[i].m_id == id && sequences[i].m_variationIndex == variation)
                    return bind::PlaysParents(data, skeleton, i);
            return false;
        }
    }

    // MakeSkinFileName, Wow.exe 0x00835A80 (cdecl), called by CM2Shared::LoadSkinProfile alone: a newer model's skin is
    // named by the FileDataID its SFID gives the profile; without one, as the client names it.
    void __cdecl MakeSkinFileName(const char* modelName, uint32_t profile, char* out)
    {
        if (bind::ModelSide* side = bind::Newer(SharedOf(modelName)))
        {
            if (const uint32_t id = bind::IdAt(bind::ChunkOf(*side, "SFID"), profile))
            {
                NameInto(*side, modelName, id, "skin", "a skin FileDataID no pack names takes its fallback name", out);
                return;
            }
            wxl::Log::Warn("models: {}: no skin FileDataID for profile {}: its skin is named as the client names it", modelName, profile);
        }
        g_original.makeSkinFileName(modelName, profile, out);
    }

    // MakeAnimFileName, Wow.exe 0x00835A20 (cdecl), called by CM2Shared::LoadLowPrioritySequence alone: a newer model's
    // key file is named by the FileDataID its AFID (or its skeletons') gives the sequence, a sequence of its skeleton's
    // parent by the parent's, and told when the file layer has no file of that name; named by none (logged at the
    // load), as the client names it.
    void __cdecl MakeAnimFileName(const char* modelName, uint32_t id, uint32_t variation, char* out)
    {
        const CM2Shared* shared = SharedOf(modelName);
        bind::ModelSide* side = bind::Newer(shared);
        const uint32_t fileDataId =
            side ? bind::AnimFileId(bind::ChunkOf(*side, "AFID"), side->skeleton, static_cast<uint16_t>(id), static_cast<uint16_t>(variation),
                                    ParentsSequence(*shared, side->skeleton, id, variation))
                 : 0;
        if (!fileDataId)
        {
            g_original.makeAnimFileName(modelName, id, variation, out);
            return;
        }
        NameInto(*side, modelName, fileDataId, "anim", "a sequence key file's FileDataID no pack names takes its fallback name", out);
        if (!stock::FileExists(out))
            wxl::Log::Warn("models: {}: sequence {}, variation {}: its key file {} is not found", modelName, id, variation, out);
    }
}
