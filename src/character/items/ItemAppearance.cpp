// SPDX-License-Identifier: GPL-3.0-or-later
// A worn item's retail appearance without the client (character/items/ItemAppearance.hpp).

#include "character/items/ItemAppearance.hpp"

#include <algorithm>

namespace wxl_modern_m2::character::items
{
    namespace
    {
        bool EitherSex(int32_t gender) { return gender == kGenderAny || gender == kGenderNone; }
    }

    uint32_t ChooseTexture(const std::vector<FileInfo>& files, uint32_t race, uint32_t sex, uint32_t cls, uint32_t fallbackRace)
    {
        if (files.empty())
            return 0;
        if (files.size() == 1)
            return files[0].fdid;
        if (std::none_of(files.begin(), files.end(), [](const FileInfo& f) { return f.known; }))
            return files[0].fdid;
        // The sex (or kGenderAny) and the class (or 0) filter; its rank is sex, class, race.
        const FileInfo* best = nullptr;
        auto rank = [&](const FileInfo& f) {
            const uint32_t s = f.gender == static_cast<int32_t>(sex) ? 0 : 1;
            const uint32_t c = cls && f.cls == static_cast<int32_t>(cls) ? 0 : 1;
            const uint32_t r = f.race == static_cast<int32_t>(race) ? 0 : (fallbackRace && f.race == static_cast<int32_t>(fallbackRace) ? 1 : 2);
            return s * 9 + c * 3 + r;
        };
        for (const FileInfo& f : files)
        {
            if (!f.known)
                continue;
            const bool sexOk = f.gender == static_cast<int32_t>(sex) || f.gender == kGenderAny;
            const bool classOk = f.cls == 0 || f.cls == static_cast<int32_t>(cls);
            if (sexOk && classOk && (!best || rank(f) < rank(*best)))
                best = &f;
        }
        if (best)
            return best->fdid;
        for (const FileInfo& f : files)
            if (!f.known)
                return f.fdid;
        return 0;
    }

    uint32_t ChooseModel(const std::vector<FileInfo>& files, uint32_t race, uint32_t sex, uint32_t fallbackRace, int32_t position)
    {
        std::vector<const FileInfo*> pool;
        for (const FileInfo& f : files)
            if (position < 0 || (f.known && f.position == position))
                pool.push_back(&f);
        if (pool.empty())
            return 0;
        if (pool.size() == 1)
            return pool[0]->fdid;
        const int32_t r = static_cast<int32_t>(race), s = static_cast<int32_t>(sex);
        for (const FileInfo* f : pool)
            if (f->known && f->race == r && f->gender == s)
                return f->fdid;
        for (const FileInfo* f : pool)
            if (f->known && f->race == r && EitherSex(f->gender))
                return f->fdid;
        if (fallbackRace)
            for (const FileInfo* f : pool)
                if (f->known && f->race == static_cast<int32_t>(fallbackRace) && (f->gender == s || EitherSex(f->gender)))
                    return f->fdid;
        for (const FileInfo* f : pool)
            if (f->known && f->race == 0)
                return f->fdid;
        return pool[0]->fdid;
    }

    uint32_t SectionTexture(Source& source, uint32_t displayId, uint32_t section, const Wearer& wearer, uint32_t* extra)
    {
        std::vector<Material> materials;
        source.Materials(displayId, materials);
        const Material* first = nullptr;
        uint32_t more = 0;
        for (const Material& m : materials)
        {
            if (m.section != section)
                continue;
            if (first)
                ++more;
            else
                first = &m;
        }
        if (extra)
            *extra = more;
        if (!first)
            return 0;
        std::vector<FileInfo> files;
        source.Textures(first->matRes, files);
        uint32_t modelRace = 0, textureRace = 0;
        source.Fallbacks(wearer.race, wearer.sex, modelRace, textureRace);
        return ChooseTexture(files, wearer.race, wearer.sex, wearer.cls, textureRace);
    }

    uint32_t TextureSections(Source& source, uint32_t displayId)
    {
        std::vector<Material> materials;
        source.Materials(displayId, materials);
        uint32_t mask = 0;
        for (const Material& m : materials)
            if (m.section < 8)
                mask |= 1u << m.section;
        return mask;
    }

    bool ShoulderPair(const Display& display)
    {
        return display.modelRes[0] && display.modelRes[0] == display.modelRes[1];
    }

    uint32_t ModelTexture(Source& source, const Display& display, uint32_t modelIndex, uint32_t textureType, const Wearer& wearer)
    {
        std::vector<ModelMaterial> rows;
        source.ModelMaterials(display.id, rows);
        uint32_t matRes = 0;
        for (const ModelMaterial& m : rows)
            if (m.modelIndex == modelIndex && m.textureType == textureType)
            {
                matRes = m.matRes;
                break;
            }
        if (!matRes && textureType == 2 && modelIndex < 2)
            matRes = display.modelMat[modelIndex];
        if (!matRes)
            return 0;
        std::vector<FileInfo> files;
        source.Textures(matRes, files);
        uint32_t modelRace = 0, textureRace = 0;
        source.Fallbacks(wearer.race, wearer.sex, modelRace, textureRace);
        return ChooseTexture(files, wearer.race, wearer.sex, wearer.cls, textureRace);
    }

    bool AttachedModel(Source& source, const Display& display, uint32_t modelIndex, const Wearer& wearer, int32_t position, Model& out)
    {
        out = {};
        if (modelIndex > 1 || !display.modelRes[modelIndex] || display.modelType[modelIndex] != 0)
            return false;
        std::vector<FileInfo> files;
        source.Models(display.modelRes[modelIndex], files);
        uint32_t modelRace = 0, textureRace = 0;
        source.Fallbacks(wearer.race, wearer.sex, modelRace, textureRace);
        out.fdid = ChooseModel(files, wearer.race, wearer.sex, modelRace, position);
        if (!out.fdid)
            return false;
        ModelTextures(source, display, modelIndex, wearer, out.textures);
        return true;
    }

    void ModelTextures(Source& source, const Display& display, uint32_t modelIndex, const Wearer& wearer, std::vector<Model::Texture>& out)
    {
        out.clear();
        if (modelIndex > 1)
            return;
        uint32_t modelRace = 0, textureRace = 0;
        source.Fallbacks(wearer.race, wearer.sex, modelRace, textureRace);
        std::vector<ModelMaterial> rows;
        source.ModelMaterials(display.id, rows);
        bool objectSkin = false;
        for (const ModelMaterial& m : rows)
        {
            if (m.modelIndex != modelIndex)
                continue;
            std::vector<FileInfo> textures;
            source.Textures(m.matRes, textures);
            if (const uint32_t fdid = ChooseTexture(textures, wearer.race, wearer.sex, wearer.cls, textureRace))
            {
                // One texture a type: the first row of it.
                if (std::none_of(out.begin(), out.end(), [&](const Model::Texture& t) { return t.type == m.textureType; }))
                    out.push_back({m.textureType, fdid});
                objectSkin = objectSkin || m.textureType == 2;
            }
        }
        if (!objectSkin && display.modelMat[modelIndex])
        {
            std::vector<FileInfo> textures;
            source.Textures(display.modelMat[modelIndex], textures);
            if (const uint32_t fdid = ChooseTexture(textures, wearer.race, wearer.sex, wearer.cls, textureRace))
                out.push_back({2, fdid});
        }
    }

    std::vector<Geoset> RetailGeosets(uint32_t itemSlot, const Display& d)
    {
        std::vector<Geoset> out;
        switch (itemSlot)
        {
        case 0: // head (slot 1): helm 27, skull 21
            out.push_back({27, 1 + d.geoset[0]});
            out.push_back({21, 1 + d.geoset[1]});
            break;
        case 1: // shoulders (slot 3): 26
            out.push_back({26, 1 + d.geoset[0]});
            break;
        case 3: // chest (slot 5): torso 22, upper arms 28; its chest group 10 when it names one (chosen: 1 + [1] shown
                // over the shirt's at any value)
            out.push_back({22, 1 + d.geoset[3]});
            out.push_back({28, 1 + d.geoset[4]});
            if (d.geoset[1])
                out.push_back({10, 1 + d.geoset[1]});
            break;
        case 6: // boots (slot 8): feet 20, special_feet (0 is 2)
            out.push_back({20, d.geoset[1] ? d.geoset[1] : 2});
            break;
        case 8: // gloves (slot 10): hand attachment 23
            out.push_back({23, 1 + d.geoset[1]});
            break;
        default:
            break;
        }
        return out;
    }

    bool ItemGeosetTakesGroup(uint32_t geoset, const uint32_t* ids, size_t count, bool known)
    {
        if (!known)
            return true;
        for (size_t i = 0; i < count; ++i)
            if (ids[i] == geoset)
                return true;
        return false;
    }
}
