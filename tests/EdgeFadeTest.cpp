// SPDX-License-Identifier: GPL-3.0-or-later
// The edge-fade effects: the programs each draws with, and the fade's numbers read from an EDGF chunk, on made-up
// chunks and on every EDGF of the model files of a folder (arguments; '|' between folders; none given: made-up only).

#include "render/EdgeFade.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

using namespace wxl_modern_m2;

namespace
{
    int g_checks = 0, g_failures = 0;

    void Check(bool ok, const std::string& what)
    {
        ++g_checks;
        if (!ok)
            ++g_failures;
        std::printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str());
    }

    std::vector<uint8_t> Chunk(std::initializer_list<float> floats)
    {
        std::vector<uint8_t> out(floats.size() * 4);
        std::memcpy(out.data(), floats.begin(), out.size());
        return out;
    }

    bool Same(const render::edgefade::EdgeFadeParams& a, float start, float span, float exponent, float enabled)
    {
        return a.start == start && a.span == span && a.exponent == exponent && a.enabled == enabled;
    }

    void MadeUp()
    {
        const auto one = Chunk({0.72f, 0.385f, 1.22f, 0, 0, 0, 0, 0}); // one record, padded to 16 bytes as the files are
        const render::edgefade::EdgeFadeParams p = render::edgefade::EdgeFadeOf(one, 0);
        Check(p.enabled == 1.0f && p.start == 0.385f && p.exponent == 1.22f && std::fabs(p.span - 1.0f / (0.72f - 0.385f)) < 1e-6f,
              "a record: start its second float, span one over the first minus it, exponent its third");
        Check(Same(render::edgefade::EdgeFadeOf(one, 5), p.start, p.span, p.exponent, 1.0f), "a batch past the records takes the last");
        Check(Same(render::edgefade::EdgeFadeOf({}, 0), 0, 0, 1, 0), "no chunk, no fade");

        const auto two = Chunk({0.5f, 0.1f, 2.0f, 0, 0, 0, 0.9f, 0.2f, 1.0f, 0, 0, 0});
        Check(render::edgefade::EdgeFadeOf(two, 0).start == 0.1f && render::edgefade::EdgeFadeOf(two, 1).start == 0.2f, "the n-th record of several");

        Check(Same(render::edgefade::EdgeFadeOf(Chunk({0.1f, 0.5f, 1.0f, 0, 0, 0}), 0), 0, 0, 1, 0), "a ramp that does not rise: no fade");
        Check(Same(render::edgefade::EdgeFadeOf(Chunk({0.9f, 0.1f, 0.0f, 0, 0, 0}), 0), 0, 0, 1, 0), "an exponent of zero: no fade");
        Check(Same(render::edgefade::EdgeFadeOf(Chunk({NAN, 0.1f, 1.0f, 0, 0, 0}), 0), 0, 0, 1, 0), "a record that is not a number: no fade");

        // The older curve a batch without a record takes: the program's pow form of kLegacyEdgeFade against
        // saturate(2.7 d^2 - 0.4) over every |N.V|.
        const render::edgefade::EdgeFadeParams legacy = render::edgefade::kLegacyEdgeFade;
        float worst = 0;
        for (int i = 0; i <= 1000; ++i)
        {
            const float d     = i / 1000.0f;
            const float curve = std::fmin(std::fmax(2.7f * d * d - 0.4f, 0.0f), 1.0f);
            const float ramp  = std::pow(std::fmin(std::fmax((d - legacy.start) * legacy.span, 0.0f), 1.0f), legacy.exponent);
            worst             = std::fmax(worst, std::fabs(curve - ramp));
        }
        Check(legacy.enabled == 1.0f && worst < 0.015f, "a batch without a record: the older curve 2.7 d^2 - 0.4, within 0.015");

        render::edgefade::EdgeEffect e{};
        Check(render::edgefade::EdgeEffectFor(19, e) && e.vertex == programs::EdgeFade::T1 && std::string(e.pixel) == "Combiners_Mod",
              "effect 19: one set, the client's Combiners_Mod");
        Check(render::edgefade::EdgeEffectFor(21, e) && e.vertex == programs::EdgeFade::T1_T2 && std::string(e.pixel) == "Combiners_Mod_Mod",
              "effect 21: two sets, Combiners_Mod_Mod");
        Check(render::edgefade::EdgeEffectFor(25, e) && e.vertex == programs::EdgeFade::T1_Env && std::string(e.pixel) == "Combiners_Mod",
              "effect 25: the environment sphere, Combiners_Mod");
        Check(render::edgefade::EdgeEffectFor(33, e) && e.vertex == programs::EdgeFade::T1_T2 && std::string(e.pixel) == "Combiners_Mod_Mod2x",
              "effect 33: two sets, Combiners_Mod_Mod2x");
        Check(!render::edgefade::EdgeEffectFor(0, e) && !render::edgefade::EdgeEffectFor(20, e) && !render::edgefade::EdgeEffectFor(34, e),
              "an effect that is not an edge fade of ours has none");
    }

    // Every EDGF chunk of a folder's chunked models: whole records, each a rising ramp with a positive exponent.
    void Corpus(const std::string& folders)
    {
        size_t at = 0;
        int files = 0, chunks = 0, records = 0, bad = 0;
        while (at <= folders.size())
        {
            size_t end = folders.find('|', at);
            if (end == std::string::npos)
                end = folders.size();
            const std::string folder = folders.substr(at, end - at);
            at                       = end + 1;
            std::error_code ec;
            if (folder.empty() || !std::filesystem::exists(folder, ec))
                continue;
            for (const auto& entry : std::filesystem::recursive_directory_iterator(folder, ec))
            {
                if (!entry.is_regular_file() || entry.path().extension() != ".m2")
                    continue;
                std::ifstream f(entry.path(), std::ios::binary);
                const std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)), {});
                if (d.size() < 8 || std::memcmp(d.data(), "MD21", 4) != 0)
                    continue;
                ++files;
                for (size_t p = 0; p + 8 <= d.size();)
                {
                    uint32_t size = 0;
                    std::memcpy(&size, d.data() + p + 4, 4);
                    if (p + 8 + size > d.size())
                        break;
                    if (std::memcmp(d.data() + p, "EDGF", 4) == 0)
                    {
                        ++chunks;
                        const std::span<const uint8_t> chunk(d.data() + p + 8, size);
                        const uint32_t count = size / render::edgefade::kEdgeFadeRecord;
                        for (uint32_t i = 0; i < count; ++i, ++records)
                            bad += render::edgefade::EdgeFadeOf(chunk, i).enabled != 1.0f;
                        bad += count == 0;
                    }
                    p += 8 + size;
                }
            }
        }
        if (files)
        {
            std::printf("%d chunked models, %d EDGF chunks, %d records\n", files, chunks, records);
            Check(chunks > 0 && bad == 0, "every EDGF record of the corpus is a rising ramp with a positive exponent");
        }
    }
}

int main(int argc, char** argv)
{
    MadeUp();
    if (argc > 1)
        Corpus(argv[1]);
    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
