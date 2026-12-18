#include "State.h"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <windows.h>
namespace
{
constexpr unsigned MaxPresets = 256;
constexpr unsigned MaxEntries = 50000;
const string DeletedPrefix = "presets/removed/";
const string DraftPrefix = "presets/draft/";
const string CreatedPrefix = "presets/created/", ModifiedPrefix = "presets/modified/";
constexpr char OldWatermarkOrder[] = "0l385641279abcdefghijkm";
constexpr int Opaque(unsigned rgb)
{
    // The serialized ImGui color has red in the least significant byte.
    return int(0xff000000u | RGB(rgb >> 16, rgb >> 8, rgb));
}
bool UpgradeWatermark(CValues &values)
{
    auto marker = values.Text.find("3//MISCELLANEOUS/Windows/Watermark/Items/Order");
    if (marker == values.Text.end() || marker->second != OldWatermarkOrder) return false;
    // Consume the retired order even for a custom palette so a subsequent edit
    // back to the old colors cannot trigger a second migration.
    values.Text.erase(marker);
    const string key = "3//MISCELLANEOUS/Windows/Watermark/Additional Colors";
    auto &colors = values.Numbers;
    auto start = colors.find(key), end = colors.find(key + "1"), background = colors.find(key + "2");
    if ((start != colors.end() && start->second != Opaque(0x96a4ff)) || (end != colors.end() && end->second != Opaque(0xe7eaff)) ||
        (background != colors.end() && background->second != Opaque(0x161822)))
        return true;
    if (start != colors.end()) start->second = Opaque(0xe1a587);
    if (end != colors.end()) end->second = Opaque(0xff3250);
    if (background != colors.end()) colors.erase(background);
    return true;
}
// Legacy profiles used one seven-entry scale selector for all three controls.
int ScaleIndex(bool windows, int old)
{
    if (old <= 0) return windows ? 2 : 0;
    return std::clamp(old - 1, windows ? 0 : 1, 5);
}
void UpgradeBindings(CValues &values)
{
    for (const auto &[id, key] : values.Text)
    {
        if (!id.starts_with("@") || !id.ends_with("/") || (key != "$Windows Scale" && key != "$ESP Scale")) continue;
        auto choices = values.Text.find(id + "choices");
        if (choices == values.Text.end() || choices->second != "Auto|75%|100%|125%|150%|175%|200%") continue;
        const bool windows = key == "$Windows Scale";
        choices->second = windows ? "75%|100%|125%|150%|175%|200%" : "Auto|100%|125%|150%|175%|200%";
        values.N(id + "max") = 5;
        values.N(id + "default") = windows ? 2 : 0;
        auto &value = values.N(id + "value");
        value = ScaleIndex(windows, value);
    }
}
bool ValidName(const string &name)
{
    if (name.empty() || name.size() > 54 || name.front() == ' ' || name.back() == ' ') return false;
    for (unsigned char c : name)
        if (c < 32 || c == '|' || c == '/') return false;
    return true;
}
bool ParseValues(std::istream &in, CValues &v)
{
    size_t a, b;
    if (!(in >> a >> b) || a > MaxEntries || b > MaxEntries) return false;
    string k, s;
    int n;
    for (size_t i = 0; i < a; ++i)
        if (!(in >> std::quoted(k) >> n) || !v.Numbers.emplace(k, n).second) return false;
    for (size_t i = 0; i < b; ++i)
        if (!(in >> std::quoted(k) >> std::quoted(s)) || !v.Text.emplace(k, s).second) return false;
    return true;
}
bool ReadValues(std::istream &in, CValues &v)
{
    if (!ParseValues(in, v)) return false;
    UpgradeBindings(v);
    UpgradeWatermark(v);
    return true;
}
void WriteValues(std::ostream &out, const CValues &v)
{
    if (v.Numbers.size() > MaxEntries || v.Text.size() > MaxEntries) out.setstate(std::ios::failbit);
    out << v.Numbers.size() << ' ' << v.Text.size() << '\n';
    for (auto &[k, n] : v.Numbers)
        out << std::quoted(k) << ' ' << n << '\n';
    for (auto &[k, s] : v.Text)
        out << std::quoted(k) << ' ' << std::quoted(s) << '\n';
}
void UpgradeArchivedWatermarks(CValues &ui)
{
    for (auto &[key, data] : ui.Text)
    {
        if ((!key.starts_with(DraftPrefix) && !key.starts_with(DeletedPrefix)) || !data.contains(OldWatermarkOrder)) continue;
        CValues archived;
        std::istringstream in(data);
        if (!ParseValues(in, archived)) continue;
        in >> std::ws;
        if (in.bad() || !in.eof() || !UpgradeWatermark(archived)) continue;
        std::ostringstream out;
        WriteValues(out, archived);
        if (out) data = std::move(out).str();
    }
}
// While auto-save is off, keep edits separate from the explicitly saved snapshot.
bool RememberDraft(CConfig &c)
{
    if (c.AutoSave() || !c.Presets.contains(c.sPreset) || c.Presets.at(c.sPreset) == c) return true;
    if (c.Ui.Text.size() >= MaxEntries) return false;
    std::ostringstream out;
    WriteValues(out, c);
    if (!out) return false;
    c.Ui.S(DraftPrefix + c.sPreset) = std::move(out).str();
    return true;
}
void ResumeDraft(CConfig &c)
{
    auto draft = c.Ui.Text.find(DraftPrefix + c.sPreset);
    if (draft == c.Ui.Text.end()) return;
    CValues live;
    std::istringstream in(draft->second);
    if (!ReadValues(in, live)) return;
    in >> std::ws;
    if (in.bad() || !in.eof()) return;
    static_cast<CValues &>(c) = std::move(live);
    c.Ui.Text.erase(draft);
}
} // namespace
shared_ptr<CConfig> CConfig::Mark()
{
    static auto p = std::make_shared<CConfig>();
    return p;
}
bool CConfig::AutoSave() const
{
    auto flag = Ui.Numbers.find("presets/autosave");
    return flag != Ui.Numbers.end() && flag->second != 0;
}
void CConfig::AutoSave(bool on)
{
    Checkpoint();
    Ui.N("presets/autosave") = on;
    Flush();
}
void CConfig::Checkpoint()
{
    if (!AutoSave() || !Presets.contains(sPreset) || Presets.at(sPreset) == *this) return;
    Touch(sPreset);
    Presets.at(sPreset) = *this;
}
void CConfig::Touch(const string &name, bool created)
{
    auto &sequence = Ui.N("presets/sequence");
    if (sequence < INT_MAX) ++sequence;
    if (created) Ui.N(CreatedPrefix + name) = sequence;
    Ui.N(ModifiedPrefix + name) = sequence;
}
int CConfig::PresetOrder(const string &name, bool modified) const
{
    auto it = Ui.Numbers.find((modified ? ModifiedPrefix : CreatedPrefix) + name);
    return it == Ui.Numbers.end() ? 0 : it->second;
}
bool CConfig::Create(const string &name, const string &source)
{
    if (!ValidName(name) || Presets.size() >= MaxPresets || Presets.contains(name)) return false;
    if (!source.empty() && !Presets.contains(source)) return false;
    if (source.empty())
        Presets.try_emplace(name);
    else
        Presets.emplace(name, source == sPreset ? static_cast<const CValues &>(*this) : Presets.at(source));
    Touch(name, true);
    return true;
}
bool CConfig::AddPreset(const string &source)
{
    string base = source.empty() ? "Unnamed" : source + " copy";
    if (base.size() > 50) base = "Unnamed";
    string name = base;
    for (int n = 2; Presets.contains(name); ++n)
        name = base + " " + std::to_string(n);
    return Create(name, source);
}
string CConfig::Export(const string &name) const
{
    if (!Presets.contains(name)) return {};
    auto &values = name == sPreset ? static_cast<const CValues &>(*this) : Presets.at(name);
    std::ostringstream out;
    out << "Hexsync2 " << std::quoted(name) << " 1\n";
    WriteValues(out, {});
    WriteValues(out, values);
    out << std::quoted(name) << '\n';
    WriteValues(out, values);
    return out ? std::move(out).str() : string{};
}
bool CConfig::Rename(string name, const string &replacement)
{
    if (!Presets.contains(name)) return false;
    if (name == replacement) return true;
    if (!ValidName(replacement) || Presets.contains(replacement)) return false;
    auto node = Presets.extract(name);
    node.key() = replacement;
    Presets.insert(std::move(node));
    if (auto draft = Ui.Text.extract(DraftPrefix + name); !draft.empty())
    {
        draft.key() = DraftPrefix + replacement;
        Ui.Text.insert(std::move(draft));
    }
    Ui.N(CreatedPrefix + replacement) = PresetOrder(name, false);
    Ui.Numbers.erase(CreatedPrefix + name);
    Ui.Numbers.erase(ModifiedPrefix + name);
    Touch(replacement);
    if (sPreset == name) sPreset = replacement;
    return true;
}
bool CConfig::Remove(const string &name)
{
    if (Presets.size() <= 1 || !Presets.contains(name) || Ui.Text.size() >= MaxEntries) return false;
    bool current = name == sPreset;
    string key = DeletedPrefix + name;
    for (int n = 2; Ui.Text.contains(key); ++n)
        key = DeletedPrefix + name + " (" + std::to_string(n) + ")";
    if (auto draft = Ui.Text.find(DraftPrefix + name); !current && draft != Ui.Text.end())
    {
        Ui.S(key) = std::move(draft->second);
        Ui.Text.erase(draft);
    }
    else
    {
        std::ostringstream data;
        WriteValues(data, current ? static_cast<const CValues &>(*this) : Presets.at(name));
        if (!data) return false;
        Ui.S(key) = std::move(data).str();
    }
    Ui.Numbers.erase(CreatedPrefix + name);
    Ui.Numbers.erase(ModifiedPrefix + name);
    Presets.erase(name);
    if (current)
    {
        sPreset = Presets.contains("default") ? "default" : Presets.begin()->first;
        static_cast<CValues &>(*this) = Presets.at(sPreset);
        ResumeDraft(*this);
    }
    return true;
}
vector<string> CConfig::Removed() const
{
    vector<string> result;
    for (auto &[key, data] : Ui.Text)
        if (key.starts_with(DeletedPrefix)) result.emplace_back(key.substr(DeletedPrefix.size()));
    return result;
}
bool CConfig::Restore(const string &name)
{
    auto it = Ui.Text.find(DeletedPrefix + name);
    if (it == Ui.Text.end() || name.empty() || Presets.contains(name) || Presets.size() >= MaxPresets) return false;
    CValues values;
    std::istringstream data(it->second);
    if (!ReadValues(data, values)) return false;
    data >> std::ws;
    if (data.bad() || !data.eof()) return false;
    Presets.emplace(name, std::move(values));
    Touch(name, true);
    Ui.Text.erase(it);
    return true;
}
void CConfig::Save(const string &name)
{
    if (!Presets.contains(name) && (!ValidName(name) || Presets.size() >= MaxPresets)) return;
    if (name != sPreset)
    {
        if (!RememberDraft(*this)) { bFailed = true; return; }
        Checkpoint();
    }
    Touch(name, !Presets.contains(name));
    Ui.Text.erase(DraftPrefix + name);
    Presets[name] = *this;
    sPreset = name;
}
bool CConfig::Select(const string &name)
{
    auto it = Presets.find(name);
    if (it == Presets.end()) return false;
    if (sPreset != name)
    {
        if (!RememberDraft(*this)) { bFailed = true; return false; }
        Checkpoint();
    }
    sPreset = name;
    static_cast<CValues &>(*this) = it->second;
    ResumeDraft(*this);
    return true;
}
string CConfig::Serialize() const
{
    if (!Presets.contains(sPreset) || Presets.size() > MaxPresets) return {};
    std::ostringstream out;
    out << "Hexsync2 " << std::quoted(sPreset) << ' ' << Presets.size() << '\n';
    WriteValues(out, Ui);
    WriteValues(out, *this);
    for (const auto &[key, values] : Presets)
    {
        out << std::quoted(key) << '\n';
        WriteValues(out, values);
    }
    return out ? std::move(out).str() : string{};
}
void CConfig::Load(std::filesystem::path file)
{
    *this = CConfig{};
    File = std::move(file);
    Presets["default"] = {};
    Presets["HVH"] = {};
    std::error_code error;
    if (!std::filesystem::exists(File, error) && !error)
    {
        Ui.N("presets/autosave", 1);
        Ui.N("profile/scale-lists", 1);
        auto &hvh = Presets.at("HVH");
        hvh.S("weaponNames") = "Global|SSG-08|Desert Eagle|AWP|R8 Revolver|Pistols";
        hvh.Numbers = {{"preview/min-damage", 1},
                       {"3//MISCELLANEOUS/Windows/Hit Chance Override", 1},
                       {"3//MISCELLANEOUS/Windows/Min Damage Override", 1},
                       {"3//MISCELLANEOUS/Windows/Double Tap", 1},
                       {"3//MISCELLANEOUS/Windows/Duck Peek Assist", 1},
                       {"3//MISCELLANEOUS/Windows/Slowdown", 1},
                       {"3//MISCELLANEOUS/Windows/Jump Bug", 1},
                       {"0/Global/MAIN/Enabled", 1},
                       {"0/Global/MAIN/Silent Aim", 1},
                       {"0/Global/MAIN/Automatic Fire", 1},
                       {"0/Global/MAIN/Limiters", 0},
                       {"0/Global/MAIN/Refine Shot", 1},
                       {"0/Global/SELECTION/Hitboxes", 63},
                       {"0/Global/SELECTION/Extrapolation", 72},
                       {"0/Global/SELECTION/Hit Chance", 50},
                       {"0/Global/SELECTION/Min Damage", 1},
                       {"0/Global/SELECTION/Quick Stop", 1},
                       {"0/Global/SELECTION/Quick Scope", 1},
                       {"0/Global/OTHER/Duck Peek Assist", 0},
                       {"0/Global/OTHER/Quick Peek Assist", 0},
                       {"0/Global/OTHER/Double Tap", 0},
                       {"0/Global/ANTI AIM/Enabled", 1},
                       {"0/Global/ANTI AIM/Enabled/Disable on Use", 1},
                       {"0/Global/ANTI AIM/Enabled/Fast Weapon Switch", 1},
                       {"0/Global/ANTI AIM/Suppress Breathing Animations", 1},
                       {"0/Global/ANTI AIM/Leg Movement", 1},
                       {"0/Global/ANTI AIM/Yaw/Avoid Backstab", 1},
                       {"0/Global/ANTI AIM/Yaw/Auto Adjust", 1},
                       {"0/Global/ANTI AIM/Mouse Override/Sensitivity", 100},
                       {"0/Global/ANTI AIM/Mouse Override/Deadzone", 50},
                       {"3//HUD/Scope Overlay", 1},
                       {"3//HUD/Radar", 15},
                       {"3//VIEW/View Options/Override FOV", 1},
                       {"3//VIEW/View Options/Value", 107},
                       {"3//VIEW/View Options/Override Aspect Ratio", 1},
                       {"3//VIEW/View Options/Value 2", 23},
                       {"3//VIEW/Scope Options/Override FOV", 1},
                       {"3//VIEW/Scope Options/Show Viewmodel", 1},
                       {"3//VIEW/Scope Options/Force Viewmodel FOV", 1},
                       {"3//VIEW/Viewmodel Options/Override FOV", 1},
                       {"3//VIEW/Viewmodel Options/Value", 120},
                       {"3//VIEW/Viewmodel Options/Override Position", 1},
                       {"3//VIEW/Viewmodel Options/X", 15},
                       {"3//VIEW/Viewmodel Options/Y", -12},
                       {"3//VIEW/Viewmodel Options/Z", -34},
                       {"3//VIEW/Unlock Spectating", 3},
                       {"3//VIEW/Visual Recoil", 15}};
        Ui.N("page", 3);
        Select("HVH");
        return;
    }
    // Never let autosave overwrite an unreadable or truncated settings file.
    bReadOnly = bFailed = true;
    std::ifstream in(File, std::ios::binary);
    string header;
    if (!(in >> header) || header != "Hexsync2") return;
    std::map<string, CValues> loaded;
    string name;
    CValues ui, live;
    int count;
    if (!(in >> std::quoted(name) >> count) || count < 1 || count > int(MaxPresets) || !ReadValues(in, ui) || !ReadValues(in, live)) return;
    for (int i = 0; i < count; ++i)
    {
        string key;
        if (!(in >> std::quoted(key)) || key.empty() || loaded.contains(key) || !ReadValues(in, loaded[key])) return;
    }
    in >> std::ws;
    if (in.bad() || !in.eof() || !loaded.contains(name)) return;
    UpgradeArchivedWatermarks(ui);
    if (!ui.N("profile/scale-lists"))
    {
        for (const string key : {"$ESP Scale", "$Windows Scale"})
            if (auto it = ui.Numbers.find(key); it != ui.Numbers.end())
                it->second = ScaleIndex(key == "$Windows Scale", it->second);
        if (loaded.contains("HVH")) loaded.at("HVH").N("preview/min-damage", 1);
        if (name == "HVH") live.N("preview/min-damage", 1);
        ui.N("profile/scale-lists") = 1;
    }
    Presets = std::move(loaded);
    Ui = std::move(ui);
    static_cast<CValues &>(*this) = std::move(live);
    sPreset = std::move(name);
    bReadOnly = bFailed = false;
    Last = Serialize();
}
void CConfig::Flush()
{
    if (bReadOnly) return;
    Checkpoint();
    if (File.empty()) return;
    auto serialized = Serialize();
    if (serialized.empty())
    {
        bFailed = true;
        return;
    }
    if (serialized == Last)
    {
        bFailed = false;
        return;
    }
    auto tmp = File;
    tmp += ".tmp";
    std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
    out << serialized;
    out.close();
    bFailed = !out || !MoveFileExW(tmp.c_str(), File.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    if (!bFailed) Last = std::move(serialized);
}
