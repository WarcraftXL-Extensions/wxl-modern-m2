// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model::RenderBatchShadowMap: wide triangle starts and vertex windows for split/large skins, safe bone constant budget (c31..c255), and bone-count change detection.

// baseline: gen/CM2Model_RenderBatchShadowMap.gen.cpp 0x16710473f9588775

#include "gen/Types.gen.hpp"
#include "render/wide/Wide.hpp"

#include <algorithm>
#include <new>
#include <optional>
#include <typeinfo>
#include "wxl/Log.hpp"
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/T.hpp"

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::gen;

    namespace
    {
        constexpr uint32_t kShadowBoneBaseRegister = 31u;
        constexpr uint32_t kMaxVertexConstants     = 256u;
        constexpr uint32_t kMaxShadowBones         = (kMaxVertexConstants - kShadowBoneBaseRegister) / 3u; // 75 bones in c31..c255

        namespace stock
        {
            inline const auto TextureGetGxTex = reinterpret_cast<CGxTex *(__cdecl*)(CTexture *, int32_t, CStatus *)>(::wxl::offsets::TextureGetGxTex);
            inline const auto CGxDevice_RsSet = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*, EGxRenderState, void *)>(::wxl::offsets::CGxDevice::RsSet);
            inline const auto CM2Shared_AllocInstances = reinterpret_cast<uint32_t(__fastcall*)(CM2Shared*, void*, uint32_t)>(::wxl::offsets::CM2Shared::AllocInstances);
            inline const auto CM2Shared_SetIndices = reinterpret_cast<int32_t(__fastcall*)(CM2Shared*, void*)>(::wxl::offsets::CM2Shared::SetIndices);
            inline const auto CM2Shared_SetVertices = reinterpret_cast<int32_t(__fastcall*)(CM2Shared*, void*, uint32_t)>(::wxl::offsets::CM2Shared::SetVertices);
            inline const auto CGxDevice_ShaderConstantsLock = reinterpret_cast<float *(__fastcall*)(CGxDevice*, void*, EGxShTarget)>(::wxl::offsets::CGxDevice::ShaderConstantsLock);
            inline const auto CGxDevice_ShaderConstantsUnlock = reinterpret_cast<void(__stdcall*)(EGxShTarget, uint32_t, uint32_t)>(::wxl::offsets::CGxDevice::ShaderConstantsUnlock);
            inline const auto CShaderEffect_SetDefaultShaders = reinterpret_cast<void(__cdecl*)(uint32_t)>(::wxl::offsets::CShaderEffect::SetDefaultShaders);
            inline auto& g_theGxDevicePtr = *reinterpret_cast<CGxDevice **>(::wxl::offsets::g_theGxDevicePtr);
        }
    }

    // M2Array<unsigned short>::Data, inlined in Wow.exe: a function of its own here.
    static unsigned short * __cdecl M2Array_unsigned_short_Data(M2Array_unsignedshort* self)
    {
        using T [[maybe_unused]] = unsigned short;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<unsigned short>::operator[], inlined in Wow.exe: a function of its own here.
    static unsigned short & __cdecl M2Array_unsigned_short_operator(M2Array_unsignedshort* self, uint32_t index)
    {
        using T [[maybe_unused]] = unsigned short;
        return M2Array_unsigned_short_Data(const_cast<M2Array_unsignedshort*>(self))[index];
    }

    // CM2Model::RenderBatchShadowMap, Wow.exe 0x00829BA0 (thiscall).
    void __fastcall CM2Model_RenderBatchShadowMap(CM2Model* self, void* /* edx */, int32_t untextured, M2Batch * batch, const CModelBatchList & list, uint32_t index, M2SkinSection * section, M2SkinSection * prevSection)
    {
        if (!self || !self->m_shared || !self->m_shared->m_data || !self->m_shared->m_skinData || !section) {
            return;
        }

        M2Data* data = self->m_shared->m_data;
        M2SkinProfile* skin = self->m_shared->m_skinData;

        if (!untextured) {
            uint16_t textureIndex = M2Array_unsigned_short_operator(&(data->m_textureCombos), batch->m_textureComboIndex);

            if (textureIndex >= data->m_textures.m_count) {
                return;
            }

            CTexture* texture = self->m_textures[textureIndex];

            if (!texture) {
                return;
            }

            CGxTex* gxTex = stock::TextureGetGxTex(texture, 0, nullptr);

            if (!gxTex) {
                return;
            }

            stock::CGxDevice_RsSet(stock::g_theGxDevicePtr, nullptr, GxRs_Texture0, gxTex);
        }

        uint32_t total = list.m_batches[index].m_count;
        uint32_t instances = stock::CM2Shared_AllocInstances(self->m_shared, nullptr, total);

        if (instances > total) {
            instances = total;
        }
        if (skin->m_vertices.m_count) {
            const uint32_t maxByVerts = (std::max)(1u, 0x10000u / skin->m_vertices.m_count);
            if (instances > maxByVerts) {
                instances = maxByVerts;
            }
        }
        if (section->m_boneCount > 0) {
            const uint32_t maxByRegs = (std::max)(1u, kMaxShadowBones / static_cast<uint32_t>(section->m_boneCount));
            if (instances > maxByRegs) {
                instances = maxByRegs;
            }
        } else {
            // 0-bone section uses a single root transform (c31..c33); never instance with boneOffset 0.
            instances = 1;
        }
        if (!instances) {
            instances = 1;
        }

        if (total > 1) {
            stock::CM2Shared_SetIndices(self->m_shared, nullptr);
            stock::CM2Shared_SetVertices(self->m_shared, nullptr, 0);
        }

        CGxBatch gxBatch;
        gxBatch.m_primType = GxPrim_Triangles;
        gxBatch.m_start = section->m_indexStart;
        gxBatch.m_count = 0;
        gxBatch.m_minIndex = 0;
        gxBatch.m_maxIndex = 0;

        // Scope the active skin section ONLY on un-instanced buffers (m_instances <= 1) so DrawWiden::hkDeviceDraw
        // restores 32-bit triangle starts ((level << 16) | indexStart) and per-submesh vertex windows for wide/split
        // modern skins without clobbering instanced index offsets when m_instances > 1.
        std::optional<wide::ScopedDrawSection> wideScope;
        const bool isInstancedBuf = self->m_shared->m_instances > 1;
        if (!isInstancedBuf) {
            wideScope.emplace(section, skin);
        }

        const uint32_t rawBoneCount = static_cast<uint32_t>(section->m_boneCount);
        const uint32_t boneCount = (std::min)(rawBoneCount, kMaxShadowBones);
        const uint32_t comboLimit = data->m_boneCombos.m_count;
        const uint32_t totalBones = data->m_bones.m_count;
        const bool sameBones = prevSection && rawBoneCount > 0 &&
                               section->m_boneComboIndex == prevSection->m_boneComboIndex &&
                               section->m_boneCount == prevSection->m_boneCount;
        const uint32_t influences = (std::min)(static_cast<uint32_t>(section->m_boneInfluences), 4u);
        const uint32_t prevInfluences = prevSection ? (std::min)(static_cast<uint32_t>(prevSection->m_boneInfluences), 4u) : ~0u;

        // One-time diagnostic if a modern shadow caster still hits an unusual bone/index layout.
        if (rawBoneCount == 0 || rawBoneCount > kMaxShadowBones) {
            static uint32_t s_diagLogged = 0;
            if (s_diagLogged < 16) {
                ++s_diagLogged;
                wxl::Log::Info("shadow m2: {} section boneCount={} influences={} comboIdx={} total={} instances={} verts={} idx={}",
                               self->m_shared->m_fileName ? self->m_shared->m_fileName : "?", rawBoneCount, influences,
                               section->m_boneComboIndex, total, instances, skin->m_vertices.m_count, skin->m_indices.m_count);
            }
        }

        auto writeBone = [](float*& dst, const C44Matrix& bone) {
            dst[0] = bone.a0; dst[1] = bone.b0; dst[2] = bone.c0; dst[3] = bone.d0;
            dst[4] = bone.a1; dst[5] = bone.b1; dst[6] = bone.c1; dst[7] = bone.d1;
            dst[8] = bone.a2; dst[9] = bone.b2; dst[10] = bone.c2; dst[11] = bone.d2;
            dst += 12;
        };

        for (uint32_t done = 0; done < total; done += instances) {
            if (done + instances > total) {
                instances = total - done;
            }

            if (total > 1 || !sameBones) {
                float* constants = stock::CGxDevice_ShaderConstantsLock(stock::g_theGxDevicePtr, nullptr, GxSh_Vertex) + kShadowBoneBaseRegister * 4;
                uint32_t registers = 0;

                for (uint32_t n = 0; n < instances; n++) {
                    CM2Model* model = list.m_batches[done + index + n].m_model;
                    if (!model) {
                        continue;
                    }

                    if (boneCount == 0) {
                        // Retail section with 0 listed bones but 1-bone shadow shader: upload root bone or model transform.
                        const C44Matrix& root = (model->m_boneMatrices && totalBones > 0) ? model->m_boneMatrices[0] : model->m_matrixF4;
                        writeBone(constants, root);
                        registers++;
                        continue;
                    }

                    if (!model->m_boneMatrices) {
                        continue;
                    }

                    for (uint32_t i = 0; i < boneCount && registers < kMaxShadowBones; i++) {
                        const uint32_t comboIdx = i + section->m_boneComboIndex;
                        const uint32_t boneIdx = comboIdx < comboLimit
                            ? M2Array_unsigned_short_operator(&(data->m_boneCombos), comboIdx)
                            : 0u;
                        const C44Matrix& bone = model->m_boneMatrices[boneIdx < totalBones ? boneIdx : 0u];
                        writeBone(constants, bone);
                        registers++;
                    }
                }

                if (registers) {
                    stock::CGxDevice_ShaderConstantsUnlock(GxSh_Vertex, kShadowBoneBaseRegister, 3 * registers);
                }
            }

            if (!prevSection || influences != prevInfluences) {
                stock::CShaderEffect_SetDefaultShaders(influences);
            }

            gxBatch.m_count = instances * section->m_indexCount;
            if (!isInstancedBuf) {
                if (!self->m_optGeo && wide::NeedsWideVertices(reinterpret_cast<const wide::M2SkinProfile*>(skin))) {
                    gxBatch.m_minIndex = 0;
                    gxBatch.m_maxIndex = section->m_vertexCount ? static_cast<uint16_t>((std::min)(static_cast<uint32_t>(section->m_vertexCount) - 1u, 0xFFFFu)) : 0;
                } else {
                    const uint32_t maxVert = skin->m_vertices.m_count;
                    gxBatch.m_minIndex = 0;
                    gxBatch.m_maxIndex = maxVert ? static_cast<uint16_t>((std::min)(maxVert - 1u, 0xFFFFu)) : 0;
                }
            } else {
                const uint32_t maxVert = instances * skin->m_vertices.m_count;
                gxBatch.m_minIndex = 0;
                gxBatch.m_maxIndex = maxVert ? static_cast<uint16_t>((std::min)(maxVert - 1u, 0xFFFFu)) : 0;
            }
            [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, CGxBatch *, int32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[42])(wxl_o, nullptr, &gxBatch, 1); }(stock::g_theGxDevicePtr);
        }
    }
}
