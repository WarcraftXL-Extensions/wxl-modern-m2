// SPDX-License-Identifier: GPL-3.0-or-later
// A worn item's retail appearance without the client (character/items/ItemAppearance.hpp): the files picked for a wearer
// (the documented rules), a pair of shoulders by position, a model's textures by type, a section's first material, the
// geosets past group 20, and a chain whose rows are missing.

#include "Check.hpp"

#include "character/items/ItemAppearance.hpp"

#include <iterator>
#include <map>

using namespace wxl_modern_m2::character::items;
namespace items = wxl_modern_m2::character::items;

namespace
{
    FileInfo F(uint32_t fdid) { return {fdid, false, 0, 0, 0, -1}; }
    FileInfo F(uint32_t fdid, int32_t gender, int32_t cls, int32_t race, int32_t position = -1) { return {fdid, true, gender, cls, race, position}; }

    /// Made-up rows.
    class Rows final : public Source
    {
    public:
        std::map<uint32_t, uint32_t> itemDisplay;
        std::map<uint32_t, items::Display> displays;
        std::multimap<uint32_t, Material> materials;
        std::multimap<uint32_t, ModelMaterial> modelMaterials;
        std::map<uint32_t, std::vector<FileInfo>> textures, models;
        uint32_t textureFallback = 0, modelFallback = 0;

        uint32_t DisplayOfItem(uint32_t item) override { return itemDisplay.count(item) ? itemDisplay[item] : 0; }
        bool Display(uint32_t id, items::Display& out) override
        {
            if (!displays.count(id))
                return false;
            out = displays[id];
            return true;
        }
        void Materials(uint32_t id, std::vector<Material>& out) override
        {
            out.clear();
            for (auto [b, e] = materials.equal_range(id); b != e; ++b)
                out.push_back(b->second);
        }
        void ModelMaterials(uint32_t id, std::vector<ModelMaterial>& out) override
        {
            out.clear();
            for (auto [b, e] = modelMaterials.equal_range(id); b != e; ++b)
                out.push_back(b->second);
        }
        void Textures(uint32_t matRes, std::vector<FileInfo>& out) override { out = textures.count(matRes) ? textures[matRes] : std::vector<FileInfo>{}; }
        void Models(uint32_t modelRes, std::vector<FileInfo>& out) override { out = models.count(modelRes) ? models[modelRes] : std::vector<FileInfo>{}; }
        void HelmetHides(uint32_t, uint32_t, std::vector<uint32_t>& out) override { out.clear(); }
        void Fallbacks(uint32_t, uint32_t, uint32_t& modelRace, uint32_t& textureRace) override
        {
            modelRace = modelFallback;
            textureRace = textureFallback;
        }
    };

    void Textures()
    {
        // One file: it, whatever it says.
        CHECK(ChooseTexture({F(10, 1, 0, 4)}, 1, 0, 1, 0) == 10);
        // No file known: the first.
        CHECK(ChooseTexture({F(10), F(11)}, 1, 0, 1, 0) == 10);
        // Male and female of either race: the sex decides (exact before "either", 3).
        CHECK(ChooseTexture({F(20, 1, 0, 0), F(21, 0, 0, 0), F(22, 3, 0, 0)}, 1, 0, 1, 0) == 21);
        CHECK(ChooseTexture({F(20, 1, 0, 0), F(21, 0, 0, 0), F(22, 3, 0, 0)}, 1, 1, 1, 0) == 20);
        CHECK(ChooseTexture({F(23, 0, 0, 0), F(22, 3, 0, 0)}, 1, 1, 1, 0) == 22);
        // A class's file (a death knight's) only for that class; else the one of no class.
        CHECK(ChooseTexture({F(30, 3, 6, 0), F(31, 3, 0, 0)}, 1, 0, 6, 0) == 30);
        CHECK(ChooseTexture({F(30, 3, 6, 0), F(31, 3, 0, 0)}, 1, 0, 1, 0) == 31);
        // The race ranks after the sex and class; the race's fallback before any other race.
        CHECK(ChooseTexture({F(40, 3, 0, 2), F(41, 3, 0, 6), F(42, 3, 0, 1)}, 6, 0, 1, 0) == 41);
        CHECK(ChooseTexture({F(40, 3, 0, 2), F(41, 3, 0, 1)}, 32, 0, 1, 1) == 41);
        // Nothing fits (only another sex, gender 2 is no "either" for textures): a file of no row, else none.
        CHECK(ChooseTexture({F(50, 1, 0, 0), F(51)}, 1, 0, 1, 0) == 51);
        CHECK(ChooseTexture({F(50, 1, 0, 0), F(52, 2, 0, 0)}, 1, 0, 1, 0) == 0);
        CHECK(ChooseTexture({}, 1, 0, 1, 0) == 0);
    }

    void Models()
    {
        // A helm of every race and sex: the race and sex.
        const std::vector<FileInfo> helm = {F(100, 0, 0, 1), F(101, 1, 0, 1), F(102, 0, 0, 2), F(103, 1, 0, 2)};
        CHECK(ChooseModel(helm, 2, 1, 0) == 103);
        CHECK(ChooseModel(helm, 1, 0, 0) == 100);
        // A race it lacks: its fallback race, else race 0, else the first.
        CHECK(ChooseModel(helm, 32, 0, 1) == 100);
        CHECK(ChooseModel({F(110, 0, 0, 1), F(111, 2, 0, 0)}, 7, 0, 0) == 111);
        CHECK(ChooseModel(helm, 7, 1, 0) == 100);
        // Either sex (2, and 3).
        CHECK(ChooseModel({F(120, 2, 0, 4), F(121, 0, 0, 1)}, 4, 1, 0) == 120);
        CHECK(ChooseModel({F(122, 3, 0, 4), F(121, 0, 0, 1)}, 4, 0, 0) == 122);
        // Shoulders: each position its own file; a position no file has, none.
        const std::vector<FileInfo> shoulders = {F(130, 2, 0, 0, 0), F(131, 2, 0, 0, 1)};
        CHECK(ChooseModel(shoulders, 1, 0, 0, 0) == 130);
        CHECK(ChooseModel(shoulders, 1, 0, 0, 1) == 131);
        CHECK(ChooseModel({F(130, 2, 0, 0, 0)}, 1, 0, 0, 1) == 0);
    }

    void Chain()
    {
        Rows rows;
        rows.itemDisplay[25] = 500;
        items::Display d;
        d.id = 500;
        d.modelRes[0] = d.modelRes[1] = 900; // a pair of shoulders
        d.modelMat[0] = d.modelMat[1] = 950;
        d.geoset[0] = 1;
        rows.displays[500] = d;
        rows.models[900] = {F(9000, 2, 0, 0, 0), F(9001, 2, 0, 0, 1)};
        rows.textures[950] = {F(9500)};
        rows.textures[951] = {F(9510)};
        rows.textures[960] = {F(9600)};
        rows.modelMaterials.insert({500, {951, 3, 1}}); // the right one's blade
        rows.materials.insert({500, {3, 960}});
        rows.materials.insert({500, {3, 961}});
        rows.materials.insert({500, {9, 962}}); // past the client's sections

        CHECK(rows.DisplayOfItem(25) == 500);
        CHECK(rows.DisplayOfItem(26) == 0);
        CHECK(ShoulderPair(d));
        const Wearer w{1, 0, 1};
        Model left, right;
        CHECK(AttachedModel(rows, d, 0, w, 0, left) && left.fdid == 9000);
        CHECK(left.textures.size() == 1 && left.textures[0].type == 2 && left.textures[0].fdid == 9500);
        CHECK(AttachedModel(rows, d, 1, w, 1, right) && right.fdid == 9001);
        CHECK(right.textures.size() == 2 && right.textures[0].type == 3 && right.textures[0].fdid == 9510 && right.textures[1].type == 2);
        // A model that follows the bones (ModelType 1, a collection): not an attached one.
        items::Display collection = d;
        collection.modelType[1] = 1;
        CHECK(!AttachedModel(rows, collection, 1, w, 1, right));
        // A resource of no file (a table cut short): none.
        items::Display missing = d;
        missing.modelRes[0] = 901;
        CHECK(!AttachedModel(rows, missing, 0, w, -1, left));

        uint32_t extra = 0;
        CHECK(SectionTexture(rows, 500, 3, w, &extra) == 9600 && extra == 1);
        CHECK(SectionTexture(rows, 500, 4, w) == 0);
        CHECK(TextureSections(rows, 500) == (1u << 3));
        CHECK(ModelTexture(rows, d, 0, 2, w) == 9500);
        CHECK(ModelTexture(rows, d, 1, 3, w) == 9510);
        CHECK(ModelTexture(rows, d, 0, 4, w) == 0);
    }

    void Geosets()
    {
        Display d;
        d.geoset[0] = 2, d.geoset[1] = 1, d.geoset[3] = 1, d.geoset[4] = 0;
        auto has = [](const std::vector<Geoset>& v, uint32_t group, uint32_t value) {
            for (const Geoset& g : v)
                if (g.group == group && g.value == value)
                    return true;
            return false;
        };
        const auto head = RetailGeosets(0, d);
        CHECK(head.size() == 2 && has(head, 27, 3) && has(head, 21, 2));
        const auto chest = RetailGeosets(3, d);
        CHECK(has(chest, 22, 2) && has(chest, 28, 1) && has(chest, 10, 2));
        CHECK(has(RetailGeosets(6, d), 20, 1));
        Display bare;
        CHECK(has(RetailGeosets(6, bare), 20, 2));
        CHECK(RetailGeosets(3, bare).size() == 2);
        CHECK(has(RetailGeosets(8, d), 23, 2));
        CHECK(has(RetailGeosets(1, d), 26, 3));
        CHECK(RetailGeosets(5, d).empty());
    }

    /// An item's geoset the model lacks leaves its group alone; one it has, or a model not loaded, takes the group.
    void MissingGeosets()
    {
        // Geoset ids of the 12.1.7 mechagnomemale00.skin around the waist, and of gnomemale_hd00.skin.
        const uint32_t mechagnome[] = {0, 1202, 1203, 1204, 1302, 1801, 1804, 2201, 2202, 2901, 3001};
        const uint32_t gnome[] = {0, 1102, 1104, 1105, 1301, 1302, 1303, 1801, 1802, 1803, 1804, 2201, 2202};
        CHECK(!ItemGeosetTakesGroup(1802, mechagnome, std::size(mechagnome), true)); // heavy belt: 1801 kept
        CHECK(!ItemGeosetTakesGroup(1104, mechagnome, std::size(mechagnome), true));
        CHECK(ItemGeosetTakesGroup(1804, mechagnome, std::size(mechagnome), true));
        CHECK(ItemGeosetTakesGroup(1802, gnome, std::size(gnome), true));
        CHECK(ItemGeosetTakesGroup(1802, nullptr, 0, false)); // not loaded: the client's rule
        CHECK(!ItemGeosetTakesGroup(1802, nullptr, 0, true));
    }
}

int main()
{
    Textures();
    Models();
    Chain();
    Geosets();
    MissingGeosets();
    if (g_failures)
        std::printf("%d failure(s)\n", g_failures);
    else
        std::printf("item appearance: ok\n");
    return g_failures ? 1 : 0;
}
