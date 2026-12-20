#include "UI/Localization/Language.h"
#include "UI/Menu/Menu.h"
#include "imgui_internal.h"

struct SControlDescription
{
    const char *pszEnglish;
    const char *pszChinese;
    int iWidth = 0, iHeight = 0;
    static const SControlDescription oRageMinDamage;
    static SControlDescription WorldPanelHint(const SSetting &oField);
    static SControlDescription AmbienceHint(const SSetting &oField);
    static SControlDescription Explain(const SSetting &oField);
};

constexpr SControlDescription SControlDescription::oRageMinDamage{
    "Minimum damage in HP required to take\na shot\n\n"
    "\"FL\" stands for Force Lethal. It sets\nminimum damage to the value required\n"
    "to kill a target with two shots. Designed\nfor use with Double Tap.\n\n"
    "If minimum damage is higher than the\ntarget's health, the aimbot will attempt\n"
    "to deal damage at least equal to the\ntarget's health",
    "开火所需的最低伤害（以 HP 为单位）。\n\n"
    "“FL”是 Force Lethal（强制致命）的缩写。\n启用后，最低伤害会设为两枪击杀目标\n"
    "所需的单发伤害，适合配合“双击”使用。\n\n"
    "如果最低伤害高于目标的剩余生命值，\n瞄准功能会尝试造成足以击杀目标的伤害。"
};

// The reference images and layout notes establish labels and groups.
// The bilingual descriptions here are local copy, not transcriptions.
SControlDescription SControlDescription::WorldPanelHint(const SSetting &oField)
{
    const auto &sKey = oField.sKey;
    const auto &sLabel = oField.sLabel;

    if (sKey.starts_with("3//HUD/Death Notices/"))
    {
        if (sLabel == "Preserve Notices")
            return {"Selects which notices to keep in the kill feed", "选择要保留的击杀通知"};

        if (sLabel == "Hide Teammate Assists")
            return {"Hides teammate assists in the kill feed", "在击杀通知中隐藏队友助攻信息"};
    }

    if (sKey.starts_with("3//HUD/Scoreboard/"))
    {
        if (sLabel == "Opacity")
            return {"Adjusts the opacity of the scoreboard", "调整计分板的不透明度"};

        if (sLabel == "Width")
            return {"Adjusts the width of the scoreboard", "调整计分板宽度"};

        if (sLabel == "Reveal Money")
            return {"Shows player funds on the scoreboard", "在计分板上显示玩家金钱"};

        if (sLabel == "Equipment")
            return {"Selects whose equipment appears on the scoreboard", "选择在计分板上显示哪些玩家的装备"};

        if (sLabel == "Primary")
            return {"Shows primary weapons on the scoreboard", "在计分板上显示主武器"};

        if (sLabel == "Secondary")
            return {"Shows secondary weapons on the scoreboard", "在计分板上显示副武器"};

        if (sLabel == "Knife")
            return {"Shows knives on the scoreboard", "在计分板上显示刀具"};

        if (sLabel == "Taser")
            return {"Shows tasers on the scoreboard", "在计分板上显示电击枪"};

        if (sLabel == "Grenades")
            return {"Shows grenades on the scoreboard", "在计分板上显示投掷物"};

        if (sLabel == "Bomb")
            return {"Shows the bomb on the scoreboard", "在计分板上显示炸弹"};

        if (sLabel == "Defuse Kit")
            return {"Shows defuse kits on the scoreboard", "在计分板上显示拆弹器"};

        if (sLabel == "Armor")
            return {"Shows armor on the scoreboard", "在计分板上显示护甲"};

        if (sLabel == "Other")
            return {"Shows other equipment on the scoreboard", "在计分板上显示其他装备"};
    }

    if (sKey.starts_with("3//HUD/Crosshairs/"))
    {
        if (sLabel == "Force Sniper Crosshair")
            return {"Shows a crosshair for sniper rifles", "使用狙击步枪时显示准星"};

        if (sLabel == "Force While Scoped")
            return {"Keeps the crosshair visible while scoped", "开镜时保留准星"};

        if (sLabel == "Force While Holding C4")
            return {"Shows the crosshair while holding C4", "手持 C4 时显示准星"};

        if (sLabel == "Hide While Holding Knife")
            return {"Hides the crosshair while holding a knife", "手持刀具时隐藏准星"};

        if (sLabel == "Hide While Holding Grenade")
            return {"Hides the crosshair while holding a grenade", "手持投掷物时隐藏准星"};

        if (sLabel == "Penetration")
            return {"Displays a penetration indicator at the crosshair", "在准星处显示穿透指示器"};

        if (sLabel == "Base")
            return {"Sets the default indicator color", "设置指示器的默认颜色"};

        if (sLabel == "Penetrable")
            return {"Sets the indicator color for penetrable surfaces", "设置指向可穿透表面时的颜色"};

        if (sLabel == "On Target")
            return {"Sets the indicator color when the crosshair is on a target", "设置准星对准目标时的颜色"};
    }

    if (sKey.starts_with("3//WORLD ESP/Grenades/"))
    {
        if (sLabel == "Colorize Smoke")
            return {"Changes the color of grenade smoke", "自定义烟雾弹的烟雾颜色"};

        if (sLabel == "Fade Offset")
            return {"Adjusts where the radius indicator starts to fade", "调整范围标记开始淡出的位置"};

        if (sLabel == "Gradient Opacity")
            return {"Sets the opacity of the gradient inside the radius", "设置范围内渐变填充的不透明度"};

        if (sLabel == "Outline Opacity")
            return {"Sets the opacity of the radius outline", "设置范围轮廓的不透明度"};

        if (sLabel == "Glow Opacity")
            return {"Sets the opacity of the glow around the radius", "设置范围边缘发光效果的不透明度"};

        if (sKey.ends_with("/Enabled/Glow"))
            return {"Adds a glow around grenades", "使投掷物发光"};

        if (sLabel == "Glow")
            return {"Adds a glow around the radius", "使范围边缘发光"};

        if (sLabel == "Disable Inferno Decals")
            return {"Hides scorch marks left by fire", "隐藏火焰留下的焦痕"};

        if (sLabel == "HE Grenade")
            return {"Sets the effect color for HE grenades", "设置高爆手雷的效果颜色"};

        if (sLabel == "Flashbang")
            return {"Sets the effect color for flashbangs", "设置闪光弹的效果颜色"};

        if (sLabel == "Smoke")
            return {"Sets the effect color for smoke grenades", "设置烟雾弹的效果颜色"};

        if (sLabel == "Molotov")
            return {"Sets the effect color for Molotovs", "设置燃烧瓶的效果颜色"};

        if (sLabel == "Decoy")
            return {"Sets the effect color for decoys", "设置诱饵弹的效果颜色"};
    }

    if (sKey.starts_with("3//HUD/Scope Overlay/"))
    {
        if (sLabel == "Mode")
            return {"Chooses a single color or a gradient for the scope lines", "为瞄准镜线条选择单色或渐变"};

        if (sLabel == "Selection")
            return {"Selects which scope lines to display", "选择要显示的瞄准镜线条"};

        if (sLabel == "Rotation")
            return {"Selects the orientation of the scope lines", "选择瞄准镜线条的方向"};

        if (sLabel == "Offset")
            return {"Adjusts the gap between the scope lines and the center", "调整瞄准镜线条与中心的距离"};

        if (sLabel == "Size")
            return {"Adjusts the size of the scope lines", "调整瞄准镜线条大小"};

        if (sLabel == "Aspect Ratio")
            return {"Adjusts the aspect ratio of the scope overlay", "调整瞄准镜叠层的宽高比"};

        if (sLabel == "Spread Scale")
            return {"Scales the spread shown by the scope overlay", "调整瞄准镜叠层显示散布的比例"};

        if (sLabel == "Glow")
            return {"Adds a glow to the scope lines", "使瞄准镜线条发光"};
    }

    if (sKey.starts_with("3//MISCELLANEOUS/Hit Marker/"))
    {
        if (sLabel == "2D Marker")
            return {"Shows the 2D hit marker", "显示二维命中标记"};

        if (sLabel == "3D Marker")
            return {"Shows the 3D hit marker", "显示三维命中标记"};

        if (sLabel == "Damage Marker")
            return {"Shows the damage marker", "显示伤害标记"};

        if (sKey.ends_with("/Duration"))
            return {"Sets how long the 2D marker remains visible", "设置二维标记的显示时长"};

        if (sKey.ends_with("/Duration 2"))
            return {"Sets how long the 3D marker remains visible", "设置三维标记的显示时长"};

        if (sKey.ends_with("/Duration 3"))
            return {"Sets how long the damage marker remains visible", "设置伤害标记的显示时长"};
    }

    if (sKey.starts_with("3//MISCELLANEOUS/Bullet Tracers/"))
    {
        if (sLabel == "Enemies")
            return {"Shows bullet tracers for enemies", "显示敌方曳光"};

        if (sLabel == "Teammates")
            return {"Shows bullet tracers for teammates", "显示队友曳光"};

        if (sLabel == "Local Player")
            return {"Shows your bullet tracers", "显示自己的曳光"};

        if (sKey.ends_with("/Duration"))
            return {"Sets how long enemy tracers remain visible", "设置敌方曳光的显示时长"};

        if (sKey.ends_with("/Duration 2"))
            return {"Sets how long teammate tracers remain visible", "设置队友曳光的显示时长"};

        if (sKey.ends_with("/Duration 3"))
            return {"Sets how long your tracers remain visible", "设置自己曳光的显示时长"};

        if (sLabel == "Use Shared Settings")
            return {"Uses the same appearance settings for all tracers", "所有曳光共用外观设置"};

        if (sLabel == "Use 3D Scale")
            return {"Uses 3D scaling for tracers", "对曳光使用三维缩放"};

        if (sLabel == "Glow Opacity")
            return {"Adjusts the opacity of the tracer glow", "调整曳光发光效果的不透明度"};

        if (sLabel == "Scale")
            return {"Adjusts the size of the tracers", "调整曳光大小"};

        if (sLabel == "Glow Radius")
            return {"Adjusts the radius of the tracer glow", "调整曳光发光效果的半径"};
    }

    if (sKey.starts_with("3//MISCELLANEOUS/Bullet Impacts/"))
    {
        if (sLabel == "Impact Sparks")
            return {"Shows sparks at bullet impact points", "在弹着点显示火花"};

        if (sLabel == "Client")
            return {"Selects the color of client impact markers", "选择客户端弹着点的颜色"};

        if (sLabel == "Server")
            return {"Selects the color of server impact markers", "选择服务器弹着点的颜色"};

        if (sLabel == "Scale")
            return {"Adjusts the size of the impact markers", "调整弹着点标记大小"};

        if (sLabel == "Rounding")
            return {"Rounds the corners of the impact markers", "调整弹着点标记的圆角"};

        if (sLabel == "Fill Opacity")
            return {"Adjusts the fill opacity of the impact markers", "调整弹着点标记的填充不透明度"};

        if (sLabel == "Outline Opacity")
            return {"Adjusts the outline opacity of the impact markers", "调整弹着点标记的描边不透明度"};

        if (sLabel == "Glow Opacity")
            return {"Adjusts the opacity of the glow around impact markers", "调整弹着点边缘发光效果的不透明度"};

        if (sLabel == "Glow" && oField.eType == Slider)
            return {"Adjusts the glow around impact markers", "调整弹着点边缘的发光强度"};

        if (sLabel == "Duration")
            return {"Sets how long impact markers stay visible", "设置弹着点标记的显示时长"};

        if (sLabel == "Radius")
            return {"Adjusts the radius of the spark effect", "调整火花效果的半径"};

        if (sLabel == "Count")
            return {"Adjusts the number of sparks per impact", "调整每次撞击的火花数量"};

        if (sLabel == "Spread")
            return {"Adjusts how far the sparks spread", "调整火花的散布范围"};

        if (sLabel == "Height")
            return {"Adjusts how high the sparks rise", "调整火花的上升高度"};

        if (sLabel == "Lifetime")
            return {"Sets how long each spark stays visible", "设置每个火花的显示时长"};

        if (sLabel == "Sparks")
            return {"Selects the color of the sparks", "选择火花颜色"};

        if (sLabel == "Glow")
            return {"Selects the color of the spark glow", "选择火花的发光颜色"};
    }

    return {};
}

SControlDescription SControlDescription::AmbienceHint(const SSetting &oField)
{
    const auto &sKey = oField.sKey;
    const auto &sLabel = oField.sLabel;

    if (sKey.contains("/EFFECTS/Exposure/"))
    {
        if (sLabel == "Minimum")
            return {"Sets the lower limit for adaptive exposure", "设置自适应曝光的下限"};

        if (sLabel == "Maximum")
            return {"Sets the upper limit for adaptive exposure", "设置自适应曝光的上限"};

        if (sLabel == "Adaptation Speed")
            return {"Adjusts how quickly exposure adapts to changes in light", "调整曝光随光线变化的速度"};

        if (sLabel == "Fixed Exposure")
            return {"Sets a constant exposure level", "设置固定的曝光值"};
    }

    if (sKey.ends_with("/Depth of Field/Focus Speed"))
        return {"Adjusts how quickly focus follows the crosshair", "调整焦点跟随准星的速度"};

    if (sKey.contains("/EFFECTS/Sunlight/"))
    {
        if (sLabel == "Pitch")
            return {"Sets the vertical angle of the sunlight", "设置阳光的垂直照射角度"};

        if (sLabel == "Yaw")
            return {"Sets the horizontal direction of the sunlight", "设置阳光的水平照射方向"};
    }

    if (sKey.contains("/EFFECTS/Sky/"))
    {
        if (sLabel == "Refresh")
            return {"Refreshes the list of skyboxes", "刷新天空盒列表"};

        if (sLabel == "Open Folder")
            return {"Opens the skybox folder", "打开天空盒文件夹"};
    }

    if (sKey.contains("/EFFECTS/Fog/"))
    {
        if (sLabel == "Height")
            return {"Sets the height of the fog layer", "设置雾层高度"};

        if (sLabel == "Start")
            return {"Sets the lower boundary of the fog layer", "设置雾层的起始高度"};

        if (sLabel == "End")
            return {"Sets the upper boundary of the fog layer", "设置雾层的结束高度"};

        if (sKey.ends_with("/Exponent 2"))
            return {"Controls how fog density changes with height", "调整雾的浓度随高度变化的幅度"};
    }

    if (sKey.ends_with("/Weather/Wind/Strength"))
        return {"Adjusts wind strength", "调整风力"};

    if (sKey.contains("/Weather/Thunder/"))
    {
        if (sLabel == "Interval")
            return {"Sets the time between lightning flashes", "设置两次闪电之间的间隔"};

        if (sLabel == "Duration")
            return {"Sets how long each lightning flash lasts", "设置每次闪电的持续时间"};

        if (sLabel == "Lightning Sound")
            return {"Plays thunder when lightning flashes", "闪电出现时播放雷声"};

        if (sLabel == "Spawn on Kill")
            return {"Triggers lightning on a kill", "击杀时显示闪电效果"};
    }

    if (sKey.contains("/Weather/Rain/"))
    {
        if (sLabel == "Rain Speed")
            return {"Sets how fast raindrops fall", "设置雨滴下落速度"};

        if (sLabel == "Radius")
            return {"Sets the radius of the rain effect", "设置降雨效果的半径"};

        if (sLabel == "Density")
            return {"Adjusts the density of raindrops", "调整雨滴密度"};

        if (sLabel == "Center Bias")
            return {"Adjusts how closely the rain clusters around the center", "调整雨滴向中心聚集的程度"};

        if (sLabel == "Rain Sound")
            return {"Plays rain sounds", "播放雨声"};
    }

    if (sKey.contains("/Weather/Snow/"))
    {
        if (sLabel == "Fall Speed")
            return {"Sets how fast snowflakes fall", "设置雪花飘落速度"};

        if (sLabel == "Radius")
            return {"Sets the radius of the snow effect", "设置降雪效果的半径"};

        if (sLabel == "Density")
            return {"Adjusts the density of snowflakes", "调整雪花密度"};
    }

    return {};
}

SControlDescription SControlDescription::Explain(const SSetting &oField)
{
    const auto &sKey = oField.sKey;

    if (sKey.starts_with("3//"))
    {
        if (auto oHint = WorldPanelHint(oField); oHint.pszEnglish)
            return oHint;
    }

    if (sKey.starts_with("map"))
    {
        if (auto oHint = AmbienceHint(oField); oHint.pszEnglish)
            return oHint;
    }

#include "UI/Controls/Hints/RageLeftHints.inl"

#include "UI/Controls/Hints/RageOtherHints.inl"

#include "UI/Controls/Hints/RageAntiHints.inl"

    if (sKey.ends_with("/MAIN/Enabled"))
    {
        if (sKey.starts_with("0/"))
            return {"Master switch for rage aimbot\nfunctionality", "激进瞄准功能的总开关", 255, 96};

        return {"Master switch for Legit Aimbot functionality", "辅助瞄准功能的总开关"};
    }

    if (sKey.starts_with("0/") && sKey.ends_with("/MAIN/Field of View"))
        return {"Angle of view within which the ragebot\nworks", "激进瞄准生效的视角范围"};

    if (sKey.starts_with("0/") && sKey.ends_with("/SELECTION/Hitboxes"))
        return {"Body parts that the aimbot will\nrecognize and aim for", "瞄准功能识别并瞄准的身体部位"};

    if (sKey.starts_with("0/") && sKey.ends_with("/SELECTION/Min Damage"))
        return oRageMinDamage;

    if (sKey.starts_with("0/") && sKey.ends_with("/OTHER/Delay Shot"))
        return {"Delays shots to wait for better\nopportunities", "延迟射击，等待更好的时机"};

    if (sKey.ends_with("/AIMBOT/Enabled"))
        return {"Enables aim assistance", "启用辅助瞄准"};

    if (sKey.ends_with("/TRIGGERBOT/Enabled"))
        return {"Master switch for Triggerbot functionality", "触发功能的总开关"};

    if (sKey.ends_with("/TEAMMATE/Enabled"))
        return {"Displays information about your teammates", "显示队友信息"};

    if (sKey.ends_with("/ENEMY/Enabled"))
        return {"Displays information about your enemies", "显示敌方信息"};

    if (sKey.ends_with("/ENEMY MODEL/History"))
        return {"Selects the model style for past positions", "选择历史位置的人物模型样式"};

    if (sKey.starts_with("0/") && sKey.ends_with("/ANTI AIM/Mouse Override/Base"))
        return {
            "- \"At Targets\" rotates the set yaw relative\nto the angle toward the current threat\n"
            "- \"Local View\" rotates the set yaw relative\nto the camera\n"
            "- \"Static\" locks the set yaw as an absolute\nrotation",
            "- “朝向目标”以当前威胁所在的方向为基准调整水平角度\n"
            "- “本地视角”以镜头方向为基准调整水平角度\n"
            "- “静态”将水平角度锁定在绝对方向",
            337,
            182
        };

    if (sKey.ends_with("/Pitch/Value"))
        return {"Sets the custom pitch angle", "设置自定义俯仰角度"};

    if (sKey.ends_with("/Transparency/Value"))
        return {"Adjusts the transparency of the player model", "设置人物模型的透明度"};

    if (sKey.ends_with("/View Options/Value"))
        return {"Sets the camera's field of view", "设置镜头的视野角度"};

    if (sKey.ends_with("/View Options/Value 2"))
        return {"Sets the custom aspect ratio", "设置自定义宽高比"};

    if (sKey.ends_with("/Viewmodel Options/Value"))
        return {"Sets the field of view of the first-person model", "设置第一人称模型的视野角度"};

    if (sKey.ends_with("/Viewmodel Options/Pitch"))
        return {"Adjusts the pitch of the first-person model", "调整第一人称模型的俯仰角"};

    if (sKey.ends_with("/Viewmodel Options/Yaw"))
        return {"Adjusts the yaw of the first-person model", "调整第一人称模型的偏航角"};

    if (sKey.ends_with("/Perspective Options/Disablers"))
        return {"Selects when to return to first person", "选择切回第一人称的条件"};

    if (sKey.ends_with("/Perspective Options/Distance"))
        return {"Sets the distance between the camera and the player", "设置镜头与人物之间的距离"};

    if (sKey.ends_with("/Slow Walk/Speed"))
        return {"Sets the walking speed while Slow Walk is active", "设置慢走时的移动速度"};

    if (sKey.ends_with("/Bomb/Enabled"))
        return {"Displays information about the bomb", "显示炸弹信息"};

    if (sKey.ends_with("/Weapons/Enabled"))
        return {"Displays information about dropped weapons", "显示掉落武器的信息"};

    if (sKey.ends_with("/Hostages/Enabled"))
        return {"Displays information about hostages", "显示人质信息"};

    if (sKey.ends_with("/Grenades/Enabled"))
        return {"Displays information about grenades", "显示投掷物信息"};

    if (sKey.ends_with("/Grenades/Enabled/Time Remaining"))
        return {"Displays the remaining duration of each effect", "显示投掷物效果的剩余时间"};

    if (sKey.ends_with("/Trajectory/Shimmer") || sKey.ends_with("/Shimmer/Strength"))
        return {"Sets the intensity of the shimmering effect", "设置轨迹的微光强度"};

    if (sKey.ends_with("Trajectory/Exponent"))
        return {"Adjusts how quickly the trajectory fades", "设置轨迹逐渐淡出的速度"};

    if (sKey.ends_with("Trajectory/Color"))
        return {"Sets the color of the grenade trajectory", "设置投掷物轨迹颜色"};

    if (sKey.ends_with("/Grenades/Enabled/Glow/Color"))
        return {"Sets the glow color for grenades", "设置投掷物的发光颜色"};

    if (sKey.ends_with("/Windows/Color"))
        return {"Sets the accent color of the floating windows", "设置悬浮窗口的强调色"};

    if (sKey.ends_with("/Windows/Background"))
        return {"Sets the background opacity of the floating windows", "设置悬浮窗口背景的不透明度"};

    if (sKey.ends_with("/Watermark/Items"))
        return {"Select the items to display in the watermark", "选择水印中显示的项目"};

    if (sKey.ends_with("/Windows/Hotkeys/Style"))
        return {"Chooses which side of the hotkey name shows its status", "选择在快捷键名称的哪一侧显示状态"};

    if (sKey.ends_with("/Windows/Hotkeys/Style/Inverted"))
        return {"Places the status to the right of the hotkey name", "将状态显示在快捷键名称右侧"};

    if (sKey.ends_with("/Windows/Double Tap"))
        return {"Shows the Double Tap indicator", "显示“双击”指示器"};

    if (sKey.ends_with("/Windows/Duck Peek Assist"))
        return {"Shows the Duck Peek Assist indicator", "显示下蹲辅助指示器"};

    if (sKey.ends_with("/Windows/Jump Bug"))
        return {"Shows the Jump Bug indicator", "显示落地跳指示器"};

    if (sKey.ends_with("/Flags/Bomb"))
        return {"Indicates when a player is carrying the bomb", "标记携带炸弹的玩家"};

    if (sKey.ends_with("/Flags/Defuser"))
        return {"Marks players carrying a defuse kit", "标记携带拆弹器的玩家"};

    if (sKey.ends_with("/ESP Items/Weapon/Bomb"))
        return {"Displays the bomb icon", "显示炸弹图标"};

    if (sKey.ends_with("/Flags/Pin Pulled"))
        return {"Indicates when a player has pulled a grenade pin", "标记已拔出投掷物保险销的玩家"};

    if (sKey.ends_with("/Fog/Distance"))
        return {"Sets the distance at which fog appears", "设置出现雾效的距离"};

    if (sKey.ends_with("/Removals/Fog"))
        return {"Removes fog from the scene", "移除场景中的雾"};

    if (sKey.ends_with("/Removals/Sunlight"))
        return {"Removes direct sunlight from the scene", "移除场景中的直射阳光"};

    if (sKey.ends_with("/EFFECTS/Removals/Post Processing"))
        return {"Disables post-processing for this map", "禁用当前地图的后期处理效果"};

    if (sKey.ends_with("/Removals/Ragdolls"))
        return {"Selects default, removed or forced ragdoll effects", "选择默认、移除或强制显示布娃娃效果"};

    if (sKey.ends_with("/Depth of Field/Mode"))
        return {"Selects manual or crosshair focus", "选择手动对焦或准星对焦"};

    if (sKey.ends_with("/Visualize/Field of View"))
        return {"Draws the selected field of view around the crosshair", "在准星周围显示选定的视野范围"};

    if (sKey.ends_with("/Visualize/Hitboxes"))
        return {"Displays the selected hitboxes", "显示选定的命中部位"};

    if (sKey.ends_with("/ESP Items/Aimbot/Hit Chance"))
        return {"Displays the estimated hit chance", "显示预估命中率"};

    if (sKey.ends_with("/ESP Items/Aimbot/Hitboxes"))
        return {"Displays hitbox markers on the player model", "在人物模型上显示部位标记"};

    if (oField.sLabel.starts_with("Blur Weight "))
        return {"Adjusts the contribution of this blur layer to the bloom effect", "调整此模糊层对泛光效果的影响"};

    static const std::unordered_map<string, SControlDescription> mHints = {
        {"Synchronization", {"Synchronizes menu preferences between profiles", "在配置之间同步菜单偏好设置"}},
        {"Developer Mode", {"Shows additional developer options", "显示额外的开发者选项"}},
        {"Silent Aim", {"Lets the aimbot work without changing\ncamera angles", "瞄准时保持镜头角度不变"}},
        {"Automatic Fire",
            {"Automatically fires the weapon when\naiming at enemies within the field of\nview", "瞄准视野范围内的敌人时自动开火"}},
        {"Limiters", {"Limits the speed, timing and range of aim adjustments", "限制瞄准的速度、时机和范围"}},
        {"Refine Shot", {"Adjusts aimbot processing for lower\nlatency", "调整瞄准处理以降低延迟"}},
        {"Field of View", {"Limits the area around the crosshair where targets can be selected", "限制准星周围的目标选择范围"}},
        {"Hitboxes", {"Selects the hitboxes to consider when aiming", "选择瞄准时考虑的身体部位"}},
        {"Hit Chance", {"Minimum chance of hitting the target required to fire", "设置开火所需的最低命中率"}},
        {"Min Damage", {"Minimum damage required to fire a shot", "设置开火所需的最低伤害"}},
        {"Quick Stop", {"Stops movement before firing to improve accuracy", "在射击前停止移动以提高精度"}},
        {"Quick Scope", {"Automatically scopes in before firing", "在开火前自动开镜"}},
        {"History", {"Controls how much target position history is considered", "设置考虑目标历史位置的范围"}},
        {"Delay Shot", {"Delays a shot when the selected conditions are expected to improve", "预计所选条件会改善时延迟射击"}},
        {"Remove Spread", {"Selects how weapon spread is handled", "选择处理武器散布的方式"}},
        {"Duck Peek Assist", {"Assists with peeking while crouched", "在蹲下时辅助探身"}},
        {"Quick Peek Assist", {"Returns to the starting position when a retreat condition is met", "达到撤回条件时返回起始位置"}},
        {"Double Tap", {"Enables two shots in quick succession", "启用快速连续两次射击"}},
        {"Suppress Breathing Animations", {"Suppresses the idle breathing animation", "隐藏静止时的呼吸动画"}},
        {"Leg Movement", {"Changes the leg movement animation", "调整腿部的移动动画"}},
        {"Pitch", {"Adjusts the vertical viewing angle", "调整垂直视角"}},
        {"Yaw", {"Adjusts the horizontal viewing angle", "调整水平视角"}},
        {"Mouse Override", {"Allows you to override the yaw direction with mouse movement", "使用鼠标移动来覆盖水平角度方向"}},
        {"Hotkey", {"Hold this key to override the direction with your mouse", "按住此键以使用鼠标控制方向"}},
        {"Sensitivity", {"Adjusts how far the direction moves with the mouse", "设置方向随鼠标移动的幅度"}},
        {"Deadzone", {"Ignores mouse movement within the specified range", "忽略指定范围内的鼠标移动"}},
        {"Future Ticks", {"Number of future ticks to consider before firing", "设置射击前预估的时间步数"}},
        {"Activation", {"Selects when aim assistance becomes active", "选择启用辅助瞄准的时机"}},
        {"Conditions", {"Selects the conditions under which this feature can be used", "选择该功能的生效条件"}},
        {"Smoothing", {"Controls how smoothly the crosshair moves towards a target", "调整准星向目标移动时的平滑程度"}},
        {"Reaction Time", {"Sets the delay before reacting to a target", "设置对目标作出反应前的延迟"}},
        {"Target Switch Delay", {"Delay before switching to a new target", "切换到新目标前的等待时间"}},
        {"Recoil Control", {"Compensates for recoil while aiming", "瞄准时补偿后坐力"}},
        {"Burst Time", {"Duration of each burst in milliseconds", "每轮连发的持续时间，单位为毫秒"}},
        {"Visualize", {"Displays visual indicators for the selected features", "显示所选功能的指示器"}},
        {"High Priority", {"Sets the color for high-priority hitboxes", "设置高优先级部位的颜色"}},
        {"Low Priority", {"Sets the color for low-priority hitboxes", "设置低优先级部位的颜色"}},
        {"Original", {"Sets the color of the original recoil indicator", "设置原始后坐力指示器的颜色"}},
        {"Compensated", {"Sets the color of the compensated recoil indicator", "设置后坐力补偿后的指示器颜色"}},
        {"Automatic Weapons", {"Adjusts the firing interval for automatic weapons", "设置自动武器的开火间隔"}},
        {"Standalone Recoil Control", {"Compensates for recoil independently of aim assistance", "独立于辅助瞄准来补偿后坐力"}},
        {"Randomize", {"Varies the timing of aim adjustments", "使瞄准调整的时机产生变化"}},
        {"Offscreen Arrow", {"Shows arrows pointing towards players outside the screen", "用箭头指示屏幕外玩家的方向"}},
        {"Sounds", {"Shows the location of sounds made by players", "显示玩家发出声音的位置"}},
        {"Player", {"Selects how the player model is rendered", "选择人物模型的渲染方式"}},
        {"Behind Walls", {"Selects the appearance of occluded parts of the model", "设置被遮挡区域的模型样式"}},
        {"On Shot", {"Shows the player model at the moment of a shot", "显示开火瞬间的人物模型"}},
        {"Ragdolls", {"Changes how ragdoll models are displayed", "设置布娃娃模型的显示方式"}},
        {"Kill Effect", {"Displays an effect when a player is eliminated", "在玩家被淘汰时显示特效"}},
        {"Glow", {"Adds a colored glow around the model", "在模型周围添加彩色光晕"}},
        {"Disable Model Rendering", {"Hides the player model", "隐藏人物模型"}},
        {"Model", {"Customizes the player model, arms and gloves", "自定义人物、手臂和手套模型"}},
        {"Weapon", {"Customizes the appearance of the held weapon and its accessories", "自定义手持武器及配件的外观"}},
        {"Transparency", {"Controls when the player model becomes transparent", "设置人物模型变为透明的条件"}},
        {"View Options", {"Adjusts the field of view, aspect ratio and camera movement", "调整视野、宽高比和镜头移动"}},
        {"Scope Options", {"Adjusts zoom and viewmodel visibility while scoped", "设置开镜时的缩放和第一人称模型显示"}},
        {"Viewmodel Options", {"Adjusts the position and appearance of the first-person model", "调整第一人称模型的位置和外观"}},
        {"Perspective Options", {"Configures the third-person camera", "设置第三人称镜头"}},
        {"Unlock Spectating", {"Selects the available spectator perspectives", "选择可用的观察者视角"}},
        {"Visual Recoil", {"Visual recoil and screen shake\nmodifications", "调整视觉后坐力和画面抖动"}},
        {"Bomb", {"Customizes the information displayed for the bomb", "自定义炸弹信息的显示方式"}},
        {"Weapons", {"Customizes the information displayed for dropped weapons", "自定义掉落武器信息的显示方式"}},
        {"Hostages", {"Customizes the information displayed for hostages", "自定义人质信息的显示方式"}},
        {"Grenades", {"Customizes the information displayed for grenades", "自定义投掷物信息的显示方式"}},
        {"Grenade Trajectory", {"Displays the predicted path of a grenade", "显示投掷物的预计轨迹"}},
        {"Grenade Proximity Warnings", {"Warns you about nearby grenades", "提示附近的投掷物"}},
        {"Radar", {"Selects radar markers and how player directions are shown", "选择雷达标记和玩家朝向的显示方式"}},
        {"Scope Overlay", {"Changes the overlay shown while scoped in", "设置开镜时的遮罩样式"}},
        {"Inaccuracy Overlay", {"Displays weapon inaccuracy around the crosshair", "在准星周围显示武器误差范围"}},
        {"Death Notices", {"Customizes the kill feed", "自定义击杀信息"}},
        {"Scoreboard", {"Customizes the information shown on the scoreboard", "自定义计分板显示的信息"}},
        {"Crosshairs", {"Controls crosshair visibility and colors", "设置准星的显示条件和颜色"}},
        {"Windows", {"Configures the watermark, hotkeys, spectators and event logs", "设置水印、快捷键、观察者和事件日志"}},
        {"Removals", {"Selects which visual effects to hide", "选择需要隐藏的视觉效果"}},
        {"Ambience", {"Customizes the lighting and atmosphere for each map", "为每张地图设置光照和环境效果"}},
        {"Hit Marker", {"Displays a marker when a shot hits a player", "命中玩家时显示标记"}},
        {"Bullet Tracers", {"Displays the path of fired bullets", "显示子弹飞行的轨迹"}},
        {"Bullet Impacts", {"Marks the positions where bullets land", "标记子弹的落点"}},
        {"Bunny Hop", {"Automatically jumps while the jump key is held", "按住跳跃键时连续跳跃"}},
        {"Air Strafe", {"Assists with directional movement while in the air", "在空中辅助调整移动方向"}},
        {"Jump Bug", {"Adjusts the timing of a jump on landing", "调整落地时的跳跃时机"}},
        {"Edge Quick Stop", {"Stops movement when approaching an edge", "靠近边缘时停止移动"}},
        {"Standalone Quick Stop", {"Stops movement when movement keys are released", "松开移动键后停止移动"}},
        {"Strafe Assist",
            {"Prioritizes the last pressed direction key when opposite inputs are detected, allowing instant direction changes without manual key releases",
                "同时按下相反方向的按键时，优先使用最后按下的键，无需手动松开即可立即换向"}},
        {"Edge Jump", {"Automatically jumps when leaving an edge", "离开边缘时自动跳跃"}},
        {"Slow Walk", {"Limits your movement speed while active", "启用时限制移动速度"}},
        {"Fast Ladder", {"Adjusts movement speed on ladders", "调整在梯子上的移动速度"}},
        {"Quick Switch", {"Switches back to the previous weapon after a shot", "开火后切换回上一把武器"}},
        {"Super Toss", {"Adjusts the timing of grenade throws", "调整投掷物的出手时机"}},
        {"Knife Bot", {"Selects the available knife attacks", "选择可用的近战攻击方式"}},
        {"Prevent AFK Kick", {"Prevents being kicked for inactivity", "防止因长时间无操作被移出"}},
        {"Hit Sound", {"Plays the selected sound when a shot hits a player", "命中玩家时播放选定的声音"}},
        {"Automatic Purchase",
            {"Selects weapons and equipment to purchase at the start of a round", "选择回合开始时购买的武器和装备"}},
        {"Automatic Grenade Release", {"Configures the conditions for releasing a grenade", "设置松开投掷物的条件"}},
        {"Auto-Accept Matchmaking", {"Automatically accepts a match when one is found", "找到比赛后自动接受"}},
        {"Disable Profanity Filter", {"Shows uncensored chat messages", "显示未过滤的聊天消息"}},
        {"Reveal Enemy Chat", {"Displays messages from the opposing team", "显示对方队伍的消息"}},
        {"Filter Console Output", {"Hides unwanted messages in the console", "隐藏控制台中的无关消息"}},
        {"Filter Chat Messages",
            {"Filters messages in the selected categories from the in-game chat", "在游戏聊天中隐藏选定类别的消息"}},
        {"Log Events", {"Selects which events are displayed in the event log", "选择事件日志中显示的事件"}},
        {"Watermark", {"Displays a customizable watermark", "显示可自定义的水印"}},
        {"Hotkeys", {"Displays the list of active hotkeys", "显示已激活的快捷键列表"}},
        {"Spectators", {"Displays a list of players spectating you", "显示正在观察你的玩家列表"}},
        {"Event Logs", {"Displays recent events in a separate window", "在独立窗口中显示最近的事件"}},
        {"Seed", {"Changes the pattern template used by the selected finish", "调整当前皮肤的图案模板"}},
        {"StatTrak", {"Selects how the StatTrak counter is displayed", "选择 StatTrak 计数器的显示方式"}},
        {"In Air", {"Applies quick stop while airborne", "在空中使用快速停止"}},
        {"Max Distance", {"Maximum distance from the starting position", "设置与起始位置的最远距离"}},
        {"Retreat Mode", {"Selects which events trigger a return to the starting position", "选择触发撤回的事件"}},
        {"Jump on Retreat", {"Selects when to jump on the way back", "选择撤回途中跳跃的条件"}},
        {"Allow Movement", {"Allows manual movement during a retreat", "在撤回途中允许手动移动"}},
        {"Disable on Use", {"Disables Anti Aim while interacting with an object", "与物体交互时关闭角度功能"}},
        {"Fast Weapon Switch", {"Changes how Anti Aim behaves when switching weapons", "设置切换武器时的角度行为"}},
        {"Avoid Backstab", {"Adjusts the direction when a knife threat is nearby", "附近出现近战威胁时调整方向"}},
        {"Auto Adjust", {"Adjusts the horizontal angle automatically", "自动调整水平角度"}},
        {"Offset", {"Changes the angle relative to the selected base", "调整相对于基准方向的角度"}},
        {"Jitter", {"Alternates between horizontal angles", "交替改变水平角度"}},
        {"Base", {"Selects the reference direction for the angle", "选择角度的参考方向"}},
        {"Disablers", {"Selects the conditions that disable the effect", "选择停用该效果的条件"}},
        {"Spin", {"Continuously rotates the horizontal angle", "持续旋转水平角度"}},
        {"Penetration Limit", {"Maximum number of surfaces a shot may pass through", "设置射击允许穿过的最大表面数"}},
        {"Smoke Threshold", {"Sets the maximum smoke density allowed for target selection", "设置选择目标时允许的最大烟雾浓度"}},
        {"Flash Threshold", {"Sets how much of the flash effect is tolerated", "设置闪光效果的允许强度"}},
        {"Prefer Center", {"Prioritizes the center of the selected hitboxes", "优先选择指定部位的中心"}},
        {"Force Center", {"Only considers the center of the selected hitboxes", "仅考虑指定部位的中心"}},
        {"First Bullet Delay", {"Delays the first shot while aim is adjusting", "瞄准调整期间延迟第一发射击"}},
        {"Curve Factor", {"Adjusts the curvature of the aim path", "调整瞄准轨迹的弯曲程度"}},
        {"Easing Out", {"Slows the adjustment as the crosshair approaches the target", "准星接近目标时减慢调整速度"}},
        {"Start Bullet", {"Selects the first shot for recoil compensation", "选择从第几发开始补偿后坐力"}},
        {"Vertical", {"Adjusts vertical recoil compensation", "调整垂直方向的后坐力补偿"}},
        {"Horizontal", {"Adjusts horizontal recoil compensation", "调整水平方向的后坐力补偿"}},
        {"Dampening", {"Smooths changes in recoil compensation", "使后坐力补偿的变化更平滑"}},
        {"Automatic Unzoom", {"Exits the scope after firing", "开火后自动取消开镜"}},
        {"Full Stop", {"Requires movement to stop completely", "要求移动完全停止"}},
        {"Ignore Spread", {"Excludes weapon spread from the hit chance calculation", "计算命中率时忽略武器散布"}},
        {"Capture Delay", {"Time a target must remain under the crosshair", "目标需持续位于准星下的时间"}},
        {"Target", {"Marks the currently selected target", "标记当前选中的目标"}},
        {"Recoil", {"Displays a recoil indicator", "显示后坐力指示器"}},
        {"Velocity", {"Displays movement speed and state", "显示移动速度与状态"}},
        {"Speed", {"Displays the current movement speed", "显示当前移动速度"}},
        {"Jump", {"Marks the speed at takeoff", "标记起跳时的速度"}},
        {"Ground", {"Marks movement on the ground", "标记地面移动状态"}},
        {"Interval", {"Time between consecutive shots", "连续射击的间隔时间"}},
        {"Crosshair Recovery", {"Returns the crosshair after recoil subsides", "后坐力消退后恢复准星位置"}},
        {"Bounding Box", {"Draws a box around the model", "在模型周围绘制外框"}},
        {"Name", {"Displays the player name", "显示玩家名称"}},
        {"Distance", {"Displays the distance to the object", "显示与对象之间的距离"}},
        {"Health Bar", {"Displays the remaining health as a bar", "使用条形图显示剩余生命值"}},
        {"Ammo Bar", {"Displays the amount of ammunition left in the magazine", "显示弹匣中的剩余弹药"}},
        {"Skeleton", {"Draws the joints and bones of the player model", "显示玩家模型的关节和骨骼"}},
        {"Font", {"Selects the font used for this label", "选择此标签使用的字体"}},
        {"Case", {"Changes the capitalization of the text", "设置文字的大小写"}},
        {"Draw Avatar", {"Displays an avatar beside the name", "在名称旁边显示头像"}},
        {"Mode", {"Selects how this item is displayed", "选择此项目的显示方式"}},
        {"Background", {"Draws a background behind the indicator", "在指示器后绘制背景"}},
        {"Shadow", {"Adds a shadow to improve contrast", "添加阴影以增强对比度"}},
        {"Format", {"Selects how the value is displayed", "选择数值的显示格式"}},
        {"Expected Damage", {"Selects which damage estimates to show on the health bar", "选择生命条上显示的预估伤害"}},
        {"Text", {"Displays a text label for the object", "显示对象的文字标签"}},
        {"Icon", {"Displays an icon for the object", "显示对象的图标"}},
        {"Readiness Bar", {"Displays when the weapon is ready to fire again", "显示武器再次就绪的时间"}},
        {"Defuser", {"Displays the defuse kit icon", "显示拆弹器图标"}},
        {"Taser", {"Shows the taser in the weapon list", "在武器列表中显示电击枪"}},
        {"Inverted", {"Flips the icon horizontally", "将图标水平翻转"}},
        {"Selection", {"Selects which equipment appears in the weapon list", "选择武器列表显示的装备"}},
        {"First Row", {"Selects which equipment appears on the first row", "选择首行显示的装备"}},
        {"Dimming", {"Selects when to dim the weapon icon", "选择武器图标变暗的时机"}},
        {"Ammo Clip Rect", {"Shows the ammunition bar below the weapon icon", "在武器图标下方显示弹药条"}},
        {"Show Numbers on Low Ammo", {"Displays the number of rounds when ammunition is low", "弹药不足时显示剩余数量"}},
        {"Show All Grenades", {"Displays every grenade in the loadout", "显示装备的所有投掷物"}},
        {"Pin Pulled", {"Sets the indicator color when the pin has been pulled", "设置拔出保险销后的指示器颜色"}},
        {"In-Hand Color", {"Changes the color of the equipped weapon", "设置手持武器的颜色"}},
        {"Scale together", {"Resizes all items together when changing their scale", "调整大小时同步缩放全部项目"}},
        {"Overlay", {"Applies a second material over the model", "在模型上叠加第二层材质"}},
        {"Arms", {"Selects the material for the arms", "选择手臂的材质"}},
        {"Gloves", {"Selects the material for the gloves", "选择手套的材质"}},
        {"Keychain", {"Selects the material for the weapon charm", "选择武器挂件的材质"}},
        {"Colorize StatTrak", {"Changes the color of the StatTrak counter", "设置 StatTrak 计数器颜色"}},
        {"While Scoped", {"Selects when to make the model transparent while scoped", "选择开镜时使模型透明的条件"}},
        {"Held Grenade", {"Makes the model transparent while holding a grenade", "手持投掷物时使模型透明"}},
        {"Close to Wall", {"Makes the model transparent near a wall", "靠近墙壁时使模型透明"}},
        {"Teammates in View", {"Makes the model transparent when it obscures a teammate", "遮挡队友时使模型透明"}},
        {"Override FOV", {"Uses a custom field of view", "使用自定义视野范围"}},
        {"Override Aspect Ratio", {"Uses a custom aspect ratio", "使用自定义宽高比"}},
        {"Scaling", {"Selects the direction in which the view is stretched", "选择画面的拉伸方向"}},
        {"Disable Landing Bob", {"Removes camera movement when landing", "移除落地时的镜头晃动"}},
        {"Scale (x1)", {"Adjusts the field of view at the first zoom level", "调整一级开镜时的视野范围"}},
        {"Scale (x2)", {"Adjusts the field of view at the second zoom level", "调整二级开镜时的视野范围"}},
        {"Instant Scope", {"Skips the zoom transition when scoping in", "开镜时跳过缩放过渡动画"}},
        {"Show Viewmodel", {"Keeps the first-person model visible while scoped", "开镜时保留第一人称模型"}},
        {"Force Viewmodel FOV", {"Keeps the same viewmodel field of view while scoped", "开镜时保持第一人称模型的视野范围不变"}},
        {"Thickness", {"Sets the thickness of each line", "设置线条的粗细"}},
        {"Length", {"Sets the length of each line", "设置线条的长度"}},
        {"Gap", {"Sets the distance from the center to the start of each line", "设置中心到线条起点的距离"}},
        {"Fade Edges", {"Gradually fades the ends of the lines", "使线条末端逐渐淡出"}},
        {"Easing", {"Selects how the speed changes during the animation", "选择动画的速度变化曲线"}},
        {"Override Position", {"Sets a custom position for the first-person model", "自定义第一人称模型的位置"}},
        {"X", {"Moves the viewmodel left or right", "向左或向右移动第一人称模型"}},
        {"Y", {"Moves the viewmodel closer or farther away", "前后移动第一人称模型"}},
        {"Z", {"Moves the viewmodel up or down", "向上或向下移动第一人称模型"}},
        {"Override Angles", {"Sets a custom rotation for the first-person model", "自定义第一人称模型的旋转角度"}},
        {"Roll", {"Rotates the viewmodel around the viewing axis", "绕视线方向旋转第一人称模型"}},
        {"Override Modifiers", {"Adjusts how the viewmodel moves with the player", "调整第一人称模型随人物移动的幅度"}},
        {"Bobbing", {"Adjusts the bobbing motion while walking", "调整行走时的晃动幅度"}},
        {"Rotation Sway", {"Adjusts how far the weapon sways when turning", "调整转身时武器的摇摆幅度"}},
        {"Velocity Sway", {"Adjusts weapon sway caused by movement", "调整移动时武器的摆动幅度"}},
        {"In Air Offset", {"Adjusts the weapon position while airborne", "调整腾空时的武器位置"}},
        {"Lower Weapon", {"Adjusts how far the weapon is lowered", "调整武器放低的幅度"}},
        {"Ladder Bob", {"Adjusts weapon movement on ladders", "调整爬梯时武器的晃动幅度"}},
        {"Reduce Motion", {"Reduces the amount of animation", "减小动画的移动幅度"}},
        {"Force Third Person", {"Moves the camera behind the player", "将镜头移至玩家身后"}},
        {"Disable Overhead", {"Selects whose overhead indicators to hide", "选择要隐藏哪些玩家的头顶信息"}},
        {"Duration", {"Sets how long the effect lasts", "设置效果的持续时间"}},
        {"Return Duration", {"Time required to return to the original perspective", "设置返回原视角的过渡时间"}},
        {"Bomb Defused", {"Sets the indicator color after the bomb has been defused", "设置炸弹拆除后的指示器颜色"}},
        {"Colorize Effects", {"Changes the color of the object's visual effects", "调整对象特效的颜色"}},
        {"Bomb Indicator", {"Displays an indicator for the planted bomb", "显示已安放炸弹的指示器"}},
        {"Defuse Indicator", {"Displays the progress of a bomb defusal", "显示拆弹进度"}},
        {"Rescue Indicator", {"Displays the progress of a hostage rescue", "显示营救人质的进度"}},
        {"Progress Bar", {"Displays progress as a bar", "以条形图显示当前进度"}},
        {"Time Remaining", {"Displays the time remaining until detonation", "显示距离爆炸的剩余时间"}},
        {"Damage", {"Displays the estimated damage from the explosion", "显示预计爆炸伤害"}},
        {"Ammo", {"Shows the ammunition left in the dropped weapon", "显示掉落武器的剩余弹药"}},
        {"Smoke Radius", {"Outlines the area covered by smoke", "标记烟雾覆盖的区域"}},
        {"Inferno Radius", {"Outlines the area covered by fire", "标记火焰覆盖的区域"}},
        {"Projectile Inferno Radius", {"Shows the expected area of fire before impact", "在投掷物着地前标记预计燃烧范围"}},
        {"Colorize Molotov", {"Changes the color of Molotov flames", "自定义燃烧瓶火焰颜色"}},
        {"Colorize Explosion", {"Changes the color of grenade explosions", "自定义手雷爆炸颜色"}},
        {"Effects", {"Changes the appearance of grenade effects", "调整投掷物特效的外观"}},
        {"Trajectory", {"Displays the path of a thrown grenade", "显示投掷物的飞行轨迹"}},
        {"Points Thickness", {"Sets the size of points along the trajectory", "设置轨迹上的点的大小"}},
        {"Shimmer", {"Selects which trajectories shimmer", "选择要添加微光的轨迹"}},
        {"Thrown Grenades", {"Keeps the trajectory visible after release", "投出后继续显示轨迹"}},
        {"Precise Trajectory", {"Displays a more detailed grenade trajectory", "显示更精细的投掷物轨迹"}},
        {"Shape", {"Selects the shape of the indicator", "选择指示器的形状"}},
        {"Line Opacity", {"Sets the opacity of the line", "设置线条的不透明度"}},
        {"Fill Opacity", {"Sets the opacity inside the outline", "设置轮廓内的填充不透明度"}},
        {"Line", {"Draws the predicted trajectory as a line", "以线条绘制预计轨迹"}},
        {"Bounces", {"Marks the points where a grenade bounces", "标记投掷物的反弹位置"}},
        {"Landing Point", {"Marks the predicted landing point", "标记预计落点"}},
        {"Line Style", {"Changes the appearance of the line", "选择线条的样式"}},
        {"Marker Shape", {"Selects the shape of trajectory markers", "选择轨迹标记的形状"}},
        {"Preserve", {"Keeps death notices visible for longer", "延长击杀信息的显示时间"}},
        {"Max Entries", {"Limits the number of visible entries", "限制同时显示的条目数"}},
        {"Highlight", {"Highlights your own death notices", "高亮显示与自己有关的击杀信息"}},
        {"Display Avatar", {"Shows the profile picture next to the name", "在名称旁边显示头像"}},
        {"Names", {"Selects the format used for player names", "选择玩家名称的显示格式"}},
        {"Avatars", {"Shows player avatars on the scoreboard", "在计分板上显示玩家头像"}},
        {"Ranks", {"Shows player ranks on the scoreboard", "在计分板上显示玩家段位"}},
        {"Team Colors", {"Changes the colors used for each team", "调整两支队伍的显示颜色"}},
        {"Order", {"Selects the order of rows on the scoreboard", "选择计分板行的排列顺序"}},
        {"Highlight Row", {"Highlights your own row on the scoreboard", "在计分板上高亮自己所在的行"}},
        {"Teammates", {"Sets the color used for teammates", "设置队友的显示颜色"}},
        {"Enemies", {"Sets the color used for opponents", "设置敌方的显示颜色"}},
        {"Local Player", {"Sets the color used for your own name", "设置自己名称的显示颜色"}},
        {"Style", {"Changes the appearance of the indicator", "选择指示器的样式"}},
        {"Center Dot", {"Draws a dot in the middle of the crosshair", "在准星中心绘制圆点"}},
        {"Outline", {"Draws an outline around the crosshair", "在准星周围绘制轮廓"}},
        {"Line Color", {"Changes the color of the crosshair lines", "设置准星线条的颜色"}},
        {"Size", {"Sets the size of the indicator", "设置指示器的大小"}},
        {"Opacity", {"Sets the opacity of the indicator", "设置指示器的不透明度"}},
        {"Position", {"Selects where the indicator is displayed", "选择指示器的显示位置"}},
        {"Density", {"Adjusts the spacing between items in the watermark", "调整水印项目之间的间距"}},
        {"Additional Colors", {"Changes the secondary colors used in the watermark", "设置水印使用的辅助颜色"}},
        {"CPU Core Colors", {"Selects the colors for low and high CPU core usage", "设置处理器各核心在低负载和高负载时的颜色"}},
        {"Show FPS Instability", {"Highlights fluctuations in frame rate", "突出显示帧率波动"}},
        {"Show Max CPU Load", {"Shows the maximum load across CPU cores", "显示各处理器核心中的最高负载"}},
        {"Show Max CPU Frequency", {"Shows the highest CPU core frequency", "显示处理器核心的最高频率"}},
        {"FPS Statistics", {"Selects the frame rate statistics shown in the watermark", "选择水印显示的帧率统计项"}},
        {"RAM Details", {"Selects how memory usage is displayed", "选择内存占用的显示方式"}},
        {"Prediction Units", {"Selects the unit used to display prediction lead", "选择预测提前量的显示单位"}},
        {"Right-Aligned", {"Aligns hotkey entries to the right", "将快捷键列表项右对齐"}},
        {"Dynamic Header", {"Changes the header to reflect the active hotkeys", "根据激活的快捷键动态调整标题"}},
        {"Hide Icons", {"Hides the icon beside each event", "隐藏事件旁的图标"}},
        {"Background Opacity", {"Sets the opacity of the background", "设置背景的不透明度"}},
        {"Hit Chance Override", {"Displays an indicator for the hit chance override", "显示命中率覆盖指示器"}},
        {"Min Damage Override", {"Displays an indicator for the minimum damage override", "显示最低伤害覆盖指示器"}},
        {"Slowdown", {"Displays the movement slowdown indicator", "显示移动减速指示器"}},
        {"Display Value", {"Shows the current value next to the indicator", "在指示器旁显示当前数值"}},
        {"Hide If Restricted", {"Hides the indicator when the feature is restricted", "功能受限时隐藏指示器"}},
        {"Show Only on Fail", {"Shows the indicator only when the action fails", "仅在操作失败时显示指示器"}},
        {"Gravity", {"Changes how strongly gravity affects ragdolls", "调整重力对布娃娃模型的影响"}},
        {"Friction", {"Changes how quickly ragdolls slow down", "调整布娃娃模型减速的快慢"}},
        {"Lines", {"Shows the lines of the hit marker", "显示命中标记的线条"}},
        {"Transition", {"Selects how the hit marker appears and disappears", "选择命中标记的显示和消失效果"}},
        {"Local", {"Shows tracers for your shots", "显示自己射击的弹道"}},
        {"Enemy", {"Shows tracers for enemy shots", "显示敌方射击的弹道"}},
        {"Ally", {"Shows tracers for teammate shots", "显示队友射击的弹道"}},
        {"Width", {"Sets the width of the tracer", "设置弹道的宽度"}},
        {"Lifetime", {"Sets how long each tracer remains visible", "设置每条弹道的显示时长"}},
        {"Fade Out", {"Gradually reduces opacity before the tracer disappears", "弹道消失前逐渐降低不透明度"}},
        {"Client", {"Marks impacts predicted by the client", "标记客户端预测的弹着点"}},
        {"Server", {"Marks impacts reported by the server", "标记服务器报告的弹着点"}},
        {"Nightmode", {"Darkens the scene using the selected color", "使用选定颜色使场景变暗"}},
        {"Fullbright", {"Applies uniform lighting to the scene", "为场景应用均匀照明"}},
        {"Exposure", {"Adjusts the brightness of the scene", "调整场景亮度"}},
        {"Sunlight", {"Changes the direction and color of sunlight", "改变阳光的方向和颜色"}},
        {"Sky", {"Selects the sky and its tint", "选择天空及其色调"}},
        {"Fog", {"Adjusts the color and density of the fog", "调整雾的颜色和浓度"}},
        {"Bloom", {"Adds a soft glow around bright areas", "在明亮区域周围添加柔和光晕"}},
        {"Vignette", {"Darkens the edges of the screen", "使屏幕边缘变暗"}},
        {"Local Contrast", {"Adjusts contrast between neighboring areas", "调整相邻区域之间的对比度"}},
        {"Color Correction", {"Adjusts the color balance and tone of the scene", "调整场景的色彩平衡与色调"}},
        {"Depth of Field", {"Blurs objects outside the selected focus range", "模糊选定对焦范围之外的对象"}},
        {"Weather", {"Adjusts wind, rain, snow and other weather effects", "调整风、雨、雪等天气效果"}},
        {"Adaptation", {"Selects how exposure reacts to changes in brightness", "选择曝光对亮度变化的响应方式"}},
        {"Compensation", {"Brightens or darkens the exposure", "提高或降低曝光"}},
        {"Strength", {"Adjusts the intensity of the effect", "调整效果强度"}},
        {"Screen Strength", {"Adjusts the contribution of bloom to the final image", "调整泛光对最终画面的影响"}},
        {"Blur Strength", {"Controls the spread of the blur", "调整模糊扩散的强度"}},
        {"Threshold", {"Minimum brightness required to produce bloom", "设置产生泛光所需的最低亮度"}},
        {"Threshold Width", {"Softens the transition around the brightness threshold", "平滑亮度阈值附近的过渡"}},
        {"Edge Strength", {"Adjusts the amount of contrast applied to edges", "调整边缘的对比度"}},
        {"Vignette Start", {"Sets where the vignette begins", "设置暗角的起始位置"}},
        {"Vignette End", {"Sets where the vignette reaches full strength", "设置暗角达到最大强度的位置"}},
        {"Vignette Blur", {"Softens the boundary of the vignette", "柔化暗角边界"}},
        {"Tone Curve", {"Selects the curve used to map brightness levels", "选择用于映射亮度的曲线"}},
        {"Contrast", {"Adjusts the difference between light and dark tones", "调整明暗区域之间的差异"}},
        {"Highlights", {"Adjusts the brightest areas of the scene", "调整场景中的明亮区域"}},
        {"Shadows", {"Adjusts the darkest areas of the scene", "调整场景中的阴影区域"}},
        {"Saturation", {"Adjusts the intensity of all colors", "调整全部颜色的饱和度"}},
        {"Vibrance", {"Adjusts the intensity of less saturated colors", "调整低饱和度颜色的鲜艳程度"}},
        {"Temperature", {"Shifts the image towards warmer or cooler tones", "调整画面的冷暖色调"}},
        {"Tint", {"Shifts the balance between green and magenta", "调整绿色与洋红色之间的平衡"}},
        {"Grayscale", {"Removes color from the image", "将画面转换为灰度"}},
        {"Quality", {"Selects the quality of the blur", "选择模糊效果的质量"}},
        {"Focus Distance", {"Sets the distance at which objects are in focus", "设置对焦的距离"}},
        {"Focus Range", {"Sets the range of distances that remain sharp", "设置保持清晰的距离范围"}},
        {"Wind", {"Changes the direction and strength of the wind", "调整风向和风力"}},
        {"Model Wetness", {"Controls the wet appearance of surfaces", "调整物体表面的潮湿效果"}},
        {"Thunder", {"Enables thunder and lightning effects", "启用雷电效果"}},
        {"Rain", {"Adds rain to the scene", "为场景添加降雨效果"}},
        {"Snow", {"Adds snow to the scene", "为场景添加降雪效果"}},
        {"Direction", {"Sets the direction of the wind", "设置风向"}},
        {"Particle Strength", {"Controls how strongly particles react to wind", "设置风对粒子的影响强度"}},
        {"Particle Turbulence", {"Adds variation to particle movement", "增加粒子移动的随机变化"}},
        {"Maximum Tilt", {"Limits how far particles tilt in the wind", "限制粒子随风倾斜的最大角度"}},
        {"Rain Strength", {"Controls the intensity of rainfall", "调整降雨强度"}},
        {"Wetness Coverage", {"Adjusts the area covered by the wetness effect", "调整潮湿效果的覆盖范围"}},
        {"Wetness Drying", {"Adjusts how quickly wet surfaces dry", "调整潮湿表面的干燥速度"}},
        {"Ignore Sky Exposure", {"Applies wetness to surfaces even when they are sheltered", "对有遮挡的表面也应用潮湿效果"}},
        {"Avoid Collisions", {"Adjusts movement near obstacles", "靠近障碍物时调整移动"}},
        {"View Angles", {"Uses the viewing direction as a movement reference", "使用视角朝向作为移动参考"}},
        {"Movement Keys", {"Uses directional key input as a movement reference", "使用方向键输入作为移动参考"}},
        {"Only While Holding Jump", {"Activates only while the jump key is held", "仅在按住跳跃键时激活"}},
        {"Stop on Shift Key", {"Stops strafing while Shift is held", "按住 Shift 时停止空中移动辅助"}},
        {"Stop on Key Release", {"Stops strafing when movement keys are released", "松开移动键时停止空中移动辅助"}},
        {"Subticks", {"Sets how often movement is adjusted within each tick", "设置每个时间步内调整移动的频率"}},
        {"Turn Speed", {"Limits how quickly the movement direction changes", "限制移动方向改变的速度"}},
        {"Corner Distance", {"Sets the distance at which corners affect movement", "设置转角开始影响移动的距离"}},
        {"Wall Slide", {"Adjusts movement parallel to nearby walls", "调整沿墙方向的移动"}},
        {"High Jump", {"Changes the height of the jump", "调整跳跃高度"}},
        {"Ramp Boost", {"Adjusts movement when landing on a ramp", "调整落在斜坡上时的移动"}},
        {"No Land Penalty", {"Prevents movement slowdown after landing", "避免落地后的移动减速"}},
        {"No Fall Damage", {"Enables fall damage prevention", "启用跌落伤害防护"}},
        {"Swing", {"Allows the primary knife attack", "允许使用近战武器的主要攻击方式"}},
        {"Stab", {"Allows the secondary knife attack", "允许使用近战武器的次要攻击方式"}},
        {"Primary", {"Selects the primary weapon to purchase", "选择要购买的主武器"}},
        {"Secondary", {"Selects the secondary weapon to purchase", "选择要购买的副武器"}},
        {"Items", {"Selects the equipment and grenades to purchase", "选择要购买的装备与投掷物"}},
        {"Minimum Damage", {"Sets the required minimum grenade damage", "设置投掷物所需的最低伤害"}},
        {"Molotov Distance Threshold", {"Sets the distance threshold for incendiary grenades", "设置燃烧弹的距离阈值"}},
        {"Pin Pulled Only", {"Applies only after the pin has been pulled", "仅在拔出保险销后生效"}},
        {"Color", {"Changes the color of the indicator", "设置指示器的颜色"}},
        {"Value", {"Sets the intensity of the selected effect", "调整选定效果的强度"}},
        {"Unarmored", {"Marks players without armor or a helmet", "标记没有护甲或头盔的玩家"}},
        {"Blind", {"Marks players affected by a flashbang", "标记受到闪光弹影响的玩家"}},
        {"Scoped", {"Marks players who are using a scope", "标记正在开镜的玩家"}},
        {"Reload", {"Marks players who are reloading", "标记正在换弹的玩家"}},
        {"Immunity", {"Indicates when a player has spawn protection", "显示玩家是否处于出生保护状态"}},
        {"Slowed", {"Marks players whose movement is slowed", "标记移动速度受到限制的玩家"}},
        {"Vulnerable", {"Marks players who cannot fire immediately", "标记无法立即开火的玩家"}},
        {"Hostage", {"Marks players carrying a hostage", "标记正在携带人质的玩家"}},
        {"Defuse", {"Marks players who are defusing the bomb", "标记正在拆弹的玩家"}},
        {"Money", {"Displays the player's current balance", "显示玩家的当前金钱"}},
        {"Order Priority", {"Displays the player's priority in the target order", "显示玩家在目标选择中的优先级"}},
        {"Delay", {"Displays the player's delay indicator", "显示玩家的延迟指示器"}},
        {"Team Intro", {"Skips the team introduction", "跳过队伍入场动画"}},
        {"HUD Panorama Dots", {"Hides the dots in the Panorama interface", "隐藏 Panorama 界面中的点状装饰"}},
        {"HUD Bottom Gradient", {"Removes the gradient at the bottom of the HUD", "移除界面底部渐变"}},
        {"HUD Damage Indicator", {"Hides the damage direction indicator", "隐藏受伤方向指示器"}},
        {"HUD Server Advertisements", {"Hides server advertisements on the HUD", "隐藏界面中的服务器广告"}},
        {"Flashbang Effect", {"Reduces the visual effect of flashbangs", "减弱闪光弹的画面效果"}},
        {"Smoke Rendering", {"Hides the smoke effect", "隐藏烟雾效果"}},
        {"First Person Legs", {"Hides your legs in first person", "隐藏第一人称视角下的腿部"}},
        {"Carried Hostage", {"Hides the model of the hostage you are carrying", "隐藏自己携带的人质模型"}},
        {"Post Processing", {"Disables post-processing effects", "禁用后期处理效果"}},
        {"Water Effects", {"Removes water effects", "移除水面效果"}},
        {"Blood Effects", {"Removes blood effects", "移除血迹效果"}},
        {"Decals", {"Hides decals on surfaces", "隐藏物体表面贴花"}},
        {"Overlay Transparency", {"Sets the transparency of the night mode overlay", "设置夜间模式覆盖层的透明度"}},
        {"Colorize Props", {"Applies the selected color to objects in the scene", "为场景中的物体应用选定颜色"}},
        {"Method", {"Selects how the chosen color affects sunlight", "选择所选颜色影响阳光的方式"}},
        {"Override Rotation", {"Overrides the map's sunlight direction", "自定义地图中的阳光方向"}},
        {"Volumetric Brightness", {"Sets the brightness of volumetric lighting", "设置体积光亮度"}},
        {"Skybox", {"Selects the sky texture for this map", "选择当前地图的天空纹理"}},
        {"Exponent", {"Controls how quickly fog density increases with distance", "控制雾的浓度随距离增加的速度"}},
        {"Override Skybox Fog", {"Overrides the fog applied to the skybox", "自定义天空盒雾效"}},
        {"Override Fog Height", {"Overrides the height of the fog layer", "自定义雾层高度"}},
        {"Radius", {"Adjusts the size of the clear area in the center", "设置中心清晰区域的大小"}},
        {"Roundness", {"Changes the shape of the vignette", "设置暗角形状"}},
        {"Feather", {"Softens the transition at the edge of the vignette", "柔化暗角边缘的过渡"}},
        {"Viewmodel Sunlight", {"Removes sunlight from the first-person model", "移除第一人称模型上的阳光"}},
        {"Barnlights", {"Disables spotlights in the scene", "禁用场景中的聚光灯"}},
        {"Baked Shadows", {"Removes shadows stored in the map", "移除地图预先烘焙的阴影"}},
        {"Dynamic Shadows", {"Removes shadows cast by moving objects", "移除移动物体投射的阴影"}},
        {"2D Skybox", {"Hides the sky texture", "隐藏天空纹理"}},
        {"3D Skybox", {"Hides distant scenery in the skybox", "隐藏天空盒中的远景"}},
        {"Cable Particles", {"Removes particle effects from cables", "移除电缆粒子效果"}},
        {"Wear", {"Sets the amount of wear on the finish", "设置皮肤的磨损程度"}},
        {"Cloth Physics", {"Simulates movement of the character's clothing", "模拟角色衣物的运动"}},
        {"Remove Sleeves", {"Hides sleeves on the first-person model", "隐藏第一人称模型的衣袖"}},
    };

    auto itEntry = mHints.find(oField.sLabel);

    return itEntry == mHints.end() ? SControlDescription{} : itEntry->second;
}

void CItems::Describe(SBox rcAnchor, const SSetting &oSetting, bool bCompact)
{
    if ((oHost.bActive && !oHost.bSearch) || !oNumberEdit.sKey.empty() || !oHost.sDrag.empty() || !oHost.sCapture.empty() ||
        oSetting.sKey.starts_with("@"))
        return;

    oHost.sHintBody.clear();

    bool bChinese = oHost.Effective("$Language") != 0;
    SControlDescription oHint = SControlDescription::Explain(oSetting);

    // An explicitly empty description marks a reference row with no tooltip.
    // A null description still falls back to the control's choices or range.
    if (oHint.pszEnglish && !*oHint.pszEnglish)
        return;

    vMeasuredHint = bChinese ? ImVec2{} : ImVec2(float(oHint.iWidth), float(oHint.iHeight));

    if (oHint.pszEnglish)
        oHost.sHintBody = bChinese ? oHint.pszChinese : oHint.pszEnglish;
    else if (oSetting.eType == Slider)
        oHost.sHintBody = Display(oSetting, oSetting.iMin) + " – " + Display(oSetting, oSetting.iMax);
    else if (oSetting.eType == Multi || oSetting.eType == Single)
    {
        for (const auto &sChoice : oSetting.vChoices)
        {
            if (!oHost.sHintBody.empty())
                oHost.sHintBody += bChinese ? "、" : ", ";

            oHost.sHintBody += bChinese ? CLanguage::Text(sChoice) : sChoice;
        }
    }
    else if (oSetting.eType == Arrow)
        oHost.sHintBody = bChinese ? "打开更多设置" : "Opens additional settings";
    else if (oSetting.eType == Swatch)
        oHost.sHintBody = Display(oSetting, Value(oSetting));
    else
        oHost.sHintBody = bChinese ? CLanguage::Text(Display(oSetting, Value(oSetting))) : Display(oSetting, Value(oSetting));

    if (bCompact)
    {
        auto rcBounds = oHost.vPopups.empty() ? rcAnchor : oHost.vPopups.back().rcBounds;

        oHost.rcGuideBox = {rcBounds.fX, rcAnchor.fY, rcBounds.fWidth, rcAnchor.fHeight};
        oHost.sGuideTitle = oSetting.sLabel;
    }
    else
    {
        oHost.rcHintBox = rcAnchor;
        oHost.sHint = oSetting.sLabel;
    }
}

SBox CItems::HintBounds(SBox rcAnchor, float fWidth, float fHeight, float fGap) const
{
    const float fLeft = 7 - oHost.vOrigin.x, fTop = 7 - oHost.vOrigin.y;
    float fX = rcAnchor.Right() + fGap;

    if (fX + fWidth > oHost.vPopupLimit.x - 7)
        fX = rcAnchor.fX - fGap - fWidth;

    fX = clamp(fX, fLeft, std::max(fLeft, oHost.vPopupLimit.x - 7 - fWidth));

    float fY = clamp(rcAnchor.Cy() - fHeight * .5f, fTop, std::max(fTop, oHost.vPopupLimit.y - 7 - fHeight));

    return {roundf(fX), roundf(fY), fWidth, fHeight};
}

void CItems::DrawHints()
{
    auto &sLabel = oHost.sHint;
    auto &rcAnchor = oHost.rcHintBox;

    if (bBarHint)
    {
        float fWidth = std::max(30.f, Width(sLabel, CMenuMetrics::fBubble, oHost.pBold) + 16);
        float fLeft = 5 - oHost.vOrigin.x;
        float fX = clamp(rcAnchor.fX - fWidth * .5f, fLeft, std::max(fLeft, oHost.vPopupLimit.x - 5 - fWidth));
        SBox rcArea{fX, rcAnchor.fY - 46.5f, fWidth, 29};

        if (rcArea.fY < 5 - oHost.vOrigin.y)
            rcArea.fY = rcAnchor.fY + 17.5f;

        oHost.rcHintRegion = rcArea;
        Shadow(rcArea, 8, CColor::Rgb(0, 112), 7);
        Panel(rcArea, 8, CColor::Themed(CColor::Rgb(0x0b0c11, 249), CColor::Rgb(0xf4f4fa, 249)));
        Text(rcArea.Mid(), rcArea.Cy(), sLabel, CTheme::clrWhite, CMenuMetrics::fBubble, .5f, oHost.pBold);
    }

    if (oHost.bUsed || ImGui::IsMouseDown(0) || ImGui::IsMouseDown(1))
        return;

    float fDelay = ImGui::GetCurrentContext()->MouseStationaryTimer;

    if (!oHost.sHintBody.empty())
    {
        if (fDelay < .4f)
            return;

        bool bCompact = !oHost.sGuideTitle.empty();
        const string &sTitle = bCompact ? oHost.sGuideTitle : sLabel;
        auto &sBody = oHost.sHintBody;
        const bool bDamageHint = sTitle == "Min Damage" && (sBody == SControlDescription::oRageMinDamage.pszEnglish ||
                                                               sBody == SControlDescription::oRageMinDamage.pszChinese);
        const bool bPreformatted = sBody.contains('\n') && !oHost.Effective("$Language");
        const bool bMainHint =
            bPreformatted && (sTitle == "Field of View" || sTitle == "Silent Aim" || sTitle == "Automatic Fire" ||
                                 sTitle == "Refine Shot" || sTitle == "Hitboxes" || sTitle == "Delay Shot");
        const bool bMeasured = vMeasuredHint.x > 0;
        const bool bViewHint = sTitle == "Visual Recoil" || bMainHint || bDamageHint || bMeasured;
        const float fPadding = !bPreformatted || bViewHint ? 12.f : 13.f;
        float fWidth = std::min(
            bPreformatted ? 350.f : 330.f,
            ceilf(std::max(Width(sTitle, 22, oHost.pBold), Width(sBody, 22))) + 2 * fPadding);

        // Keep the observed full lines and right inset when fractional font advances round down.
        if (bDamageHint)
            fWidth = 336;
        else if (bMainHint)
        {
            const float fMinimum = sTitle == "Field of View"    ? 321.f
                                   : sTitle == "Silent Aim"     ? 323.f
                                   : sTitle == "Automatic Fire" ? 306.f
                                   : sTitle == "Hitboxes"       ? 259.f
                                   : sTitle == "Delay Shot"     ? 254.f
                                                                : 300.f;

            fWidth = std::max(fWidth, fMinimum);
        }

        // Explicit reference line breaks must survive fractional font advances and DPI scaling.
        if (bMeasured)
            fWidth = vMeasuredHint.x;

        float fWrap = bMeasured ? 0 : (fWidth - 2 * fPadding) * oHost.fScale;
        auto vSize = oHost.pFont->CalcTextSizeA(22 * oHost.fScale, FLT_MAX, fWrap, sBody.c_str());

        // Keep the full 22 px line advance across both paragraph breaks in the long damage hint.
        float fHeight =
            bPreformatted && !bDamageHint ? 53 + roundf(vSize.y / oHost.fScale * 21.5f / 22) : 54 + roundf(vSize.y / oHost.fScale);

        if (bMeasured)
            fHeight = vMeasuredHint.y;

        SBox rcTarget = bCompact ? oHost.rcGuideBox : rcAnchor;
        const bool bViewRow = bViewHint && !bCompact && !oHost.bSearch;
        const bool bMeasuredPanel = bMeasured && bCompact && !oHost.bSearch && !oHost.vPopups.empty();

        if (bViewRow || bMeasuredPanel)
            rcTarget.fY -= 1;

        SBox rcArea = HintBounds(rcTarget, fWidth, fHeight, bCompact && !oHost.vPopups.empty() ? 2.f : bViewRow ? 20.f : 19.f);

        (bCompact ? oHost.rcGuideRegion : oHost.rcHintRegion) = rcArea;
        Shadow(rcArea, 12);
        Panel(rcArea, 12, CColor::Themed(CColor::Rgb(0x15151d, 250), CColor::Rgb(0xf0f0f3, 250)));
        Text(rcArea.fX + fPadding, rcArea.fY + 24, sTitle, CTheme::clrWhite, 22, 0, oHost.pBold, fWidth - 2 * fPadding);

        const auto vTextOrigin = Pos(rcArea.fX + fPadding, rcArea.fY + (bMeasuredPanel ? 35.f : 40.f));
        auto iFirstVertex = oHost.pDraw->VtxBuffer.Size;

        oHost.pDraw->AddText(
            oHost.pFont,
            22 * oHost.fScale,
            vTextOrigin,
            CColor::Alpha(CTheme::clrInk, oHost.fAlpha),
            sBody.c_str(),
            nullptr,
            fWrap);

        if (bMeasured && vSize.x > (fWidth - 2 * fPadding) * oHost.fScale)
        {
            const float fScaleX = (fWidth - 2 * fPadding) * oHost.fScale / vSize.x;

            for (int iVertex = iFirstVertex; iVertex < oHost.pDraw->VtxBuffer.Size; ++iVertex)
            {
                auto &vPosition = oHost.pDraw->VtxBuffer[iVertex].pos;

                vPosition.x = vTextOrigin.x + (vPosition.x - vTextOrigin.x) * fScaleX;
            }
        }
    }
    else if (!bBarHint && !sLabel.empty() && !sLabel.starts_with("ESP/") && fDelay > .35f)
    {
        const bool bVisibility = sLabel == "Display in Hotkey List" && std::ranges::any_of(
                                                                           oHost.vPopups,
                                                                           [](const SPopup &oPopup)
                                                                           {
                                                                               return oPopup.eType == Bind;
                                                                           });

        const float fFontSize = bVisibility ? 22.f : 21.f;
        const float fTextWidth = Width(sLabel, fFontSize);
        float fPreferred = fTextWidth + 24;
        SBox rcTarget = rcAnchor;

        if (bVisibility)
        {
            fPreferred = oHost.Effective("$Language") ? ceilf(fPreferred) : 188.f;
            rcTarget.fY -= .5f; // Align the even-height hint with the 39 px visibility row.
        }

        float fWidth = std::min(oHost.vPopupLimit.x + oHost.vOrigin.x - 16, fPreferred);

        if (sLabel == "Toggle Big Preview" && !oHost.Effective("$Language"))
            fWidth = 170;

        auto rcArea = HintBounds(rcTarget, fWidth, 46, bVisibility ? 10.f : 19.f);

        oHost.rcHintRegion = rcArea;
        Shadow(rcArea, 12);
        Panel(rcArea, 12, CColor::Themed(CColor::Rgb(0x15151d, 250), CColor::Rgb(0xf0f0f3, 250)));

        float fSize = fFontSize * clamp((fWidth - 22) / std::max(1.f, fTextWidth), .85f, 1.f);

        Text(rcArea.Mid(), rcArea.Cy(), sLabel, CTheme::clrInk, fSize, .5f, nullptr, fWidth - 20);
    }
}
