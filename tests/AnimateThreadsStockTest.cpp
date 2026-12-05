// SPDX-License-Identifier: GPL-3.0-or-later
// What the AnimateMT phase on the animation pool (animate/AnimateThreads.hpp) rests on, in Wow.exe's own bytes.
// CM2Scene::Animate hands CM2Scene::AnimateThread to CM2Cache::BeginThread and walks its list as the native scene
// animate does (native/CM2Scene_Animate.cpp); AnimateMT and AnimateMTSimple return at once for a model already stamped
// for the frame, and stamp it at their end; what they call stays inside a known set of functions that read no
// thread-local storage and name one writable address only, AnimateTextureTransformsMT's static pivot, which no other
// code names.

#include "StockImage.hpp"

#include "wxl/offsets/C3Vector.hpp"
#include "wxl/offsets/C44Matrix.hpp"
#include "wxl/offsets/C4Quaternion.hpp"
#include "wxl/offsets/CM2Cache.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CM2Scene.hpp"
#include "wxl/offsets/CParticleEmitter2.hpp"
#include "wxl/offsets/SSyncObject.hpp"
#include "wxl/offsets/free/M.hpp"
#include "wxl/offsets/free/O.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>

namespace
{
    namespace stock = wxl::stock;
    namespace off   = wxl::offsets;

    constexpr uintptr_t kAnimate        = off::CM2Scene::Animate;
    constexpr uintptr_t kAnimateThread  = off::CM2Scene::AnimateThread;
    constexpr uintptr_t kBeginThread    = off::CM2Cache::BeginThread;
    constexpr uintptr_t kWaitThread     = off::CM2Cache::WaitThread;
    constexpr uintptr_t kAnimateMT      = off::CM2Model::AnimateMT;
    constexpr uintptr_t kAnimateSimple  = off::CM2Model::AnimateMTSimple;
    constexpr uintptr_t kTransforms     = off::CM2Model::AnimateTextureTransformsMT;
    constexpr uint32_t  kTransformsCode = 0x213; ///< AnimateTextureTransformsMT's code bytes
    constexpr uintptr_t kPivot          = off::CM2Model::s_textureTransformPivot;
    constexpr uintptr_t kPivotGuard     = off::CM2Model::s_textureTransformPivotGuard;
    constexpr uintptr_t kHalf           = 0x009E2EC4; ///< the client's float constant 0.5 (.rdata)

    const uint8_t* At(uintptr_t address) { return reinterpret_cast<const uint8_t*>(address); }

    bool Bytes(uintptr_t address, std::initializer_list<uint8_t> expected)
    {
        size_t i = 0;
        for (uint8_t b : expected)
            if (At(address)[i++] != b) return false;
        return true;
    }

    uint32_t Dword(uintptr_t address)
    {
        uint32_t v;
        std::memcpy(&v, At(address), 4);
        return v;
    }

    /// A call rel32 at `at` lands on `target`.
    bool CallAt(uintptr_t at, uintptr_t target) { return At(at)[0] == 0xE8 && at + 5 + Dword(at + 1) == target; }

    bool Calls(uintptr_t from, uintptr_t to, uintptr_t target)
    {
        for (uintptr_t at = from; at + 5 <= to; ++at)
            if (CallAt(at, target)) return true;
        return false;
    }

    /// The functions AnimateMT and AnimateMTSimple run, with their sizes (atlas).
    struct Fn
    {
        const char* name;
        uintptr_t   start;
        uint32_t    code; ///< its code's bytes (AnimateMT's switch tables follow its code)
    };
    const Fn kClosure[] = {
        { "CM2Model::AnimateMT", kAnimateMT, 0x187C },
        { "CM2Model::AnimateMTSimple", kAnimateSimple, 0x408 },
        { "CM2Model::AnimateAttachmentsMT", off::CM2Model::AnimateAttachmentsMT, 0x1CA },
        { "CM2Model::AnimateTextureTransformsMT", kTransforms, kTransformsCode },
        { "CM2Model::AnimateParticlesMT", off::CM2Model::AnimateParticlesMT, 0x3F1 },
        { "CM2Model::FindKey", off::CM2Model::FindKey, 0x1A4 },
        { "M2AnimateTrack<M2CompQuat>", off::M2AnimateTrack_M2CompQuat_C4Quaternion, 0x375 },
        { "M2AnimateTrack<C4Quaternion>", off::M2AnimateTrack_C4Quaternion_C4Quaternion, 0x1E2 },
        { "M2AnimateTrack<fixed16>", off::M2AnimateTrack_fixed16_float, 0x159 },
        { "M2AnimateTrack<C3Vector>", off::M2AnimateTrack_C3Vector_C3Vector, 0x1C2 },
        { "M2AnimateTrack<uint8_t>", off::M2AnimateTrack_uint8_t_uint8_t, 0xC8 },
        { "M2AnimateTrack<float>", off::M2AnimateTrack_float_float, 0x111 },
        { "M2AnimateSplineTrack<C3Vector>", off::M2AnimateSplineTrack_M2SplineKey_C3Vector_C3Vector, 0x43A },
        { "M2AnimateSplineTrack<float>", off::M2AnimateSplineTrack_M2SplineKey_float_float, 0x2A7 },
        { "M2AnimateTrack<uint16_t>", off::M2AnimateTrack_uint16_t_uint16_t, 0xCE },
        { "CParticleEmitter2::HasLiveParticles", off::CParticleEmitter2::HasLiveParticles, 0x44 },
        { "C4Quaternion::Slerp", off::C4Quaternion::Slerp, 0x10C },
        { "C4Quaternion::NormalizeApprox", off::C4Quaternion::NormalizeApprox, 0xBF },
        { "C4Quaternion::Nlerp", off::C4Quaternion::Nlerp, 0x6F },
        { "C44Matrix::operator=", off::C44Matrix::operator_assign, 0x6A },
        { "C44Matrix::Translate", off::C44Matrix::Translate, 0x5A },
        { "C44Matrix::Scale", off::C44Matrix::Scale, 0x56 },
        { "C44Matrix::FromQuaternion", off::C44Matrix::FromQuaternion, 0xAA },
        { "C44Matrix::C44Matrix", off::C44Matrix::ctor_4C1DE0, 0x33 },
        { "operator*(C44Matrix, C44Matrix)", off::operator_mul_4C1F00, 0x215 },
        { "operator*(C3Vector, C44Matrix)", off::operator_mul_4C21B0, 0x5D },
        { "C44Matrix::operator*=", off::C44Matrix::operator_mul_assign, 0x2B },
        { "C44Matrix::Rotate", off::C44Matrix::Rotate, 0x52 },
        { "C3Vector::NormalizeSafe", off::C3Vector::NormalizeSafe, 0x43 },
    };

    bool InClosure(uintptr_t target)
    {
        for (const Fn& f : kClosure)
            if (target == f.start) return true;
        return false;
    }

    /// One instruction of 32-bit code, as far as these checks need it: its length, the absolute addresses it names
    /// (a disp32 without base, a moffs, an imm32), a relative call's target, an indirect call, an fs: access.
    struct Insn
    {
        uint32_t  length       = 0; ///< 0: an opcode this decoder does not know
        uintptr_t named[2]     = {};
        uint32_t  namedCount   = 0;
        uintptr_t callTarget   = 0;
        bool      indirectCall = false;
        bool      fs           = false;
    };

    Insn Decode(uintptr_t at)
    {
        Insn           in;
        const uint8_t* p    = At(at);
        uint32_t       i    = 0;
        bool           op16 = false;
        for (;; ++i)
        {
            const uint8_t b = p[i];
            if (b == 0x66) op16 = true;
            else if (b == 0x64) in.fs = true;
            else if (b == 0xF2 || b == 0xF3 || b == 0xF0 || b == 0x2E || b == 0x3E || b == 0x26 || b == 0x36 || b == 0x65) {}
            else break;
            if (i > 4) return in;
        }
        const uint32_t immz = op16 ? 2 : 4;
        uint8_t        op   = p[i++];
        bool           modrm = false, immIsAddress = false;
        uint32_t       imm   = 0;
        if (op == 0x0F)
        {
            op = p[i++];
            if (op >= 0x80 && op <= 0x8F)
            {
                in.length = i + 4;
                return in;
            }
            if ((op >= 0x40 && op <= 0x4F) || (op >= 0x90 && op <= 0x9F) || op == 0xB6 || op == 0xB7 || op == 0xBE
                || op == 0xBF || op == 0xAF || (op >= 0x10 && op <= 0x17) || (op >= 0x28 && op <= 0x2F)
                || (op >= 0x50 && op <= 0x6F) || (op >= 0x74 && op <= 0x7F) || op == 0xA3 || op == 0xAB || op == 0xB3
                || op == 0xBB || op == 0xA5 || op == 0xAD || op == 0xBC || op == 0xBD || op == 0xC0 || op == 0xC1
                || op == 0x18 || op == 0x1F || (op >= 0xD0 && op <= 0xFE))
                modrm = true;
            else if ((op >= 0x70 && op <= 0x73) || op == 0xA4 || op == 0xAC || op == 0xBA || op == 0xC2
                     || (op >= 0xC4 && op <= 0xC6))
                modrm = true, imm = 1;
            else if (op == 0x31 || op == 0xA2 || op == 0x0B || (op >= 0xC8 && op <= 0xCF)) {}
            else return in;
        }
        else if (op < 0x40)
        {
            const uint8_t lo = op & 7;
            if (lo <= 3) modrm = true;
            else if (lo == 4) imm = 1;
            else if (lo == 5) imm = immz;
        }
        else if (op < 0x62) {}
        else if (op == 0x62 || op == 0x63) modrm = true;
        else if (op == 0x68) imm = immz, immIsAddress = true;
        else if (op == 0x69) modrm = true, imm = immz;
        else if (op == 0x6A) imm = 1;
        else if (op == 0x6B) modrm = true, imm = 1;
        else if (op >= 0x6C && op <= 0x6F) {}
        else if (op >= 0x70 && op <= 0x7F) imm = 1;
        else if (op == 0x80 || op == 0x82 || op == 0x83) modrm = true, imm = 1;
        else if (op == 0x81) modrm = true, imm = immz;
        else if (op >= 0x84 && op <= 0x8F) modrm = true;
        else if (op >= 0x90 && op <= 0x9F) { if (op == 0x9A) imm = 6; }
        else if (op >= 0xA0 && op <= 0xA3)
        {
            in.named[in.namedCount++] = Dword(at + i);
            i += 4;
        }
        else if (op >= 0xA4 && op <= 0xAF) { if (op == 0xA8) imm = 1; else if (op == 0xA9) imm = immz; }
        else if (op >= 0xB0 && op <= 0xB7) imm = 1;
        else if (op >= 0xB8 && op <= 0xBF) imm = immz, immIsAddress = true;
        else if (op == 0xC0 || op == 0xC1 || op == 0xC6) modrm = true, imm = 1;
        else if (op == 0xC2 || op == 0xCA) imm = 2;
        else if (op == 0xC7) modrm = true, imm = immz, immIsAddress = true;
        else if (op == 0xC8) imm = 3;
        else if (op == 0xC3 || op == 0xC9 || op == 0xCB || op == 0xCC || op == 0xCE || op == 0xCF) {}
        else if (op == 0xCD) imm = 1;
        else if (op >= 0xD0 && op <= 0xD3) modrm = true;
        else if (op == 0xD4 || op == 0xD5) imm = 1;
        else if (op >= 0xD8 && op <= 0xDF) modrm = true;
        else if (op >= 0xE0 && op <= 0xE7) imm = 1;
        else if (op == 0xE8 || op == 0xE9)
        {
            if (op == 0xE8) in.callTarget = at + i + 4 + Dword(at + i);
            i += 4;
        }
        else if (op == 0xEB) imm = 1;
        else if (op >= 0xEC && op <= 0xEF) {}
        else if (op == 0xF4 || op == 0xF5 || (op >= 0xF8 && op <= 0xFD)) {}
        else if (op == 0xF6 || op == 0xF7)
        {
            modrm = true;
            if (((p[i] >> 3) & 7) <= 1) imm = op == 0xF6 ? 1 : immz;
        }
        else if (op == 0xFE) modrm = true;
        else if (op == 0xFF)
        {
            modrm = true;
            const uint8_t reg = (p[i] >> 3) & 7;
            if (reg == 2 || reg == 3) in.indirectCall = true;
        }
        else return in;

        if (modrm)
        {
            const uint8_t m = p[i++];
            const uint8_t mod = m >> 6, rm = m & 7;
            if (mod != 3)
            {
                bool absolute = false;
                if (rm == 4)
                {
                    const uint8_t sib = p[i++];
                    if ((sib & 7) == 5 && mod == 0) absolute = true;
                }
                else if (rm == 5 && mod == 0) absolute = true;
                if (absolute)
                {
                    in.named[in.namedCount++] = Dword(at + i);
                    i += 4;
                }
                else if (mod == 1) i += 1;
                else if (mod == 2) i += 4;
            }
        }
        if (imm == 4 && immIsAddress && in.namedCount < 2) in.named[in.namedCount++] = Dword(at + i);
        i += imm;
        in.length = i;
        return in;
    }

    constexpr uintptr_t kDataStart = 0x00AB6000, kDataEnd = 0x00DD2019; ///< .data, .zdata, .tls: the writable image
    constexpr uintptr_t kTextStart = 0x00401000, kTextEnd = 0x009DE3B3;
}

int main(int argc, char** argv)
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const char* exe = stock::ExePath(argc, argv);
    if (!exe)
    {
        std::printf("no Wow.exe (argument or WXL_WOW_EXE): the bytes are not checked\n");
        return stock::kSkipped;
    }
    std::string why;
    if (!stock::Map(exe, why))
    {
        stock::Check(false, why.c_str());
        return stock::Result();
    }

    // CM2Cache::BeginThread: thiscall, stores the function and its parameter, sets the start event, ret 8.
    stock::Check(Bytes(kBeginThread, { 0x55, 0x8B, 0xEC, 0x8B, 0x45, 0x08, 0x8B, 0x55, 0x0C, 0x89, 0x81, 0x14, 0x10, 0x00, 0x00 })
                     && Bytes(kBeginThread + 0x21, { 0xC2, 0x08, 0x00 }),
                 "CM2Cache::BeginThread stores (func, param) and returns 8 bytes of arguments");
    stock::Check(Bytes(kWaitThread, { 0x6A, 0xFF, 0x81, 0xC1, 0x0C, 0x10, 0x00, 0x00 }) && CallAt(kWaitThread + 0x08, off::SSyncObject::Wait)
                     && At(kWaitThread + 0x0D)[0] == 0xC3,
                 "CM2Cache::WaitThread waits on the done event, no argument");
    stock::Check(Calls(kAnimateThread, kAnimateThread + 0xA4, kAnimateMT) && Calls(kAnimateThread, kAnimateThread + 0xA4, kAnimateSimple),
                 "CM2Scene::AnimateThread animates with AnimateMT and AnimateMTSimple");

    // CM2Scene::Animate: the frame stamp first, then the threaded branch on the cache's flag 4.
    stock::Check(Bytes(kAnimate + 0x0D, { 0x83, 0x46, 0x14, 0x01 }), "Animate raises the scene's frame stamp (+0x14) first");
    stock::Check(Bytes(kAnimate + 0x42, { 0x8D, 0x9E, 0x84, 0x00, 0x00, 0x00 }), "the scene's view matrix is at +0x84");
    stock::Check(Bytes(kAnimate + 0xA7, { 0xF6, 0x41, 0x04, 0x04, 0x0F, 0x84 }), "the threaded branch tests the cache's flag 4 (M2UseThreads)");
    stock::Check(Bytes(kAnimate + 0xB4, { 0x68 }) && Dword(kAnimate + 0xB5) == kAnimateThread && CallAt(kAnimate + 0xBB, kBeginThread),
                 "it hands CM2Scene::AnimateThread to CM2Cache::BeginThread");
    stock::Check(Bytes(kAnimate + 0xC0, { 0x8B, 0x7E, 0x28 }), "its list is m_animateList (+0x28)");
    stock::Check(Bytes(kAnimate + 0xC7, { 0x83, 0x7F, 0x48, 0x00 }), "a model with an attach parent (+0x48) is skipped");
    stock::Check(Bytes(kAnimate + 0xD2, { 0xF7, 0x47, 0x10, 0x00, 0x10, 0x00, 0x00 }) && CallAt(kAnimate + 0x101, kAnimateSimple)
                     && CallAt(kAnimate + 0x12E, kAnimateMT),
                 "flag 0x1000 of m_fFlags (+0x10) picks AnimateMTSimple, else AnimateMT");
    stock::Check(Bytes(kAnimate + 0xFE, { 0x53 }) && Bytes(kAnimate + 0x12D, { 0x53 }), "both get the view matrix (ebx) as their first argument");
    stock::Check(Bytes(kAnimate + 0x133, { 0x8B, 0x7F, 0x44 }), "the next model is m_animateNext (+0x44)");
    stock::Check(CallAt(kAnimate + 0x144, kWaitThread) && Bytes(kAnimate + 0x1CE, { 0x8B, 0x7E, 0x28 })
                     && CallAt(kAnimate + 0x1DD, off::CM2Model::AnimateST),
                 "then CM2Cache::WaitThread, then AnimateST over the list");

    // The early return of a model already stamped, and the stamp at the end.
    for (uintptr_t fn : { kAnimateMT + 0x0C, kAnimateSimple + 0x09 })
        stock::Check(Bytes(fn, { 0x8B, 0x46, 0x10, 0xA8, 0x01, 0x0F, 0x84 })
                         && Bytes(fn + 11, { 0x8B, 0x4E, 0x28, 0x8B, 0x56, 0x3C, 0x3B, 0x51, 0x14, 0x0F, 0x84 }),
                     fn == kAnimateMT + 0x0C ? "AnimateMT returns at once when m_frameStamp (+0x3C) is its scene's"
                                             : "AnimateMTSimple returns at once when m_frameStamp is its scene's");
    stock::Check(Bytes(kAnimateMT + 0x186B, { 0x8B, 0x46, 0x28, 0x8B, 0x48, 0x14, 0x89, 0x4E, 0x3C }),
                 "AnimateMT stamps the model with its scene's frame at its end");
    stock::Check(Bytes(kAnimateSimple + 0x3F8, { 0x8B, 0x56, 0x28, 0x8B, 0x42, 0x14, 0x89, 0x46, 0x3C }),
                 "AnimateMTSimple stamps the model with its scene's frame at its end");

    // The static pivot: its guard tested and set, then (0.5, 0.5, 0) stored.
    stock::Check(Bytes(kTransforms + 0x20, { 0xD9, 0x05 }) && Dword(kTransforms + 0x22) == kHalf && Dword(kHalf) == 0x3F000000
                     && Bytes(kTransforms + 0x27, { 0xD9, 0xEE }) && Bytes(kTransforms + 0x2A, { 0xD9, 0xE8 }),
                 "AnimateTextureTransformsMT loads 0.5, 0 and 1");
    stock::Check(Bytes(kTransforms + 0x3C, { 0xF6, 0x05 }) && Dword(kTransforms + 0x3E) == kPivotGuard && Bytes(kTransforms + 0x42, { 0x01, 0x75 })
                     && Bytes(kTransforms + 0x45, { 0x83, 0x0D }) && Dword(kTransforms + 0x47) == kPivotGuard
                     && Bytes(kTransforms + 0x4B, { 0x01, 0xD9, 0xCA })
                     && Bytes(kTransforms + 0x4E, { 0xD9, 0x15 }) && Dword(kTransforms + 0x50) == kPivot
                     && Bytes(kTransforms + 0x54, { 0xD9, 0x1D }) && Dword(kTransforms + 0x56) == kPivot + 4
                     && Bytes(kTransforms + 0x5A, { 0xD9, 0x15 }) && Dword(kTransforms + 0x5C) == kPivot + 8,
                 "its pivot's first use sets guard bit 0, then stores (0.5, 0.5, 0)");

    // The closure, decoded instruction by instruction: every call lands inside it, none is indirect, none reads
    // thread-local storage, and the only writable address any of them names is the pivot.
    uint32_t unknown = 0, outside = 0, indirect = 0, tls = 0, writable = 0;
    for (const Fn& f : kClosure)
    {
        const uintptr_t end = f.start + f.code;
        uintptr_t       at  = f.start;
        while (at < end)
        {
            const Insn in = Decode(at);
            if (!in.length)
            {
                std::printf("     %s: an opcode not decoded at 0x%08X (%02X %02X)\n", f.name, unsigned(at), At(at)[0], At(at)[1]);
                break;
            }
            if (in.callTarget && !InClosure(in.callTarget))
            {
                std::printf("     %s calls 0x%08X at 0x%08X\n", f.name, unsigned(in.callTarget), unsigned(at));
                ++outside;
            }
            if (in.indirectCall) ++indirect;
            if (in.fs) ++tls;
            for (uint32_t n = 0; n < in.namedCount; ++n)
                if (in.named[n] >= kDataStart && in.named[n] < kDataEnd && !(in.named[n] >= kPivot && in.named[n] <= kPivotGuard))
                {
                    std::printf("     %s names 0x%08X at 0x%08X\n", f.name, unsigned(in.named[n]), unsigned(at));
                    ++writable;
                }
            at += in.length;
        }
        if (at != end) ++unknown;
    }
    stock::Check(unknown == 0, "the 29 functions decode, instruction by instruction, to their last byte of code");
    stock::Check(outside == 0, "AnimateMT's and AnimateMTSimple's calls stay among those 29 functions");
    stock::Check(indirect == 0, "none of them calls through a pointer");
    stock::Check(tls == 0, "none of them reads thread-local storage (fs:)");
    stock::Check(writable == 0, "none of them names a writable address but AnimateTextureTransformsMT's pivot");

    uint32_t pivotUsers = 0;
    for (uintptr_t at = kTextStart; at + 4 <= kTextEnd; ++at)
    {
        const uint32_t v = Dword(at);
        if (v >= kPivot && v <= kPivotGuard && (at < kTransforms || at >= kTransforms + kTransformsCode))
        {
            std::printf("     0x%08X names the pivot (0x%08X)\n", unsigned(at), unsigned(v));
            ++pivotUsers;
        }
    }
    stock::Check(pivotUsers == 0, "no other code names the pivot or its guard");
    return stock::Result();
}
