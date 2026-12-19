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
constexpr std::size_t kStudioModelBytes = 148u;
constexpr std::size_t kStudioMeshBytes = 116u;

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


bool read_relative_offset(const std::vector<std::uint8_t>& bytes,
                          std::size_t record, std::uint32_t relative,
                          std::size_t count, std::size_t stride,
                          std::size_t& target) {
    if (!relative || record > bytes.size() || relative > bytes.size() - record)
        return false;
    target = record + relative;
    return checked_range(bytes.size(), static_cast<std::uint32_t>(target), count, stride);
}

bool read_u16(const std::vector<std::uint8_t>& bytes, std::size_t offset,
              std::uint16_t& value) {
    if (offset > bytes.size() || bytes.size() - offset < 2) return false;
    value = static_cast<std::uint16_t>(bytes[offset]) |
            static_cast<std::uint16_t>(static_cast<std::uint16_t>(bytes[offset + 1]) << 8);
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
        path.compare(path.size() - 4, 4, ".mdl") != 0 ||
        path.find('\\\\') != std::string::npos ||
        path.find(':') != std::string::npos)
        return false;

    const bool builtin = path.compare(0, 7, "models/") == 0;
    const bool addon = path.compare(0, 7, "addons/") == 0;
    if (!builtin && !addon) return false;

    std::size_t segment_start = 0;
    std::size_t segment_index = 0;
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
        if (addon && segment_index == 1) {
            for (unsigned char c : segment) {
                const bool id_char = (c >= 'a' && c <= 'z') ||
                                     (c >= '0' && c <= '9') ||
                                     c == '_' || c == '-' || c == '.';
                if (!id_char) return false;
            }
        }
        segment_start = i + 1;
        ++segment_index;
    }
    if (addon) {
        const std::size_t addon_id_end = path.find('/', 7);
        if (segment_index < 4 || addon_id_end == std::string::npos ||
            path.compare(addon_id_end + 1, 7, "models/") != 0)
            return false;
    }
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
        std::uint32_t name_offset = 0, model_count = 0, model_offset = 0;
        if (!read_u32(bytes, record, name_offset) ||
            !read_u32(bytes, record + 4, model_count) ||
            !read_u32(bytes, record + 12, model_offset) ||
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
        std::size_t models = 0;
        if (model_count && !read_relative_offset(bytes, record, model_offset,
                                                  model_count, kStudioModelBytes, models)) {
            set_error(error, "invalid Source MDL model table");
            return false;
        }
        for (std::uint32_t model_index = 0; model_index < model_count; ++model_index) {
            const std::size_t model_record = models +
                static_cast<std::size_t>(model_index) * kStudioModelBytes;
            std::uint32_t mesh_count = 0, mesh_offset = 0, vertex_count = 0;
            std::uint32_t vertex_data_offset = 0;
            StudioModelDefinition model;
            if (!read_fixed_string(bytes, model_record, 64, model.name) ||
                !read_u32(bytes, model_record + 72, mesh_count) ||
                !read_u32(bytes, model_record + 76, mesh_offset) ||
                !read_u32(bytes, model_record + 80, vertex_count) ||
                !read_u32(bytes, model_record + 84, vertex_data_offset) ||
                mesh_count > 4096 || vertex_count > 65536 ||
                vertex_data_offset % 48u != 0) {
                set_error(error, "invalid Source MDL model record");
                return false;
            }
            model.vertex_count = vertex_count;
            model.vertex_data_offset = vertex_data_offset / 48u;
            std::size_t meshes = 0;
            if (mesh_count && !read_relative_offset(bytes, model_record, mesh_offset,
                                                     mesh_count, kStudioMeshBytes, meshes)) {
                set_error(error, "invalid Source MDL mesh table");
                return false;
            }
            for (std::uint32_t mesh_index = 0; mesh_index < mesh_count; ++mesh_index) {
                const std::size_t mesh_record = meshes +
                    static_cast<std::size_t>(mesh_index) * kStudioMeshBytes;
                StudioMeshDefinition mesh;
                if (!read_u32(bytes, mesh_record + 8, mesh.vertex_count) ||
                    !read_u32(bytes, mesh_record + 12, mesh.vertex_offset) ||
                    mesh.vertex_count > vertex_count ||
                    mesh.vertex_offset > vertex_count ||
                    mesh.vertex_count > vertex_count - mesh.vertex_offset) {
                    set_error(error, "invalid Source MDL mesh vertex range");
                    return false;
                }
                model.meshes.push_back(mesh);
            }
            part.models.push_back(std::move(model));
        }
        candidate.body_parts.push_back(std::move(part));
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


bool StudioModelLoader::load_optimized_mesh(bsp::IFileSource& files,
                                             StudioModelAsset& asset,
                                             std::string* error) const {
    if (error) error->clear();
    const std::string expected = asset.source_path.substr(0, asset.source_path.size() - 4) + ".dx90.vtx";
    if (!is_safe_model_path(asset.source_path) || asset.optimized_mesh_path != expected ||
        asset.vertices.empty()) {
        set_error(error, "invalid Source VTX asset or missing VVD vertices");
        return false;
    }

    std::vector<std::uint8_t> bytes;
    if (!files.read_file(asset.optimized_mesh_path, maximum_model_bytes(), bytes)) {
        set_error(error, "Source VTX file could not be read");
        return false;
    }

    constexpr std::size_t kHeaderBytes = 36;
    constexpr std::size_t kBodyPartBytes = 8;
    constexpr std::size_t kModelBytes = 8;
    constexpr std::size_t kLodBytes = 12;
    constexpr std::size_t kMeshBytes = 9;
    constexpr std::size_t kGroupBytes = 25;
    constexpr std::size_t kVertexBytes = 9;
    constexpr std::size_t kStripBytes = 27;
    constexpr std::uint32_t kVersion = 7;
    constexpr std::uint8_t kTriList = 0x01;
    constexpr std::uint8_t kTriStrip = 0x02;

    std::uint32_t version=0, checksum=0, lod_count=0;
    std::uint32_t body_part_count=0, body_part_offset=0;
    if (bytes.size() < kHeaderBytes ||
        !read_u32(bytes,0,version) || !read_u32(bytes,16,checksum) ||
        !read_u32(bytes,20,lod_count) || !read_u32(bytes,28,body_part_count) ||
        !read_u32(bytes,32,body_part_offset) || version != kVersion ||
        checksum != asset.checksum || lod_count == 0 || lod_count > 8 ||
        body_part_count != asset.body_parts.size() || body_part_count > kMaximumBodyParts ||
        !checked_range(bytes.size(),body_part_offset,body_part_count,kBodyPartBytes)) {
        set_error(error, "invalid or mismatched Source VTX header");
        return false;
    }

    std::vector<std::uint32_t> decoded_indices;
    for (std::uint32_t bp=0; bp<body_part_count; ++bp) {
        const std::size_t bp_record=static_cast<std::size_t>(body_part_offset)+bp*kBodyPartBytes;
        std::uint32_t model_count=0, model_offset=0;
        if (!read_u32(bytes,bp_record,model_count) ||
            !read_u32(bytes,bp_record+4,model_offset) ||
            model_count != asset.body_parts[bp].model_count ||
            asset.body_parts[bp].models.size() != model_count || model_count > 256) {
            set_error(error, "Source VTX body-part model count mismatch");
            return false;
        }
        std::size_t models=0;
        if (!read_relative_offset(bytes,bp_record,model_offset,model_count,kModelBytes,models)) {
            set_error(error, "invalid Source VTX model table");
            return false;
        }
        for (std::uint32_t mi=0; mi<model_count; ++mi) {
            const std::size_t model=models+static_cast<std::size_t>(mi)*kModelBytes;
            std::uint32_t model_lods=0,lod_offset=0;
            if (!read_u32(bytes,model,model_lods) || !read_u32(bytes,model+4,lod_offset) ||
                model_lods == 0 || model_lods > lod_count) {
                set_error(error, "invalid Source VTX model LOD table");
                return false;
            }
            std::size_t lods=0;
            if (!read_relative_offset(bytes,model,lod_offset,model_lods,kLodBytes,lods)) {
                set_error(error, "invalid Source VTX LOD table");
                return false;
            }
            // LOD 0 is the highest-detail mesh and is the first playable target.
            const std::size_t lod=lods;
            std::uint32_t mesh_count=0,mesh_offset=0;
            if (!read_u32(bytes,lod,mesh_count) || !read_u32(bytes,lod+4,mesh_offset) ||
                mesh_count != asset.body_parts[bp].models[mi].meshes.size() || mesh_count > 4096) {
                set_error(error, "invalid Source VTX mesh table");
                return false;
            }
            std::size_t meshes=0;
            if (mesh_count && !read_relative_offset(bytes,lod,mesh_offset,mesh_count,kMeshBytes,meshes)) {
                set_error(error, "invalid Source VTX mesh table");
                return false;
            }
            for (std::uint32_t me=0; me<mesh_count; ++me) {
                const std::size_t mesh=meshes+static_cast<std::size_t>(me)*kMeshBytes;
                std::uint32_t group_count=0,group_offset=0;
                if (!read_u32(bytes,mesh,group_count) || !read_u32(bytes,mesh+4,group_offset) ||
                    group_count > 4096) {
                    set_error(error, "invalid Source VTX strip-group table");
                    return false;
                }
                std::size_t groups=0;
                if (group_count && !read_relative_offset(bytes,mesh,group_offset,group_count,kGroupBytes,groups)) {
                    set_error(error, "invalid Source VTX strip-group table");
                    return false;
                }
                for (std::uint32_t gi=0; gi<group_count; ++gi) {
                    const std::size_t group=groups+static_cast<std::size_t>(gi)*kGroupBytes;
                    std::uint32_t vertex_count=0,vertex_offset=0,index_count=0,index_offset=0;
                    std::uint32_t strip_count=0,strip_offset=0;
                    if (!read_u32(bytes,group,vertex_count) || !read_u32(bytes,group+4,vertex_offset) ||
                        !read_u32(bytes,group+8,index_count) || !read_u32(bytes,group+12,index_offset) ||
                        !read_u32(bytes,group+16,strip_count) || !read_u32(bytes,group+20,strip_offset) ||
                        vertex_count > 65536 || index_count > 196608 || strip_count > 65536) {
                        set_error(error, "invalid Source VTX strip-group ranges");
                        return false;
                    }
                    // This renderer has no bone skinning or flex support. Reject these
                    // groups rather than displaying a model with incorrect deformation.
                    if (bytes[group + 24] != 0) {
                        set_error(error, "unsupported Source VTX strip-group features");
                        return false;
                    }
                    std::size_t vertices=0,indices=0,strips=0;
                    if ((vertex_count && !read_relative_offset(bytes,group,vertex_offset,vertex_count,kVertexBytes,vertices)) ||
                        (index_count && !read_relative_offset(bytes,group,index_offset,index_count,2,indices)) ||
                        (strip_count && !read_relative_offset(bytes,group,strip_offset,strip_count,kStripBytes,strips))) {
                        set_error(error, "Source VTX strip-group data is outside the file");
                        return false;
                    }
                    std::vector<std::uint32_t> vertex_map;
                    vertex_map.reserve(vertex_count);
                    for (std::uint32_t vi=0; vi<vertex_count; ++vi) {
                        std::uint16_t original=0;
                        if (!read_u16(bytes,vertices+static_cast<std::size_t>(vi)*kVertexBytes+4,original)) {
                            set_error(error, "invalid Source VTX original mesh vertex index");
                            return false;
                        }
                        const StudioMeshDefinition& source_mesh =
                            asset.body_parts[bp].models[mi].meshes[me];
                        const StudioModelDefinition& source_model =
                            asset.body_parts[bp].models[mi];
                        const std::uint32_t mesh_local_vertex =
                            source_mesh.vertex_offset + static_cast<std::uint32_t>(original);
                        const std::uint32_t model_vertex =
                            source_model.vertex_data_offset + mesh_local_vertex;
                        if (original >= source_mesh.vertex_count ||
                            mesh_local_vertex >= source_model.vertex_count ||
                            model_vertex >= asset.vertices.size()) {
                            set_error(error, "Source VTX vertex references missing MDL/VVD mesh vertex");
                            return false;
                        }
                        vertex_map.push_back(model_vertex);
                    }
                    for (std::uint32_t si=0; si<strip_count; ++si) {
                        const std::size_t strip=strips+static_cast<std::size_t>(si)*kStripBytes;
                        std::uint32_t strip_indices=0,strip_index_offset=0,strip_vertices=0,strip_vertex_offset=0;
                        std::uint32_t bone_state_changes=0;
                        std::uint16_t strip_bones=0;
                        if (!read_u32(bytes,strip,strip_indices) ||
                            !read_u32(bytes,strip+4,strip_index_offset) ||
                            !read_u32(bytes,strip+8,strip_vertices) ||
                            !read_u32(bytes,strip+12,strip_vertex_offset) ||
                            !read_u16(bytes,strip+16,strip_bones) ||
                            !read_u32(bytes,strip+20,bone_state_changes) ||
                            strip_indices < 3 || strip_indices > index_count ||
                            strip_index_offset > index_count-strip_indices ||
                            strip_vertices == 0 || strip_vertex_offset > vertex_count ||
                            strip_vertices > vertex_count-strip_vertex_offset) {
                            set_error(error, "invalid Source VTX strip range");
                            return false;
                        }
                        if (strip_bones != 0 || bone_state_changes != 0) {
                            set_error(error, "unsupported Source VTX bone skinning");
                            return false;
                        }
                        const std::uint8_t flags=bytes[strip+18];
                        if (flags != kTriList && flags != kTriStrip) {
                            set_error(error, "unsupported Source VTX strip primitive");
                            return false;
                        }
                        std::vector<std::uint32_t> strip_local;
                        strip_local.reserve(strip_indices);
                        for (std::uint32_t ii=0; ii<strip_indices; ++ii) {
                            std::uint16_t index=0;
                            const std::size_t at=indices+static_cast<std::size_t>(strip_index_offset+ii)*2;
                            if (!read_u16(bytes,at,index) || index < strip_vertex_offset ||
                                index >= strip_vertex_offset+strip_vertices) {
                                set_error(error, "Source VTX strip index is outside its vertex range");
                                return false;
                            }
                            strip_local.push_back(vertex_map[index]);
                        }
                        if (flags == kTriList) {
                            if (strip_indices % 3 != 0) {
                                set_error(error, "Source VTX triangle list has incomplete triangle");
                                return false;
                            }
                            for (std::uint32_t ii=0; ii<strip_indices; ++ii)
                                decoded_indices.push_back(strip_local[ii]);
                        } else {
                            for (std::uint32_t ii=2; ii<strip_indices; ++ii) {
                                const std::uint32_t a=strip_local[ii-2];
                                const std::uint32_t b=strip_local[ii-1];
                                const std::uint32_t c=strip_local[ii];
                                if (a==b || b==c || a==c) continue;
                                if ((ii & 1u) == 0) {
                                    decoded_indices.push_back(a);
                                    decoded_indices.push_back(b);
                                } else {
                                    decoded_indices.push_back(b);
                                    decoded_indices.push_back(a);
                                }
                                decoded_indices.push_back(c);
                            }
                        }
                        if (decoded_indices.size() > 3u*1000000u) {
                            set_error(error, "Source VTX mesh exceeds triangle limit");
                            return false;
                        }
                    }
                }
            }
        }
    }
    if (decoded_indices.empty() || decoded_indices.size()%3 != 0) {
        set_error(error, "Source VTX contains no supported triangles");
        return false;
    }
    asset.indices=std::move(decoded_indices);
    return true;
}


} } // namespace sandbox::studio
