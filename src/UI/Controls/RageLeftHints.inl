    if (key.starts_with("0/") && key.ends_with("/MAIN/Limiters/Aim FOV"))
        return {"Angle of view within which aimbot will\naim according to \"Aim Speed\" option",
                "在此视角范围内按“瞄准速度”设定调整瞄准方向", 314, 92};
    if (key.starts_with("0/") && key.ends_with("/MAIN/Limiters/Aim Speed"))
        return {"Maximum rotation per tick", "每个时间步内的最大旋转角度", 228, 70};
    if (key.starts_with("0/") && key.ends_with("/MAIN/Limiters/Reaction Time")) return {"", ""};
    if (key.starts_with("0/") && key.ends_with("/MAIN/Limiters/Kill Delay")) return {"", ""};
    if (key.starts_with("0/") && key.ends_with("/MAIN/Limiters/Max Walls"))
        return {"Maximum number of walls the aimbot\ncan shoot through",
                "瞄准功能允许射穿的最大墙体数", 316, 92};
    if (key.starts_with("0/") && key.ends_with("/MAIN/Limiters/Backtrack")) return {"", ""};
    if (key.starts_with("0/") && key.ends_with("/MAIN/Limiters/Selftrack")) return {"", ""};
    if (key.starts_with("0/") && key.ends_with("/SELECTION/Extrapolation"))
        return {"Attempts to predict enemy positions\n"
                "based on their movement patterns.\n"
                "Value represents an abstract level of\n"
                "aggressiveness for extrapolation. Higher\n"
                "values may potentially cause more\n"
                "misses",
                "根据敌人的移动规律预测其位置。\n"
                "该数值表示外推的激进程度。\n"
                "数值越高，越有可能射偏。",
                335, 184};
    if (key.starts_with("0/") && key.ends_with("/SELECTION/Hit Chance"))
        return {"Minimum hit probability required before\ntaking a shot",
                "开火所需的最低命中率", 333, 96};
    if (key.starts_with("0/") && key.ends_with("/SELECTION/Hit Chance/Force Shot"))
        return {"Uses \"Min. Hit Chance\" instead of the\n"
                "main hit chance when the weapon\n"
                "reaches maximum accuracy in the given\n"
                "state",
                "当武器达到当前状态下的最高精度时，\n"
                "用“最低命中率”替代主命中率设置。",
                330, 136};
    if (key.starts_with("0/") && key.ends_with("/SELECTION/Hit Chance/Min. Hit Chance"))
        return {"Minimum allowed hit probability with \"\nForce Shot\"",
                "“强制开火”允许的最低命中率", 320, 92};
    if (key.starts_with("0/") && key.ends_with("/SELECTION/Quick Stop"))
        return {"Automatically stops player movement\n"
                "for accurate shooting\n\n"
                "- \"In Air\" minimizes horizontal velocity by\n"
                "the time you reach the peak of the jump.\n"
                "Designed for \"jump-scouting\"\n"
                "- \"On Land\" prevents you from\n"
                "bunny-hopping if the aimbot can shoot\n"
                "quickly after landing\n"
                "- \"Between Shots\" stops you even if the\n"
                "weapon is not ready to fire",
                "自动停止移动，提高射击精度。\n\n"
                "- “空中”在跳到最高点时将水平\n"
                "速度降至最低，适合用 SSG 08 跳射。\n"
                "- “落地时”在落地后能迅速开火\n"
                "的情况下阻止连续跳跃。\n"
                "- “射击间隔”即使武器尚未就绪，\n"
                "也会让你停止移动。",
                336, 295};
    if (key.starts_with("0/") && key.ends_with("/SELECTION/Quick Stop/In Air")) return {"", ""};
    if (key.starts_with("0/") && key.ends_with("/SELECTION/Quick Stop/On Land")) return {"", ""};
    if (key.starts_with("0/") && key.ends_with("/SELECTION/Quick Stop/Between Shots")) return {"", ""};
    if (key.starts_with("0/") && key.ends_with("/SELECTION/Quick Scope"))
        return {"Automatically scopes in before shooting\nfor increased accuracy",
                "射击前自动开镜，提高射击精度。", 329, 96};
