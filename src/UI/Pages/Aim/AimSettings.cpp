#include "UI/Pages/Catalog/PageCatalog.h"

SPageLayout CPageCatalog::RagePage()
{
    const auto pUi = CControls::Mark();

    return {
        .vLeft = pUi->Column(
            pUi->Group(
                "MAIN",
                pUi->Toggle("Enabled", true),
                pUi->Toggle("Silent Aim", true),
                pUi->Toggle("Automatic Fire", true),
                pUi->Toggle("Limiters", {.bMore = true}),
                pUi->Toggle("Refine Shot", true),
                pUi->Range("Field of View", 180, 180, ".0°")),

            pUi->Group(
                "SELECTION",
                pUi->MultiCombo("Hitboxes", "Head|Chest|Stomach|Arms|Legs|Feet", 7),
                pUi->Range("Extrapolation", 50, 100, "%"),
                pUi->Range("Hit Chance", 65, 100, "%", {.bMore = true}),
                pUi->Range("Min Damage", 10, 100),
                pUi->Toggle("Quick Stop", {.bMore = true}),
                pUi->Toggle("Quick Scope"))),

        .vRight = pUi->Column(
            pUi->Group(
                "OTHER",
                pUi->Combo("History", "Low|Medium|High|Maximum", 3),
                pUi->MultiCombo("Delay Shot", "Damage|Hit Chance", 3, {.bMore = true}),
                pUi->Combo("Remove Spread", "Off|Seed Check|Full"),
                pUi->Toggle("Duck Peek Assist"),
                pUi->Toggle("Quick Peek Assist", {.bMore = true}),
                pUi->Toggle("Double Tap")),

            pUi->Group(
                "ANTI AIM",
                pUi->Toggle("Enabled", {.bMore = true}),
                pUi->Toggle("Suppress Breathing Animations"),
                pUi->Combo("Leg Movement", "Off|Sliding|Walking"),
                pUi->Next("Pitch"),
                pUi->Next("Yaw"),
                pUi->Next("Mouse Override")))
    };
}

SPageLayout CPageCatalog::LegitPage()
{
    const auto pUi = CControls::Mark();
    const string sConditions = "Through Walls|Through Smokes|While Blind|While in Air|Only While Scoped";
    constexpr string_view sHitboxes = "Head|Chest|Stomach|Arms|Legs";
    const auto oReaction = pUi->Range("Reaction Time", 200, 500, "ms", {.bMore = true});
    const auto oQuickScope = pUi->Toggle("Quick Scope", {.bMore = true});

    return {
        .vLeft = pUi->Column(
            pUi->Group("MAIN", pUi->Toggle("Enabled")),

            pUi->Group(
                "AIMBOT",
                pUi->Toggle("Enabled"),
                pUi->Combo("Activation", "Assisted|On Attack|Always on"),
                pUi->MultiCombo("Conditions", sConditions + "|Only While Able to Shoot", 14, {.bMore = true}),
                pUi->MultiCombo("Hitboxes", sHitboxes, 1, {.bMore = true}),
                pUi->Range("Field of View", 20, 180, "u"),
                pUi->Range("Smoothing", 15, 100, "%", {.bMore = true}),
                oReaction,
                pUi->Range("Min Damage", 1, 100),
                pUi->Toggle("Recoil Control", {.bMore = true}),
                oQuickScope,
                pUi->Toggle("Quick Stop", {.bMore = true}))),

        .vRight = pUi->Column(
            pUi->Group(
                "TRIGGERBOT",
                pUi->Toggle("Enabled"),
                pUi->MultiCombo("Conditions", sConditions, 14, {.bMore = true}),
                pUi->MultiCombo("Hitboxes", sHitboxes, 7, {.bMore = true}),
                pUi->Range("Hit Chance", 50, 100, "%", {.bMore = true}),
                pUi->Range("Min Damage", 0, 100),
                oReaction,
                pUi->Range("Burst Time", 50, 500, "ms"),
                oQuickScope),

            pUi->Group(
                "OTHER",
                pUi->Toggle("Visualize", {.bMore = true}),
                pUi->Toggle("Automatic Weapons", {.bMore = true}),
                pUi->Toggle("Standalone Recoil Control", {.bMore = true}),
                pUi->Combo("Randomize", "None|Low|High", 1)))
    };
}
