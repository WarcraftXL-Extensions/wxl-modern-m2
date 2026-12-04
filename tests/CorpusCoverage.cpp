// SPDX-License-Identifier: GPL-3.0-or-later
// Every chunk and header array of every model file of a corpus: each must have a named handler and fit its
// layout. Also reports where MD20 blocks and their arrays fall against 16 bytes, and the FileDataIDs met.

#include "format/Walk.hpp"

#include "wxl/corpus/Corpus.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

namespace
{
    using namespace wxl_modern_m2::format;

    constexpr size_t kKinds = static_cast<size_t>(FileKind::Count);
    constexpr int kSkipped = 77;

    struct Totals
    {
        uint64_t files = 0, bytes = 0, problems = 0, errors = 0;
        std::array<uint64_t, kKinds> kindFiles{}, kindBytes{}, kindMax{};
        std::map<std::string, uint64_t> arrays;          // handler name -> arrays met
        std::array<uint64_t, 2> destinations{};          // chunks and arrays met, by destination
        uint64_t blocks = 0, blockAt8 = 0, blockFirst = 0, arraysAligned = 0, arraysMet = 0;
        std::map<std::string, uint64_t> ids;             // FileDataID chunk -> ids
        std::map<uint32_t, uint64_t> versions;
    };

    std::string Base(const std::string& path)
    {
        const size_t slash = path.find_last_of('/');
        return path.substr(slash == std::string::npos ? 0 : slash + 1);
    }

    void Read(const wxl::corpus::File& file, FileKind kind, wxl::corpus::Census& census, Totals& t)
    {
        const std::string top = KindName(kind);
        int index = 0;
        const WalkResult r = Walk(kind, file.bytes, [&](const Visit& v) {
            if (v.scope == Scope::Chunk)
            {
                // The census prints tags in the terrain order: a model file's, stored as read, swapped for it.
                const uint32_t shown = TagOrderOf(kind) == wxl::formats::TagOrder::AsRead ? _byteswap_ulong(v.tag) : v.tag;
                census.Count(top, shown, v.data.size());
                if (v.handler)
                    census.Handled(top, shown, v.handler->name);
                // The MD20 block's place in the file: first chunk, data 8 bytes in.
                if (kind == FileKind::Model && v.handler && v.tag == wxl::formats::Tag("MD21", wxl::formats::TagOrder::AsRead))
                {
                    ++t.blocks;
                    t.blockFirst += index == 0;
                    t.blockAt8 += v.data.data() - file.bytes.data() == 8;
                }
                // FileDataID references: an ...Ids chunk holds records, an ...Id chunk one id.
                if (v.handler)
                {
                    const std::string name = v.handler->name;
                    if (name.ends_with("Ids") && v.handler->recordSize)
                        t.ids[top + " " + name] += v.data.size() / v.handler->recordSize;
                    else if (name.ends_with("Id"))
                        t.ids[top + " " + name] += 1;
                }
                ++index;
            }
            else if (v.handler)
            {
                ++t.arrays[std::string(KindName(kind)) + " " + v.handler->name];
                if (kind == FileKind::Model)
                {
                    const std::span<const uint8_t> block = ModelBlock(file.bytes);
                    ++t.arraysMet;
                    t.arraysAligned += !v.data.empty() && (v.data.data() - block.data()) % 16 == 0;
                }
            }
            if (v.handler)
                ++t.destinations[static_cast<size_t>(v.handler->destination)];
            if (v.problem && t.problems++ < 10)
                std::printf("LAYOUT %s: %s %s\n", file.path.c_str(), v.handler ? v.handler->name : "?", v.problem);
        });
        census.EndFile();
        if (r.error && t.errors++ < 10)
            std::printf("ERROR %s: %s\n", file.path.c_str(), r.error);
        if (kind == FileKind::Model)
            ++t.versions[r.version];
        const size_t k = static_cast<size_t>(kind);
        ++t.files;
        t.bytes += file.bytes.size();
        ++t.kindFiles[k];
        t.kindBytes[k] += file.bytes.size();
        t.kindMax[k] = std::max<uint64_t>(t.kindMax[k], file.bytes.size());
    }

    void Report(const Totals& t)
    {
        std::printf("\n%llu files, %.2f GB\n", static_cast<unsigned long long>(t.files), static_cast<double>(t.bytes) / 1e9);
        for (size_t k = 0; k < kKinds; ++k)
            if (t.kindFiles[k])
                std::printf("  %-8s %7llu files, average %8.1f KB, largest %8.1f KB\n", KindName(static_cast<FileKind>(k)),
                            static_cast<unsigned long long>(t.kindFiles[k]),
                            static_cast<double>(t.kindBytes[k]) / static_cast<double>(t.kindFiles[k]) / 1024.0,
                            static_cast<double>(t.kindMax[k]) / 1024.0);
        std::printf("model versions:");
        for (const auto& [v, n] : t.versions)
            std::printf(" %u: %llu", v, static_cast<unsigned long long>(n));
        std::printf("\nheader arrays met:\n");
        for (const auto& [name, n] : t.arrays)
            std::printf("  %-34s %10llu\n", name.c_str(), static_cast<unsigned long long>(n));
        std::printf("met by destination: client %llu, extension %llu\n", static_cast<unsigned long long>(t.destinations[0]),
                    static_cast<unsigned long long>(t.destinations[1]));
        std::printf("MD20 blocks in MD21: %llu, first chunk %llu, data at file offset 8 %llu\n",
                    static_cast<unsigned long long>(t.blocks), static_cast<unsigned long long>(t.blockFirst),
                    static_cast<unsigned long long>(t.blockAt8));
        std::printf("model header arrays 16-aligned in their block: %llu of %llu\n",
                    static_cast<unsigned long long>(t.arraysAligned), static_cast<unsigned long long>(t.arraysMet));
        std::printf("FileDataIDs and file references:");
        for (const auto& [name, n] : t.ids)
            std::printf(" %s %llu,", name.c_str(), static_cast<unsigned long long>(n));
        std::printf("\n");
    }
}

int main(int argc, char** argv)
{
    if (argc < 2 || !argv[1][0])
    {
        std::printf("no corpus (WXL_CORPUS_DIR, folders of model files separated by ';' or '|'): skipped\n");
        return kSkipped;
    }
    wxl::corpus::Census census;
    Totals totals;
    const std::string roots = argv[1];
    for (size_t at = 0; at <= roots.size();)
    {
        const size_t end = std::min(roots.find_first_of(";|", at), roots.size());
        const std::string root = roots.substr(at, end - at);
        at = end + 1;
        if (root.empty())
            continue;
        const long read = wxl::corpus::Walk(
            root, [](const std::string& path) { FileKind k; return KindOf(Base(path).c_str(), k); },
            [&](const wxl::corpus::File& file) {
                FileKind kind;
                KindOf(Base(file.path).c_str(), kind);
                if (!file.bytes.empty())
                    Read(file, kind, census, totals);
            });
        if (read < 0)
        {
            std::printf("FAIL %s cannot be read\n", root.c_str());
            return 1;
        }
        std::printf("%s: %ld files\n", root.c_str(), read);
    }
    census.Print(stdout);
    Report(totals);
    const int unhandled = census.Unhandled(stdout);
    std::printf("\n%d chunk ids without a handler, %llu layout problems, %llu walk errors\n", unhandled,
                static_cast<unsigned long long>(totals.problems), static_cast<unsigned long long>(totals.errors));
    return unhandled || totals.problems || totals.errors ? 1 : 0;
}
