#include "studio_model_loader.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <utility>

namespace sandbox { namespace studio {
namespace {

constexpr std::uint32_t kStudioId = 0x54534449u; // "IDST" little-endian
constexpr std::uint32_t kStudioVersion = 48u;
constexpr std::size_t kStudioHeaderMinimum = 240u;
constexpr std::size_t kMaximumBodyParts = 256u;
constexpr std::size_t kBodyPartBytes = 16u;

void set_error(std::string* error, const char* message) {
    if (error) *error = message;
}

bool read_u32(const std::vector<std::uint8_t>& bytes, std::size_t offset,
              std::uint32_t& value) {
    if (offset > bytes.size() || bytes.size() - offset < 4) return false;
    value = static_cast<std::uint32_t>(bytes[offset]) |
            (static_cast<std::uint32_t>(bytes[offset + 1]) << 8) |
            (static_cast<std::uint32_t>(bytes[offset + 2]) << 16) |
            (static_cast<std::uint32_t>(bytes[offset + 3]) << 24);
    return true;
}

bool read_float(const std::vector<std::uint8_t>& bytes, std::size_t offset,
                float& value) {
    std::uint32_t bits = 0;
    if (!read_u32(bytes, offset, bits)) return false;
    std::memcpy(&value, &bits, sizeof(value));
    return std::isfinite(value);
}

bool checked_range(std::size_t size, std::uint32_t offset,
                   std::size_t count, std::size_t stride) {
    if (count && stride > std::numeric_limits<std::size_t>::max() / count)
        return false;
    const std::size_t bytes = count * stride;
    return offset <= size && bytes <= size - offset;
}

bool read_relative_string(const std::vector<std::uint8_t>& bytes,
                          std::size_t record, std::uint32_t relative,
                          std::string& out) {
    if (relative == 0 || relative > bytes.size() - record) return false;
    const std::size_t start = record + relative;
    std::size_t end = start;
    while (end < bytes.size() && bytes[end] != 0 && end - start < 128) ++end;
    if (end == bytes.size() || end - start == 0 || end - start >= 128)
        return false;
    out.assign(reinterpret_cast<const char*>(bytes.data() + start), end - start);
    return true;
}

bool read_fixed_string(const std::vector<std::uint8_t>& bytes,
                       std::size_t offset, std::size_t width,
                       std::string& out) {
    if (offset > bytes.size() || width > bytes.size() - offset) return false;
    std::size_t length = 0;
    while (length < width && bytes[offset + length] != 0) ++length;
    if (length == 0 || length == width) return false;
    out.assign(reinterpret_cast<const char*>(bytes.data() + offset), length);
    return true;
}

bool valid_bounds(const bsp::Vec3& mins, const bsp::Vec3& maxs) {
    const float values[] = {mins.x, mins.y, mins.z, maxs.x, maxs.y, maxs.z};
    for (float value : values)
        if (!std::isfinite(value) || std::fabs(value) > 1000000.0f)
            return false;
    return mins.x <= maxs.x && mins.y <= maxs.y && mins.z <= maxs.z;
}

bool companion_path(const std::string& path, const char* suffix,
                    std::string& out) {
    const std::size_t dot = path.size() - 4;
    if (path.size() < 4 || path.compare(dot, 4, ".mdl") != 0) return false;
    out = path.substr(0, dot) + suffix;
    return true;
}

} // namespace

bool StudioModelLoader::is_safe_model_path(const std::string& path) {
    if (path.size() < 11 || path.size() > 240 ||
        path.compare(0, 7, "models/") != 0 ||
        path.compare(path.size() - 4, 4, ".mdl") != 0 ||
        path.find("..") != std::string::npos ||
        path.find('\\') != std::string::npos ||
        path.find(':') != std::string::npos)
        return false;
    for (unsigned char c : path)
        if (c < 32 || c == 127) return false;
    return true;
}

bool StudioModelLoader::load(bsp::IFileSource& files,
                             const std::string& relative_path,
                             StudioModelAsset& out,
                             std::string* error) const {
    if (error) error->clear();
    if (!is_safe_model_path(relative_path)) {
        set_error(error, "unsafe Source model path");
        return false;
    }

    std::vector<std::uint8_t> bytes;
    if (!files.read_file(relative_path, maximum_model_bytes(), bytes)) {
        set_error(error, "MDL file could not be read");
        return false;
    }
    if (bytes.size() < kStudioHeaderMinimum) {
        set_error(error, "truncated Source MDL header");
        return false;
    }

    std::uint32_t id = 0, version = 0, checksum = 0, declared_length = 0;
    if (!read_u32(bytes, 0, id) || !read_u32(bytes, 4, version) ||
        !read_u32(bytes, 8, checksum) || !read_u32(bytes, 76, declared_length)) {
        set_error(error, "truncated Source MDL header");
        return false;
    }
    if (id != kStudioId || version != kStudioVersion) {
        set_error(error, "unsupported Source MDL signature or version");
        return false;
    }
    if (declared_length < kStudioHeaderMinimum ||
        declared_length > bytes.size()) {
        set_error(error, "invalid Source MDL declared length");
        return false;
    }
    // All embedded offsets are relative to the declared MDL image, not any
    // trailing bytes a file source may return after it.
    bytes.resize(declared_length);

    StudioModelAsset candidate;
    candidate.source_path = relative_path;
    candidate.version = version;
    candidate.checksum = checksum;
    if (!read_fixed_string(bytes, 12, 64, candidate.model_name)) {
        set_error(error, "invalid Source MDL model name");
        return false;
    }

    float bounds[6] = {};
    for (std::size_t i = 0; i < 6; ++i) {
        if (!read_float(bytes, 104 + i * 4, bounds[i])) {
            set_error(error, "invalid Source MDL hull bounds");
            return false;
        }
    }
    candidate.hull_mins = {bounds[0], bounds[1], bounds[2]};
    candidate.hull_maxs = {bounds[3], bounds[4], bounds[5]};
    if (!valid_bounds(candidate.hull_mins, candidate.hull_maxs)) {
        set_error(error, "invalid Source MDL hull bounds");
        return false;
    }

    std::uint32_t body_part_count = 0, body_part_offset = 0;
    std::uint32_t texture_count = 0, bone_count = 0;
    if (!read_u32(bytes, 232, body_part_count) ||
        !read_u32(bytes, 236, body_part_offset) ||
        !read_u32(bytes, 156, bone_count) ||
        !read_u32(bytes, 204, texture_count) ||
        body_part_count > kMaximumBodyParts || bone_count > 128 ||
        texture_count > 4096 ||
        !checked_range(declared_length, body_part_offset,
                       body_part_count, kBodyPartBytes)) {
        set_error(error, "invalid Source MDL table ranges");
        return false;
    }

    for (std::uint32_t i = 0; i < body_part_count; ++i) {
        const std::size_t record = body_part_offset +
                                   static_cast<std::size_t>(i) * kBodyPartBytes;
        std::uint32_t name_offset = 0, model_count = 0;
        if (!read_u32(bytes, record, name_offset) ||
            !read_u32(bytes, record + 4, model_count) ||
            model_count > 256) {
            set_error(error, "invalid Source MDL body-part record");
            return false;
        }
        StudioBodyPart part;
        if (!read_relative_string(bytes, record, name_offset, part.name)) {
            set_error(error, "invalid Source MDL body-part name");
            return false;
        }
        part.model_count = model_count;
        candidate.body_parts.push_back(part);
    }

    if (!companion_path(relative_path, ".vvd", candidate.vertex_data_path) ||
        !companion_path(relative_path, ".dx90.vtx", candidate.optimized_mesh_path)) {
        set_error(error, "could not derive Source model companion paths");
        return false;
    }

    out = std::move(candidate);
    return true;
}


bool StudioModelLoader::load_vertex_data(bsp::IFileSource& files,
                                         StudioModelAsset& asset,
                                         std::string* error) const {
    if (error) error->clear();
    if (!is_safe_model_path(asset.source_path) ||
        asset.vertex_data_path != asset.source_path.substr(0, asset.source_path.size() - 4) + ".vvd") {
        set_error(error, "invalid Source VVD asset path");
        return false;
    }
    std::vector<std::uint8_t> bytes;
    if (!files.read_file(asset.vertex_data_path, maximum_model_bytes(), bytes)) {
        set_error(error, "Source VVD file could not be read");
        return false;
    }
    constexpr std::size_t kHeaderBytes = 64;
    constexpr std::size_t kVertexBytes = 48;
    constexpr std::size_t kFixupBytes = 12;
    if (bytes.size() < kHeaderBytes || std::memcmp(bytes.data(), "IDSV", 4) != 0) {
        set_error(error, "invalid or mismatched Source VVD header");
        return false;
    }
    std::uint32_t version=0, checksum=0, lod_count=0, lod0_vertices=0;
    std::uint32_t fixup_count=0, fixup_offset=0, vertex_offset=0;
    if (!read_u32(bytes,4,version) || !read_u32(bytes,8,checksum) ||
        !read_u32(bytes,12,lod_count) || !read_u32(bytes,16,lod0_vertices) ||
        !read_u32(bytes,48,fixup_count) || !read_u32(bytes,52,fixup_offset) ||
        !read_u32(bytes,56,vertex_offset) || version != 4 ||
        checksum != asset.checksum || lod_count == 0 || lod_count > 8 ||
        lod0_vertices == 0 || lod0_vertices > 65536 || fixup_count > 65536 ||
        vertex_offset < kHeaderBytes ||
        (fixup_count && (fixup_offset < kHeaderBytes ||
         !checked_range(bytes.size(),fixup_offset,fixup_count,kFixupBytes)))) {
        set_error(error, "invalid or mismatched Source VVD header");
        return false;
    }
    struct VertexRange { std::uint32_t source; std::uint32_t count; };
    std::vector<VertexRange> ranges;
    std::size_t total = 0;
    if (!fixup_count) {
        ranges.push_back({0,lod0_vertices});
        total = lod0_vertices;
    } else {
        for (std::uint32_t i=0; i<fixup_count; ++i) {
            const std::size_t p=static_cast<std::size_t>(fixup_offset)+
                                static_cast<std::size_t>(i)*kFixupBytes;
            std::uint32_t lod=0,source=0,count=0;
            if (!read_u32(bytes,p,lod) || !read_u32(bytes,p+4,source) ||
                !read_u32(bytes,p+8,count) || lod>=lod_count || !count ||
                source>1000000u || count>1000000u-source) {
                set_error(error, "invalid Source VVD fixup record");
                return false;
            }
            ranges.push_back({source,count});
            total += count;
            if (total > lod0_vertices) {
                set_error(error, "Source VVD fixups exceed LOD0 vertex count");
                return false;
            }
        }
        if (total != lod0_vertices) {
            set_error(error, "Source VVD fixups do not match LOD0 vertex count");
            return false;
        }
    }
    std::vector<StudioVertex> decoded;
    decoded.reserve(lod0_vertices);
    for (const VertexRange& range : ranges) {
        const std::size_t source_end=static_cast<std::size_t>(range.source)+range.count;
        if (source_end > std::numeric_limits<std::size_t>::max()/kVertexBytes ||
            !checked_range(bytes.size(),vertex_offset,source_end,kVertexBytes)) {
            set_error(error, "Source VVD vertex range is outside the file");
            return false;
        }
        for (std::uint32_t i=0; i<range.count; ++i) {
            const std::size_t base=static_cast<std::size_t>(vertex_offset)+
                static_cast<std::size_t>(range.source+i)*kVertexBytes;
            float v[8]={};
            for (std::size_t n=0; n<8; ++n) {
                if (!read_float(bytes,base+16+n*4,v[n])) {
                    set_error(error, "invalid Source VVD vertex data");
                    return false;
                }
            }
            StudioVertex vertex;
            vertex.position={v[0],v[1],v[2]};
            vertex.normal={v[3],v[4],v[5]};
            vertex.u=v[6]; vertex.v=v[7];
            decoded.push_back(vertex);
        }
    }
    if (decoded.size()!=lod0_vertices) {
        set_error(error, "Source VVD decoded vertex count mismatch");
        return false;
    }
    asset.vertices=std::move(decoded);
    return true;
}

} } // namespace sandbox::studio
