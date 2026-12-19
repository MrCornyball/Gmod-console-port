#pragma once

#include "../bsp/bsp_map_loader.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace sandbox { namespace studio {

struct StudioBodyPart {
    std::string name;
    std::uint32_t model_count = 0;
};

struct StudioModelAsset {
    std::string source_path;
    std::string model_name;
    std::string vertex_data_path;
    std::string optimized_mesh_path;
    std::uint32_t checksum = 0;
    std::uint32_t version = 0;
    bsp::Vec3 hull_mins;
    bsp::Vec3 hull_maxs;
    std::vector<StudioBodyPart> body_parts;
};

class StudioModelLoader {
public:
    static constexpr std::size_t maximum_model_bytes() {
        return 64u * 1024u * 1024u;
    }

    bool load(bsp::IFileSource& files, const std::string& relative_path,
              StudioModelAsset& out, std::string* error = nullptr) const;

    static bool is_safe_model_path(const std::string& path);
};

} } // namespace sandbox::studio
