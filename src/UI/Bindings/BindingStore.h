#pragma once

#include "State/State.h"
#include <optional>
#include <string_view>

// A non-owning view over the stable @id/ binding records already persisted by
// CConfig. The adapter keeps schema knowledge in one place while preserving the
// existing file format and runtime values.
struct BindingRecordView
{
    string id;
    string field;
    int key = 0;
    int value = 0;
    int mode = 0;
    int visible = 0;
    int itemMask = 0;
    string label;
};

class BindingStore
{
    CConfig *config = nullptr;

  public:
    explicit BindingStore(CConfig &source) : config(&source) {}

    static bool IsId(std::string_view id)
    {
        return id.size() >= 2 && id.front() == '@' && id.back() == '/';
    }

    vector<string> Keys(const string &target = {}, std::optional<int> item = std::nullopt) const
    {
        vector<string> result;
        if (!config) return result;
        for (const auto &[id, field] : config->Text)
        {
            if (!IsId(id) || field.empty()) continue;
            if (!target.empty() && (field != target || (item && config->Number(id + "item") != *item))) continue;
            result.push_back(id);
        }
        return result;
    }

    BindingRecordView Read(const string &id) const
    {
        BindingRecordView record;
        record.id = id;
        if (!config || !IsId(id)) return record;
        const auto text = [&](const string &key) {
            auto it = config->Text.find(key);
            return it == config->Text.end() ? string{} : it->second;
        };
        record.field = text(id);
        record.key = config->Number(id + "key");
        record.value = config->Number(id + "value");
        record.mode = config->Number(id + "mode");
        record.visible = config->Number(id + "visible");
        record.itemMask = config->Number(id + "item");
        record.label = text(id + "name");
        return record;
    }
};
