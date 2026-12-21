#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace sandbox { namespace game {

enum class SpawnCategory {
    Props = 0,
    NPCs,
    Weapons,
    Tools,
    Addons
};

struct SpawnOffset {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

struct SpawnableDefinition {
    std::string id;
    std::string name;
    SpawnCategory category = SpawnCategory::Props;
    std::string model_path;
    std::string description;
    std::string subcategory;
    SpawnOffset spawn_offset;
    bool enabled = true;
};

class SandboxRegistry {
public:
    bool add(const SpawnableDefinition& definition, std::string* error = nullptr);
    const SpawnableDefinition* find(const std::string& id) const;
    const SpawnableDefinition* at(std::size_t index) const;
    std::size_t size() const { return entries_.size(); }
    std::size_t collect(SpawnCategory category, const std::string& search,
                        std::vector<std::size_t>& results,
                        bool enabled_only = true,
                        const std::string& subcategory = std::string()) const;
    void clear() { entries_.clear(); }

private:
    std::vector<SpawnableDefinition> entries_;
};

bool is_valid_spawnable_id(const std::string& id);
bool is_safe_asset_path(const std::string& path);

} }
