#include "bsp_map_loader.hpp"

#include <utility>

namespace sandbox { namespace bsp {

bool MapLoader::is_safe_map_path(const std::string& path) {
    if (path.size() < 10 || path.compare(0, 5, "maps/") != 0 ||
        path.compare(path.size() - 4, 4, ".bsp") != 0)
        return false;

    std::size_t segment_start = 0;
    for (std::size_t i = 0; i <= path.size(); ++i) {
        if (i < path.size()) {
            const unsigned char c = static_cast<unsigned char>(path[i]);
            const bool allowed = (c >= 'a' && c <= 'z') ||
                                 (c >= 'A' && c <= 'Z') ||
                                 (c >= '0' && c <= '9') ||
                                 c == '_' || c == '-' || c == '.' || c == '/';
            if (!allowed) return false;
            if (c != '/') continue;
        }
        const std::string segment = path.substr(segment_start, i - segment_start);
        if (segment.empty() || segment == "." || segment == "..") return false;
        segment_start = i + 1;
    }
    return true;
}

bool MapLoader::load(IFileSource& files, const std::string& path,
                     MapAsset& out, std::string* error) const {
    const auto fail = [error](const char* message) {
        if (error) *error = message;
        return false;
    };
    if (!is_safe_map_path(path)) return fail("unsafe map path");

    std::vector<std::uint8_t> bytes;
    if (!files.read_file(path, maximum_map_bytes(), bytes))
        return fail("map file could not be read");
    if (bytes.empty() || bytes.size() > maximum_map_bytes())
        return fail("map file size is invalid");

    MapAsset candidate;
    candidate.source_path = path;
    if (!candidate.document.parse(bytes.data(), bytes.size(), error))
        return false;
    if (!candidate.document.has_world_model())
        return fail("BSP has no world model");
    if (!candidate.document.extract_model_mesh(0, candidate.world_mesh))
        return fail("BSP world mesh extraction failed");
    if (candidate.world_mesh.indices.empty())
        return fail("BSP world model contains no renderable triangles");

    out = std::move(candidate);
    if (error) error->clear();
    return true;
}

} } // namespace sandbox::bsp
