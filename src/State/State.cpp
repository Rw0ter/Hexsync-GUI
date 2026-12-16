#include "State.h"
#include <fstream>
#include <iomanip>
#include <sstream>
#include <windows.h>
shared_ptr<CConfig> CConfig::Mark()
{
    static auto p = std::make_shared<CConfig>();
    return p;
}
void CConfig::Save(const string &name)
{
    if (name.empty()) return;
    sPreset = name;
    Presets[name] = *this;
}
void CConfig::Select(const string &name)
{
    auto it = Presets.find(name);
    if (it == Presets.end()) return;
    sPreset = name;
    static_cast<CValues &>(*this) = it->second;
}
void CConfig::Load(std::filesystem::path file)
{
    *this = CConfig{};
    File = std::move(file);
    Presets["default"] = {};
    Presets["HVH"] = {};
    std::error_code error;
    if (!std::filesystem::exists(File, error) && !error) return;
    // Never let autosave overwrite an unreadable or truncated settings file.
    bReadOnly = bFailed = true;
    std::ifstream in(File, std::ios::binary);
    string header;
    if (!(in >> header) || header != "Hexsync2") return;
    std::map<string, CValues> loaded;
    string name;
    CValues ui, live;
    auto read = [&](CValues &v) {
        size_t a, b;
        if (!(in >> a >> b) || a > 50000 || b > 50000) return false;
        string k, s;
        int n;
        for (size_t i = 0; i < a; ++i)
        {
            if (!(in >> std::quoted(k) >> n) || !v.Numbers.emplace(k, n).second) return false;
        }
        for (size_t i = 0; i < b; ++i)
        {
            if (!(in >> std::quoted(k) >> std::quoted(s)) || !v.Text.emplace(k, s).second) return false;
        }
        return true;
    };
    int count;
    if (!(in >> std::quoted(name) >> count) || count < 1 || count > 256 || !read(ui) || !read(live)) return;
    for (int i = 0; i < count; ++i)
    {
        string key;
        if (!(in >> std::quoted(key)) || key.empty() || loaded.contains(key) || !read(loaded[key])) return;
    }
    in >> std::ws;
    if (in.bad() || !in.eof() || !loaded.contains(name)) return;
    if (loaded.size() < 256) loaded.try_emplace("default");
    Presets = std::move(loaded);
    Ui = std::move(ui);
    static_cast<CValues &>(*this) = std::move(live);
    sPreset = std::move(name);
    bReadOnly = bFailed = false;
}
void CConfig::Flush()
{
    if (bReadOnly || File.empty()) return;
    std::ostringstream os;
    os << "Hexsync2 " << std::quoted(sPreset) << ' ' << Presets.size() << '\n';
    auto write = [&](const CValues &v) {
        os << v.Numbers.size() << ' ' << v.Text.size() << '\n';
        for (auto &[k, n] : v.Numbers)
            os << std::quoted(k) << ' ' << n << '\n';
        for (auto &[k, s] : v.Text)
            os << std::quoted(k) << ' ' << std::quoted(s) << '\n';
    };
    write(Ui);
    write(*this);
    for (auto &[k, v] : Presets)
    {
        os << std::quoted(k) << '\n';
        write(v);
    }
    if (!os)
    {
        bFailed = true;
        return;
    }
    if (os.view() == Last)
    {
        bFailed = false;
        return;
    }
    auto tmp = File;
    tmp += ".tmp";
    std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
    out << os.view();
    out.close();
    bFailed = !out || !MoveFileExW(tmp.c_str(), File.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    if (!bFailed) Last = std::move(os).str();
}
