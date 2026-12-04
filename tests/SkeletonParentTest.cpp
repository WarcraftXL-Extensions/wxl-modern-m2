// SPDX-License-Identifier: GPL-3.0-or-later
// A skeleton's parent's sequences made the model's too (bind/SkeletonParent.hpp), device-free, on made-up arrays: the
// model's own sequences first, the parent's after; each track's table the model's entries then the parent's, written
// over the parent's table or into the room beside; a global loop's track kept or taken; the links, the lookup, the
// bounds (PSBC) and the events (PEDC) of the parent's sequences; and what is refused, nothing changed.

#include "Check.hpp"

#include "bind/SkeletonParent.hpp"

#include <cstring>
#include <vector>

namespace
{
    using namespace wxl_modern_m2::client;
    namespace bind = wxl_modern_m2::bind;

    struct Entry
    {
        uint32_t count, at;
    };

    uint32_t Pointer(const void* p) { return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p)); }

    M2Sequence Sequence(uint16_t id, uint16_t variation, uint32_t flags, uint16_t next, uint16_t alias, uint32_t duration)
    {
        M2Sequence s;
        std::memset(&s, 0, sizeof s);
        s.m_id = id;
        s.m_variationIndex = variation;
        s.m_flags = flags;
        s.m_variationNext = next;
        s.m_aliasNext = alias;
        s.m_duration = duration;
        return s;
    }

    /// A track's fields in a record: interpolation, global loop, the times' table, the keys' table.
    void Track(void* record, uint32_t at, uint16_t type, uint16_t loop, std::vector<Entry>* times, std::vector<Entry>* keys)
    {
        auto* t = static_cast<uint8_t*>(record) + at;
        std::memcpy(t, &type, 2);
        std::memcpy(t + 2, &loop, 2);
        const uint32_t fields[4] = {times ? static_cast<uint32_t>(times->size()) : 0, times && !times->empty() ? Pointer(times->data()) : 0,
                                    keys ? static_cast<uint32_t>(keys->size()) : 0, keys && !keys->empty() ? Pointer(keys->data()) : 0};
        std::memcpy(t + 4, fields, keys || !times ? 16 : 8);
    }

    Entry* TableOf(void* record, uint32_t at, uint32_t which, uint32_t& count)
    {
        uint32_t fields[2];
        std::memcpy(fields, static_cast<uint8_t*>(record) + at + 4 + 8 * which, 8);
        count = fields[0];
        return reinterpret_cast<Entry*>(static_cast<uintptr_t>(fields[1]));
    }

    /// A model of three sequences (Stand, a streamed emote, its alias) and two bones, and its parent of six.
    struct Made
    {
        M2Data model;
        bind::ParentArrays parent;
        bind::Skeleton skeleton;
        std::vector<uint32_t> loops{100, 200}, parentLoops{100};
        std::vector<M2Sequence> sequences, parentSequences;
        std::vector<uint16_t> lookup{0, 1, 2}, parentLookup{0, 0xFFFF, 1, 5, 2};
        std::vector<M2CompBone> bones, parentBones;
        // bone 0: translation in both, rotation in the parent alone, scale in the model alone.
        std::vector<Entry> t0{{1, 0xA000}, {2, 0x40}, {0, 0}}, t0k{{1, 0xA100}, {2, 0x48}, {0, 0}};
        std::vector<Entry> pt0{{1, 0xB000}, {1, 0xB010}, {3, 0x80}, {1, 0xB030}, {0, 0}, {2, 0x10}};
        std::vector<Entry> pt0k{{1, 0xB100}, {1, 0xB110}, {3, 0x88}, {1, 0xB130}, {0, 0}, {2, 0x18}};
        std::vector<Entry> pr0{{1, 0xC000}, {1, 0xC010}, {0, 0}, {1, 0xC030}, {0, 0}, {4, 0x20}}, pr0k = pr0;
        std::vector<Entry> s0{{1, 0xD000}, {0, 0}, {0, 0}}, s0k = s0;
        // bone 1: translation on the model's second loop, rotation on the parent's loop.
        std::vector<Entry> t1{{2, 0xE000}}, t1k{{2, 0xE100}};
        std::vector<Entry> pr1{{2, 0xF000}}, pr1k{{2, 0xF100}};
        // One event: times alone.
        std::vector<uint8_t> events = std::vector<uint8_t>(0x24, 0);
        std::vector<Entry> eventTimes{{1, 0x1000}, {2, 0x30}, {0, 0}};
        std::vector<uint8_t> pedc, psbc;

        Made()
        {
            std::memset(&model, 0, sizeof model);
            std::memset(&parent, 0, sizeof parent);
            sequences = {Sequence(0, 0, 0x20, 0xFFFF, 0, 1000), Sequence(60, 0, 0, 0xFFFF, 2, 2000), Sequence(61, 0, 0x40, 0xFFFF, 1, 2000)};
            parentSequences = {Sequence(0, 0, 0x20, 3, 0, 500),   Sequence(4, 0, 0x20, 0xFFFF, 1, 600), Sequence(60, 0, 0, 0xFFFF, 4, 700),
                               Sequence(0, 1, 0x20, 0xFFFF, 3, 800), Sequence(61, 0, 0x40, 0xFFFF, 2, 700), Sequence(5, 0, 0, 1, 5, 900)};
            bones.resize(2);
            parentBones.resize(2);
            std::memset(bones.data(), 0, sizeof(M2CompBone) * 2);
            std::memset(parentBones.data(), 0, sizeof(M2CompBone) * 2);
            for (uint32_t b = 0; b < 2; ++b)
            {
                bones[b].m_boneNameCRC = parentBones[b].m_boneNameCRC = 0x1000 + b;
                bones[b].m_parentIndex = parentBones[b].m_parentIndex = b ? 0 : 0xFFFF;
                bones[b].m_pivot.x = parentBones[b].m_pivot.x = 1.0f + b;
                bones[b].m_flags = 0x200;
                parentBones[b].m_flags = 0x200;
            }
            bones[1].m_flags = 0;
            Track(&bones[0], 0x10, 1, 0xFFFF, &t0, &t0k);
            Track(&bones[0], 0x24, 0, 0xFFFF, nullptr, nullptr);
            Track(&bones[0], 0x38, 1, 0xFFFF, &s0, &s0k);
            Track(&bones[1], 0x10, 1, 1, &t1, &t1k);
            Track(&bones[1], 0x24, 0, 0xFFFF, nullptr, nullptr);
            Track(&bones[1], 0x38, 0, 0xFFFF, nullptr, nullptr);
            Track(&parentBones[0], 0x10, 1, 0xFFFF, &pt0, &pt0k);
            Track(&parentBones[0], 0x24, 1, 0xFFFF, &pr0, &pr0k);
            Track(&parentBones[0], 0x38, 0, 0xFFFF, nullptr, nullptr);
            Track(&parentBones[1], 0x10, 0, 0xFFFF, nullptr, nullptr);
            Track(&parentBones[1], 0x24, 1, 0, &pr1, &pr1k);
            Track(&parentBones[1], 0x38, 0, 0xFFFF, nullptr, nullptr);
            Track(events.data(), 0x18, 0, 0xFFFF, &eventTimes, nullptr);

            model.m_loops.m_count = 2, model.m_loops.m_offset = Pointer(loops.data());
            model.m_sequences.m_count = 3, model.m_sequences.m_offset = Pointer(sequences.data());
            model.m_sequenceIdxHashById.m_count = 3, model.m_sequenceIdxHashById.m_offset = Pointer(lookup.data());
            model.m_bones.m_count = 2, model.m_bones.m_offset = Pointer(bones.data());
            model.m_events.m_count = 1, model.m_events.m_offset = Pointer(events.data());
            parent.loops.m_count = 1, parent.loops.m_offset = Pointer(parentLoops.data());
            parent.sequences.m_count = 6, parent.sequences.m_offset = Pointer(parentSequences.data());
            parent.lookup.m_count = 5, parent.lookup.m_offset = Pointer(parentLookup.data());
            parent.bones.m_count = 2, parent.bones.m_offset = Pointer(parentBones.data());

            // PEDC: an array of one track (16 bytes in), its table of six entries (32 in), their times after.
            pedc.assign(32 + 6 * 8 + 64, 0);
            const uint32_t head[2] = {1, 16};
            std::memcpy(pedc.data(), head, 8);
            const uint16_t none = 0xFFFF;
            std::memcpy(pedc.data() + 16 + 2, &none, 2);
            const uint32_t table[2] = {6, 32};
            std::memcpy(pedc.data() + 16 + 4, table, 8);
            const Entry entries[6] = {{1, 80}, {2, 84}, {1, 92}, {0, 0}, {0, 0}, {3, 96}};
            std::memcpy(pedc.data() + 32, entries, sizeof entries);
            // PSBC: six bounds (28 bytes), each one's first float its sequence's index + 0.5.
            psbc.assign(16 + 6 * 28, 0);
            const uint32_t boundsHead[2] = {6, 16};
            std::memcpy(psbc.data(), boundsHead, 8);
            for (uint32_t i = 0; i < 6; ++i)
            {
                const float tag = static_cast<float>(i) + 0.5f;
                std::memcpy(psbc.data() + 16 + 28 * i, &tag, 4);
            }
        }

        const char* Compose(bind::ParentUse& use, float slack = 0.001f)
        {
            return bind::ComposeWithParent(model, parent, std::span<uint8_t>(pedc), std::span<const uint8_t>(psbc), slack, skeleton, use);
        }

        ~Made() { delete[] skeleton.room; }
    };

    bool Same(const Entry* table, std::initializer_list<Entry> wanted)
    {
        uint32_t i = 0;
        for (const Entry& e : wanted)
        {
            if (table[i].count != e.count || table[i].at != e.at)
                return false;
            ++i;
        }
        return true;
    }
}

int main()
{
    static_assert(sizeof(void*) == 4, "the client's arrays hold 32-bit pointers");
    {
        Made m;
        bind::ParentUse use;
        const char* why = m.Compose(use);
        CHECK(why == nullptr);
        if (why)
            std::printf("  %s\n", why);
        // Its own three first, then the parent's Walk (4), Stand's second variation (0, 1) and the streamed 5.
        CHECK(use.own == 3 && use.parents == 3 && use.parentsStreamed == 1 && m.skeleton.ownSequences == 3);
        CHECK(m.model.m_sequences.m_count == 6 && m.model.m_sequences.m_offset == Pointer(m.parentSequences.data()));
        const M2Sequence* s = m.parentSequences.data();
        CHECK(s[0].m_id == 0 && s[0].m_duration == 1000 && s[1].m_id == 60 && s[2].m_id == 61 && s[2].m_aliasNext == 1);
        CHECK(s[3].m_id == 4 && s[3].m_duration == 600 && s[4].m_id == 0 && s[4].m_variationIndex == 1 && s[5].m_id == 5);
        // The parent's links to where their targets are now: 5's next variation was the parent's 1 (Walk), now 3.
        CHECK(s[3].m_aliasNext == 3 && s[4].m_aliasNext == 4 && s[5].m_aliasNext == 5 && s[5].m_variationNext == 3);
        // The parent's lookup, its indices taken along: 0 -> 0, 1 -> 3, 5 -> 5, 2 (the emote) -> the model's own 1.
        CHECK(m.model.m_sequenceIdxHashById.m_count == 5 && m.parentLookup[0] == 0 && m.parentLookup[1] == 0xFFFF &&
              m.parentLookup[2] == 3 && m.parentLookup[3] == 5 && m.parentLookup[4] == 1);
        // The bounds of the parent's sequences from PSBC, by the parent's index (1, 3, 5); the model's own kept.
        float tag[3];
        for (uint32_t k = 0; k < 3; ++k)
            std::memcpy(&tag[k], &s[3 + k].m_bounds, 4);
        CHECK(use.bounds && tag[0] == 1.5f && tag[1] == 3.5f && tag[2] == 5.5f);

        // Bone 0's translation: both, over the parent's tables.
        uint32_t count;
        Entry* table = TableOf(&m.bones[0], 0x10, 0, count);
        CHECK(count == 6 && table == m.pt0.data() && Same(table, {{1, 0xA000}, {2, 0x40}, {0, 0}, {1, 0xB010}, {1, 0xB030}, {2, 0x10}}));
        table = TableOf(&m.bones[0], 0x10, 1, count);
        CHECK(count == 6 && table == m.pt0k.data() && Same(table, {{1, 0xA100}, {2, 0x48}, {0, 0}, {1, 0xB110}, {1, 0xB130}, {2, 0x18}}));
        // Its rotation: the parent's alone, the model's sequences empty, the parent's interpolation.
        table = TableOf(&m.bones[0], 0x24, 0, count);
        uint16_t type;
        std::memcpy(&type, reinterpret_cast<uint8_t*>(&m.bones[0]) + 0x24, 2);
        CHECK(count == 6 && table == m.pr0.data() && type == 1 && Same(table, {{0, 0}, {0, 0}, {0, 0}, {1, 0xC010}, {1, 0xC030}, {4, 0x20}}));
        // Its scale: the model's alone, in the room beside, the parent's sequences empty.
        table = TableOf(&m.bones[0], 0x38, 0, count);
        CHECK(count == 6 && table == reinterpret_cast<Entry*>(m.skeleton.room) &&
              Same(table, {{1, 0xD000}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}}));
        CHECK(use.roomBytes == 2 * 6 * 8 && m.skeleton.bytes == use.roomBytes);
        // Bone 1's translation on the model's own loop: kept; its rotation on the parent's: taken, loop 0.
        table = TableOf(&m.bones[1], 0x10, 0, count);
        CHECK(count == 1 && table == m.t1.data());
        table = TableOf(&m.bones[1], 0x24, 0, count);
        uint16_t loop;
        std::memcpy(&loop, reinterpret_cast<uint8_t*>(&m.bones[1]) + 0x26, 2);
        CHECK(count == 1 && table == m.pr1.data() && loop == 0);
        CHECK(use.tracks == 3 && use.ownLoops == 1 && use.parentLoops == 1 && use.interpolations == 0);
        // The bone the parent animates is animated here too.
        CHECK(m.bones[1].m_flags == 0x200);
        // The event: its own times, then PEDC's for the parent's sequences 1, 3 and 5, made pointers into the chunk.
        table = TableOf(m.events.data(), 0x18, 0, count);
        const uint32_t base = Pointer(m.pedc.data());
        CHECK(use.events == 1 && use.eventsLeft == 0 && count == 6 && table == reinterpret_cast<Entry*>(m.pedc.data() + 32) &&
              Same(table, {{1, 0x1000}, {2, 0x30}, {0, 0}, {2, base + 84}, {0, 0}, {3, base + 96}}));
    }
    // The parent holds the bones in another order: found by name, the same tables.
    {
        Made m;
        bind::ParentUse use;
        std::swap(m.parentBones[0], m.parentBones[1]);
        m.parentBones[0].m_parentIndex = 1;
        const char* why = m.Compose(use);
        CHECK(why == nullptr && use.moved == 2 && use.tracks == 3 && use.parentLoops == 1);
        uint32_t count;
        CHECK(TableOf(&m.bones[0], 0x10, 0, count) == m.pt0.data() && count == 6 && TableOf(&m.bones[1], 0x24, 0, count) == m.pr1.data());
        // Under another parent bone: refused.
        Made other;
        std::swap(other.parentBones[0], other.parentBones[1]);
        CHECK(other.Compose(use) != nullptr && other.model.m_sequences.m_count == 3);
    }
    // Refused, nothing changed: a pivot past the slack (and taken with a wider one), another bone, a sequence the
    // parent has not, loops that are not the parent's first, a table of another shape, aliases that do not close.
    {
        Made m;
        bind::ParentUse use;
        m.bones[1].m_pivot.x += 0.01f;
        CHECK(m.Compose(use) != nullptr && m.model.m_sequences.m_count == 3 && m.skeleton.ownSequences == 0);
        CHECK(m.Compose(use, 0.1f) == nullptr && m.model.m_sequences.m_count == 6);
    }
    {
        Made m;
        bind::ParentUse use;
        m.bones[1].m_boneNameCRC = 0x9999;
        CHECK(m.Compose(use) != nullptr && m.model.m_sequences.m_count == 3);
        uint32_t count;
        CHECK(TableOf(&m.bones[0], 0x10, 0, count) == m.t0.data() && count == 3 && m.pt0[0].at == 0xB000);
    }
    {
        Made m;
        bind::ParentUse use;
        m.sequences[1].m_id = 77;
        CHECK(m.Compose(use) != nullptr && m.model.m_sequences.m_count == 3);
    }
    {
        Made m;
        bind::ParentUse use;
        m.parentLoops[0] = 101;
        CHECK(m.Compose(use) != nullptr && m.model.m_sequences.m_count == 3);
    }
    {
        Made m;
        bind::ParentUse use;
        m.pt0.pop_back();
        Track(&m.parentBones[0], 0x10, 1, 0xFFFF, &m.pt0, &m.pt0k);
        CHECK(m.Compose(use) != nullptr && m.model.m_sequences.m_count == 3);
    }
    {
        // The model holds the emote (60) but not its alias (61), and Walk (4) instead: the parent's alias plays the
        // model's emote. Its record is the emote's under its own id, its entries the emote's, and the ring goes
        // from the emote through the alias and back.
        Made m;
        bind::ParentUse use;
        m.sequences[2] = Sequence(4, 0, 0x20, 0xFFFF, 2, 100);
        m.sequences[1].m_aliasNext = 1;
        const char* why = m.Compose(use);
        CHECK(why == nullptr && use.own == 3 && use.parents == 3 && use.aliasesOfOwn == 1);
        const M2Sequence* q = m.parentSequences.data();
        // Kept, in the parent's order: Stand's second variation (0, 1), the alias 61, the streamed 5.
        CHECK(q[3].m_id == 0 && q[3].m_variationIndex == 1 && q[4].m_id == 61 && q[5].m_id == 5);
        CHECK(q[4].m_flags == 0x40 && q[4].m_duration == 2000 && q[4].m_aliasNext == 1 && q[1].m_aliasNext == 4 && q[2].m_aliasNext == 2);
        // 5's next variation was the parent's Walk: now the model's own Walk, at 2.
        CHECK(q[5].m_variationNext == 2);
        uint32_t count;
        const Entry* table = TableOf(&m.bones[0], 0x10, 0, count);
        CHECK(count == 6 && Same(table, {{1, 0xA000}, {2, 0x40}, {0, 0}, {1, 0xB030}, {2, 0x40}, {2, 0x10}}));
        table = TableOf(m.events.data(), 0x18, 0, count);
        CHECK(count == 6 && table[4].count == 2 && table[4].at == 0x30);
        // Whose keys each sequence plays: the alias the model's, the two others the parent's.
        CHECK(!bind::PlaysParents(m.model, &m.skeleton, 1) && !bind::PlaysParents(m.model, &m.skeleton, 4) &&
              bind::PlaysParents(m.model, &m.skeleton, 3) && bind::PlaysParents(m.model, &m.skeleton, 5));
    }
    {
        // An alias of the model's own that never reaches a source: refused.
        Made m;
        bind::ParentUse use;
        m.sequences[1].m_flags = 0x40;
        CHECK(m.Compose(use) != nullptr && m.model.m_sequences.m_count == 3 && m.parentSequences[1].m_duration == 600);
    }
    {
        // No PEDC, no PSBC: the event still gets an entry per sequence (the client reads it by the sequence's index
        // with no look at the count), the parent's without a time, in the room beside; the bounds are the parent's own.
        Made m;
        bind::ParentUse use;
        m.pedc.clear();
        m.psbc.clear();
        CHECK(m.Compose(use) == nullptr && use.events == 0 && use.eventsLeft == 1 && !use.bounds);
        uint32_t count;
        const Entry* table = TableOf(m.events.data(), 0x18, 0, count);
        CHECK(count == 6 && table != m.eventTimes.data() && Same(table, {{1, 0x1000}, {2, 0x30}, {0, 0}, {0, 0}, {0, 0}, {0, 0}}));
        CHECK(use.roomBytes == 3 * 6 * 8); // the scale's two tables and the event's
    }

    std::printf("%s (%d failure(s))\n", g_failures ? "FAILED" : "ok", g_failures);
    return g_failures ? 1 : 0;
}
