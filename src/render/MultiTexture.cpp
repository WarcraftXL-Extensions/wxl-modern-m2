// SPDX-License-Identifier: GPL-3.0-or-later
// A newer model's particles and ribbons of several textures, drawn with their textures combined as retail combines them.
//
// Particles (a record's flag 0x10000000, MultiTextureParticles): the client's CM2SceneRender::DrawParticle draws an
// emitter's one texture with its Particle effect (Effects\Particle.wfx: CDiffuse_T1 or Color_T1, Combiners_Mod). For such
// an emitter it is drawn here instead, as the client draws one (Wow.exe 0x008214E0: the material made of the emitter's
// flags and blend, the lighting, the billboard view; CParticleEmitter2::Render 0x0097EA60 building the vertices into a
// buffer, CParticleEmitter2::RenderParticleVertices 0x0097A580 drawing them), with
//   * its second and third textures bound at stages 1 and 2 (the record's texture field, 5 bits each);
//   * the vertices built in format PNCT2 (CParticleEmitter2::FillOutParticleVertex followed): each vertex's second
//     texture coordinates in TEXCOORD1 and its third's in the normal (the particles' normal is the same for every vertex
//     of a draw, s_particleNormal: it goes to the vertex program as a constant), written after the client's
//     CParticleEmitter2::BuildVertex (0x0097BE80) made each particle's quad;
//   * our effect (render/Programs.hpp, MultiTextureEffect) and the combine's factors (ParticlePixel.hlsl's Combine).
// The extra layers' coordinates: the quad's corner (0 to 1, from its first coordinates' extent) times the layer's
// multiTexScale (the record at 0x2C, int8 2.5 fixed point), plus the particle's offset: a start and a drift speed
// multiTexScrollMid + multiTexScrollRange * (-1..1) (the record's last 16 bytes, fixed point 6.9 with a sign bit),
// drawn per particle from its slot (the address >> 5 the client's twinkle takes for each particle, BuildVertex), times
// its age. Not confirmed: the use of these fields is taken from the documented field names, not from retail's code
// (not available).
//
// Ribbons (RibbonTextures 2): a newer ribbon with more textures than materials is made with the passes that have one
// (native/Records.hpp, bind::RibbonLayers): its first texture. Its draw (CM2SceneRender::DrawRibbon, 0x00820F40, followed)
// binds its second and third textures at stages 1 and 2 with our ribbon effect: retail's ribbon program of three
// textures (12.1.7 pixel\gpuribbon.bls, permutations 2 and 3: t0 t1 t2 colour times 4, the alpha saturated). The three
// read the ribbon's one coordinate set (retail scales and offsets each by a row of its own, cb0[8..10], whose values
// are made on the CPU: not confirmed that they are the identity).

#include "render/MultiTexture.hpp"
#include "render/BlendAdd.hpp"

#include "bind/Newer.hpp"
#include "format/Records.hpp"
#include "render/Programs.hpp"
#include "render/RibbonCurve.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CGxDeviceD3d.hpp"
#include "wxl/offsets/CM2SceneRender.hpp"
#include "wxl/offsets/CParticleEmitter2.hpp"
#include "wxl/offsets/CRibbonEmitter.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/S.hpp"
#include "wxl/offsets/free/T.hpp"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <unordered_set>

namespace wxl_modern_m2::render::multitexture
{
    using namespace wxl_modern_m2::client;

    namespace
    {
        namespace off = ::wxl::offsets;

        /// The client's particle vertex writer (CParticleEmitter2::FillOutParticleVertex, 0x0097A2E0: its stack record).
        struct ParticleVertex
        {
            uint8_t* position;
            uint8_t* normal;
            uint8_t* color;
            uint8_t* texCoord;
            uint32_t positionStride, normalStride, colorStride, texCoordStride;
            uint32_t count;
        };

        constexpr uint32_t kFormatPNCT2 = 6;                                     // EGxVertexBufferFormat GxVBF_PNCT2
        constexpr uint32_t kAttribNormal = 3, kAttribTex0 = 6, kAttribTex1 = 7;  // EGxVertexAttrib (FillOutParticleVertex)
        constexpr uint32_t kTexture0 = 21, kTexture1 = 22, kTexture2 = 23;       // EGxRenderState GxRs_Texture0..2
        constexpr uint32_t kXformWorld = 8;
        constexpr uintptr_t kIdentity = off::s_identity; // the identity DrawParticle and DrawRibbon set the view and world to

        using DrawParticleFn = uint32_t(__fastcall*)(CM2SceneRender*, void*, uint32_t, M2Element*, uint32_t*, uint32_t);
        using DrawRibbonFn = void(__fastcall*)(CM2SceneRender*, void*);
        using FillFn = void(__fastcall*)(CParticleEmitter2*, void*, void*, uint32_t, ParticleVertex*);
        using BuildVertexFn = int32_t(__fastcall*)(CParticleEmitter2*, void*, const void*, ParticleVertex*);
        wxl::Hook<DrawParticleFn> g_drawParticle;
        wxl::Hook<DrawRibbonFn> g_drawRibbon;
        wxl::Hook<FillFn> g_fill;
        wxl::Hook<BuildVertexFn> g_buildVertex;

        void* Device() { return *reinterpret_cast<void**>(off::g_theGxDevicePtr); }
        template <class R, class... A>
        R Virtual(void* device, uint32_t slot, A... args)
        {
            return reinterpret_cast<R(__fastcall*)(void*, void*, A...)>((*reinterpret_cast<void* const* const*>(device))[slot])(device, nullptr, args...);
        }
        void Constants(uint32_t target, uint32_t at, const float (&row)[4])
        {
            if (void* device = Device())
                Virtual<void>(device, off::CGxDeviceD3d::vftable_slot::ShaderConstantsSet, target, at, static_cast<const float*>(row), 1u);
        }
        void* GxTex(void* texture)
        {
            return texture ? reinterpret_cast<void*(__cdecl*)(void*, int, int)>(off::TextureGetGxTex)(texture, 0, 0) : nullptr;
        }
        void RsTexture(uint32_t stage, void* gxTex) { reinterpret_cast<void(__cdecl*)(uint32_t, void*)>(off::GxRsSet)(stage, gxTex); }
        void Wrap(void* gxTex) { reinterpret_cast<void(__cdecl*)(void*, uint32_t, uint32_t)>(off::GxTexSetWrap)(gxTex, 1, 1); }
        uint32_t VertexSize(uint32_t format) { return reinterpret_cast<uint32_t(__cdecl*)(uint32_t)>(off::GxVertexSize)(format); }
        uint32_t AttribOffset(uint32_t format, uint32_t attrib)
        {
            return reinterpret_cast<uint32_t(__cdecl*)(uint32_t, uint32_t)>(off::GxVertexAttribOffset)(format, attrib);
        }
        void SetCurrent(void* effect) { reinterpret_cast<void(__fastcall*)(void*, void*)>(off::CShaderEffect::SetCurrent)(effect, nullptr); }
        void Setup(CM2SceneRender* self, const C3Vector& eye)
        {
            reinterpret_cast<void(__fastcall*)(void*, void*)>(off::CM2SceneRender::SetupLighting)(self, nullptr);
            reinterpret_cast<void(__fastcall*)(void*, void*)>(off::CM2SceneRender::SetupMaterial)(self, nullptr);
            reinterpret_cast<void(__fastcall*)(void*, void*, const C3Vector*)>(off::CM2SceneRender::SetupBillboardView)(self, nullptr, &eye);
        }
        /// The end of the client's DrawParticle and DrawRibbon: the view and the world back to the identity.
        void Restore()
        {
            if (void* device = Device())
                Virtual<void>(device, off::CGxDeviceD3d::vftable_slot::XformSetView, reinterpret_cast<const void*>(kIdentity));
            reinterpret_cast<void(__cdecl*)(uint32_t, const void*)>(off::GxXformSet)(kXformWorld, reinterpret_cast<const void*>(kIdentity));
        }

        // --- what a draw logs, once per model and kind (the draws run on the main thread) ---

        // A set of (model, kind) told, looked up in constant time (a walk of up to 512 pairs on every such draw would
        // cost time, and once the 512 were taken every draw would answer "first" and write its line). Past kMostTold pairs
        // nothing more is told, said once. 4096 pairs is far more than a session's newer models of several textures.
        constexpr size_t kMostTold = 4096;
        std::unordered_set<uint64_t> g_told;
        bool g_toldFull = false;
        bool FirstTime(const void* shared, uintptr_t kind)
        {
            const uint64_t key = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(shared)) << 32 | static_cast<uint32_t>(kind);
            if (g_told.contains(key))
                return false;
            if (g_told.size() >= kMostTold) {
                if (!g_toldFull) {
                    g_toldFull = true;
                    wxl::Log::Info("models of several textures: {} first draws told; the next ones are not", kMostTold);
                }
                return false;
            }
            g_told.insert(key);
            return true;
        }

        // --- particles ---

        /// Fixed point 6.9 with a sign bit (multiTexScrollMid, multiTexScrollRange: 0x8002 reads -0.0039 in a model's
        /// records; the top bit is a sign, which the data's values make plain).
        float Fixed69(uint16_t v) { return (v & 0x8000 ? -1.0f : 1.0f) * static_cast<float>(v & 0x7FFF) / 512.0f; }

        /// What an emitter of several textures draws with.
        struct Multi
        {
            void* texture[2] = {};      ///< its second and third textures (the model's)
            float scale[2] = {};        ///< each layer's scale of the quad's corner
            float mid[2][2] = {};       ///< each layer's drift speed (u, v) per second
            float range[2][2] = {};     ///< and its spread
            float combine[4] = {};      ///< the pixel program's Combine row
            uint32_t index = 0;         ///< the emitter's record
            uint32_t ids[3] = {};
        };

        bool Describe(const CM2Model* model, const CParticleEmitter2* emitter, Multi& out)
        {
            if (!bind::g_switches.multiTextureParticles || !model || !emitter || !model->m_shared || !model->m_particleEmitters ||
                emitter->m_params.m_hasModel)
                return false;
            const CM2Shared* shared = model->m_shared;
            if (!bind::Newer(shared) || !shared->m_data || !model->m_textures)
                return false;
            M2Data* data = shared->m_data;
            uint32_t i = 0;
            while (i < data->m_particles.m_count && model->m_particleEmitters[i] != emitter)
                ++i;
            if (i == data->m_particles.m_count)
                return false;   // a child emitter: its record is another model's
            const M2Particle& p = format::ParticleAt(&data->m_particles, i);
            if (!(p.m_flags & 0x10000000))
                return false;
            const auto* raw = reinterpret_cast<const uint8_t*>(&p);
            const uint32_t textures = data->m_textures.m_count;
            out.index = i;
            out.ids[0] = p.m_textureIndex & 0x1F;
            for (uint32_t k = 0; k < 2; ++k) {
                const uint32_t id = (p.m_textureIndex >> (5 * (k + 1))) & 0x1F;
                out.ids[k + 1] = id;
                if (id >= textures || !(out.texture[k] = model->m_textures[id]))
                    return false;
                out.scale[k] = static_cast<float>(static_cast<int8_t>(raw[0x2C + k])) / 32.0f;
                uint16_t v[2];
                std::memcpy(v, raw + 0x1DC + 4 * k, 4);
                out.mid[k][0] = Fixed69(v[0]), out.mid[k][1] = Fixed69(v[1]);
                std::memcpy(v, raw + 0x1E4 + 4 * k, 4);
                out.range[k][0] = Fixed69(v[0]), out.range[k][1] = Fixed69(v[1]);
            }
            // particle_3colortex_3alphatex (ParticlePixel.hlsl): its flag bit 0 makes the third texture colour too and the
            // colour's factor 4, bit 1 the alpha's factor 4. Which record flag is which bit is not confirmed: 0x40000000 (three
            // colours) bit 0, 0x20000000 (modulate x4) bit 1, the reading under which each name says what its bit does.
            const bool threeColours = p.m_flags & 0x40000000, x4 = p.m_flags & 0x20000000;
            out.combine[0] = threeColours ? 4.0f : 2.0f;
            out.combine[1] = x4 ? 4.0f : 2.0f;
            out.combine[2] = threeColours ? 1.0f : 0.0f;
            out.combine[3] = 0.0f;
            return true;
        }

        /// The emitter being built and what its vertices take (the main thread's draw).
        struct Build
        {
            const CParticleEmitter2* emitter = nullptr;
            const Multi* multi = nullptr;
            uint8_t* buffer = nullptr;
            uint32_t stride = 0, normal = 0, tex0 = 0, tex1 = 0;
        };
        Build g_build;

        void __fastcall Fill(CParticleEmitter2* self, void* edx, void* buffer, uint32_t format, ParticleVertex* vertex)
        {
            if (self != g_build.emitter || !buffer)
                return g_fill(self, edx, buffer, format, vertex);
            g_fill(self, edx, buffer, kFormatPNCT2, vertex);
            // The normal written into the buffer for every particle (unlit ones too): the third coordinates go there after.
            vertex->normal = static_cast<uint8_t*>(buffer) + g_build.normal;
            vertex->normalStride = g_build.stride;
            g_build.buffer = static_cast<uint8_t*>(buffer);
        }

        /// A number in [0, 1) drawn from a particle's slot and a draw number.
        float Draw01(uint32_t slot, uint32_t n)
        {
            uint32_t h = slot * 0x9E3779B1u + n * 0x85EBCA77u;
            h ^= h >> 15, h *= 0x2C1B3C6Du, h ^= h >> 12, h *= 0x297A2D39u, h ^= h >> 15;
            return static_cast<float>(h >> 8) / 16777216.0f;
        }

        int32_t __fastcall BuildVertex(CParticleEmitter2* self, void* edx, const void* particle, ParticleVertex* vertex)
        {
            if (self != g_build.emitter || !g_build.buffer || !particle)
                return g_buildVertex(self, edx, particle, vertex);
            const uint32_t first = vertex->count;
            const int32_t built = g_buildVertex(self, edx, particle, vertex);
            const uint32_t last = vertex->count;
            const Multi& m = *g_build.multi;
            // The client's own number for a particle (its twinkle, BuildVertex): its slot in the emitter's pool.
            const uint32_t slot = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(particle) >> 5);
            float age = 0.0f;
            std::memcpy(&age, particle, 4);   // CParticle2::m_age (0x00)
            float offset[2][2];
            for (uint32_t k = 0; k < 2; ++k)
                for (uint32_t a = 0; a < 2; ++a) {
                    const float speed = m.mid[k][a] + m.range[k][a] * (2.0f * Draw01(slot, 4 * k + 2 * a + 1) - 1.0f);
                    const float at = Draw01(slot, 4 * k + 2 * a) + speed * age;
                    offset[k][a] = at - std::floor(at);
                }
            for (uint32_t q = first; q < last; q += 4) {
                const uint32_t end = q + 4 < last ? q + 4 : last;
                float lo[2] = {1e30f, 1e30f}, hi[2] = {-1e30f, -1e30f};
                for (uint32_t v = q; v < end; ++v) {
                    float uv[2];
                    std::memcpy(uv, g_build.buffer + v * g_build.stride + g_build.tex0, 8);
                    for (uint32_t a = 0; a < 2; ++a)
                        lo[a] = uv[a] < lo[a] ? uv[a] : lo[a], hi[a] = uv[a] > hi[a] ? uv[a] : hi[a];
                }
                for (uint32_t v = q; v < end; ++v) {
                    uint8_t* at = g_build.buffer + v * g_build.stride;
                    float uv[2], corner[2], layer[2][2];
                    std::memcpy(uv, at + g_build.tex0, 8);
                    for (uint32_t a = 0; a < 2; ++a)
                        corner[a] = hi[a] > lo[a] ? (uv[a] - lo[a]) / (hi[a] - lo[a]) : 0.0f;
                    for (uint32_t k = 0; k < 2; ++k)
                        for (uint32_t a = 0; a < 2; ++a)
                            layer[k][a] = corner[a] * m.scale[k] + offset[k][a];
                    const float third[3] = {layer[1][0], layer[1][1], 0.0f};
                    std::memcpy(at + g_build.tex1, layer[0], 8);
                    std::memcpy(at + g_build.normal, third, 12);
                }
            }
            return built;
        }

        uint32_t __fastcall DrawParticle(CM2SceneRender* self, void* edx, uint32_t index, M2Element* elements, uint32_t* indices, uint32_t count)
        {
            M2Element* element = self->m_curElement;
            CParticleEmitter2* emitter = element ? element->m_emitter : nullptr;
            CM2Model* model = self->m_curModel;
            Multi multi;
            if (!Describe(model, emitter, multi))
                return g_drawParticle(self, edx, index, elements, indices, count);
            void* effect = programs::MultiTextureEffect(false);
            void* gx0 = GxTex(emitter->m_texture);
            void* gx1 = GxTex(multi.texture[0]);
            void* gx2 = GxTex(multi.texture[1]);
            if (!effect || !gx0 || !gx1 || !gx2)
                return g_drawParticle(self, edx, index, elements, indices, count);   // its first texture, as before

            if (FirstTime(model->m_shared, 1))
                wxl::Log::Info("{}: particles of several textures drawn combined (first: emitter {}, textures {} {} {}, colour x{} "
                               "alpha x{}{}, layer scales {:.3f} {:.3f}, drifts ({:.3f}, {:.3f}) ({:.3f}, {:.3f}) per second)",
                               model->m_shared->m_fileName, multi.index, multi.ids[0], multi.ids[1], multi.ids[2], multi.combine[0],
                               multi.combine[1], multi.combine[2] ? ", the third colouring" : "", multi.scale[0], multi.scale[1],
                               multi.mid[0][0], multi.mid[0][1], multi.mid[1][0], multi.mid[1][1]);

            // The material, as the client's DrawParticle makes it (0x008214E0).
            const uint32_t flags = emitter->m_params.m_materialFlags;
            M2Material material;
            material.m_flags = static_cast<uint16_t>((flags & 1 ? 4 : 5) | (flags & 2 ? 0 : 2) | (flags & 4 ? 0 : 0x10));
            // ParticleBlendToM2Blend (0x0081CA20), ours once render/BlendAdd.cpp's table is in (blend add state 13 -> 7).
            material.m_blendMode = static_cast<decltype(material.m_blendMode)>(blendadd::ParticleMode(emitter->m_params.m_materialBlend));
            self->m_curMaterial = &material;
            self->m_prevMaterial = nullptr;

            RsTexture(kTexture0, gx0);
            Wrap(gx1), Wrap(gx2);   // the masks scroll past their edge: repeated (retail's sampler is not confirmed)
            RsTexture(kTexture1, gx1);
            RsTexture(kTexture2, gx2);
            SetCurrent(effect);
            const C3Vector eye{self->m_scene->m_viewInv.d0, self->m_scene->m_viewInv.d1, self->m_scene->m_viewInv.d2};
            Setup(self, eye);
            Constants(GxSh_Pixel, programs::kCombineRegister, multi.combine);

            // The vertices, as CParticleEmitter2::RenderParticles builds them (0x0097E730), into a buffer of our format.
            const uint32_t perParticle = emitter->m_vertsPerParticle ? emitter->m_vertsPerParticle : 4;
            uint32_t particles = 0x4000 / perParticle;
            if (emitter->m_liveList.m_count < particles)
                particles = emitter->m_liveList.m_count;
            void* device = Device();
            void* buffer = nullptr;
            uint8_t* data = nullptr;
            const uint32_t stride = VertexSize(kFormatPNCT2);
            if (device && particles) {
                buffer = reinterpret_cast<void*(__fastcall*)(void*, void*, uint32_t, uint32_t, uint32_t)>(off::CGxDevice::BufStream)(
                    device, nullptr, 0, stride, particles * perParticle);
                data = buffer ? Virtual<uint8_t*>(device, off::CGxDeviceD3d::vftable_slot::BufLock, buffer) : nullptr;
            }
            const auto render = reinterpret_cast<void(__fastcall*)(CParticleEmitter2*, void*, const void*, void*, uint32_t)>(off::CParticleEmitter2::Render);
            if (data) {
                g_build = {emitter, &multi, nullptr, stride, AttribOffset(kFormatPNCT2, kAttribNormal),
                           AttribOffset(kFormatPNCT2, kAttribTex0), AttribOffset(kFormatPNCT2, kAttribTex1)};
                render(emitter, nullptr, model->m_frameOfReference, data, 1);
                g_build = {};
                Virtual<int32_t>(device, off::CGxDeviceD3d::vftable_slot::BufUnlock, buffer, 0u);
                reinterpret_cast<CGxBuf*>(buffer)->m_hasData = 1;
                if (const uint32_t drawn = emitter->m_renderedParticles) {
                    const auto* normal = reinterpret_cast<const float*>(off::s_particleNormal);
                    const float row[4] = {normal[0], normal[1], normal[2], 0.0f};
                    Constants(GxSh_Vertex, programs::kParticleNormalRegister, row);
                    reinterpret_cast<void(__stdcall*)(void*, uint32_t, uint32_t, uint32_t)>(off::CParticleEmitter2::RenderParticleVertices)(
                        buffer, kFormatPNCT2, drawn * perParticle, drawn * emitter->m_indicesPerParticle);
                }
            } else {
                render(emitter, nullptr, model->m_frameOfReference, nullptr, 1);   // no live particle: its flags kept as the client does
            }
            RsTexture(kTexture1, nullptr);
            RsTexture(kTexture2, nullptr);
            Restore();
            return 0;
        }

        // --- ribbons ---

        /// A newer ribbon of an opaque material (M2 blend 0) whose texture has an alpha channel, drawn additive and without
        /// writing depth for the draw in progress (OpaqueRibbonsAdditive), its emitter's materials given back after.
        /// The client draws a ribbon's blend 0 opaque (s_ribbonBlendModes[0] = GxBlend_Opaque, CRibbonEmitter::Render
        /// 0x00980B70 sets each material's blend), alpha ignored. The one blend 0 ribbon of the 12.1.7 spells (ribbon 4 of
        /// cfx_mage_frostbolt_missile.m2, ribbonne1_white.blp: 803 of its 2048 texels of alpha 0, their colour at most 8 / 255;
        /// colour and alpha correlated 0.965) was a solid band with black edges. Added (the client's mode 4, SrcAlpha + One),
        /// the texture never darkens what is behind it; blended (mode 2) its dark rims still do, by up to 0.2 on a bright
        /// background. Not confirmed: that retail does not draw it opaque (gpuribbon has no alpha test) and that it adds it.
        class OpaqueRibbon
        {
        public:
            OpaqueRibbon(const CM2Model* model, const M2Data* data, const M2Element* element)
            {
                if (!bind::g_switches.opaqueRibbonsAdditive || !model || !data || !element || !model->m_ribbonEmitters ||
                    !model->m_shared || !bind::Newer(model->m_shared) || static_cast<uint32_t>(element->m_index) >= data->m_ribbons.m_count)
                    return;
                const uint32_t i = static_cast<uint32_t>(element->m_index);
                const M2Ribbon& r = reinterpret_cast<const M2Ribbon*>(static_cast<uintptr_t>(data->m_ribbons.m_offset))[i];
                CRibbonEmitter* emitter = model->m_ribbonEmitters[i];
                if (!emitter || !emitter->m_materials.m_data)
                    return;
                const auto* materials = reinterpret_cast<const M2Material*>(static_cast<uintptr_t>(data->m_materials.m_offset));
                const auto* materialIds = reinterpret_cast<const uint16_t*>(static_cast<uintptr_t>(r.m_materialIndices.m_offset));
                const uint32_t* gxBlends = reinterpret_cast<const uint32_t*>(off::s_ribbonBlendModes);
                const uint32_t count = emitter->m_materials.m_count < kMost ? emitter->m_materials.m_count : kMost;
                for (uint32_t j = 0; j < count && j < r.m_materialIndices.m_count; ++j)
                {
                    if (materialIds[j] >= data->m_materials.m_count || materials[materialIds[j]].m_blendMode != 0)
                        continue;
                    const CTexture* texture = j < emitter->m_textures.m_count && emitter->m_textures.m_data ? emitter->m_textures.m_data[j] : nullptr;
                    if (!texture || !texture->m_alphaBits)
                        continue;   // no alpha to read (or not loaded yet): the client's opaque draw
                    CRibbonMat& m = emitter->m_materials.m_data[j];
                    if (!m_emitter)
                        m_emitter = emitter;
                    m_kept[j] = {true, m.m_blendMode, m.m_depthWrite};
                    m.m_blendMode = gxBlends[4];   // the client's state of M2 blend 4 (additive)
                    m.m_depthWrite = 0;
                    if (FirstTime(model->m_shared, 0x1000u + i * 16u + j))
                        wxl::Log::Info("{}: ribbon {} material {} (blend 0, flags 0x{:x}) of a texture of {} bits of alpha drawn additive, "
                                       "without writing depth (OpaqueRibbonsAdditive; not confirmed for retail)",
                                       model->m_shared->m_fileName, i, materialIds[j], materials[materialIds[j]].m_flags, texture->m_alphaBits);
                }
            }
            ~OpaqueRibbon()
            {
                if (!m_emitter)
                    return;
                for (uint32_t j = 0; j < kMost && j < m_emitter->m_materials.m_count; ++j)
                    if (m_kept[j].changed)
                        m_emitter->m_materials.m_data[j].m_blendMode = m_kept[j].blend, m_emitter->m_materials.m_data[j].m_depthWrite = m_kept[j].depthWrite;
            }
            OpaqueRibbon(const OpaqueRibbon&) = delete;
            OpaqueRibbon& operator=(const OpaqueRibbon&) = delete;

        private:
            static constexpr uint32_t kMost = 4;
            struct Kept
            {
                bool changed = false;
                uint32_t blend = 0;
                uint32_t depthWrite = 0;
            };
            CRibbonEmitter* m_emitter = nullptr;
            Kept m_kept[kMost];
        };

        void __fastcall DrawRibbon(CM2SceneRender* self, void* edx)
        {
            // Every path below ends in CRibbonEmitter::Render: the ribbon drawn there as a curve (render/RibbonCurve.hpp).
            const ribboncurve::Scope curve(self->m_curModel, self->m_scene,
                                           self->m_curElement ? static_cast<uint32_t>(self->m_curElement->m_index) : 0u);
            const OpaqueRibbon opaque(self->m_curModel, self->m_data, self->m_curElement);
            CM2Model* model = self->m_curModel;
            const M2Element* element = self->m_curElement;
            const M2Data* data = self->m_data;
            const CM2Shared* shared = model ? model->m_shared : nullptr;
            if (!element || !data || !shared || !model->m_ribbonEmitters || !bind::Newer(shared) ||
                static_cast<uint32_t>(element->m_index) >= data->m_ribbons.m_count)
                return g_drawRibbon(self, edx);
            const uint32_t i = static_cast<uint32_t>(element->m_index);
            const M2Ribbon& r = reinterpret_cast<const M2Ribbon*>(static_cast<uintptr_t>(data->m_ribbons.m_offset))[i];
            CRibbonEmitter* emitter = model->m_ribbonEmitters[i];
            const uint32_t textures = r.m_textureIndices.m_count;
            if (!emitter || emitter->m_textures.m_count >= textures || !r.m_materialIndices.m_count)
                return g_drawRibbon(self, edx);   // every texture its own pass (the client's models, RibbonTextures 0)
            const auto* ids = reinterpret_cast<const uint16_t*>(static_cast<uintptr_t>(r.m_textureIndices.m_offset));
            void* effect = bind::g_switches.ribbonTextures == 2 && textures >= 3 ? programs::MultiTextureEffect(true) : nullptr;
            void* gx1 = effect && ids[1] < data->m_textures.m_count ? GxTex(model->m_textures[ids[1]]) : nullptr;
            void* gx2 = effect && ids[2] < data->m_textures.m_count ? GxTex(model->m_textures[ids[2]]) : nullptr;
            if (!gx1 || !gx2) {
                if (FirstTime(shared, 2))
                    wxl::Log::Info("{}: ribbon {} of {} textures and {} material(s) drawn with its first texture alone ({})", shared->m_fileName,
                                   i, textures, r.m_materialIndices.m_count,
                                   bind::g_switches.ribbonTextures != 2 ? "RibbonTextures 1"
                                   : textures < 3                          ? "retail's combine takes three"
                                                                           : "our programs or its textures are not there");
                return g_drawRibbon(self, edx);
            }
            if (FirstTime(shared, 3))
                wxl::Log::Info("{}: ribbon {} of {} textures and {} material(s) drawn in one pass, its textures multiplied (x4, as retail's "
                               "gpuribbon), life {:.2f} s", shared->m_fileName, i, textures, r.m_materialIndices.m_count, emitter->m_edgeLifetime);

            // The client's DrawRibbon (0x00820F40), our effect in place of its Particle_Unlit, the layers bound after its
            // SetupTextures (which clears stages 0 and 1 for a ribbon).
            const auto* materials = reinterpret_cast<M2Material*>(static_cast<uintptr_t>(data->m_materials.m_offset));
            const auto* materialIds = reinterpret_cast<const uint16_t*>(static_cast<uintptr_t>(r.m_materialIndices.m_offset));
            self->m_curMaterial = const_cast<M2Material*>(&materials[materialIds[0]]);
            SetCurrent(effect);
            reinterpret_cast<void(__fastcall*)(void*, void*)>(off::CM2SceneRender::SetupTextures)(self, nullptr);
            Setup(self, C3Vector{0.0f, 0.0f, 0.0f});
            reinterpret_cast<void(__cdecl*)(uint32_t)>(off::CShaderEffect::SetTexMtx_Identity)(0);
            Wrap(gx1), Wrap(gx2);
            RsTexture(kTexture1, gx1);
            RsTexture(kTexture2, gx2);
            const float combine[4] = {4.0f, 4.0f, 1.0f, 0.0f};
            Constants(GxSh_Pixel, programs::kCombineRegister, combine);
            reinterpret_cast<int32_t(__fastcall*)(CRibbonEmitter*, void*, const void*)>(off::CRibbonEmitter::Render)(emitter, nullptr,
                                                                                                                     model->m_frameOfReference);
            RsTexture(kTexture1, nullptr);
            RsTexture(kTexture2, nullptr);
            Restore();
        }
    }

    bool Install()
    {
        return g_fill.Attach("CParticleEmitter2::FillOutParticleVertex (multi-texture)", off::CParticleEmitter2::FillOutParticleVertex, &Fill) &&
               g_buildVertex.Attach("CParticleEmitter2::BuildVertex (multi-texture)", off::CParticleEmitter2::BuildVertex, &BuildVertex) &&
               g_drawParticle.Attach("CM2SceneRender::DrawParticle (multi-texture)", off::CM2SceneRender::DrawParticle, &DrawParticle) &&
               g_drawRibbon.Attach("CM2SceneRender::DrawRibbon (multi-texture)", off::CM2SceneRender::DrawRibbon, &DrawRibbon);
    }
}
