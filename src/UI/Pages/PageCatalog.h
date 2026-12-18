#pragma once
#include "UI/Types.h"

struct CatalogEntry
{
    Page page;
    string group;
    vector<string> path;
    Setting field;
};

vector<CatalogEntry> PageCatalog(const string &weapon, int map = 0);
const Group &AmbienceGroup();
vector<Setting> SubmenuRows(const Setting &field);
class CItems;
void DrawSubmenuRow(CItems &items, Box bounds, const Setting &field, bool &input, float &alpha);
vector<Setting> EnvironmentRows(const Setting &swatch);
Setting SkyboxField(const string &swatchKey);
void AddPlayerFields(vector<CatalogEntry> &entries, const string &prefix);
