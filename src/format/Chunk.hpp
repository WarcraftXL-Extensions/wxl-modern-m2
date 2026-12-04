// SPDX-License-Identifier: GPL-3.0-or-later
// A model file's chunk or header array handler: which file it lives in, its layout, and what takes its data.

#pragma once

#include <cstdint>
#include <span>

namespace wxl_modern_m2::format
{
    /// The files of a model.
    enum class FileKind : uint8_t
    {
        Model,   ///< .m2: MD20 (the client's) or MD21 (chunks around an MD20 block)
        Skin,    ///< <model>NN.skin: one skin profile
        LodSkin, ///< <model>_lodNN.skin: a distance skin profile
        Anim,    ///< .anim: a sequence's keys, raw (the client's) or chunked (AFM2, AFSA, AFSB)
        Skel,    ///< .skel: bones, sequences and attachments shared by models
        Bone,    ///< .bone: an alternative set of bone matrices
        Phys,    ///< .phys: rigid bodies, shapes and joints
        Count,
    };

    /// A chunk of the file, or an array of its header (MD20, SKIN), keyed by the array's offset in the header.
    enum class Scope : uint8_t
    {
        Chunk,
        Header,
    };

    /// What the data goes to.
    enum class Destination : uint8_t
    {
        Client,    ///< the client's own structures (its loaders, replaced natively)
        Extension, ///< a system this extension adds (distance skins, physics, waterfalls...)
    };

    /// The header count a chunk's records follow, when they follow one.
    enum class CountOf : uint8_t
    {
        None,
        Textures,
        Particles,
        Lights,
        MaterialsAndParticles,
        SkinProfilesAtLeast, ///< the skin profiles, then any distance skins
    };

    /// One chunk id (or header array) of one file kind and version range: its layout and its destination.
    struct Handler
    {
        FileKind kind;
        Scope scope;
        uint32_t tag;        ///< Chunk: the tag as the file's first four bytes read; Header: the array's offset
        uint16_t version;    ///< the first version it holds for (model: MD20 version; others: 0)
        uint16_t versionMax; ///< the last
        uint32_t recordSize; ///< the data is whole records of this size (0: no records)
        uint32_t fixedSize;  ///< the data is exactly this size (0: any)
        CountOf count;       ///< the records number this header count
        bool padded;         ///< the data is padded to 16 bytes after its records
        bool array;          ///< the data starts with a count and an offset from the chunk to its records
        Destination destination;
        const char* name;    ///< the handler's name, as the coverage report and /wxl show it
    };

    /// The header counts a model chunk's layout is held to.
    struct Counts
    {
        uint32_t textures = 0, particles = 0, lights = 0, materials = 0, skinProfiles = 0;
    };

    /// Why a chunk does not match its handler's layout, or null.
    const char* LayoutProblem(const Handler& h, std::span<const uint8_t> data, const Counts& counts);

    const char* KindName(FileKind kind);
}
