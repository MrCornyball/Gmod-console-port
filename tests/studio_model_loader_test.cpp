#include "../src/engine/studio/studio_model_loader.hpp"

#include <cassert>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

using namespace sandbox::studio;

static void put32(std::vector<std::uint8_t>& b, std::size_t p, std::uint32_t v) {
    b[p] = static_cast<std::uint8_t>(v);
    b[p+1] = static_cast<std::uint8_t>(v >> 8);
    b[p+2] = static_cast<std::uint8_t>(v >> 16);
    b[p+3] = static_cast<std::uint8_t>(v >> 24);
}
static void put16(std::vector<std::uint8_t>& b, std::size_t p, std::uint16_t v) {
    b[p] = static_cast<std::uint8_t>(v);
    b[p+1] = static_cast<std::uint8_t>(v >> 8);
}
static void putfloat(std::vector<std::uint8_t>& b, std::size_t p, float v) {
    std::uint32_t bits = 0;
    std::memcpy(&bits, &v, sizeof(v));
    put32(b, p, bits);
}
static std::vector<std::uint8_t> make_mdl() {
    std::vector<std::uint8_t> b(560, 0);
    std::memcpy(b.data(), "IDST", 4);
    put32(b, 4, 48);
    put32(b, 8, 0x12345678u);
    std::memcpy(b.data() + 12, "models/props/crate.mdl", 22);
    put32(b, 76, static_cast<std::uint32_t>(b.size()));
    putfloat(b, 104, -16); putfloat(b, 108, -16); putfloat(b, 112, -16);
    putfloat(b, 116, 16); putfloat(b, 120, 16); putfloat(b, 124, 16);
    put32(b, 232, 1);  // one body part
    put32(b, 236, 240); // body-part table follows the 240-byte header
    put32(b, 240, 308); // body-part name at byte 548
    put32(b, 244, 1);   // one model in the body part
    put32(b, 252, 40);  // model table is relative to the body-part record
    std::memcpy(b.data() + 280, "crate_model", 12);
    put32(b, 352, 1);   // one mesh in the model
    put32(b, 356, 148); // mesh table is relative to the model record
    put32(b, 360, 5);   // model vertex count
    put32(b, 364, 144); // model starts at VVD vertex 3
    put32(b, 436, 3);   // mesh vertex count
    put32(b, 440, 2);   // mesh vertex offset within model
    std::memcpy(b.data() + 548, "crate_body", 11);
    return b;
}

static std::vector<std::uint8_t> make_vvd() {
    constexpr std::size_t vertex_count = 8;
    std::vector<std::uint8_t> b(64 + vertex_count * 48, 0);
    std::memcpy(b.data(), "IDSV", 4);
    put32(b, 4, 4); put32(b, 8, 0x12345678u);
    put32(b, 12, 1); put32(b, 16, vertex_count);
    put32(b, 48, 0); put32(b, 52, 0); put32(b, 56, 64);
    for (std::size_t i = 0; i < vertex_count; ++i) {
        const std::size_t p = 64 + i * 48;
        putfloat(b, p + 16, static_cast<float>(i + 1));
        putfloat(b, p + 20, 2.0f); putfloat(b, p + 24, 3.0f);
        putfloat(b, p + 28, 0.0f); putfloat(b, p + 32, 0.0f);
        putfloat(b, p + 36, 1.0f);
        putfloat(b, p + 40, 0.25f); putfloat(b, p + 44, 0.75f);
    }
    return b;
}


static std::vector<std::uint8_t> make_vtx() {
    std::vector<std::uint8_t> b(158, 0);
    put32(b,0,7); put32(b,16,0x12345678u); put32(b,20,1);
    put32(b,28,1); put32(b,32,36); put32(b,36,1); put32(b,40,8);
    put32(b,44,1); put32(b,48,8); put32(b,52,1); put32(b,56,12);
    put32(b,64,1); put32(b,68,9); put32(b,73,3); put32(b,77,25);
    put32(b,81,3); put32(b,85,52); put32(b,89,1); put32(b,93,58);
    for (std::uint16_t i=0; i<3; ++i) put16(b,98+i*9+4,i);
    put16(b,125,0); put16(b,127,1); put16(b,129,2);
    put32(b,131,3); put32(b,135,0); put32(b,139,3); put32(b,143,0);
    b[149]=1;
    return b;
}
class MemoryFiles final : public sandbox::bsp::IFileSource {
public:
    std::vector<std::uint8_t> bytes = make_mdl();
    std::vector<std::uint8_t> vvd = make_vvd();
    std::vector<std::uint8_t> vtx = make_vtx();
    std::string last_path;
    std::size_t last_limit = 0;
    bool available = true;
    bool read_file(const std::string& path, std::size_t limit,
                   std::vector<std::uint8_t>& out) override {
        last_path = path;
        last_limit = limit;
        if (!available) return false;
        const std::vector<std::uint8_t>* source = nullptr;
        if (path == "models/props/crate.mdl") source = &bytes;
        else if (path == "models/props/crate.vvd") source = &vvd;
        else if (path == "models/props/crate.dx90.vtx") source = &vtx;
        else return false;
        if (source->size() > limit) return false;
        out = *source;
        return true;
    }
};

int main() {
    StudioModelLoader loader;
    MemoryFiles files;
    StudioModelAsset asset;
    std::string error;
    assert(StudioModelLoader::is_safe_model_path("models/props/crate.mdl"));
    assert(StudioModelLoader::is_safe_model_path("addons/sample.addon/models/custom.mdl"));
    assert(!StudioModelLoader::is_safe_model_path("addons/../models/custom.mdl"));
    assert(!StudioModelLoader::is_safe_model_path("addons/sample.addon/scripts/custom.mdl"));
    assert(!StudioModelLoader::is_safe_model_path("../crate.mdl"));
    assert(!StudioModelLoader::is_safe_model_path("models/../crate.mdl"));
    assert(!StudioModelLoader::is_safe_model_path("models\\props\\crate.mdl"));
    assert(!StudioModelLoader::is_safe_model_path("materials/crate.vtf"));

    assert(loader.load(files, "models/props/crate.mdl", asset, &error));
    assert(error.empty());
    assert(files.last_path == "models/props/crate.mdl");
    assert(files.last_limit == StudioModelLoader::maximum_model_bytes());
    assert(asset.model_name == "models/props/crate.mdl");
    assert(asset.version == 48);
    assert(asset.checksum == 0x12345678u);
    assert(asset.hull_mins.x == -16 && asset.hull_maxs.z == 16);
    assert(asset.vertex_data_path == "models/props/crate.vvd");
    assert(asset.optimized_mesh_path == "models/props/crate.dx90.vtx");
    assert(asset.body_parts.size() == 1);
    assert(asset.body_parts[0].name == "crate_body");
    assert(asset.body_parts[0].model_count == 1);
    assert(asset.body_parts[0].models.size() == 1);
    assert(asset.body_parts[0].models[0].name == "crate_model");
    assert(asset.body_parts[0].models[0].vertex_count == 5);
    assert(asset.body_parts[0].models[0].vertex_data_offset == 3);
    assert(asset.body_parts[0].models[0].meshes.size() == 1);
    assert(asset.body_parts[0].models[0].meshes[0].vertex_count == 3);
    assert(asset.body_parts[0].models[0].meshes[0].vertex_offset == 2);
    assert(loader.load_vertex_data(files, asset, &error));
    assert(asset.vertices.size() == 8);
    assert(asset.vertices[0].position.x == 1.0f);
    assert(asset.vertices[0].position.z == 3.0f);
    assert(asset.vertices[0].u == 0.25f && asset.vertices[0].v == 0.75f);
    assert(loader.load_optimized_mesh(files, asset, &error));
    assert(asset.indices.size() == 3);
    assert(asset.indices[0] == 5 && asset.indices[1] == 6 && asset.indices[2] == 7);

    files.vtx = make_vtx();
    files.vtx[97] = 1; // strip-group flex/skinning flags
    assert(!loader.load_optimized_mesh(files, asset, &error));
    assert(error == "unsupported Source VTX strip-group features");

    files.vtx = make_vtx();
    put16(files.vtx, 147, 1); // strip uses bone transforms
    assert(!loader.load_optimized_mesh(files, asset, &error));
    assert(error == "unsupported Source VTX bone skinning");

    files.vtx = make_vtx();
    files.vtx[16] = 0;
    assert(!loader.load_optimized_mesh(files, asset, &error));
    assert(error == "invalid or mismatched Source VTX header");
    files.vtx = make_vtx();
    asset.vertices.resize(1);
    files.vvd[8] = 0;
    assert(!loader.load_vertex_data(files, asset, &error));
    assert(error == "invalid or mismatched Source VVD header");
    files.vvd = make_vvd();

    files.bytes = make_mdl();
    put32(files.bytes, 364, 145); // MDL vertexindex must be aligned to 48-byte VVD vertices
    assert(!loader.load(files, "models/props/crate.mdl", asset, &error));
    assert(error == "invalid Source MDL model record");

    files.available = false;
    assert(!loader.load(files, "models/props/crate.mdl", asset, &error));
    assert(error == "MDL file could not be read");

    files.available = true;
    files.bytes.resize(32);
    assert(!loader.load(files, "models/props/crate.mdl", asset, &error));
    assert(error == "truncated Source MDL header");

    files.bytes = make_mdl();
    put32(files.bytes, 4, 49);
    assert(!loader.load(files, "models/props/crate.mdl", asset, &error));
    assert(error == "unsupported Source MDL signature or version");

    files.bytes = make_mdl();
    put32(files.bytes, 76, 260); // body part name lies beyond declared image
    put32(files.bytes, 240, 32);
    assert(!loader.load(files, "models/props/crate.mdl", asset, &error));
    assert(error == "invalid Source MDL body-part name");

    files.bytes = make_mdl();
    put32(files.bytes, 76, 9999);
    assert(!loader.load(files, "models/props/crate.mdl", asset, &error));
    assert(error == "invalid Source MDL declared length");
    return 0;
}
