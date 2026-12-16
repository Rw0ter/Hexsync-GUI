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
    int &N(const string &key, int value = 0) { return Numbers.try_emplace(key, value).first->second; }
    string &S(const string &key, const string &value = "") { return Text.try_emplace(key, value).first->second; }
};
class CConfig : public CValues
{
    std::filesystem::path File;
    string Last;
    bool bReadOnly = false;

  public:
    bool bFailed = false;
    string sPreset = "default";
    CValues Ui;
    std::map<string, CValues> Presets;
    static shared_ptr<CConfig> Mark();
    bool ReadOnly() const { return bReadOnly; }
    void Load(std::filesystem::path file);
    void Flush();
    void Save(const string &name);
    void Select(const string &name);
};
