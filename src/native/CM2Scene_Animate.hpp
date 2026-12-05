// SPDX-License-Identifier: GPL-3.0-or-later
// What the three units of the native CM2Scene_Animate share: the client's functions they call, with the conventions
// each one takes (thiscall as fastcall with a dummy edx), the growth of the scene's element and index arrays, the water
// side of a model, and the frame's running counts handed from one part to the next (no state of its own here).
//
// The client's functions replaced by other natives (CM2Model::AnimateMT, AnimateST) are called at their client
// address, so through whatever hook lies there.

#pragma once

#include "client/Types.hpp"
#include "native/Natives.hpp"

#include "wxl/offsets/C44Matrix.hpp"
#include "wxl/offsets/CM2Cache.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CM2Scene.hpp"
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/CRibbonEmitter.hpp"
#include "wxl/offsets/TSFixedArray.hpp"
#include "wxl/offsets/World.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/H.hpp"
#include "wxl/offsets/free/O.hpp"
#include "wxl/offsets/free/S.hpp"

#include <bit>
#include <cmath>
#include <cstdint>

namespace wxl_modern_m2::native::scene
{
    namespace off = ::wxl::offsets;

    // CM2Cache::m_flags.
    inline constexpr uint32_t kCacheSortByDepth = 0x1;    ///< transparent batches of depth-sorted models sorted by depth
    inline constexpr uint32_t kCacheBothSides = 0x2;      ///< a model across the water keeps both sides
    inline constexpr uint32_t kCacheThreads = 0x4;        ///< roots animated on two threads
    inline constexpr uint32_t kCacheSortAdditive = 0x80;  ///< additive particles sorted
    inline constexpr uint32_t kCacheOptMask = 0xE000;     ///< the optimisation level, copied to CM2Scene::s_optFlags

    // CM2Lighting::m_flags.
    inline constexpr uint32_t kLightAbove = 0x20;
    inline constexpr uint32_t kLightBelow = 0x40;

    // M2Element::m_type and the scene's passes.
    inline constexpr int32_t kTypeBatch = 0, kTypeProjected = 1, kTypeDoodad = 2, kTypeRibbon = 3, kTypeCallback = 5;
    inline constexpr uint32_t kPassOpaque = 0, kPassAbove = 1, kPassBelow = 2;

    inline constexpr float kMinAlpha = 0.0001f;     ///< below it a batch or a particle is not listed (NaN is listed)
    inline constexpr float kOpaqueAlpha = 0.99999f; ///< below it a batch or a ribbon is transparent
    inline constexpr uint32_t kElementChunkMax = 8; ///< the largest growth step of the element array
    inline constexpr uint32_t kIndexChunkMax = 64;  ///< the largest growth step of an index array
    inline constexpr uint32_t kDoodadSlots = 251;   ///< s_doodadHash's slots
    inline constexpr uint32_t kEmptySlot = 0xFFFFFFFFu;

    // ---- the client's functions ----

    using AssignFn = client::C44Matrix*(__fastcall*)(client::C44Matrix* self, void* edx, const client::C44Matrix* source);
    using TranslateFn = client::C44Matrix*(__fastcall*)(client::C44Matrix* self, void* edx, const client::C3Vector* move);
    using DeterminantFn = float(__fastcall*)(const client::C44Matrix* self, void* edx);
    using InverseFn = client::C44Matrix*(__fastcall*)(const client::C44Matrix* self, void* edx, client::C44Matrix* result,
                                                      float determinant);
    using BeginThreadFn = void(__fastcall*)(client::CM2Cache* self, void* edx, uintptr_t function, client::CM2Scene* scene);
    using WaitThreadFn = void(__fastcall*)(client::CM2Cache* self, void* edx);
    using AnimateMTFn = decltype(&CM2Model_AnimateMT);
    using AnimateSTFn = decltype(&CM2Model_AnimateST);
    using ModelFn = void(__fastcall*)(client::CM2Model* self, void* edx);
    using IsDrawableFn = int32_t(__fastcall*)(client::CM2Model* self, void* edx, int32_t a, int32_t b);
    using CompatibleFn = int32_t(__fastcall*)(client::CM2Model* self, void* edx, const client::M2Batch* batch);
    using IsDeadFn = int32_t(__fastcall*)(client::CRibbonEmitter* self, void* edx);
    using AddParticleFn = void(__fastcall*)(client::CM2Scene* self, void* edx, client::CParticleEmitter2* emitter,
                                            client::CM2Model* model, float depth, float alpha, int32_t side,
                                            uint32_t* elements, uint32_t* additive);
    using SortAdditiveFn = void(__fastcall*)(client::CM2Scene* self, void* edx, uint32_t pass);
    using ReallocFn = void(__fastcall*)(void* array, void* edx, uint32_t count);
    using ElementFn = void(__stdcall*)(client::M2Element* element);
    using HashFn = uint32_t(__stdcall*)(const client::M2Element* element);
    using TransformFn = client::C3Vector*(__cdecl*)(client::C3Vector* result, const client::C3Vector* point,
                                                    const client::C44Matrix* matrix);
    using CompareFn = int32_t(__cdecl*)(uint32_t a, uint32_t b, client::CM2Scene* scene);
    using HeapSortFn = void(__cdecl*)(CompareFn compare, uint32_t* indices, uint32_t count, client::CM2Scene* scene);

    template <class Fn>
    inline Fn At(uintptr_t address)
    {
        return reinterpret_cast<Fn>(address);
    }

    /// The world's model scene (null on the selection and creation screens).
    inline client::CM2Scene* WorldScene() { return *reinterpret_cast<client::CM2Scene* const*>(off::World::s_m2Scene); }

    /// `point` moved by `matrix` (its translation included), by the client's own product.
    inline client::C3Vector Transform(const client::C3Vector& point, const client::C44Matrix& matrix)
    {
        client::C3Vector result{};
        At<TransformFn>(off::operator_mul_4C21B0)(&result, &point, &matrix);
        return result;
    }

    /// The squared length, summed at the FPU's precision and rounded to a float once, as the client does.
    inline float LengthSq(const client::C3Vector& v)
    {
        return static_cast<float>(static_cast<double>(v.x) * v.x + static_cast<double>(v.y) * v.y + static_cast<double>(v.z) * v.z);
    }

    /// The length of a matrix's first column (a0, a1, a2): its scale along x.
    inline double ColumnLength(const client::C44Matrix& m)
    {
        return std::sqrt(static_cast<double>(m.a0) * m.a0 + static_cast<double>(m.a1) * m.a1 + static_cast<double>(m.a2) * m.a2);
    }

    inline int32_t IsDrawable(client::CM2Model* model) { return At<IsDrawableFn>(off::CM2Model::IsDrawable)(model, nullptr, 0, 0); }
    inline void ComputeShaders(client::M2Element* element) { At<ElementFn>(off::CM2Scene::ComputeElementShaders)(element); }

    /// The signed distance of a model's bounding centre (m_data->m_bounds, moved by m_matrixF4) from its lighting's
    /// water plane, and its bounding radius scaled by m_matrixF4's first column.
    inline float WaterDistance(const client::CM2Model* model, float& radius)
    {
        const client::M2Bounds& bounds = model->m_shared->m_data->m_bounds;
        const client::C3Vector centre{(bounds.m_extent.b.x + bounds.m_extent.t.x) * 0.5f,
                                      (bounds.m_extent.b.y + bounds.m_extent.t.y) * 0.5f,
                                      (bounds.m_extent.b.z + bounds.m_extent.t.z) * 0.5f};
        const client::C3Vector at = Transform(centre, model->m_matrixF4);
        radius = bounds.m_radius * ColumnLength(model->m_matrixF4);
        const client::C4Plane& plane = model->m_currentLighting->m_liquidPlane;
        return plane.n.x * at.x + plane.n.y * at.y + plane.n.z * at.z + plane.d;
    }

    /// Takes the head of one of the scene's model lists out: the list starts at its next link, and the model leaves with
    /// both its links null.
    inline client::CM2Model* TakeHead(client::CM2Model*& head, client::CM2Model** client::CM2Model::*prev,
                                      client::CM2Model* client::CM2Model::*next)
    {
        client::CM2Model* model = head;
        client::CM2Model* following = model->*next;
        head = following;
        if (following)
            following->*prev = &head;
        model->*prev = nullptr;
        model->*next = nullptr;
        return model;
    }

    // ---- the arrays ----

    /// Room for `wanted` items: past m_alloc the array is reallocated by the client's ReallocData to `wanted` rounded up
    /// to the growth step. The step is m_chunk when set; otherwise the largest power of 2 not above `wanted`, unless that
    /// reaches `maxChunk`: the step is then `maxChunk`, and it is kept in m_chunk. False when the size cannot be had.
    template <class Item, class Array>
    inline bool Reserve(Array& array, uint32_t wanted, uint32_t maxChunk, uintptr_t realloc)
    {
        if (wanted <= array.m_alloc)
            return true;
        uint32_t chunk = array.m_chunk;
        if (!chunk)
        {
            chunk = std::bit_floor(wanted);   // wanted > m_alloc >= 0: at least 1
            if (chunk >= maxChunk)
            {
                chunk = maxChunk;
                array.m_chunk = maxChunk;
            }
        }
        const uint64_t size = (static_cast<uint64_t>(wanted) + chunk - 1) / chunk * chunk;
        if (size > UINT32_MAX / sizeof(Item))
            return false;
        At<ReallocFn>(realloc)(&array, nullptr, static_cast<uint32_t>(size));
        if (!array.m_data)
            return false;
        array.m_alloc = static_cast<uint32_t>(size);
        return true;
    }

    /// A new element at the end of the scene's elements, its fields as the buffer held them; null when it cannot be
    /// added. `index`: its place.
    inline client::M2Element* AddElement(client::CM2Scene* scene, uint32_t& index)
    {
        client::TSGrowableArray_M2Element& elements = scene->m_elements;
        if (elements.m_count == UINT32_MAX ||
            !Reserve<client::M2Element>(elements, elements.m_count + 1, kElementChunkMax, off::TSFixedArray_M2Element::ReallocData))
            return nullptr;
        index = elements.m_count++;
        return &elements.m_data[index];
    }

    /// `value` added at the end of an index array; false when it cannot be.
    inline bool PushIndex(client::TSGrowableArray_unsignedint& array, uint32_t value)
    {
        if (array.m_count == UINT32_MAX ||
            !Reserve<uint32_t>(array, array.m_count + 1, kIndexChunkMax, off::TSFixedArray_unsigned_int::ReallocData))
            return false;
        array.m_data[array.m_count++] = value;
        return true;
    }

    // ---- the frame ----

    /// What one part of the frame hands to the next.
    struct Frame
    {
        uint32_t models = 0;      ///< models counted for the statistics (drawable, not set aside)
        uint32_t additive = 0;    ///< additive particle elements (CM2Scene::AddParticleElement's count)
        uint32_t doodads = 0;     ///< combinable elements before the runs
        uint32_t runs = 0;        ///< instanced runs made
        uint32_t inRuns = 0;      ///< elements in them
    };

    /// The draw list: every drawable model's batches, ribbons and callback listed (CM2Scene_AnimateDraw.cpp). False when
    /// an element could not be added.
    bool ListDrawModels(client::CM2Scene* scene, Frame& frame);

    /// The particle list: each drawable model's live emitters given to CM2Scene::AddParticleElement
    /// (CM2Scene_AnimatePost.cpp).
    void ListParticles(client::CM2Scene* scene, Frame& frame);

    /// The combinable batches keyed and gathered into instanced runs, the others back to pass 0. False when an index
    /// could not be added.
    bool GatherRuns(client::CM2Scene* scene, Frame& frame);

    /// The passes sorted, the additive particles too when the cache asks.
    void SortPasses(client::CM2Scene* scene, const Frame& frame);
}
