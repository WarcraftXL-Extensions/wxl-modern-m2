// SPDX-License-Identifier: GPL-3.0-or-later
// A waist display's buckle without the client (character/items/BeltBuckles.hpp): which model slot is drawn at the
// BeltBuckle attachment, its file and object skin, and the displays that have none. The rows are the 12.1.7 ones of
// items 160734 (ItemDisplayInfo 172337) and 180560 (150710), cut to what the rule reads.

#include "Check.hpp"

#include "character/items/BeltBuckles.hpp"

#include <map>
#include <utility>
#include <vector>

using namespace wxl_modern_m2::character::items;
namespace items = wxl_modern_m2::character::items;
namespace buckles = wxl_modern_m2::character::items::buckles;

namespace
{
    FileInfo F(uint32_t fdid) { return {fdid, false, 0, 0, 0, -1}; }

    class Rows final : public Source
    {
    public:
        std::map<uint32_t, items::Display> displays;
        std::multimap<uint32_t, ModelMaterial> modelMaterials;
        std::map<uint32_t, std::vector<FileInfo>> textures, models;

        uint32_t DisplayOfItem(uint32_t) override { return 0; }
        bool Display(uint32_t id, items::Display& out) override
        {
            if (!displays.count(id))
                return false;
            out = displays[id];
            return true;
        }
        void Materials(uint32_t, std::vector<Material>& out) override { out.clear(); }
        void ModelMaterials(uint32_t id, std::vector<ModelMaterial>& out) override
        {
            out.clear();
            for (auto [b, e] = modelMaterials.equal_range(id); b != e; ++b)
                out.push_back(b->second);
        }
        void Textures(uint32_t matRes, std::vector<FileInfo>& out) override { out = textures.count(matRes) ? textures[matRes] : std::vector<FileInfo>{}; }
        void Models(uint32_t modelRes, std::vector<FileInfo>& out) override { out = models.count(modelRes) ? models[modelRes] : std::vector<FileInfo>{}; }
        void HelmetHides(uint32_t, uint32_t, std::vector<uint32_t>& out) override { out.clear(); }
        void Fallbacks(uint32_t, uint32_t, uint32_t& modelRace, uint32_t& textureRace) override { modelRace = textureRace = 0; }
    };

    items::Display Waist(uint32_t id, uint32_t res0, int32_t type0, uint32_t mat0, uint32_t res1 = 0, int32_t type1 = -1, uint32_t mat1 = 0)
    {
        items::Display d;
        d.id = id;
        d.modelRes[0] = res0, d.modelType[0] = type0, d.modelMat[0] = mat0;
        d.modelRes[1] = res1, d.modelType[1] = type1, d.modelMat[1] = mat1;
        return d;
    }

    void Buckles()
    {
        Rows rows;
        // Buckle resources of one file and no ComponentModelFileData row (2 758 of the 2 765 of 12.1.7).
        rows.models[49404] = {F(2055135)};
        rows.models[37863] = {F(1309278)};
        rows.textures[453474] = {F(2057166)};
        rows.textures[250532] = {F(1309256)};
        rows.models[49407] = {F(2055146)}; // a collection's (ModelType 1)

        CHECK(buckles::kLink == 53 && buckles::kWaistSlot == 4);

        // The priest's Preview belt (160734): slot 0, ModelType 0, its ModelMaterialResourcesID as the object skin, for
        // every race and sex alike.
        const items::Display priest = Waist(172337, 49404, 0, 453474);
        for (const Wearer& w : {Wearer{1, 0, 5}, Wearer{10, 1, 5}, Wearer{84, 0, 5}})
        {
            const buckles::Choice c = buckles::Choose(rows, priest, w);
            CHECK(c.kind == buckles::Kind::Attached && c.modelIndex == 0 && !c.otherLeft && c.model.fdid == 2055135);
            CHECK(c.model.textures.size() == 1 && c.model.textures[0].type == 2 && c.model.textures[0].fdid == 2057166);
        }
        // The rogue's (180560).
        const buckles::Choice rogue = buckles::Choose(rows, Waist(150710, 37863, 0, 250532), Wearer{7, 1, 4});
        CHECK(rogue.kind == buckles::Kind::Attached && rogue.model.fdid == 1309278 && rogue.model.textures[0].fdid == 1309256);

        // A buckle and a model that follows the bones (305 displays): the buckle; the collection is not this rule's.
        const buckles::Choice both = buckles::Choose(rows, Waist(1, 37863, 0, 250532, 49407, 1, 453474), Wearer{1, 0, 1});
        CHECK(both.kind == buckles::Kind::Attached && both.modelIndex == 0 && !both.otherLeft);
        // A collection alone: no buckle.
        CHECK(buckles::Choose(rows, Waist(2, 0, -1, 0, 49407, 1, 453474), Wearer{1, 0, 1}).kind == buckles::Kind::None);
        CHECK(buckles::Choose(rows, Waist(3, 49407, 1, 453474), Wearer{1, 0, 1}).kind == buckles::Kind::None);
        // Textures alone (no model): none.
        CHECK(buckles::Choose(rows, Waist(4, 0, -1, 0), Wearer{1, 0, 1}).kind == buckles::Kind::None);
        // Slot 0 empty, slot 1 an attached model (32 displays): slot 1's (not confirmed against retail).
        const buckles::Choice second = buckles::Choose(rows, Waist(5, 0, -1, 0, 49404, 0, 453474), Wearer{1, 0, 1});
        CHECK(second.kind == buckles::Kind::Attached && second.modelIndex == 1 && second.model.fdid == 2055135 &&
              second.model.textures.size() == 1 && second.model.textures[0].fdid == 2057166);
        // Two attached models (24 displays): slot 0's, the other told.
        const buckles::Choice two = buckles::Choose(rows, Waist(6, 49404, 0, 453474, 37863, 0, 250532), Wearer{1, 0, 1});
        CHECK(two.kind == buckles::Kind::Attached && two.modelIndex == 0 && two.otherLeft && two.model.fdid == 2055135);
        // A resource the deployed ModelFileData lacks: no file.
        CHECK(buckles::Choose(rows, Waist(7, 99999, 0, 453474), Wearer{1, 0, 1}).kind == buckles::Kind::NoFile);
    }

    /// A belt model of ModelType 0 whose file is skinned to the character: the rows of ItemDisplayInfo 173880
    /// (the belt of the dressed NPC outfit 142144, 12.1.7): slot 0 empty, slot 1 resource 45576 (its human female file
    /// collections_armor_kultirasnpccivilian_c_01_hu_f, 1676534, the chest 173879's collection), ModelType 0.
    bool Skinned(void* context, uint32_t fdid)
    {
        const auto* files = static_cast<const std::vector<uint32_t>*>(context);
        for (uint32_t f : *files)
            if (f == fdid)
                return true;
        return false;
    }

    void SkinnedBelts()
    {
        Rows rows;
        rows.models[45576] = {{1676534, true, 1, 0, 1, -1}, {1676535, true, 0, 0, 1, -1}, {1931975, true, 0, 0, 32, -1}, {1934648, true, 1, 0, 32, -1}};
        rows.models[49404] = {F(2055135)};
        rows.textures[393875] = {F(1676905)};
        rows.textures[453474] = {F(2057166)};
        std::vector<uint32_t> skinned = {1676534, 1676535, 1931975, 1934648};
        const items::Display belt = Waist(173880, 0, -1, 0, 45576, 0, 393875);

        // Without the test (RetailSkinnedAttachedModels off): the buckle at 53, the whole outfit about the waist.
        const buckles::Choice before = buckles::Choose(rows, belt, Wearer{1, 1, 1});
        CHECK(before.kind == buckles::Kind::Attached && before.modelIndex == 1 && before.model.fdid == 1676534 && before.skinnedIndex == -1);
        // With it: no buckle, the slot told as skinned (the belt's collection), for each race and sex of the resource.
        for (const auto& [w, file] : {std::pair{Wearer{1, 1, 1}, 1676534u}, std::pair{Wearer{1, 0, 1}, 1676535u}, std::pair{Wearer{32, 0, 1}, 1931975u}})
        {
            const buckles::Choice c = buckles::Choose(rows, belt, w, &Skinned, &skinned);
            CHECK(c.kind == buckles::Kind::None && c.skinnedIndex == 1 && c.skinnedFile == file && !c.otherLeft);
        }
        // A buckle beside it: the buckle, whichever slot holds it, the other not counted as a second buckle.
        const buckles::Choice beside = buckles::Choose(rows, Waist(1, 45576, 0, 393875, 49404, 0, 453474), Wearer{1, 1, 1}, &Skinned, &skinned);
        CHECK(beside.kind == buckles::Kind::Attached && beside.modelIndex == 1 && beside.model.fdid == 2055135 && beside.skinnedIndex == 0 &&
              !beside.otherLeft);
        const buckles::Choice first = buckles::Choose(rows, Waist(2, 49404, 0, 453474, 45576, 0, 393875), Wearer{1, 1, 1}, &Skinned, &skinned);
        CHECK(first.kind == buckles::Kind::Attached && first.modelIndex == 0 && first.skinnedIndex == 1 && !first.otherLeft);
        // A buckle file the test says is not skinned: as before.
        const buckles::Choice priest = buckles::Choose(rows, Waist(172337, 49404, 0, 453474), Wearer{1, 0, 5}, &Skinned, &skinned);
        CHECK(priest.kind == buckles::Kind::Attached && priest.model.fdid == 2055135 && priest.skinnedIndex == -1);
    }

    /// Group 18 of a buckle: the rows of item 228873 (12.1.7), belt_plate_raidwarriorgoblin_d_01 (1801 and
    /// 1802 at the same place): its modifier 0 (ItemDisplayInfo 693559, GeosetGroupOverride 0) and its mythic look,
    /// modifier 3 (693552, 1), whose type 3 is its 0x8003 batches' emissive third layer (6044562, 6044576).
    void BuckleGeosets()
    {
        items::Display normal = Waist(693559, 75157, 0, 842665);
        normal.geosetOverride = 0;
        CHECK(buckles::ShownGeoset(normal) == 1801);
        items::Display mythic = Waist(693552, 75157, 0, 842679);
        mythic.geosetOverride = 1;
        CHECK(buckles::ShownGeoset(mythic) == 1802);
        // The one display of an override and an AttachmentGeosetGroup (both 1, a file of 1802 alone): the override.
        items::Display both = Waist(1, 1, 0, 1);
        both.geosetOverride = 1;
        both.attachGeoset[0] = 1;
        CHECK(buckles::ShownGeoset(both) == 1802);
        // No override: AttachmentGeosetGroup[0], as on a collection.
        items::Display attach = Waist(2, 1, 0, 1);
        attach.attachGeoset[0] = 2;
        CHECK(buckles::ShownGeoset(attach) == 1803);
        // An override of -1 (12 rows of 12.1.7), or one past the group: none of the group.
        items::Display none = Waist(3, 1, 0, 1);
        none.geosetOverride = -1;
        CHECK(buckles::ShownGeoset(none) == 0);
        none.geosetOverride = 99;
        CHECK(buckles::ShownGeoset(none) == 0);
        none.geosetOverride = 98;
        CHECK(buckles::ShownGeoset(none) == 1899);
        // A default-made row: 1801 (its fields set by name, never by position).
        CHECK(buckles::ShownGeoset(items::Display{}) == 1801);
    }
}

int main()
{
    Buckles();
    SkinnedBelts();
    BuckleGeosets();
    if (g_failures)
        std::printf("%d failure(s)\n", g_failures);
    else
        std::printf("belt buckles: ok\n");
    return g_failures ? 1 : 0;
}
