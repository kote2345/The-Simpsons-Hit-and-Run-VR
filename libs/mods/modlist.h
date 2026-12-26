#pragma once
#include <string>
#include <vector>

struct ModChoice
{
    std::string name;
    bool enabled;
    bool installed;
};

// A draft is independent of the live file index and Lua states.
struct ModList
{
    std::vector<ModChoice> rows;
    bool Scan();
    bool Save() const;
    bool Move(int index, int delta);
};
