// SPDX-License-Identifier: GPL-3.0-or-later
// The guard before the client's parse of a newer model: a model whose sequences stream from .anim files while
// StreamedSequences is off, whose skeleton file (SKID) gives no sequence, or whose tracks name more sequences than it
// has, is refused with its reason
// instead of reaching the client's track readers (M2ModelHeader::ReadTransparency, Wow.exe 0x008382A0, faults on a model
// of no sequence: the reported crash at 0x008383F0). On made-up blocks, then on the named models of the folders given
// (folders separated by '|'; the creatures of the Floodgate displays and goblinskeleton when present).
//
//   wxl-modern-m2-sequence-guard [<folders>]

#include "Check.hpp"

#include "bind/Newer.hpp"
#include "format/Newer.hpp"

#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace wxl_modern_m2;

namespace
{
    void Put32(std::vector<uint8_t>& b, size_t at, uint32_t v) { std::memcpy(b.data() + at, &v, 4); }

    /// A block of `sequences` sequences (flag 0x20, embedded, unless `streamed`) and one texture weight track of `perSequence`
    /// per-sequence arrays.
    std::vector<uint8_t> Block(uint32_t sequences, uint32_t perSequence, bool streamed = false)
    {
        std::vector<uint8_t> b(0x200 + 0x40 * sequences, 0);
        Put32(b, 0, 0x3032444D), Put32(b, 4, 274);
        Put32(b, 0x1C, sequences), Put32(b, 0x20, 0x200);
        for (uint32_t i = 0; i < sequences; ++i)
            Put32(b, 0x200 + 0x40 * i + 0x0C, streamed && i == sequences - 1 ? 0 : 0x20);
        Put32(b, 0x58, 1), Put32(b, 0x5C, 0x140);   // one texture weight
        Put32(b, 0x140 + 4, perSequence);            // its track's timestamps: one array a sequence
        return b;
    }

    const char* Refusal(const std::vector<uint8_t>& block, bool skeleton)
    {
        const auto size = static_cast<uint32_t>(block.size());
        return bind::NewerSequenceRefusal(*reinterpret_cast<const client::M2Data*>(block.data()), size, block.data(), size, skeleton);
    }

    bool Has(const char* text, const char* part) { return text && std::strstr(text, part); }

    void MadeUp()
    {
        CHECK(Refusal(Block(3, 3), false) == nullptr);                       // embedded sequences, a track of each
        CHECK(Refusal(Block(3, 1), false) == nullptr);                       // a track of fewer arrays
        CHECK(Refusal(Block(3, 3, true), false) == nullptr);                 // a sequence streamed from its .anim, read
        bind::g_switches.streamedSequences = false;
        CHECK(Has(Refusal(Block(3, 3, true), false), "streamed"));           // ... unless StreamedSequences is off
        bind::g_switches.streamedSequences = true;
        CHECK(Has(Refusal(Block(0, 1), true), "skeleton"));                  // SKID, and no sequence taken from it
        CHECK(Has(Refusal(Block(0, 1), false), "more sequences"));           // none, and a track naming one
        CHECK(Has(Refusal(Block(2, 5), false), "more sequences"));
        CHECK(Refusal(Block(0, 0), false) == nullptr);                       // none and no track: nothing to read
    }

    std::vector<uint8_t> Read(const fs::path& p)
    {
        std::ifstream f(p, std::ios::binary);
        return f ? std::vector<uint8_t>(std::istreambuf_iterator<char>(f), {}) : std::vector<uint8_t>{};
    }

    /// The MD21 block and whether the file has SKID, from a chunked model.
    bool Model(const std::vector<uint8_t>& file, std::vector<uint8_t>& block, bool& skeleton)
    {
        skeleton = false;
        bool found = false;
        for (size_t at = 0; at + 8 <= file.size();) {
            uint32_t size = 0;
            std::memcpy(&size, file.data() + at + 4, 4);
            if (at + 8 + size > file.size())
                break;
            if (std::memcmp(file.data() + at, "MD21", 4) == 0)
                block.assign(file.begin() + static_cast<std::ptrdiff_t>(at + 8), file.begin() + static_cast<std::ptrdiff_t>(at + 8 + size)), found = true;
            skeleton |= std::memcmp(file.data() + at, "SKID", 4) == 0;
            at += 8 + size;
        }
        return found && block.size() >= 0x130;
    }

    void Corpus(const std::string& folders)
    {
        struct Named
        {
            const char* file;
            const char* why;
            bool seen = false;
        } named[] = {{"spiderunderground.m2", nullptr}, {"hyena2goblin.m2", nullptr}, {"koboldmale.m2", nullptr},
                     {"goblinskeleton.m2", "skeleton"}}; // streamed ones read; a block alone of SKID gives no sequence
        uint32_t models = 0, refused = 0, past = 0;
        for (std::string all = folders; !all.empty();) {
            const size_t bar = all.find('|');
            const fs::path root = all.substr(0, bar);
            all = bar == std::string::npos ? std::string() : all.substr(bar + 1);
            std::error_code ec;
            if (!fs::is_directory(root, ec))
                continue;
            for (fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, ec), end; it != end; it.increment(ec)) {
                if (ec || !it->is_regular_file(ec) || it->path().extension() != ".m2")
                    continue;
                std::vector<uint8_t> block;
                bool skeleton = false;
                if (!Model(Read(it->path()), block, skeleton))
                    continue;
                ++models;
                const auto* data = reinterpret_cast<const client::M2Data*>(block.data());
                const auto size = static_cast<uint32_t>(block.size());
                const char* why = bind::NewerSequenceRefusal(*data, size, block.data(), size, skeleton);
                refused += why != nullptr;
                // What the guard lets through never has a track past its sequences.
                past += !why && format::NewerTracksPastSequences(*data, static_cast<uint32_t>(block.size()));
                const std::string name = it->path().filename().string();
                for (Named& n : named)
                    if (name == n.file && !n.seen) {
                        n.seen = true;
                        const bool ok = n.why ? Has(why, n.why) : why == nullptr;
                        std::printf("%s %s: %s\n", ok ? "ok  " : "FAIL", n.file, why ? why : "let through");
                        CHECK(ok);
                    }
            }
        }
        CHECK(past == 0);
        std::printf("newer models %u, refused before the parse %u\n", models, refused);
        for (const Named& n : named)
            if (!n.seen)
                std::printf("     %s: not in the folders\n", n.file);
    }
}

int main(int argc, char** argv)
{
    MadeUp();
    if (argc > 1 && *argv[1])
        Corpus(argv[1]);
    std::printf("%s\n", g_failures ? "FAILED" : "ok");
    return g_failures ? 1 : 0;
}
