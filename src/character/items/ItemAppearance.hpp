// SPDX-License-Identifier: GPL-3.0-or-later
// A worn item's retail appearance (12.1.7), without the client: the chain from an item to its display and the rules
// that pick its files for one character.
//
// The chain (from the 12.1.7 tables):
//  - ItemModifiedAppearance (ItemID, ItemAppearanceModifierID 0) -> ItemAppearance -> ItemDisplayInfo;
//  - its body textures: ItemDisplayInfoMaterialRes (ComponentSection 0 to 7: the client's sections, the same numbers)
//    -> TextureFileData (MaterialResourcesID, UsageType 0) -> the FileDataID ComponentTextureFileData picks for the
//    character's race, sex and class;
//  - its models: ItemDisplayInfo.ModelResourcesID[2] -> ModelFileData -> the FileDataID ComponentModelFileData picks
//    for the race and sex (and, for a shoulder, its position: 0 left, 1 right);
//  - its models' textures: ItemDisplayInfoModelMatRes (TextureType, ModelIndex) -> TextureFileData;
//  - its geosets: ItemDisplayInfo.GeosetGroup[6]; a helmet's hidden groups: HelmetGeosetData by
//    ItemDisplayInfo.HelmetGeosetVis[sex] and the race.
// Nothing here assumes a table is whole: a row missing anywhere is an item or a file the caller draws as before.

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace wxl_modern_m2::character::items
{
    /// A file a material or a model resource names, with what ComponentTextureFileData or ComponentModelFileData say
    /// of it (`known` false: no row; the file is for anyone).
    struct FileInfo
    {
        uint32_t fdid = 0;
        bool known = false;
        int32_t gender = 0, cls = 0, race = 0, position = -1;
    };

    /// ComponentTextureFileData and ComponentModelFileData's sex of "either" (3).
    inline constexpr int32_t kGenderAny = 3;
    /// ComponentModelFileData's other sex value of no sex in particular: 2550 rows of 12.1.7 have it (3: 4 rows);
    /// read as "either" too (chosen, not confirmed against retail).
    inline constexpr int32_t kGenderNone = 2;

    /// The body texture among a material's files for a character: one file is
    /// it; files of no row, the first; else those of the character's sex or either and of its class or none, ranked by
    /// the exact sex, the exact class, then the race (the race's ChrRaces texture fallback ranked next, not confirmed
    /// against retail); none of them, the first file of no row. 0 when nothing fits.
    uint32_t ChooseTexture(const std::vector<FileInfo>& files, uint32_t race, uint32_t sex, uint32_t cls, uint32_t fallbackRace);

    /// The model among a resource's files for a race and sex (when `position` is 0 or 1, only the
    /// files of that position): the race and sex,
    /// the race and either sex, the race's ChrRaces model fallback and the sex or either, a file of race 0, the first.
    /// 0 when nothing fits (a position no file has).
    uint32_t ChooseModel(const std::vector<FileInfo>& files, uint32_t race, uint32_t sex, uint32_t fallbackRace, int32_t position = -1);

    /// One ItemDisplayInfo row (12.1.7, wxl.db2's WXL_Db2ItemDisplayInfoRow): what the appearance of a worn item reads.
    struct Display
    {
        uint32_t id = 0;
        uint32_t modelRes[2] = {};
        uint32_t modelMat[2] = {};
        int32_t modelType[2] = {};
        /// GeosetGroupOverride: on a buckle, the variant of group 18 shown (character/items/BeltBuckles.hpp). Set by
        /// name, never by position: a field here shifts every positional initialisation without a compiler error.
        int32_t geosetOverride = 0;
        uint32_t geoset[6] = {};
        uint32_t attachGeoset[6] = {};
        uint32_t helmVis[2] = {};
        uint32_t flags = 0;
        uint32_t itemVisual = 0;    ///< ItemVisual: the glow attached to the item's model (ItemVisuals)
        uint32_t particleColor = 0; ///< ParticleColorID: the colours of the model's emitters 11 to 13 (ParticleColor)
    };

    /// ItemDisplayInfoMaterialRes: a body texture of a section.
    struct Material
    {
        uint32_t section = 0, matRes = 0;
    };

    /// ItemDisplayInfoModelMatRes: a texture of one of the item's models, by the model's texture type.
    struct ModelMaterial
    {
        uint32_t matRes = 0, textureType = 0, modelIndex = 0;
    };

    /// The tables the chain reads, row by row (wxl.db2 in the client, made-up rows in the tests).
    class Source
    {
    public:
        virtual ~Source() = default;
        /// ItemModifiedAppearance (modifier 0) -> ItemAppearance -> its ItemDisplayInfoID; 0 for none.
        virtual uint32_t DisplayOfItem(uint32_t itemId) = 0;
        virtual bool Display(uint32_t displayId, items::Display& out) = 0;
        virtual void Materials(uint32_t displayId, std::vector<Material>& out) = 0;
        virtual void ModelMaterials(uint32_t displayId, std::vector<ModelMaterial>& out) = 0;
        /// TextureFileData of a MaterialResourcesID (usage 0), with each file's ComponentTextureFileData.
        virtual void Textures(uint32_t matRes, std::vector<FileInfo>& out) = 0;
        /// ModelFileData of a ModelResourcesID, with each file's ComponentModelFileData.
        virtual void Models(uint32_t modelRes, std::vector<FileInfo>& out) = 0;
        /// HelmetGeosetData of a HelmetGeosetVis id for a race: the character geoset groups it hides.
        virtual void HelmetHides(uint32_t visId, uint32_t race, std::vector<uint32_t>& out) = 0;
        /// ChrRaces' model and texture fallback races for a sex (0: none).
        virtual void Fallbacks(uint32_t race, uint32_t sex, uint32_t& modelRace, uint32_t& textureRace) = 0;
    };

    /// The character an item is drawn on.
    struct Wearer
    {
        uint32_t race = 0, sex = 0, cls = 0;
    };

    /// The body texture of a display's section for a wearer: its first material of that section (a second one is
    /// counted in `extra`), its file picked; 0 when the display has none there or no file fits.
    uint32_t SectionTexture(Source& source, uint32_t displayId, uint32_t section, const Wearer& wearer, uint32_t* extra = nullptr);

    /// The sections 0 to 7 a display has body textures for (a bit each): what the client is told to paint.
    uint32_t TextureSections(Source& source, uint32_t displayId);

    /// One attached model of an item and its textures by type.
    struct Model
    {
        uint32_t fdid = 0;
        struct Texture
        {
            uint32_t type = 0, fdid = 0;
        };
        std::vector<Texture> textures;
    };

    /// The model of `modelIndex` (0 or 1) of a display for a wearer, and the textures its ItemDisplayInfoModelMatRes
    /// rows give it (by model index; without a row of type 2, ModelMaterialResourcesID[modelIndex] as type 2).
    /// `position` 0 or 1: the file of that position (a pair of shoulders of one resource). False when the display
    /// names no model there, the model is not an attached one (ModelType 0; 1 and 4 follow the bones: later), or no
    /// file fits.
    bool AttachedModel(Source& source, const Display& display, uint32_t modelIndex, const Wearer& wearer, int32_t position, Model& out);

    /// The textures of a display's model `modelIndex` (0 or 1) for a wearer, by texture type: the first
    /// ItemDisplayInfoModelMatRes row of each type whose file fits the wearer; without a row of type 2,
    /// ModelMaterialResourcesID[modelIndex] as type 2. For any kind of model (attached, collection, 3D cloak).
    void ModelTextures(Source& source, const Display& display, uint32_t modelIndex, const Wearer& wearer, std::vector<Model::Texture>& out);

    /// Both model slots naming the same resource: 8 541 of the 12.1.7 shoulder
    /// displays. The client's shoulders take slot 0 at position 0 and slot 1 at position 1 whatever this says.
    bool ShoulderPair(const Display& display);

    /// The texture of a display's model of a type, for a wearer (a cape's: model 0, type 2); 0 for none.
    uint32_t ModelTexture(Source& source, const Display& display, uint32_t modelIndex, uint32_t textureType, const Wearer& wearer);

    /// A geoset an item shows past the client's groups (the groups 20 and above): `group` x 100 + `value`.
    struct Geoset
    {
        uint32_t group = 0, value = 0;
    };

    /// The geosets of the groups 20 and above a display shows in one of the client's item slots (ITEM_SLOT: 0 head,
    /// 1 shoulder, 3 chest, 6 boots, 8 gloves), by the documented slot-to-geoset mapping: the head's GeosetGroup[0] the
    /// helm (27) and [1] the skull (21); the shoulders' [0] the shoulders (26); the chest's [3] the torso (22) and [4]
    /// the upper arms (28); the gloves' [1] the hand attachment (23); the boots' [1] the feet (20). Each at 1 + its
    /// value, the feet at their value or 2 for 0. Not confirmed for the retail client (the mapping is the documented
    /// one); the groups below 20 are the client's own (its GeosRenderPrep reads GeosetGroup[0..2]: the same 98.5 % of
    /// the time).
    std::vector<Geoset> RetailGeosets(uint32_t itemSlot, const Display& display);

    /// Whether an item's geoset takes its group's place on a model whose skin sections have the geoset ids `ids`
    /// (`count` of them; a newer skin's ids already cut to their 16 low bits): true when one of them is `geoset`, or
    /// when the ids are not known (`known` false: the model not loaded yet, the client's rule kept: the group hidden,
    /// the geoset shown). False when the model lacks the geoset: the group is left as the look set it. A retail
    /// mechagnome has 1801 and 1804 of the belt's group and no 1802: a heavy belt (GeosetGroup[0] 1) hid 1801 and
    /// showed nothing, a gap between its torso and its pelvis. Not confirmed: the retail client's own rule is not read.
    bool ItemGeosetTakesGroup(uint32_t geoset, const uint32_t* ids, size_t count, bool known);
}
