// SPDX-License-Identifier: GPL-3.0-or-later
// A bone set file's read and the pose it gives a model's bones (character/looks/FaceBoneFile.hpp), device-free: made-up
// files (refused ones too), a pose written, changed and put back at rest on made-up bones, and every .bone file of
// the folders given as argument (separated by '|': exported characters), each read and held to what the pose needs.

#include "Check.hpp"

#include "character/looks/FaceBoneFile.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <string>
#include <vector>

namespace
{
    using namespace wxl_modern_m2;
    using namespace wxl_modern_m2::client;
    namespace face = wxl_modern_m2::character::face;

    void Put32(std::vector<uint8_t>& out, uint32_t value)
    {
        const auto* p = reinterpret_cast<const uint8_t*>(&value);
        out.insert(out.end(), p, p + 4);
    }

    void PutChunk(std::vector<uint8_t>& out, const char* tag, const void* data, size_t size)
    {
        out.insert(out.end(), tag, tag + 4);
        Put32(out, static_cast<uint32_t>(size));
        const auto* p = static_cast<const uint8_t*>(data);
        out.insert(out.end(), p, p + size);
    }

    /// A file of `ids` whose matrix k is the identity moved by (k + 1) * 0.01 along x.
    std::vector<uint8_t> MakeFile(const std::vector<uint16_t>& ids, uint32_t version = 1)
    {
        std::vector<float> matrices;
        for (size_t k = 0; k < ids.size(); ++k)
        {
            const float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, float(k + 1) * 0.01f, 0, 0, 1};
            matrices.insert(matrices.end(), m, m + 16);
        }
        std::vector<uint8_t> file;
        Put32(file, version);
        PutChunk(file, "BIDA", ids.data(), ids.size() * 2);
        PutChunk(file, "BOMT", matrices.data(), matrices.size() * 4);
        return file;
    }

    std::vector<void*> g_allocated;
    void* __cdecl TestAlloc(uint32_t bytes)
    {
        void* p = _aligned_malloc(bytes, 16);
        g_allocated.push_back(p);
        return p;
    }

    void MadeUpFiles()
    {
        face::BoneSet set;
        CHECK(face::Parse(MakeFile({3, 5, 9}), set) == nullptr);
        CHECK(set.bones.size() == 3 && set.matrices.size() == 48);
        CHECK(set.bones[1] == 5 && set.matrices[16 + 12] == 0.02f && set.matrices[16 + 15] == 1.0f);

        CHECK(face::Parse({}, set) != nullptr);
        CHECK(face::Parse(MakeFile({3, 5}, 2), set) != nullptr);  // another version
        CHECK(face::Parse(MakeFile({5, 3}), set) != nullptr);     // out of order
        CHECK(face::Parse(MakeFile({3, 3}), set) != nullptr);     // twice
        CHECK(face::Parse(MakeFile({}), set) != nullptr);         // no bone

        // A chunk longer than the file, counts that do not pair, a value not finite, a projective column.
        std::vector<uint8_t> file = MakeFile({3, 5});
        file.resize(file.size() - 8);
        CHECK(face::Parse(file, set) != nullptr);
        file = MakeFile({3, 5});
        const uint16_t one[1] = {3};
        std::vector<uint8_t> odd;
        Put32(odd, 1);
        PutChunk(odd, "BIDA", one, 2);
        odd.insert(odd.end(), file.begin() + 4 + 8 + 4, file.end()); // the two matrices
        CHECK(face::Parse(odd, set) != nullptr);
        file = MakeFile({3, 5});
        const float bad = std::numeric_limits<float>::infinity();
        std::memcpy(&file[4 + 8 + 4 + 8 + 4 * 12], &bad, 4);
        CHECK(face::Parse(file, set) != nullptr);
        file = MakeFile({3, 5});
        const float half = 0.5f;
        std::memcpy(&file[4 + 8 + 4 + 8 + 4 * 3], &half, 4);
        CHECK(face::Parse(file, set) != nullptr);

        // An unknown chunk before the two is skipped.
        std::vector<uint8_t> extra;
        Put32(extra, 1);
        PutChunk(extra, "XXXX", one, 2);
        extra.insert(extra.end(), file.begin() + 4, file.end());
        std::memcpy(&extra[4 + 10 + 8 + 4 + 8 + 4 * 3], "\0\0\0\0", 4);
        CHECK(face::Parse(extra, set) == nullptr && set.bones.size() == 2);
    }

    void MadeUpPose()
    {
        // Ten bones: bone 0, bone 4 a key bone the client transforms (id 6, the head), bone 9 a key bone it does not
        // (id 12, a finger: posed as any other) and seven of no key id.
        constexpr uint32_t kCount = 10;
        std::vector<M2ModelBone> bones(kCount);
        std::vector<M2CompBone> data(kCount);
        std::memset(bones.data(), 0, bones.size() * sizeof(M2ModelBone));
        std::memset(data.data(), 0, data.size() * sizeof(M2CompBone));
        for (uint32_t i = 0; i < kCount; ++i)
        {
            data[i].m_boneId = face::kNoKeyBone;
            data[i].m_flags = 0x200;
            bones[i].m_flags = 0x200;
        }
        data[4].m_boneId = 6;
        data[9].m_boneId = 12;
        CHECK(face::ClientTransforms(4) && face::ClientTransforms(6) && face::ClientTransforms(27) && face::ClientTransforms(34));
        CHECK(!face::ClientTransforms(12) && !face::ClientTransforms(35) && !face::ClientTransforms(face::kNoKeyBone));
        {
            face::BoneSet finger;
            CHECK(face::Parse(MakeFile({9}), finger) == nullptr);
            const face::BoneSet* sets[] = {&finger};
            const face::Posed fingerPose = face::PoseBones(bones.data(), data.data(), kCount, sets, &TestAlloc);
            CHECK(fingerPose.written == 1 && fingerPose.skipped == 0 && bones[9].m_proceduralTransform);
            const face::Posed rest = face::PoseBones(bones.data(), data.data(), kCount, {}, &TestAlloc);
            CHECK(rest.rested == 1 && g_allocated.size() == 1);
            _aligned_free(g_allocated[0]);
            g_allocated.clear();
            bones[9].m_proceduralTransform = nullptr;
            bones[9].m_flags = 0x200;
        }

        face::BoneSet first, second;
        CHECK(face::Parse(MakeFile({0, 3, 4, 5, 12}), first) == nullptr);
        CHECK(face::Parse(MakeFile({5, 7}), second) == nullptr);

        // The first set: bones 3 and 5 posed; bone 0, the key bone 4 and the bone the model lacks are left out.
        const face::BoneSet* one[] = {&first};
        face::Posed posed = face::PoseBones(bones.data(), data.data(), kCount, one, &TestAlloc);
        CHECK(posed.written == 2 && posed.rested == 0 && posed.skipped == 3);
        CHECK(bones[3].m_proceduralTransform && bones[5].m_proceduralTransform && g_allocated.size() == 2);
        CHECK(!bones[0].m_proceduralTransform && !bones[4].m_proceduralTransform);
        CHECK((bones[3].m_flags & face::kProceduralFlag) && bones[3].m_flags == 0x280 && bones[4].m_flags == 0x200);
        CHECK(bones[3].m_proceduralTransform->d0 == 0.02f && bones[5].m_proceduralTransform->d0 == 0.04f);
        CHECK(bones[3].m_proceduralTransform->a0 == 1.0f && bones[3].m_proceduralTransform->d3 == 1.0f);

        // The second set after it: bone 3 back at rest (the identity, its matrix kept), 5 rewritten, 7 new.
        const face::BoneSet* two[] = {&second};
        posed = face::PoseBones(bones.data(), data.data(), kCount, two, &TestAlloc);
        CHECK(posed.written == 2 && posed.rested == 1 && posed.skipped == 0 && g_allocated.size() == 3);
        CHECK(bones[3].m_proceduralTransform->d0 == 0.0f && bones[3].m_proceduralTransform->a0 == 1.0f);
        CHECK(bones[5].m_proceduralTransform->d0 == 0.01f && bones[7].m_proceduralTransform->d0 == 0.02f);

        // Both, in order: a bone two sets name takes the last.
        const face::BoneSet* both[] = {&first, &second};
        posed = face::PoseBones(bones.data(), data.data(), kCount, both, &TestAlloc);
        CHECK(posed.written == 3 && posed.rested == 0 && posed.skipped == 3 && g_allocated.size() == 3);
        CHECK(bones[3].m_proceduralTransform->d0 == 0.02f && bones[5].m_proceduralTransform->d0 == 0.01f);

        // No set: every posed bone at rest, none freed (the client frees them with the model).
        posed = face::PoseBones(bones.data(), data.data(), kCount, {}, &TestAlloc);
        CHECK(posed.written == 0 && posed.rested == 3 && g_allocated.size() == 3);
        CHECK(bones[5].m_proceduralTransform->d0 == 0.0f && bones[7].m_proceduralTransform->d0 == 0.0f);

        // A procedural transform the client gave a key bone (a wheel) is never touched.
        C44Matrix wheel{};
        wheel.a0 = 0.5f;
        bones[4].m_proceduralTransform = &wheel;
        bones[4].m_flags |= face::kProceduralFlag;
        posed = face::PoseBones(bones.data(), data.data(), kCount, one, &TestAlloc);
        CHECK(wheel.a0 == 0.5f && posed.written == 2 && posed.skipped == 3);

        // A copy of the model takes the posed bones' matrices (not the wheel's on the key bone).
        {
            std::vector<M2ModelBone> copy(kCount);
            std::memset(copy.data(), 0, copy.size() * sizeof(M2ModelBone));
            const size_t before = g_allocated.size();
            const uint32_t copied = face::CopyPose(copy.data(), bones.data(), data.data(), kCount, &TestAlloc);
            CHECK(copied == 3 && g_allocated.size() == before + 3);
            CHECK(copy[3].m_proceduralTransform && copy[3].m_proceduralTransform != bones[3].m_proceduralTransform);
            CHECK(copy[3].m_proceduralTransform->d0 == bones[3].m_proceduralTransform->d0 && (copy[3].m_flags & face::kProceduralFlag));
            CHECK(copy[7].m_proceduralTransform && !copy[4].m_proceduralTransform && !copy[0].m_proceduralTransform);
            CHECK(face::CopyPose(nullptr, bones.data(), data.data(), kCount, &TestAlloc) == 0);
        }

        // No memory: the bone is left out, the others posed.
        std::vector<M2ModelBone> bare(kCount);
        std::memset(bare.data(), 0, bare.size() * sizeof(M2ModelBone));
        posed = face::PoseBones(bare.data(), data.data(), kCount, one, [](uint32_t) -> void* { return nullptr; });
        CHECK(posed.written == 0 && posed.skipped == 5 && !bare[3].m_proceduralTransform && !(bare[3].m_flags & face::kProceduralFlag));
        // No bones at all.
        posed = face::PoseBones(nullptr, data.data(), kCount, one, &TestAlloc);
        CHECK(posed.written == 0 && posed.skipped == 5);

        for (void* p : g_allocated)
            _aligned_free(p);
        g_allocated.clear();
    }

    /// Every .bone file under the folders: read, and what the pose relies on counted.
    void Corpus(const char* folders)
    {
        uint32_t files = 0, refused = 0, matrices = 0, mostBones = 0;
        std::string list = folders ? folders : "";
        for (size_t at = 0; at <= list.size();)
        {
            const size_t bar = list.find('|', at);
            const std::string folder = list.substr(at, bar == std::string::npos ? std::string::npos : bar - at);
            at = bar == std::string::npos ? list.size() + 1 : bar + 1;
            std::error_code ec;
            if (folder.empty() || !std::filesystem::is_directory(folder, ec))
                continue;
            for (std::filesystem::recursive_directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec))
            {
                if (!it->is_regular_file(ec) || it->path().extension() != ".bone")
                    continue;
                std::ifstream in(it->path(), std::ios::binary);
                const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
                face::BoneSet set;
                ++files;
                if (const char* problem = face::Parse(bytes, set))
                {
                    ++refused;
                    std::printf("refused %s: %s\n", it->path().string().c_str(), problem);
                    continue;
                }
                matrices += static_cast<uint32_t>(set.bones.size());
                if (set.bones.size() > mostBones)
                    mostBones = static_cast<uint32_t>(set.bones.size());
            }
        }
        std::printf("bone files: %u read, %u refused, %u matrices, %u bones at most in one\n", files, refused, matrices, mostBones);
        CHECK(refused == 0);
        CHECK(!files || mostBones <= face::kMaxBones);
    }
}

int main(int argc, char** argv)
{
    MadeUpFiles();
    MadeUpPose();
    Corpus(argc > 1 ? argv[1] : nullptr);
    std::printf("%s (%d failure(s))\n", g_failures ? "FAILED" : "ok", g_failures);
    return g_failures ? 1 : 0;
}
