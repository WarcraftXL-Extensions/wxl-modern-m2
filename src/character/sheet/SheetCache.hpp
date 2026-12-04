// SPDX-License-Identifier: GPL-3.0-or-later
// Composed skin sheets shared between components (PlayerHdSheetShare): the client-free part of the compositor's cache
// (character/sheet/SkinSheet.hpp). A sheet is a pure function of its request (sheet::Compose): its size, its format, the
// recipe's layers (file, blend, rectangle) in paint order and the armour layers (file, rectangle) in paste order. Two
// components whose requests are the same have the same sheet, whatever their race, sex, class, bytes, choices and items
// were: those only reach the sheet through the files and rectangles they choose. The key is that request written out
// (character/sheet/SkinSheet.cpp, KeyOf), so it is complete by construction: nothing the composition reads is out of it.
//
// The client keeps one sheet per component (CCharacterComponent::CreateBaseTexture 0x004EFF10: TextureCreate with the
// component as its user argument, once per component); sixty dressed NPCs of six outfits made sixty sheets. Here an
// entry is made once per key, held by every component showing it or waiting for it (its refs), and let go when none
// does: kept idle while the idle sheets stay under a budget (PlayerHdSheetCacheMb; 0: let go at once), the oldest first
// past it. Nothing here touches the client: the owner (SkinSheet) makes and lets go each entry's texture.

#pragma once

#include "character/sheet/SheetCompose.hpp"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>

namespace wxl_modern_m2::character::sheet
{
    /// One composition handed to the worker, owned by it and by whoever waits for it.
    struct Job
    {
        Request request;
        std::atomic<bool> started{false}, done{false}, dropped{false};
        std::shared_ptr<Mips> out; ///< written by the worker before `done`
        Stats stats;
        /// The recipe's layers in paint order, for the log: "file (mode M)" each (M: ChrModelTextureLayer.BlendMode).
        std::string recipe;
    };

    /// The worker's part of a job (its thread): composed unless dropped before it started.
    void Run(Job& job);

    class SharedSheets
    {
    public:
        struct Entry
        {
            std::string key;
            uint32_t id = 0;                    ///< never reused: the texture callback's user argument
            std::shared_ptr<Job> job;           ///< the composition making it, until taken
            std::shared_ptr<const Mips> mips;   ///< the sheet, once taken
            Stats stats;                        ///< its composition's
            std::string recipe;
            void* texture = nullptr;            ///< the owner's texture of it (made and let go by the owner)
            uint32_t refs = 0;                  ///< components showing it or waiting for it
            uint32_t peakRefs = 0;
            uint64_t idleSince = 0;             ///< the release count when its last holder let it go
            /// Its sheet there, or its composition done (Take then gives it).
            bool Ready() const { return mips || (job && job->done.load()); }
        };

        /// Running totals, since start.
        struct Totals
        {
            uint64_t composed = 0;  ///< entries composed (each key once while held or idle)
            uint64_t reused = 0;    ///< holders given a sheet already composed
            uint64_t joined = 0;    ///< holders given a composition under way
            uint64_t evicted = 0;   ///< idle entries let go past the budget (or at once, budget 0)
            uint64_t dropped = 0;   ///< compositions let go before they were taken (no holder left)
            double workerMs = 0.0;  ///< the composed entries' time on the worker
        };

        /// Called on an entry let go (its texture to let go by its owner).
        using Evict = void (*)(Entry& entry);
        void SetEvict(Evict evict) { m_evict = evict; }
        /// The idle entries' budget (their sheets' bytes); trimmed at once.
        void SetIdleBudget(size_t bytes);

        /// The entry of `key`, one more holder. A new one (or one whose composition failed) takes `job`: `submit` is
        /// then true and the caller hands the job to the worker; else the job is not used.
        Entry* Acquire(const std::string& key, const std::shared_ptr<Job>& job, bool& submit);
        /// A ready entry's sheet taken from its composition (once): false when there is none (it failed).
        bool Take(Entry& entry);
        /// One holder less. The last: a composition under way is dropped and the entry let go; a sheet kept idle
        /// within the budget.
        void Release(Entry* entry);
        /// The entry of an id, null when let go.
        Entry* ById(uint32_t id) const;

        /// Entries held (count, their sheets' bytes) and idle ones.
        size_t HeldBytes(uint32_t* entries = nullptr, uint32_t* holders = nullptr) const;
        size_t IdleBytes(uint32_t* entries = nullptr) const;
        const Totals& Seen() const { return m_totals; }
        /// Every entry let go (Evict called on each), whatever its holders: the owner's teardown, the tests.
        void Clear();

    private:
        void Trim();
        void Erase(Entry* entry);

        std::unordered_map<std::string, std::unique_ptr<Entry>> m_byKey;
        std::unordered_map<uint32_t, Entry*> m_byId;
        uint32_t m_nextId = 1;
        uint64_t m_releases = 0;
        size_t m_idleBudget = 16u << 20;
        Evict m_evict = nullptr;
        Totals m_totals;
    };
}
