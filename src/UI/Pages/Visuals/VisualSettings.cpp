#include "UI/Pages/Catalog/PageCatalog.h"

SPageLayout CPageCatalog::PlayerPage(bool bTeammate)
{
    const auto pUi = CControls::Mark();
    const auto fnModel = [pUi](const char *pszLabel, int iColor)
    {
        return pUi->Combo(pszLabel, CMenuDefaults::szModelStyles, {.iColor = iColor});
    };

    if (bTeammate)
        return {
            .vLeft = pUi->Column(
                pUi->Group("TEAMMATE", pUi->Toggle("Enabled", true)),

                pUi->Group(
                    "TEAMMATE MODEL",
                    fnModel("Player", 0xd7dcff),
                    fnModel("Behind Walls", 0xffdbbd),
                    pUi->Toggle("Disable Model Rendering"),
                    pUi->Toggle("Glow", true, {.iColor = 0xceced6})),

                pUi->Group("LOCAL PLAYER MODEL", pUi->Next("Model"), pUi->Next("Weapon"), pUi->Next("Transparency")))
        };

    return {
        .vLeft = pUi->Column(
            pUi->Group(
                "ENEMY",
                pUi->Toggle("Enabled"),
                pUi->Toggle("Offscreen Arrow", {.iColor = 0xffffff}),
                pUi->Toggle("Sounds", {.iColor = 0xff5899})),

            pUi->Group(
                "ENEMY MODEL",
                fnModel("Player", 0x95acff),
                fnModel("Behind Walls", 0x5bfaf9),
                fnModel("On Shot", 0xd5e2de),
                fnModel("History", 0xbcbcbc),
                fnModel("Ragdolls", 0x8f90ac),
                pUi->Toggle("Kill Effect", {.iColor = 0xff384f}),
                pUi->Toggle("Glow", {.iColor = 0xc9c2e7})))
    };
}

SPageLayout CPageCatalog::WorldPage()
{
    const auto pUi = CControls::Mark();

    return {
        .vLeft = pUi->Column(
            pUi->Group(
                "VIEW",
                pUi->Next("View Options"),
                pUi->Next("Scope Options"),
                pUi->Next("Viewmodel Options"),
                pUi->Next("Perspective Options"),
                pUi->MultiCombo("Unlock Spectating", "Perspective|Enemies"),
                pUi->MultiCombo("Visual Recoil", "No Shake|No Recoil|No Viewmodel Recoil|No Burst Sway/dip")),

            pUi->Group(
                "WORLD ESP",
                pUi->Next("Bomb"),
                pUi->Next("Weapons"),
                pUi->Next("Hostages"),
                pUi->Next("Grenades"),
                pUi->Toggle("Grenade Trajectory", true, {.bMore = true}),
                pUi->Toggle("Grenade Proximity Warnings", true))),

        .vRight = pUi->Column(
            pUi->Group(
                "HUD",
                pUi->MultiCombo("Radar", "Reveal Enemies|Reveal Hostages|Reveal Bomb|Override Player Angles"),
                pUi->Combo("Scope Overlay", "Default|Lines|None", {.iColor = 0xc1c0e6}),
                pUi->Toggle("Inaccuracy Overlay", {.iColor = 0x757575}),
                pUi->Next("Death Notices"),
                pUi->Next("Scoreboard"),
                pUi->Next("Crosshairs")),

            pUi->Group(
                "MISCELLANEOUS",
                pUi->Next("Windows"),
                pUi->Next("Removals"),
                pUi->Next("Ambience"),
                pUi->Next("Hit Marker"),
                pUi->Next("Bullet Tracers"),
                pUi->Next("Bullet Impacts")))
    };
}

const SGroup &CPageCatalog::AmbienceGroup() const
{
    const auto pUi = CControls::Mark();

    static const auto oEffects = pUi->Group(
        "EFFECTS",
        pUi->Toggle("Nightmode", true, {.iColor = 0x8080a8}),
        pUi->Toggle("Fullbright", {.iColor = 0xffffff}),
        pUi->Toggle("Exposure", true, {.bMore = true}),
        pUi->Toggle("Sunlight", true, {.iColor = 0x5a5a73}),
        pUi->Toggle("Sky", true, {.iColor = 0x090909}),
        pUi->Toggle("Fog", {.iColor = 0xffffff}),
        pUi->Toggle("Bloom", true, {.bMore = true}),
        pUi->Toggle("Vignette", {.iColor = 0xffffff}),
        pUi->Toggle("Local Contrast", {.bMore = true}),
        pUi->Toggle("Color Correction", {.bMore = true}),
        pUi->Toggle("Depth of Field", {.bMore = true}),
        pUi->Next("Weather"),
        pUi->Next("Removals"));

    return oEffects;
}
