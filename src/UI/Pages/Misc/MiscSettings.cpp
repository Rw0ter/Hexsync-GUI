#include "UI/Pages/Catalog/PageCatalog.h"

SPageLayout CPageCatalog::MiscPage()
{
    const auto pUi = CControls::Mark();

    return {
        .vLeft = pUi->Column(pUi->Group(
            "MOVEMENT",
            pUi->Toggle("Bunny Hop", true),
            pUi->Toggle("Air Strafe", true, {.bMore = true}),
            pUi->Toggle("Jump Bug", true, {.bMore = true}),
            pUi->Toggle("Edge Quick Stop"),
            pUi->Toggle("Standalone Quick Stop", true),
            pUi->Toggle("Strafe Assist", true),
            pUi->Toggle("Edge Jump"),
            pUi->Toggle("Slow Walk", {.bMore = true}),
            pUi->Toggle("Fast Ladder", true))),

        .vRight = pUi->Column(pUi->Group(
            "FEATURES",
            pUi->Toggle("Quick Switch", true),
            pUi->Toggle("Super Toss", true),
            pUi->Toggle("Knife Bot", {.bMore = true}),
            pUi->Toggle("Prevent AFK Kick", true),
            pUi->Toggle("Hit Sound", true, {.bMore = true}),
            pUi->Toggle("Automatic Purchase", {.bMore = true}),
            pUi->Toggle("Automatic Grenade Release", true, {.bMore = true}),
            pUi->Toggle("Auto-Accept Matchmaking"),
            pUi->Toggle("Disable Profanity Filter", true),
            pUi->Toggle("Reveal Enemy Chat", true),
            pUi->Toggle("Filter Console Output"),
            pUi->MultiCombo("Filter Chat Messages", "Server Messages|Radio Messages", 3),
            pUi->MultiCombo(
                "Log Events",
                "Damage Dealt|Damage Received|Missed Shots|Purchases|Votes|Lua Output",
                63,
                {.iColor = 0xb4c8ff})))
    };
}
