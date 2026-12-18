    if (key.starts_with("0/") && key.ends_with("/ANTI AIM/Enabled"))
        return {"Makes it harder for other players to hit\n"
                "you by manipulating your character\n"
                "angles",
                "通过改变角色朝向，让其他玩家\n更难击中你。",
                320, 118};
    if (key.starts_with("0/") && key.ends_with("/ANTI AIM/Suppress Breathing Animations"))
        return {"Suppresses idle breathing animations to\n"
                "maintain consistent hitbox positioning\n"
                "with Anti-Aim",
                "隐藏静止时的呼吸动画，使角度功能\n生效时的命中框位置保持稳定。",
                332, 118};
    if (key.starts_with("0/") && key.ends_with("/ANTI AIM/Leg Movement"))
        return {"Forces a sliding or walking leg animation\nwhen moving",
                "移动时强制使用滑动或行走的腿部动画。",
                335, 96};
    if (key.starts_with("0/") && key.ends_with("/ANTI AIM/Enabled/Disable on Use"))
        return {"Disables Anti-Aim when Use key is\n"
                "pressed, instead of only when\n"
                "interactions are available",
                "按下“使用”键时立即关闭角度功能，\n即使当前没有可交互的物体。",
                283, 115};
    if (key.starts_with("0/") && key.ends_with("/ANTI AIM/Enabled/Fast Weapon Switch"))
        return {"Speeds up weapon switch animation", "加快切换武器的动画。", 303, 70};
    if (key.starts_with("0/") && key.ends_with("/ANTI AIM/Pitch/Pitch"))
        return {"Controls the vertical character angle", "控制角色的俯仰角。", 301, 70};
    if (key.starts_with("0/") && key.ends_with("/ANTI AIM/Yaw/Yaw"))
        return {"Controls horizontal body direction\n\n"
                "- \"At Targets\" sets yaw relative to the\n"
                "angle toward the current threat\n"
                "- \"Local View\" sets yaw relative to the\n"
                "camera",
                "控制身体的水平朝向。\n\n"
                "- “朝向目标”以当前威胁所在的方向\n为基准设置偏航角。\n"
                "- “本地视角”以镜头方向为基准\n设置偏航角。",
                306, 182};
    if (key.starts_with("0/") && key.ends_with("/ANTI AIM/Yaw/Avoid Backstab"))
        return {"Automatically turns you to face enemies\nwith knives", "自动转身面向持刀的敌人。", 330, 92};
    if (key.starts_with("0/") && key.ends_with("/ANTI AIM/Yaw/Auto Adjust"))
        return {"Attempts to hide your head behind your\nbody as much as possible", "尽可能用身体挡住头部。", 330, 92};
    if (key.starts_with("0/") && key.ends_with("/ANTI AIM/Yaw/Offset")) return {"", ""};
    if (key.starts_with("0/") && key.ends_with("/ANTI AIM/Yaw/Jitter"))
        return {"Adds variations to the set angle", "让设定的角度产生变化。", 265, 70};
    if (key.starts_with("0/") && key.ends_with("/ANTI AIM/Yaw/Spin"))
        return {"Continuously rotates yaw at the set\nspeed", "以设定的速度持续旋转偏航角。", 293, 92};
    if (key.starts_with("0/") && key.ends_with("/ANTI AIM/Mouse Override/Hotkey/key"))
        return {"Locks mouse control so you can\n"
                "manually set the desired yaw angle\n"
                "when the cursor is farther from the\n"
                "screen center. Release the key to apply\n"
                "the chosen angles; press again to reset",
                "锁定鼠标控制。将光标移离屏幕中心，\n"
                "即可手动设置偏航角。松开按键应用\n"
                "所选角度，再次按下可重置。",
                323, 160};
    if (key.starts_with("0/") && key.ends_with("/ANTI AIM/Mouse Override/Sensitivity")) return {"", ""};
    if (key.starts_with("0/") && key.ends_with("/ANTI AIM/Mouse Override/Deadzone")) return {"", ""};
    if (key.starts_with("0/") && key.ends_with("/ANTI AIM/Mouse Override/Color")) return {"", ""};
    if (key.starts_with("0/") && key.ends_with("/ANTI AIM/Mouse Override/Style")) return {"", ""};
