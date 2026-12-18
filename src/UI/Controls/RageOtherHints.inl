    if (key.starts_with("0/") && key.ends_with("/OTHER/History"))
        return {"Manipulates the lag compensation\n"
                "system to shoot at enemies' past\n"
                "positions. Higher settings may impact\n"
                "framerate.",
                "利用延迟补偿系统，向敌人之前的\n"
                "位置射击。设置越高，越可能影响帧率。",
                312, 140};
    if (key.starts_with("0/") && key.ends_with("/OTHER/Delay Shot/Future Ticks")) return {"", ""};
    if (key.starts_with("0/") && key.ends_with("/OTHER/Remove Spread"))
        return {"Eliminates weapon spread when the\n"
                "weapon spread random seed is known\n\n"
                "- \"Seed Check\" checks whether the shot\n"
                "will land in addition to the hit chance\n"
                "requirement\n"
                "- \"Full\" completely removes spread",
                "已知武器散布的随机种子时，\n"
                "消除武器散布。\n\n"
                "- “种子检查”会在满足命中率要求后，\n"
                "额外检查这一枪能否命中。\n"
                "- “完全”会彻底消除散布。",
                325, 206};
    if (key.starts_with("0/") && key.ends_with("/OTHER/Duck Peek Assist"))
        return {"When enabled, crouches until the\n"
                "aimbot can shoot from an uncrouched\n"
                "eye position, provided you have enough\n"
                "stamina to uncrouch quickly",
                "启用后，只要体力足以快速起身，\n"
                "就会保持下蹲，直到瞄准功能能从\n"
                "站立时的视点开火。",
                329, 140};
    if (key.starts_with("0/") && key.ends_with("/OTHER/Quick Peek Assist"))
        return {"Automatically retreats after peeking", "探身后自动返回", 298, 74};
    if (key.starts_with("0/") && key.ends_with("/OTHER/Quick Peek Assist/Color")) return {"", ""};
    if (key.starts_with("0/") && key.ends_with("/OTHER/Quick Peek Assist/Max Distance")) return {"", ""};
    if (key.starts_with("0/") && key.ends_with("/OTHER/Quick Peek Assist/Retreat Mode")) return {"", ""};
    if (key.starts_with("0/") && key.ends_with("/OTHER/Quick Peek Assist/Jump on Retreat")) return {"", ""};
    if (key.starts_with("0/") && key.ends_with("/OTHER/Quick Peek Assist/Allow Movement"))
        return {"Stops retreat when pressing a\nmovement key", "按下移动键时停止返回", 252, 94};
    if (key.starts_with("0/") && key.ends_with("/OTHER/Double Tap"))
        return {"Exploits weapon mechanic flaws to let\n"
                "you fire two shots rapidly regardless of\n"
                "the weapon fire rate",
                "利用武器机制的缺陷，让你不受武器\n"
                "射速限制，快速连开两枪。",
                321, 118};
