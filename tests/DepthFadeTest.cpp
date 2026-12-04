// SPDX-License-Identifier: GPL-3.0-or-later
// The depth fade's rules, device-free (render/DepthFadeRule.hpp, render/SceneDepth.hpp): which batch is faded and how,
// the pixel family for a vertex program and a combiner, the twin's vertex permutations and its hold on the programs,
// and the depth's row against a projection.

#include "Check.hpp"

#include "render/DepthFadeRule.hpp"
#include "render/SceneDepth.hpp"

#include <cmath>
#include <string>

using namespace wxl_modern_m2;
using namespace wxl_modern_m2::render::depthfade;

namespace
{
    void States()
    {
        // The client's rows (render/BlendModes.hpp): pass 0 draws modes 0 and 1 opaque, passes 1 and 2 blended.
        CHECK(StateOf(0, 0, true) == 0 && StateOf(0, 1, true) == 1 && StateOf(1, 0, true) == 2 && StateOf(2, 1, true) == 2);
        CHECK(StateOf(1, 2, true) == 2 && StateOf(1, 3, true) == 10 && StateOf(1, 4, true) == 3 && StateOf(1, 5, true) == 4 &&
              StateOf(1, 6, true) == 5);
        CHECK(StateOf(1, 7, true) == 13 && StateOf(1, 7, false) == 3 && StateOf(1, 9, true) == 2);

        // The alpha always takes the fade; the colour where the factors ignore the alpha, toward the blend's neutral value.
        CHECK(!KindOf(0).fades && !KindOf(1).fades);
        const Kind alpha = KindOf(2), add = KindOf(3), mod = KindOf(4), mod2x = KindOf(5), noAlphaAdd = KindOf(10), pre = KindOf(13);
        CHECK(alpha.fades && alpha.alpha == 1.0f && alpha.colour == 0.0f);
        CHECK(add.fades && add.alpha == 1.0f && add.colour == 0.0f);
        CHECK(mod.colour == 1.0f && mod.neutral == 1.0f);
        CHECK(mod2x.colour == 1.0f && mod2x.neutral == 0.5f);
        CHECK(noAlphaAdd.colour == 1.0f && noAlphaAdd.neutral == 0.0f);
        CHECK(pre.alpha == 1.0f && pre.colour == 1.0f && pre.neutral == 0.0f);

        // The batches: blended, in passes 1 and 2, colour drawn, no depth written (material flag 0x10).
        Skip skip = Skip::Count;
        CHECK(Eligible(1, 0x15, 0, 3, skip));                                  // the lightning sheet 1715082: 0x15 blend 4
        CHECK(!Eligible(0, 0x15, 0, 3, skip) && skip == Skip::Pass0);
        CHECK(!Eligible(1, 0x05, 0, 2, skip) && skip == Skip::WritesDepth);
        CHECK(!Eligible(2, 0x10, 1, 2, skip) && skip == Skip::NoColour);
        CHECK(!Eligible(1, 0x10, 0, 1, skip) && skip == Skip::Opaque);
    }

    void Families()
    {
        CHECK(ViewSetsOf("Diffuse_T1") == 1 && ViewSetsOf("Diffuse_T2") == 1 && ViewSetsOf("Diffuse_Env") == 1);
        CHECK(ViewSetsOf("Diffuse_T1_T2") == 2 && ViewSetsOf("Diffuse_T1_Env") == 2 && ViewSetsOf("Diffuse_Env_T2") == 2 &&
              ViewSetsOf("Diffuse_Env_Env") == 2);
        CHECK(ViewSetsOf("WxlModelEdgeFade_T1") == 1 && ViewSetsOf("WxlModelEdgeFade_T1_T2") == 2 && ViewSetsOf("WxlModelEdgeFade_T1_ENV") == 2 &&
              ViewSetsOf("WxlModelDiffuse_T1_T1") == 2);
        CHECK(ViewSetsOf("Diffuse_Proj_Proj") == 2);   // a projected batch's: never drawn by CM2SceneRender::DrawBatch
        CHECK(ViewSetsOf("Color_T1") == 0 && ViewSetsOf("Diffuse_") == 0 && ViewSetsOf(nullptr) == 0 && ViewSetsOf("Diffuse_A_B_C") == 0);

        CHECK(!TwoTextures("Combiners_Mod") && TwoTextures("Combiners_Mod_Mod") && TwoTextures("Combiners_Opaque_Mod2xNA_Alpha_Add"));
        char family[96];
        CHECK(FamilyFor("Combiners_Mod", 1, family) && std::string(family) == "WxlModelDepth_Mod");
        CHECK(FamilyFor("Combiners_Mod", 2, family) && std::string(family) == "WxlModelDepthV2_Mod");   // edge fade 25: T1_Env
        CHECK(FamilyFor("Combiners_Mod_Mod2x", 2, family) && std::string(family) == "WxlModelDepth_Mod_Mod2x");
        CHECK(FamilyFor("Combiners_Opaque_Mod2xNA_Alpha_Add", 2, family) &&
              std::string(family) == "WxlModelDepth_Opaque_Mod2xNA_Alpha_Add");
        CHECK(FamilyFor("Combiners_Mod_AddAlpha", 2, family) && std::string(family) == "WxlModelDepth_Mod_AddAlpha");
        // A level cross-fade's twin (lod/Effects.cpp) takes the family of the combiner it copies.
        bool fading = false;
        CHECK(CombinerPart("WxlModelFade_Mod_Mod2x", &fading) && fading && CombinerPart("Combiners_Mod", &fading) && !fading &&
              !CombinerPart("WxlParticleMultiPixel"));
        CHECK(FamilyFor("WxlModelFade_Mod", 1, family) && std::string(family) == "WxlModelDepth_Mod");
        CHECK(FamilyFor("WxlModelFade_Mod", 2, family) && std::string(family) == "WxlModelDepthV2_Mod");
        CHECK(FamilyFor("WxlModelFade_Mod_Mod2x", 2, family) && std::string(family) == "WxlModelDepth_Mod_Mod2x");
        CHECK(FamilyFor("WxlModelFade_Mod_AddAlpha", 2, family) && std::string(family) == "WxlModelDepth_Mod_AddAlpha");
        CHECK(!FamilyFor("WxlModelFade_Mod_Mod", 1, family) && !FamilyFor("Combiners_", 1, family));
        CHECK(!FamilyFor("Combiners_Mod_Mod", 1, family) && !FamilyFor("WxlParticleMultiPixel", 1, family) &&
              !FamilyFor("Combiners_Mod", 0, family) && !FamilyFor(nullptr, 1, family));
    }

    /// The models the fade reaches (DepthFadeModels; the choice is not confirmed against retail), with the cases seen in
    /// play: the glowing blade of the worn polearm 189861 (polearm_2h_progenitorraid_d_01.m2, batch 2: material 0x11
    /// blend 2, effect 6) is not faded at the default; the lightning sheet of the reveal (1715082, materials 0x15 blend 4)
    /// and a doodad's glow are.
    void Models()
    {
        const char* blade = "item\\objectcomponents\\weapon\\polearm_2h_progenitorraid_d_01.m2";
        const char* sheet = "Spells\\7fx_shivarracoven_golganneth_lightning_debuff.m2";
        const char* glow = "world\\expansion10\\doodads\\goblin\\11go_goblin_light08.m2";
        CHECK(KindOfModel(blade) == ModelKind::Item && KindOfModel(sheet) == ModelKind::Spell && KindOfModel(glow) == ModelKind::World);
        CHECK(KindOfModel("PARTICLES/lootfx02.m2") == ModelKind::Particle && KindOfModel("Character\\Human\\Female\\humanfemale_hd.m2") ==
              ModelKind::Character && KindOfModel("creature\\wolf\\wolf.m2") == ModelKind::Creature);
        CHECK(KindOfModel("spellsfoo\\x.m2") == ModelKind::Other && KindOfModel("fdid\\1715082.m2") == ModelKind::Other &&
              KindOfModel("spells") == ModelKind::Other && KindOfModel(nullptr) == ModelKind::Other);

        // The blade's batch is one the rule of the batches alone fades (blended, writes no depth): the model's kind leaves it.
        Skip skip = Skip::Count;
        CHECK(Eligible(1, 0x11, 0, StateOf(1, 2, true), skip));
        CHECK(!ModelFaded(1, KindOfModel(blade)) && !ModelFaded(2, KindOfModel(blade)) && ModelFaded(0, KindOfModel(blade)));
        CHECK(ModelFaded(1, KindOfModel(sheet)) && ModelFaded(2, KindOfModel(sheet)));
        CHECK(ModelFaded(1, KindOfModel(glow)) && !ModelFaded(2, KindOfModel(glow)));
        CHECK(!ModelFaded(1, ModelKind::Character) && !ModelFaded(1, ModelKind::Creature) && !ModelFaded(1, ModelKind::Other));
    }

    void Twin()
    {
        // The vertex permutation of shadow 1 for those of shadow 0 (vertex = lit + 2 * (lights + 5 * (influences + 3 *
        // shadow))), the others kept.
        for (uint32_t k = 0; k < 90; ++k) {
            const uint32_t shadow = k / 30, rest = k % 30;
            CHECK(ViewPermutation(k) == (shadow == 0 ? 30 + rest : k));
        }

        struct Program
        {
            alignas(4) uint8_t bytes[0x58] = {};
        };
        static Program vertex[90], ours[16];
        auto shader = [](Program& p) { return reinterpret_cast<client::CGxShader*>(p.bytes); };
        client::CShaderEffect original{}, twin{};
        for (uint32_t k = 0; k < 90; ++k)
            original.m_vertexShaders[k] = shader(vertex[k]), render::fadetwin::Holders(shader(vertex[k])) = 1;
        original.m_fixedFuncPassCount = 1;
        void* pixels[16];
        for (int k = 0; k < 16; ++k)
            pixels[k] = ours[k].bytes, render::fadetwin::Holders(shader(ours[k])) = 1;
        CHECK(CopyDepthTwin(twin, original, pixels));
        CHECK(twin.m_vertexShaders[3] == shader(vertex[33]) && twin.m_vertexShaders[33] == shader(vertex[33]) &&
              twin.m_vertexShaders[70] == shader(vertex[70]) && twin.m_pixelShaders[9] == shader(ours[9]));
        CHECK(twin.m_fixedFuncPassCount == 1);
        // Held once for each slot naming it: the shadow-1 programs twice, the shadow-0 ones not at all.
        CHECK(render::fadetwin::Holders(shader(vertex[3])) == 1 && render::fadetwin::Holders(shader(vertex[33])) == 3 && render::fadetwin::Holders(shader(vertex[70])) == 2 &&
              render::fadetwin::Holders(shader(ours[0])) == 2);
        // Given back as often as held.
        render::fadetwin::ReleaseTwin(twin, [](client::CGxShader** slot) { --render::fadetwin::Holders(*slot); });
        uint32_t wrong = 0;
        for (Program& p : vertex)
            wrong += render::fadetwin::Holders(shader(p)) != 1;
        for (Program& p : ours)
            wrong += render::fadetwin::Holders(shader(p)) != 1;
        CHECK(wrong == 0);

        // A shadow-1 permutation missing: no twin, nothing held.
        client::CShaderEffect gap = original, none{};
        gap.m_vertexShaders[31] = nullptr;
        CHECK(!CopyDepthTwin(none, gap, pixels) && none.m_pixelShaders[0] == nullptr && render::fadetwin::Holders(shader(ours[0])) == 1);
    }

    void Row()
    {
        // A Direct3D projection (near 0.2, far 1000) and a world viewport whose depth spans 0 to 0.99, as wxl.scene gives
        // it: a point z yards away writes raw = zMin + (b + a / z) (zMax - zMin); the row gives z back.
        const float n = 0.2f, f = 1000.0f, b = f / (f - n), a = -f * n / (f - n), zMin = 0.0f, zMax = 0.99f;
        float row[4];
        render::scenedepth::RowOf(a, b, zMin, zMax, 1920, 1080, row);
        float worst = 0.0f;
        for (float z : {0.5f, 1.0f, 3.0f, 10.0f, 50.0f, 200.0f, 900.0f}) {
            const float raw = zMin + (b + a / z) * (zMax - zMin);
            const float back = row[0] / (raw - row[1]);
            worst = std::fmax(worst, std::fabs(back - z) / z);
        }
        CHECK(worst < 2e-3f);
        CHECK(std::fabs(row[2] - 1.0f / 1920.0f) < 1e-9f && std::fabs(row[3] - 1.0f / 1080.0f) < 1e-9f);
    }
}

int main()
{
    States();
    Families();
    Models();
    Twin();
    Row();
    std::printf("%s\n", g_failures ? "FAILED" : "ok");
    return g_failures ? 1 : 0;
}
