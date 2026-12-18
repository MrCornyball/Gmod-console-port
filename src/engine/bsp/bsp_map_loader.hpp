#pragma once

#include "bsp_reader.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace sandbox { namespace bsp {

class IFileSource {
public:
    virtual ~IFileSource() = default;
    virtual bool read_file(const std::string& relative_path,
                           std::size_t maximum_bytes,
                           std::vector<std::uint8_t>& out) = 0;
};

struct MapAsset {
    std::string source_path;
    Document document;
    ModelMesh world_mesh;
};

class MapLoader {
public:
    static constexpr std::size_t maximum_map_bytes() {
        return 256u * 1024u * 1024u;
    }

    bool load(IFileSource& files, const std::string& relative_path,
              MapAsset& out, std::string* error = nullptr) const;

    static bool is_safe_map_path(const std::string& relative_path);
};

} } // namespace sandbox::bsp
