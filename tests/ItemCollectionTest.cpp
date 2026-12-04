// SPDX-License-Identifier: GPL-3.0-or-later
// An item's collection model without the client (character/items/ItemCollections.hpp): the file picked for a race and sex
// (and a race's model fallback: a mechagnome wears a gnome's), its object skin, the slot of ModelType 1, and the
// geosets each item slot shows of it (the documented slot-to-geoset-groups table). The rows are the 12.1.7 ones of items
// 161400 (ItemDisplayInfo 172916) and 180556, 180557, 180559 (154690, 154618, 154620), cut to what the rule reads.

#include "Check.hpp"

#include "character/items/ItemCollections.hpp"

#include <cstring>
#include <map>

using namespace wxl_modern_m2::character::items;
namespace items = wxl_modern_m2::character::items;
namespace collections = wxl_modern_m2::character::items::collections;

namespace
{
    FileInfo F(uint32_t fdid) { return {fdid, false, 0, 0, 0, -1}; }
    FileInfo F(uint32_t fdid, int32_t gender, int32_t race) { return {fdid, true, gender, 0, race, -1}; }

    class Rows final : public Source
    {
    public:
        std::map<uint32_t, std::vector<FileInfo>> textures, models;
        std::map<uint32_t, uint32_t> modelFallback; // race -> race
        std::map<uint32_t, std::vector<ModelMaterial>> modelMaterials; // ItemDisplayInfoModelMatRes by display

        uint32_t DisplayOfItem(uint32_t) override { return 0; }
        bool Display(uint32_t, items::Display&) override { return false; }
        void Materials(uint32_t, std::vector<Material>& out) override { out.clear(); }
        void ModelMaterials(uint32_t id, std::vector<ModelMaterial>& out) override
        {
            out = modelMaterials.count(id) ? modelMaterials[id] : std::vector<ModelMaterial>{};
        }
        void Textures(uint32_t matRes, std::vector<FileInfo>& out) override { out = textures.count(matRes) ? textures[matRes] : std::vector<FileInfo>{}; }
        void Models(uint32_t modelRes, std::vector<FileInfo>& out) override { out = models.count(modelRes) ? models[modelRes] : std::vector<FileInfo>{}; }
        void HelmetHides(uint32_t, uint32_t, std::vector<uint32_t>& out) override { out.clear(); }
        void Fallbacks(uint32_t race, uint32_t, uint32_t& modelRace, uint32_t& textureRace) override
        {
            modelRace = modelFallback.count(race) ? modelFallback[race] : 0;
            textureRace = modelRace;
        }
    };

    items::Display Shown(uint32_t id, uint32_t res0, int32_t type0, uint32_t mat0, uint32_t res1 = 0, int32_t type1 = -1, uint32_t mat1 = 0)
    {
        items::Display d;
        d.id = id;
        d.modelRes[0] = res0, d.modelType[0] = type0, d.modelMat[0] = mat0;
        d.modelRes[1] = res1, d.modelType[1] = type1, d.modelMat[1] = mat1;
        return d;
    }

    bool Same(const std::vector<uint16_t>& a, std::initializer_list<uint16_t> b) { return a == std::vector<uint16_t>(b); }

    void Files()
    {
        Rows rows;
        // ComponentModelFileData (GenderIndex, RaceID) of a few of the 37 files of each resource.
        rows.models[49407] = {F(2055136, 0, 10), F(2055137, 1, 10), F(2055142, 0, 7), F(2055143, 1, 7), F(2055146, 0, 1), F(2055147, 1, 1)};
        rows.models[40207] = {F(1360747, 0, 3), F(1360748, 1, 7), F(1360749, 0, 7), F(1360752, 1, 1), F(1360753, 0, 1)};
        rows.textures[453454] = {F(2057157)};
        rows.textures[265305] = {F(1360784)};
        rows.modelFallback[37] = 7; // ChrRaces 37 (mechagnome): MaleModelFallbackRaceID / FemaleModelFallbackRaceID 7

        // The priest's robe (161400): its file by race and sex, its object skin ModelMaterialResourcesID[0].
        const items::Display robe = Shown(172916, 49407, 1, 453454);
        collections::Choice c = collections::Choose(rows, robe, Wearer{1, 0, 5});
        CHECK(c.kind == collections::Kind::Found && c.modelIndex == 0 && c.fdid == 2055146 && c.skin == 2057157);
        CHECK(collections::Choose(rows, robe, Wearer{1, 1, 5}).fdid == 2055147);
        CHECK(collections::Choose(rows, robe, Wearer{10, 1, 5}).fdid == 2055137);
        // A mechagnome (37, no file of its own): the gnome's of its sex.
        CHECK(collections::Choose(rows, robe, Wearer{37, 0, 5}).fdid == 2055142);
        CHECK(collections::Choose(rows, robe, Wearer{37, 1, 5}).fdid == 2055143);

        // The rogue's set: one resource for the chest, trousers and boots.
        const collections::Choice rogue = collections::Choose(rows, Shown(154618, 40207, 1, 265305), Wearer{7, 1, 4});
        CHECK(rogue.kind == collections::Kind::Found && rogue.fdid == 1360748 && rogue.skin == 1360784);

        // A belt of a buckle (slot 0, ModelType 0) and a collection (slot 1, ModelType 1): slot 1.
        const collections::Choice belt = collections::Choose(rows, Shown(1, 49404, 0, 453474, 40207, 1, 265305), Wearer{1, 0, 4});
        CHECK(belt.kind == collections::Kind::Found && belt.modelIndex == 1 && belt.fdid == 1360753 && belt.skin == 1360784);
        // No ModelType 1: none (an attached model alone, a 3D cloak, textures alone).
        CHECK(collections::Choose(rows, Shown(2, 49404, 0, 453474), Wearer{1, 0, 4}).kind == collections::Kind::None);
        CHECK(collections::Choose(rows, Shown(3, 49407, 4, 453454), Wearer{1, 0, 4}).kind == collections::Kind::None);
        CHECK(collections::Choose(rows, Shown(4, 0, -1, 0), Wearer{1, 0, 4}).kind == collections::Kind::None);
        // A resource the deployed ModelFileData lacks: no file.
        CHECK(collections::Choose(rows, Shown(5, 99999, 1, 453454), Wearer{1, 0, 4}).kind == collections::Kind::NoFile);
        // No texture named: the model drawn with its own.
        CHECK(collections::Choose(rows, Shown(6, 49407, 1, 0), Wearer{1, 0, 4}).skin == 0);
    }

    void Geosets()
    {
        items::Display d;
        std::vector<uint16_t> g;
        // The robe (chest, item slot 3): sleeves, chest, trousers (1301: the robe file's skirt), torso, upper arms.
        CHECK(collections::Geosets(3, d, g) && Same(g, {801, 1001, 1301, 2201, 2801}));
        // The rogue's trousers (legs, 5): 1101 of the set's file; its boots (feet, 6): 501.
        CHECK(collections::Geosets(5, d, g) && Same(g, {1101, 901, 1301}));
        CHECK(collections::Geosets(6, d, g) && Same(g, {501, 2001}));
        CHECK(collections::Geosets(0, d, g) && Same(g, {2701, 2101}));
        CHECK(collections::Geosets(8, d, g) && Same(g, {401, 2301}));
        CHECK(collections::Geosets(10, d, g) && Same(g, {1501}));
        // AttachmentGeosetGroup: 1 + its value.
        d.attachGeoset[0] = 2;
        CHECK(collections::Geosets(4, d, g) && Same(g, {1803}));
        d.attachGeoset[1] = 1;
        CHECK(collections::Geosets(6, d, g) && Same(g, {503, 2002}));
        // No row (shoulders, shirt, tabard): all shown.
        for (uint32_t slot : {1u, 2u, 9u, 11u})
            CHECK(!collections::Geosets(slot, d, g));
        // The wrist: group 23 alone, by AttachmentGeosetGroup[0] (224931's wrists: 2301 of the set's file);
        // RetailItemsWristGeosets off, all shown.
        items::Display w;
        CHECK(collections::Geosets(7, w, g) && Same(g, {2301}));
        CHECK(!collections::Geosets(7, w, g, false));
    }

    void AttachedGeosets()
    {
        using collections::GroupChoice;
        auto Is = [](const std::vector<GroupChoice>& v, std::initializer_list<GroupChoice> want) {
            if (v.size() != want.size())
                return false;
            size_t i = 0;
            for (const GroupChoice& w : want)
                if (v[i].group != w.group || v[i].shown != w.shown)
                    return false;
                else
                    ++i;
            return true;
        };
        items::Display d;
        std::vector<GroupChoice> g;
        // ItemDisplayInfo 660087 (item 195498): AttachmentGeosetGroup 0 0, helm_plate_raidwarriorprimalist_d_02 shows
        // 2701 (absent from its file) and 2101: its 2702 (texture type 24, none given) hidden.
        CHECK(collections::AttachedGeosets(0, d, g) && Is(g, {{27, 2701}, {21, 2101}}));
        // 660096: 1 0, its 2702 shown.
        d.attachGeoset[0] = 1;
        CHECK(collections::AttachedGeosets(0, d, g) && Is(g, {{27, 2702}, {21, 2101}}));
        // 664812: -1, none of group 27.
        d.attachGeoset[0] = static_cast<uint32_t>(-1);
        CHECK(collections::AttachedGeosets(0, d, g) && Is(g, {{27, 0}, {21, 2101}}));
        // A value past the group: none of it.
        d.attachGeoset[0] = 99;
        CHECK(collections::AttachedGeosets(0, d, g) && Is(g, {{27, 0}, {21, 2101}}));
        // No row (shoulders): nothing to change.
        CHECK(!collections::AttachedGeosets(1, d, g) && g.empty());
    }

    /// An M2 of `keys` bones (their key_bone_id), as a bare MD20 block or in an MD21 chunk; a SpineLow (key 4) bone's
    /// pivot at height `spineZ` (M2CompBone +0x54).
    std::vector<uint8_t> M2(std::initializer_list<int32_t> keys, bool chunked, float spineZ = 1.213f)
    {
        std::vector<uint8_t> md(0x140 + 88 * keys.size(), 0);
        std::memcpy(md.data(), "MD20", 4);
        const uint32_t count = static_cast<uint32_t>(keys.size()), offset = 0x140;
        std::memcpy(md.data() + 0x2C, &count, 4);
        std::memcpy(md.data() + 0x30, &offset, 4);
        size_t i = 0;
        for (int32_t key : keys)
        {
            std::memcpy(md.data() + offset + 88 * i, &key, 4);
            if (key == 4)
                std::memcpy(md.data() + offset + 88 * i + 0x54, &spineZ, 4);
            ++i;
        }
        if (!chunked)
            return md;
        std::vector<uint8_t> file(8);
        std::memcpy(file.data(), "MD21", 4);
        const uint32_t size = static_cast<uint32_t>(md.size());
        std::memcpy(file.data() + 4, &size, 4);
        file.insert(file.end(), md.begin(), md.end());
        const char sfid[12] = {'S', 'F', 'I', 'D', 4, 0, 0, 0, 1, 2, 3, 4};
        file.insert(file.end(), sfid, sfid + 12);
        return file;
    }

    void Capes()
    {
        Rows rows;
        // ItemDisplayInfo 185472 (12.1.7): models [0, 56712] of ModelType [-1, 4], ModelMaterialResourcesID [0, 659202];
        // resource 56712 one file (cape_special_maldraxxus_d_01.m2, no ComponentModelFileData row); the texture's
        // FileDataID made up.
        rows.models[56712] = {F(3221583)};
        rows.textures[659202] = {F(9000001)};
        const items::Display cape = Shown(185472, 0, -1, 0, 56712, 4, 659202);
        const collections::Choice c = collections::Choose(rows, cape, Wearer{7, 0, 1}, 4);
        CHECK(c.kind == collections::Kind::Found && c.modelIndex == 1 && c.fdid == 3221583 && c.skin == 9000001);
        // Not a collection.
        CHECK(collections::Choose(rows, cape, Wearer{7, 0, 1}).kind == collections::Kind::None);
        // A cloak of textures alone (ModelType 5) has no 3D cloak.
        CHECK(collections::Choose(rows, Shown(7, 56712, 5, 659202), Wearer{1, 0, 1}, 4).kind == collections::Kind::None);

        // Its rig: no key bone (maldraxxus_d_01: three bones, none keyed) at the back; a key bone (Root 26, Cape1 36)
        // following the character; chunked or not.
        using collections::Rig;
        for (bool chunked : {false, true})
        {
            std::vector<uint8_t> b = M2({-1, -1, -1}, chunked);
            CHECK(collections::CapeRig(b.data(), b.size()) == Rig::AtBack);
            b = M2({26, -1, 36, 37}, chunked);
            CHECK(collections::CapeRig(b.data(), b.size()) == Rig::OwnSkeleton);
            CHECK(collections::CapeRig(b.data(), b.size(), false) == Rig::Follows);
            // SpineLow at a character's height (humanfemale_hd 1.213, the gnome females' 0.429) follows; about
            // the origin (cape_special_ulatek_d_01_red 0, the murloc backpack's 0.033) a skeleton of its own.
            b = M2({54, 26, 4, -1, 36}, chunked, 1.213f);
            CHECK(collections::CapeRig(b.data(), b.size()) == Rig::Follows);
            b = M2({54, 26, 4, -1, 36}, chunked, 0.429f);
            CHECK(collections::CapeRig(b.data(), b.size()) == Rig::Follows);
            b = M2({54, 26, 4, -1, 293, 292}, chunked, 0.0f);
            CHECK(collections::CapeRig(b.data(), b.size()) == Rig::OwnSkeleton);
            CHECK(collections::CapeRig(b.data(), b.size(), false) == Rig::Follows);
            b = M2({54, 26, 4}, chunked, 0.033f);
            CHECK(collections::CapeRig(b.data(), b.size()) == Rig::OwnSkeleton);
            b = M2({}, chunked);
            CHECK(collections::CapeRig(b.data(), b.size()) == Rig::AtBack);
        }
        // Not an M2, cut short, its bones past its block: unreadable.
        const uint8_t junk[16] = {'S', 'K', 'I', 'N'};
        CHECK(collections::CapeRig(junk, sizeof junk) == Rig::Unreadable);
        CHECK(collections::CapeRig(nullptr, 0) == Rig::Unreadable);
        std::vector<uint8_t> b = M2({-1, 36}, false);
        CHECK(collections::CapeRig(b.data(), b.size() - 1) == Rig::Unreadable);
        b = M2({-1}, true);
        const uint32_t tooBig = 0x7FFFFFFF;
        std::memcpy(b.data() + 4, &tooBig, 4);
        CHECK(collections::CapeRig(b.data(), b.size()) == Rig::Unreadable);

        // Its geosets: following, the cloak slot's (1501 + AttachmentGeosetGroup[0]); at the back, all of its file.
        std::vector<uint16_t> g;
        items::Display d;
        CHECK(collections::CapeGeosets(Rig::Follows, d, g) && Same(g, {1501}));
        d.attachGeoset[0] = 1;
        CHECK(collections::CapeGeosets(Rig::Follows, d, g) && Same(g, {1502}));
        CHECK(!collections::CapeGeosets(Rig::AtBack, d, g) && g.empty());
        // A skeleton of its own (geoset 0 alone in the 8 such 12.1.7 files): all of its file, as at the back.
        CHECK(!collections::CapeGeosets(Rig::OwnSkeleton, d, g) && g.empty());
        CHECK(collections::kCloakSlot == 10 && collections::kBackAttachment == 12);

        // Its animation. The modes: 0 Stand; 1 by id; 2 by id for a display of flag 0x40 (the murloc's
        // 0xC00040), substitutes for any other (ulatek's 0xC00000).
        using collections::CapeAnim;
        CHECK(collections::CapeAnimOf(0, 0xC00040) == CapeAnim::Stand);
        CHECK(collections::CapeAnimOf(1, 0xC00000) == CapeAnim::Inherit);
        CHECK(collections::CapeAnimOf(2, 0xC00040) == CapeAnim::Inherit);
        CHECK(collections::CapeAnimOf(2, 0xC00000) == CapeAnim::Substitute);
        // The wings' sequences (cape_special_ulatek_d_01_red: Stand, CustomSpell01, CustomSpell03).
        const uint16_t wings[] = {0, 213, 215};
        CHECK(collections::CapeSequence(38, CapeAnim::Stand, wings, 3) == 0);
        CHECK(collections::CapeSequence(0, CapeAnim::Substitute, wings, 3) == 0);   // Stand: its own
        CHECK(collections::CapeSequence(37, CapeAnim::Substitute, wings, 3) == 215); // JumpStart
        CHECK(collections::CapeSequence(38, CapeAnim::Substitute, wings, 3) == 215); // Jump
        CHECK(collections::CapeSequence(40, CapeAnim::Substitute, wings, 3) == 215); // Fall
        CHECK(collections::CapeSequence(39, CapeAnim::Substitute, wings, 3) == 213); // JumpEnd
        CHECK(collections::CapeSequence(5, CapeAnim::Substitute, wings, 3) == 213);  // Run
        CHECK(collections::CapeSequence(4, CapeAnim::Substitute, wings, 3) == 213);  // Walk
        CHECK(collections::CapeSequence(69, CapeAnim::Substitute, wings, 3) == 69);  // anything else: the client's fallback
        CHECK(collections::CapeSequence(38, CapeAnim::Inherit, wings, 3) == 38);     // by id alone: the client's fallback
        // A file of Stand alone (brinthe, tanariswasteland): nothing to substitute.
        const uint16_t stand[] = {0, 0};
        CHECK(collections::CapeSequence(38, CapeAnim::Substitute, stand, 2) == 38);
        CHECK(collections::CapeSequence(5, CapeAnim::Substitute, stand, 2) == 5);
        // The murloc's (Stand x4, CustomSpell01 to 03, Run, Death, Dead): its own Run, by id.
        const uint16_t murloc[] = {0, 215, 0, 5, 0, 213, 214, 0, 1, 6};
        CHECK(collections::CapeSequence(5, CapeAnim::Inherit, murloc, 10) == 5);
        CHECK(collections::CapeSequence(5, CapeAnim::Substitute, murloc, 10) == 5);
        CHECK(collections::CapeSequence(1, CapeAnim::Inherit, murloc, 10) == 1);
    }

    // A collection's runtime textures past its object skin, its display's ItemDisplayInfoModelMatRes rows
    // (12.1.7): item 228851, ItemDisplayInfo 690537, resource 73525, types 2 (840628 -> 6022518), 3 (840788 ->
    // 6024522), 4 (849305 -> 6153603); its torso's emblem draws type 4 additive (white squares unbound).
    void RuntimeTextures()
    {
        Rows rows;
        rows.models[73525] = {F(5649441, 0, 1), F(5649442, 1, 1)};
        rows.textures[840628] = {F(6022518)};
        rows.textures[840788] = {F(6024522)};
        rows.textures[849305] = {F(6153603)};
        rows.modelMaterials[690537] = {{840628, 2, 0}, {840788, 3, 0}, {849305, 4, 0}};
        const collections::Choice c = collections::Choose(rows, Shown(690537, 73525, 1, 840628), Wearer{1, 1, 1});
        CHECK(c.kind == collections::Kind::Found && c.fdid == 5649442 && c.skin == 6022518);
        CHECK(c.runtime.size() == 2 && c.runtime[0].type == 3 && c.runtime[0].fdid == 6024522 && c.runtime[1].type == 4 &&
              c.runtime[1].fdid == 6153603);
        // A display of the same file that gives the object skin alone (690537 cut to its type 2): none.
        rows.modelMaterials[1] = {{840628, 2, 0}};
        CHECK(collections::Choose(rows, Shown(1, 73525, 1, 840628), Wearer{1, 1, 1}).runtime.empty());
        // Another model slot's rows are not this one's; a type's first row whose file fits wins; a file that fits no
        // wearer is none.
        rows.textures[2] = {F(7000001, 0, 2), F(7000002, 0, 3)};
        rows.modelMaterials[2] = {{849305, 4, 1}, {2, 3, 0}, {840788, 3, 0}, {840788, 24, 0}};
        const collections::Choice d = collections::Choose(rows, Shown(2, 73525, 1, 840628), Wearer{1, 1, 1});
        CHECK(d.runtime.size() == 2 && d.runtime[0].type == 3 && d.runtime[0].fdid == 6024522 && d.runtime[1].type == 24);
        // No collection: none.
        CHECK(collections::Choose(rows, Shown(3, 0, -1, 0), Wearer{1, 1, 1}).runtime.empty());
    }
    /// A belt's collection named as ModelType 0: ItemDisplayInfo 173880 and 174049 (12.1.7) name resource
    /// 45576, collections_armor_kultirasnpccivilian_c_01 (a file per race and sex, the chest 173879's collection), in slot 1
    /// as ModelType 0; 174049 shows group 18's third variant (AttachmentGeosetGroup[0] 2).
    bool Skinned(void* context, uint32_t fdid) { return fdid != *static_cast<const uint32_t*>(context); }

    void SkinnedAttached()
    {
        Rows rows;
        rows.models[45576] = {F(1676534, 1, 1), F(1676535, 0, 1), F(1931975, 0, 32), F(1934648, 1, 32)};
        rows.models[49404] = {F(2055135)};
        rows.textures[393875] = {F(1676905)};
        rows.textures[393870] = {F(1676902)};
        rows.textures[453474] = {F(2057166)};
        uint32_t notSkinned = 2055135; // the buckle file

        items::Display belt = Shown(174049, 0, -1, 0, 45576, 0, 393870);
        belt.attachGeoset[0] = 2;
        const collections::Choice c = collections::ChooseSkinnedAttached(rows, belt, Wearer{1, 1, 1}, &Skinned, &notSkinned);
        CHECK(c.kind == collections::Kind::Found && c.modelIndex == 1 && c.fdid == 1676534 && c.skin == 1676902);
        CHECK(collections::ChooseSkinnedAttached(rows, belt, Wearer{32, 0, 1}, &Skinned, &notSkinned).fdid == 1931975);
        // Its geosets: the waist's group 18 alone, 1801 + 2.
        std::vector<uint16_t> shown;
        CHECK(collections::Geosets(4, belt, shown) && shown == std::vector<uint16_t>{1803});
        // ModelType 1 is not this rule's (Choose has it), nor is a ModelType 0 file the test calls not skinned.
        CHECK(collections::Choose(rows, belt, Wearer{1, 1, 1}).kind == collections::Kind::None);
        CHECK(collections::ChooseSkinnedAttached(rows, Shown(1, 45576, 1, 393875), Wearer{1, 1, 1}, &Skinned, &notSkinned).kind ==
              collections::Kind::None);
        CHECK(collections::ChooseSkinnedAttached(rows, Shown(2, 49404, 0, 453474), Wearer{1, 1, 1}, &Skinned, &notSkinned).kind ==
              collections::Kind::None);
        // A buckle beside it: the skinned slot.
        const collections::Choice both = collections::ChooseSkinnedAttached(rows, Shown(3, 49404, 0, 453474, 45576, 0, 393875), Wearer{1, 0, 1},
                                                                            &Skinned, &notSkinned);
        CHECK(both.kind == collections::Kind::Found && both.modelIndex == 1 && both.fdid == 1676535 && both.skin == 1676905);
        // No test: none.
        CHECK(collections::ChooseSkinnedAttached(rows, belt, Wearer{1, 1, 1}, nullptr, nullptr).kind == collections::Kind::None);
    }
}

int main()
{
    Files();
    RuntimeTextures();
    Geosets();
    AttachedGeosets();
    Capes();
    SkinnedAttached();
    if (g_failures)
        std::printf("%d failure(s)\n", g_failures);
    else
        std::printf("item collections: ok\n");
    return g_failures ? 1 : 0;
}
