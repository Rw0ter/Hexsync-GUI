#pragma once
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>
using std::shared_ptr;
using std::string;
using std::vector;
class CValues
{
  public:
    std::map<string, int> Numbers;
    std::map<string, string> Text;
    bool operator==(const CValues &) const = default;
    int Number(const string &key, int fallback = 0) const
    {
        auto it = Numbers.find(key);
        return it == Numbers.end() ? fallback : it->second;
    }
    int &N(const string &key, int value = 0) { return Numbers.try_emplace(key, value).first->second; }
    string &S(const string &key, const string &value = "") { return Text.try_emplace(key, value).first->second; }
};
class CConfig : public CValues
{
    std::filesystem::path File;
    string Last;
    bool bReadOnly = false;
    void Checkpoint();
    void Touch(const string &name, bool created = false);
    string Serialize() const;

  public:
    bool bFailed = false;
    string sPreset = "default";
    CValues Ui;
    std::map<string, CValues> Presets;
    static shared_ptr<CConfig> Mark();
    bool ReadOnly() const { return bReadOnly; }
    void Load(std::filesystem::path file);
    void Flush();
    bool AutoSave() const;
    void AutoSave(bool on);
    bool Create(const string &name, const string &source = {});
    bool AddPreset(const string &source = {});
    int PresetOrder(const string &name, bool modified) const;
    string Export(const string &name) const;
    bool Rename(string name, const string &replacement);
    bool Remove(const string &name);
    vector<string> Removed() const;
    bool Restore(const string &name);
    void Save(const string &name);
    bool Select(const string &name);
};
