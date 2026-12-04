// SPDX-License-Identifier: GPL-3.0-or-later
// The lists of the "wxl.character-look" service (api/CharacterLookApi.h), kept by subject: what was set, and the
// revision of each subject's last change. No client call: the service (character/looks/Looks.hpp) draws from it.

#pragma once

#include "api/CharacterLookApi.h"

#include <cstdint>
#include <functional>
#include <unordered_map>
#include <vector>

namespace wxl_modern_m2::character::looks
{
    /// The lists by subject. Revisions are unique across subjects and only grow.
    class Store
    {
    public:
        struct Entry
        {
            uint32_t revision = 0; ///< of the subject's last change
            bool set = false;      ///< a list is set (an entry is kept once cleared, for its revision)
            std::vector<WXL_LookChoice> choices;
        };

        /// The most subjects kept (set or cleared). Past it, the subjects of the lowest revisions that `inUse`
        /// does not name are forgotten; the creation screen's is never forgotten.
        static constexpr size_t kMaxSubjects = 4096;

        /// Sets a subject's list. `changed` false when the list equals the one set (the same entries in the same
        /// order): nothing is touched. @return the subject's revision; 0 when refused (null, past the maximum).
        uint32_t Set(uint64_t subject, const WXL_LookChoice* choices, uint32_t count, bool& changed);

        /// Forgets a subject's list. `changed` false when it had none.
        /// @return the subject's revision (0 when it never had a list).
        uint32_t Clear(uint64_t subject, bool& changed);

        /// Forgets every list; the subjects that had one are written to `cleared`.
        void ClearAll(std::vector<uint64_t>& cleared);

        /// A subject's entry, null when it was never set.
        const Entry* Find(uint64_t subject) const;

        /// The revision of a subject's last change, 0 when it was never set.
        uint32_t Revision(uint64_t subject) const;

        /// How many subjects have a list set.
        size_t Lists() const { return m_lists; }
        size_t Subjects() const { return m_entries.size(); }

        /// Past kMaxSubjects, forgets the subjects of the lowest revisions `inUse` does not name. @return how many.
        size_t Trim(const std::function<bool(uint64_t)>& inUse);

    private:
        std::unordered_map<uint64_t, Entry> m_entries;
        uint32_t m_revision = 0;
        size_t m_lists = 0;
    };
}
