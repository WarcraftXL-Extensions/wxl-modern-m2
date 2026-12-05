// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's file names: the wrappers of the client's skin and key file name functions beside the
// client's own, through Wow.exe's entries.

#pragma once

    /// A skin and a sequence key file name as Wow.exe's entries give them for `shared`.
    std::pair<std::string, std::string> NamesAt(CM2Shared* shared, uint32_t profile, uint32_t id, uint32_t variation)
    {
        using SkinNameFn = void(__cdecl*)(const char*, uint32_t, char*);
        using AnimNameFn = void(__cdecl*)(const char*, uint32_t, uint32_t, char*);
        char skin[260] = {}, anim[260] = {};
        reinterpret_cast<SkinNameFn>(off::MakeSkinFileName)(shared->m_fileName, profile, skin);
        reinterpret_cast<AnimNameFn>(off::MakeAnimFileName)(shared->m_fileName, id, variation, anim);
        return {skin, anim};
    }

    /// The same names with the wrappers laid over the client's two functions (the load and sequence groups).
    std::pair<std::string, std::string> WrappedNamesAt(CM2Shared* shared, uint32_t profile, uint32_t id, uint32_t variation)
    {
        Lay(kLoadGroup, true);
        Lay(kSequenceGroup, true);
        auto names = NamesAt(shared, profile, id, variation);
        Lay(kSequenceGroup, false);
        Lay(kLoadGroup, false);
        return names;
    }

    /// A client's model named by the client's functions through their wrappers; a newer model's skin by its SFID and
    /// its key files by its AFID, the client's names where they give no id.
    void FileNames()
    {
        namespace bind = wxl_modern_m2::bind;
        auto memory = std::make_unique<uint8_t[]>(sizeof(CM2Shared));
        std::memset(memory.get(), 0, sizeof(CM2Shared));
        auto* shared = reinterpret_cast<CM2Shared*>(memory.get());
        std::snprintf(shared->m_fileName, sizeof shared->m_fileName, "%s", "creature\\made\\up.m2");

        const auto client = NamesAt(shared, 1, 4, 2);
        const auto wrapped = WrappedNamesAt(shared, 1, 4, 2);
        Check(!client.first.empty() && wrapped.first == client.first, "a client's model's skin named by the client's function through its wrapper");
        Check(!client.second.empty() && wrapped.second == client.second,
              "a client's model's sequence key file named by the client's function through its wrapper");
        Check(NamesAt(shared, 1, 4, 2) == client, "the client's functions given back once the wrappers are taken off");

        // A newer model's side: SFID names profile 0 alone; AFID names (4, 2), and (5, 0) by 0.
        std::vector<uint8_t> file;
        auto chunk = [&](const char* tag, std::initializer_list<uint32_t> words) {
            file.insert(file.end(), tag, tag + 4);
            const uint32_t n = static_cast<uint32_t>(4 * words.size());
            file.insert(file.end(), reinterpret_cast<const uint8_t*>(&n), reinterpret_cast<const uint8_t*>(&n) + 4);
            for (uint32_t w : words)
                file.insert(file.end(), reinterpret_cast<const uint8_t*>(&w), reinterpret_cast<const uint8_t*>(&w) + 4);
        };
        chunk("SFID", {12345});
        chunk("AFID", {4 | 2u << 16, 777, 5, 0});
        std::vector<uint8_t> base(8);
        base.insert(base.end(), file.begin(), file.end());
        const uint32_t models = bind::ModelCount();
        Check(bind::AddModel(shared, base.data(), static_cast<uint32_t>(file.size())), "a newer model's side added");
        g_files["byid\\777.anim"] = {};
        const auto newer = WrappedNamesAt(shared, 0, 4, 2);
        g_files.erase("byid\\777.anim");
        Check(newer.first == "byid\\12345.skin" && newer.second == "byid\\777.anim", "a newer model's skin named by SFID, its key file by AFID");
        const auto unnamed = WrappedNamesAt(shared, 1, 5, 0);
        Check(unnamed.first == NamesAt(shared, 1, 5, 0).first && unnamed.second == NamesAt(shared, 1, 5, 0).second,
              "a newer model's profile without an SFID id and sequence named 0 by AFID named as the client names them");
        Check(WrappedNamesAt(shared, 0, 6, 1).second == NamesAt(shared, 0, 6, 1).second,
              "a newer model's sequence its AFID does not hold named as the client names it");
        bind::RemoveModel(shared);
        Check(bind::ModelCount() == models, "the newer model's side removed");
    }
