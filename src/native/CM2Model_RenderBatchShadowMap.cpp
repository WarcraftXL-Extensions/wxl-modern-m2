// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model_RenderBatchShadowMap: one batch of the shadow list drawn into the shadow map. The batch's texture is set
// (textured list only), then its instances are drawn in passes: each pass sends the bone matrices of its models to the
// vertex constants from c31 on, sets the client's default shaders for the section's bone influences when they change,
// and draws the section's triangles once per instance of the pass.
//
// Instances per pass: what CM2Shared::AllocInstances gives, at most the batch's count, at most what 16-bit indices
// address (65,536 vertices) and what c31 to c255 hold (75 bones), at least one. A section of no bone sends its model's
// root bone (or the model's own matrix) one instance a pass. A client model resends its bones unless the previous
// batch's section has the same bone combo; a newer model only when the bone count is also the same and not zero.
// Bone indices are held to the model's tables. While the shared model draws one instance at a time, the section and
// skin are published (wide::ScopedDrawSection) so that the device draw hook widens the triangle start and sets the
// vertex window of a wide skin. Sections of no bone or past the budget are logged, the first 16 of the process.
//
// The draws read the buffers the device holds: the shared model's, bound here for a batch of several instances and by
// the caller (CM2Model::RenderModelBatchListShadowMap) for one. Where the client draws from whatever the device holds,
// the batch is not drawn: the shared model's buffers not made for several instances, no index buffer, a vertex stream
// that is not the shared model's vertex buffer (another model's vertices, its base vertex anywhere), or one of no item
// size where the device divides by it for the base vertex. The first 16 such batches of the process are logged.

#include "native/Natives.hpp"

#include "bind/Newer.hpp"
#include "render/wide/SkinLayout.hpp"
#include "render/wide/Wide.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CGxDeviceD3d.hpp"
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/T.hpp"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <optional>

namespace wxl_modern_m2::native
{
    namespace
    {
        using namespace client;
        namespace off = ::wxl::offsets;

        using GetGxTexFn = CGxTex*(__cdecl*)(CTexture* texture, int32_t wait, void* status);
        using RsSetFn = void(__fastcall*)(void* device, void* edx, uint32_t state, void* value);
        using AllocInstancesFn = uint32_t(__fastcall*)(CM2Shared* self, void* edx, uint32_t count);
        using ConstantsLockFn = float*(__fastcall*)(void* device, void* edx, uint32_t target);
        using ConstantsUnlockFn = void(__fastcall*)(void* device, void* edx, uint32_t target, uint32_t first, uint32_t count);
        using DefaultShadersFn = void(__cdecl*)(uint32_t influences);

        constexpr uint32_t kFirstBoneRegister = 31;  ///< the first vertex constant of the bones
        constexpr uint32_t kRegisterCount = 256;     ///< the vertex constants a shader reaches
        constexpr uint32_t kRegistersPerBone = 3;    ///< a bone: three rows of its matrix
        constexpr uint32_t kMostBones = (kRegisterCount - kFirstBoneRegister) / kRegistersPerBone; // 75
        constexpr uint32_t kIndexReach = 0x10000;    ///< the vertices a 16-bit index addresses
        constexpr uint32_t kMostMaxIndex = 0xFFFF;
        constexpr uint32_t kMostInfluences = 4;
        constexpr uint32_t kDrawSlot = 42;           ///< the device's virtual draw (CGxDeviceD3d::Draw)
        constexpr int32_t kIndexed = 1;
        constexpr uint32_t kMostTold = 16;           ///< sections logged in the process's life
        constexpr uint32_t kMostRefused = 16;        ///< batches left undrawn logged in the process's life

        std::atomic<uint32_t> g_told{0};
        std::atomic<uint32_t> g_refused{0};

        template <class T>
        const T* At(uint32_t address)
        {
            return reinterpret_cast<const T*>(static_cast<uintptr_t>(address));
        }

        uint32_t Influences(const M2SkinSection& section) { return std::min<uint32_t>(section.m_boneInfluences, kMostInfluences); }

        /// One bone into three vertex constants: register k holds the matrix's column k (a_k, b_k, c_k, d_k). The client
        /// copies through the x87 stack, which quiets a signalling NaN (its quiet bit set, sign and payload kept).
        void PutBone(float* registers, const C44Matrix& m)
        {
            const float* const columns[kRegistersPerBone][4] = {
                {&m.a0, &m.b0, &m.c0, &m.d0}, {&m.a1, &m.b1, &m.c1, &m.d1}, {&m.a2, &m.b2, &m.c2, &m.d2}};
            for (uint32_t k = 0; k < kRegistersPerBone; ++k)
                for (uint32_t j = 0; j < 4; ++j)
                {
                    uint32_t bits;
                    std::memcpy(&bits, columns[k][j], sizeof bits);
                    if ((bits & 0x7F800000u) == 0x7F800000u && (bits & 0x007FFFFFu) != 0)
                        bits |= 0x00400000u;
                    std::memcpy(registers + 4 * k + j, &bits, sizeof bits);
                }
        }

        /// The bones of one pass's models (`first`, `count` of the list's entries from `index`) written from c31 on, at
        /// most 75; how many were written.
        uint32_t PutBones(float* constants, const M2Data& data, const M2SkinSection& section, const CModelBatchList& list,
                          uint32_t index, uint32_t first, uint32_t count)
        {
            float* const registers = constants + 4 * kFirstBoneRegister;
            const uint32_t boneCount = section.m_boneCount;
            const uint32_t bones = data.m_bones.m_count;
            const uint32_t combos = data.m_boneCombos.m_count;
            const uint16_t* const combo = At<uint16_t>(data.m_boneCombos.m_offset);
            uint32_t written = 0;
            for (uint32_t k = first; k < first + count && written < kMostBones; ++k)
            {
                const CM2Model* model = list.m_batches[index + k].m_model;
                if (!model)
                    continue;
                if (boneCount == 0)
                {
                    const C44Matrix& root = model->m_boneMatrices && bones ? model->m_boneMatrices[0] : model->m_matrixF4;
                    PutBone(registers + 4 * kRegistersPerBone * written++, root);
                    continue;
                }
                if (!model->m_boneMatrices)
                    continue;
                const uint32_t own = std::min(boneCount, kMostBones);
                for (uint32_t i = 0; i < own && written < kMostBones; ++i)
                {
                    const uint32_t at = static_cast<uint32_t>(section.m_boneComboIndex) + i;
                    uint32_t bone = at < combos ? combo[at] : 0;
                    if (bone >= bones)
                        bone = 0;
                    PutBone(registers + 4 * kRegistersPerBone * written++, model->m_boneMatrices[bone]);
                }
            }
            return written;
        }

        /// `amount` - 1 held to a 16-bit index, 0 for none.
        uint16_t LastIndex(uint64_t amount)
        {
            return static_cast<uint16_t>(amount ? std::min<uint64_t>(amount - 1, kMostMaxIndex) : 0);
        }

        /// Why the device cannot draw the shared model's vertices, or null when it can. CGxDeviceD3d::Draw reads the
        /// index buffer it holds and the stream of its first vertex attribute (m_primVertexFormatBuf[0], the buffer the
        /// last vertex bind gave), and divides that stream's offset by its item size for the base vertex unless the
        /// device takes stream offsets (m_caps.m_streamOffset).
        const char* Unbound(const CGxDevice& device, const CM2Shared& shared)
        {
            const CGxBuf* const stream = device.m_primVertexFormatBuf[0];
            if (!device.m_primIndexBuf)
                return "no index buffer";
            if (!stream)
                return "no vertex stream";
            if (!device.m_caps.m_streamOffset && stream->m_itemSize == 0)
                return "a vertex stream of no item size";
            if (stream != shared.m_vertexBuf)
                return "a vertex stream not the model's";
            return nullptr;
        }

        /// A batch left undrawn, logged the first kMostRefused times of the process.
        void Refuse(const CM2Shared& shared, const CGxDevice& device, const char* why, uint32_t total)
        {
            // The count stops a few past the limit (one per thread at most): it never wraps.
            if (g_refused.load(std::memory_order_relaxed) >= kMostRefused ||
                g_refused.fetch_add(1, std::memory_order_relaxed) >= kMostRefused)
                return;
            const CGxBuf* const stream = device.m_primVertexFormatBuf[0];
            const uint32_t size = stream ? stream->m_itemSize : 0;
            const uint32_t offset = stream ? stream->m_index : 0;
            wxl::Log::Warn("{}: shadow batch of {} instances not drawn: {} (stream {}, item size {}, offset {}, base vertex {}; "
                           "the model's vertex buffer {})",
                           static_cast<const char*>(shared.m_fileName), total, why, static_cast<const void*>(stream), size, offset,
                           size ? offset / size : 0, static_cast<const void*>(shared.m_vertexBuf));
        }
    }

    void __fastcall CM2Model_RenderBatchShadowMap(CM2Model* self, void* /*edx*/, int32_t untextured, M2Batch* batch,
                                                  const CModelBatchList& list, uint32_t index, M2SkinSection* section,
                                                  M2SkinSection* prevSection)
    {
        if (!self || !self->m_shared || !section)
            return;
        CM2Shared* const shared = self->m_shared;
        if (!shared->m_data || !shared->m_skinData)
            return;
        const M2Data& data = *shared->m_data;
        const M2SkinProfile& skin = *shared->m_skinData;
        void* const device = *reinterpret_cast<void* const*>(off::g_theGxDevicePtr);

        // The batch's texture, as the client sets it: nothing drawn without one.
        if (!untextured)
        {
            if (!batch || !self->m_textures)
                return;
            const uint32_t texture = At<uint16_t>(data.m_textureCombos.m_offset)[batch->m_textureComboIndex];
            if (texture >= data.m_textures.m_count || !self->m_textures[texture])
                return;
            CGxTex* const gxTex = reinterpret_cast<GetGxTexFn>(off::TextureGetGxTex)(self->m_textures[texture], 0, nullptr);
            if (!gxTex)
                return;
            reinterpret_cast<RsSetFn>(off::CGxDevice::RsSet)(device, nullptr, GxRs_Texture0, gxTex);
        }

        // Instances per pass.
        const uint32_t total = list.m_batches[index].m_count;
        const uint32_t given = reinterpret_cast<AllocInstancesFn>(off::CM2Shared::AllocInstances)(shared, nullptr, total);
        const uint32_t vertices = skin.m_vertices.m_count;
        const uint32_t boneCount = section->m_boneCount;
        uint32_t perPass = std::min(given, total);
        if (vertices)
            perPass = std::min(perPass, std::max(1u, kIndexReach / vertices));
        perPass = boneCount ? std::min(perPass, std::max(1u, kMostBones / boneCount)) : 1;
        perPass = std::max(perPass, 1u);
        const CGxDevice& gx = *static_cast<const CGxDevice*>(device);
        if (total > 1)
        {
            // Both bound, as the client binds them, before either answer is read.
            const bool indexed = reinterpret_cast<off::CM2Shared::SetIndicesFn>(off::CM2Shared::SetIndices)(shared, nullptr) != 0;
            const bool vertexed = reinterpret_cast<off::CM2Shared::SetVerticesFn>(off::CM2Shared::SetVertices)(shared, nullptr, 0) != 0;
            if (!indexed || !vertexed)
            {
                Refuse(*shared, gx, "the shared model's buffers not made", total);
                return;
            }
        }
        if (const char* why = total ? Unbound(gx, *shared) : nullptr)
        {
            Refuse(*shared, gx, why, total);
            return;
        }
        const uint32_t instances = shared->m_instances;

        // Wide triangle starts and vertex windows of a skin drawn one instance at a time.
        std::optional<wide::ScopedDrawSection> published;
        if (instances <= 1)
            published.emplace(section, &skin);

        if ((boneCount == 0 || boneCount > kMostBones) && g_told.load(std::memory_order_relaxed) < kMostTold &&
            g_told.fetch_add(1, std::memory_order_relaxed) < kMostTold)
            wxl::Log::Info("{}: shadow batch of a section of {} bones ({} influences, bone combo {}): {} instances, {} a pass, "
                           "skin of {} vertices and {} indices",
                           static_cast<const char*>(shared->m_fileName), boneCount, Influences(*section), section->m_boneComboIndex,
                           total, perPass, vertices, skin.m_indices.m_count);

        // Whether the bones the previous batch sent stand for this one's.
        bool sameBones = prevSection && prevSection->m_boneComboIndex == section->m_boneComboIndex;
        if (sameBones && bind::Newer(shared))
            sameBones = boneCount != 0 && prevSection->m_boneCount == boneCount;
        const bool shadersChange = !prevSection || Influences(*prevSection) != Influences(*section);

        CGxBatch draw{};
        draw.m_primType = GxPrim_Triangles;
        draw.m_start = section->m_indexStart;
        draw.m_minIndex = 0;
        if (instances > 1)
            draw.m_maxIndex = 0;   // set per pass
        else if (!self->m_optGeo && wide::NeedsWideVertices(reinterpret_cast<const wide::M2SkinProfile*>(&skin)))
            draw.m_maxIndex = LastIndex(section->m_vertexCount);
        else
            draw.m_maxIndex = LastIndex(vertices);

        for (uint32_t first = 0, count = 0; first < total; first += count)
        {
            count = std::min(perPass, total - first);
            // Each pass draws its own instances: the last one may hold fewer.
            draw.m_count = count * section->m_indexCount;
            if (instances > 1)
                draw.m_maxIndex = LastIndex(static_cast<uint64_t>(count) * vertices);
            if (total > 1 || !sameBones)
            {
                float* const constants = reinterpret_cast<ConstantsLockFn>(off::CGxDevice::ShaderConstantsLock)(device, nullptr, GxSh_Vertex);
                const uint32_t written = PutBones(constants, data, *section, list, index, first, count);
                if (written)
                    reinterpret_cast<ConstantsUnlockFn>(off::CGxDevice::ShaderConstantsUnlock)(device, nullptr, GxSh_Vertex,
                                                                                              kFirstBoneRegister,
                                                                                              kRegistersPerBone * written);
            }
            if (shadersChange)
                reinterpret_cast<DefaultShadersFn>(off::CShaderEffect::SetDefaultShaders)(Influences(*section));
            const auto drawFn = reinterpret_cast<off::CGxDeviceD3d::DrawFn>((*reinterpret_cast<void* const* const*>(device))[kDrawSlot]);
            drawFn(device, nullptr, &draw, kIndexed);
        }
    }
}
