namespace
{
constexpr const char *Sounds[] = {"Default",    "Switch",      "Killcard",     "Body Damage", "Body Break",
                                  "Wood Plank", "Coin Pickup", "Rank Neutral", "Level Up",    "Press"};
constexpr const char *SoundMarks[] = {"Profile", "Player", "Skull", "Injured", "Alert"};
constexpr int SoundIcons[] = {0xe063, 0xf007, 0xf54c, 0xf728, 0xf06a};

vector<Setting> SoundSettings(const string &prefix)
{
    constexpr int active[] = {1, 4, -1, 5, 8};
    vector<Setting> rows;
    rows.reserve(std::size(Sounds) * std::size(SoundMarks));
    for (int i = 0; i < int(std::size(Sounds)); ++i)
        for (int j = 0; j < int(std::size(SoundMarks)); ++j)
        {
            auto field = Toggle(string(Sounds[i]) + " · " + SoundMarks[j], active[j] == i);
            field.sKey = prefix + "/" + Sounds[i] + "/" + to_string(j + 1);
            rows.push_back(std::move(field));
        }
    return rows;
}
} // namespace

void CMenu::SoundPanel(Popup &p)
{
    auto controls = CItems::Mark();
    const auto b = p.Bounds;
    const auto id = "sounds/" + p.sKey;
    controls->Text(b.x + 18, b.y + 25, p.iIndex == 2 ? "Built-in Sounds" : p.sTitle, White, 23, 0, pBold);
    controls->Rule(b.x + 2, b.y + 50, b.w - 4);
    auto mode = [&](int index) {
        p.iIndex = p.iIndex == index ? 0 : index;
        Scroll[id] = Motion["scroll" + id] = 0;
    };
    if (controls->Tool(b.x + 242, b.y + 25, 0xf001, p.iIndex == 1 ? "Show all sounds" : "Show selected sounds", p.iIndex == 1 ? Accent : Ink))
        mode(1);
    if (controls->Tool(b.x + 282, b.y + 25, 0xf021, "Refresh list"))
    {
        mode(0);
        Toast("List refreshed");
    }
    if (controls->Tool(b.x + 322, b.y + 25, 0xf07b, "Built-in Sounds", p.iIndex == 2 ? Accent : Ink)) mode(2);
    vector<int> entries;
    for (int i = 0; i < int(std::size(Sounds)); ++i)
    {
        bool assigned = false;
        for (int j = 0; j < 5; ++j)
        {
            auto &field = p.Rows[i * 5 + j];
            Fields[field.sKey] = field;
            assigned |= controls->Value(field) != 0;
        }
        if (p.iIndex != 1 || assigned) entries.push_back(i);
    }
    Box view{b.x + 12, b.y + 57.5f, b.w - 20, 429.5f};
    if (entries.empty()) controls->Text(view.Mid(), view.Cy(), "No sounds selected", Muted, 21, .5f);
    float top = view.y - controls->Scroller(id, view, entries.size() * 54.5f - 6.5f);
    controls->Clip(view);
    for (int i : entries)
    {
        Box row{b.x + 15, top, 320, 48};
        top += 54.5f;
        if (row.Bottom() <= view.y || row.y >= view.Bottom()) continue;
        bool selected = false;
        for (int j = 0; j < 5; ++j)
            selected |= controls->Value(p.Rows[i * 5 + j]) != 0;
        float k = controls->Animate("sound/" + p.Rows[i * 5].sKey, float(selected), 27, float(selected));
        controls->Fill(row, Mix(Field, Alpha(Accent, .12f), k), 11);
        controls->Border(row, 11, Mix(Line, Accent, k));
        if (p.iIndex == 2)
        {
            controls->Text(row.x + 12, row.y + 15, Sounds[i], Ink, 20, 0, nullptr, 148);
            controls->Text(row.x + 12, row.y + 34, "Local sample", Muted, 16);
        }
        else
            controls->Text(row.x + 12, row.Cy(), Sounds[i], Ink, 21.5f, 0, nullptr, 148);
        for (int j = 0; j < 5; ++j)
        {
            auto &field = p.Rows[i * 5 + j];
            Box target{b.x + 180 + 30 * j, row.Cy() - 18, 30, 36};
            bool on = controls->Value(field) != 0;
            float active = controls->Animate("sound-icon/" + field.sKey, float(on), 26, float(on));
            if (controls->Hover(target))
            {
                controls->Fill(target.In(2), Themed(Rgb(0xffffff, 17), Rgb(0x142555, 17)), 7);
                HintBox = target;
                sHint = SoundMarks[j];
            }
            controls->Icon(target.Mid(), target.Cy(), SoundIcons[j], Mix(controls->Hover(target) ? White : Muted, Accent, active), 16);
            RightClick(target, field);
            if (!controls->Click(target)) continue;
            for (int n = 0; n < int(std::size(Sounds)); ++n)
                controls->Base(p.Rows[n * 5 + j]) = n == i && !on;
        }
    }
    controls->EndClip();
}
