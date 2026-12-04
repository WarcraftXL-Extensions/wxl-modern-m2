// SPDX-License-Identifier: GPL-3.0-or-later
// The lists of the wxl.character-look service (character/looks/LookStore.hpp), device-free: a list set, set again unchanged,
// replaced and cleared by subject; revisions unique and growing; the refusals; the subjects kept and forgotten.

#include "Check.hpp"

#include "character/looks/LookStore.hpp"

#include <set>
#include <vector>

int main()
{
    using wxl_modern_m2::character::looks::Store;
    Store store;
    bool changed = true;
    const uint64_t player = 0x0000000000ABCDEFull, other = 0x0000000000000042ull;

    // Nothing set: no entry, revision 0; clearing it changes nothing.
    CHECK(!store.Find(player) && store.Revision(player) == 0 && store.Lists() == 0);
    CHECK(store.Clear(player, changed) == 0 && !changed);

    // A list set: copied, its revision the first.
    std::vector<WXL_LookChoice> list = {{815, 9158}, {0, 1489}};
    const uint32_t first = store.Set(player, list.data(), 2, changed);
    CHECK(first == 1 && changed && store.Lists() == 1);
    list[0].choiceId = 7; // the caller's own copy: the store's is untouched
    CHECK(store.Find(player) && store.Find(player)->set && store.Find(player)->choices.size() == 2 &&
          store.Find(player)->choices[0].optionId == 815 && store.Find(player)->choices[0].choiceId == 9158 &&
          store.Find(player)->choices[1].optionId == 0 && store.Find(player)->choices[1].choiceId == 1489);

    // The same entries in the same order: nothing changes, the same revision.
    const WXL_LookChoice same[] = {{815, 9158}, {0, 1489}};
    CHECK(store.Set(player, same, 2, changed) == first && !changed && store.Revision(player) == first);
    // Another order, another option, one entry fewer: each a new list.
    const WXL_LookChoice swapped[] = {{0, 1489}, {815, 9158}};
    const uint32_t second = store.Set(player, swapped, 2, changed);
    CHECK(second == 2 && changed);
    const WXL_LookChoice named[] = {{700, 1489}, {815, 9158}};
    CHECK(store.Set(player, named, 2, changed) == 3 && changed);
    CHECK(store.Set(player, named, 1, changed) == 4 && changed && store.Find(player)->choices.size() == 1);

    // Another subject: its own list, a revision past every other's; the creation screen's is subject 0.
    CHECK(store.Set(other, same, 2, changed) == 5 && changed && store.Lists() == 2);
    CHECK(store.Set(WXL_LOOK_SUBJECT_CREATION, same, 1, changed) == 6 && changed && store.Lists() == 3);
    CHECK(store.Revision(player) == 4 && store.Revision(other) == 5);

    // The refusals: no entries given, more than the maximum; the list set is kept.
    std::vector<WXL_LookChoice> many(WXL_LOOK_MAX_CHOICES + 1, WXL_LookChoice{0, 1});
    CHECK(store.Set(player, nullptr, 2, changed) == 0 && !changed);
    CHECK(store.Set(player, many.data(), WXL_LOOK_MAX_CHOICES + 1, changed) == 0 && !changed);
    CHECK(store.Revision(player) == 4 && store.Find(player)->choices.size() == 1);
    CHECK(store.Set(player, many.data(), WXL_LOOK_MAX_CHOICES, changed) == 7 && changed);

    // No entry is a clear: the list forgotten, the revision grown; a second one changes nothing.
    CHECK(store.Set(player, same, 0, changed) == 8 && changed && !store.Find(player)->set && store.Lists() == 2);
    CHECK(store.Clear(player, changed) == 8 && !changed);
    CHECK(store.Set(player, nullptr, 0, changed) == 8 && !changed);
    // Set again after a clear: a new revision.
    CHECK(store.Set(player, same, 2, changed) == 9 && changed && store.Lists() == 3);

    // Every list cleared: each subject that had one named once, a new revision each.
    std::vector<uint64_t> cleared;
    store.ClearAll(cleared);
    CHECK(std::set<uint64_t>(cleared.begin(), cleared.end()) == (std::set<uint64_t>{player, other, WXL_LOOK_SUBJECT_CREATION}));
    CHECK(store.Lists() == 0 && !store.Find(player)->set && store.Revision(player) > 9 && store.Revision(other) > 9 &&
          store.Revision(player) != store.Revision(other));
    store.ClearAll(cleared);
    CHECK(cleared.empty());

    // Past the room: the subjects of the lowest revisions no character is drawn of are forgotten, down to three
    // quarters; the creation screen's and those in use are kept.
    Store big;
    big.Set(WXL_LOOK_SUBJECT_CREATION, same, 1, changed);
    for (uint64_t guid = 1; guid <= Store::kMaxSubjects; ++guid)
        big.Set(guid, same, 2, changed);
    CHECK(big.Subjects() == Store::kMaxSubjects + 1);
    const size_t gone = big.Trim([](uint64_t subject) { return subject == 1 || subject == 2; });
    CHECK(gone == Store::kMaxSubjects + 1 - (Store::kMaxSubjects - Store::kMaxSubjects / 4));
    CHECK(big.Subjects() == Store::kMaxSubjects - Store::kMaxSubjects / 4 && big.Lists() == big.Subjects());
    CHECK(big.Find(WXL_LOOK_SUBJECT_CREATION) && big.Find(1) && big.Find(2) && !big.Find(3) && big.Find(Store::kMaxSubjects));
    CHECK(big.Trim(nullptr) == 0); // within the room: nothing forgotten

    std::printf("look store: %d failure(s)\n", g_failures);
    return g_failures ? 1 : 0;
}
