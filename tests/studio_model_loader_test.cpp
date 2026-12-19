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
static void putfloat(std::vector<std::uint8_t>& b, std::size_t p, float v) {
    std::uint32_t bits = 0;
    std::memcpy(&bits, &v, sizeof(v));
    put32(b, p, bits);
}
static std::vector<std::uint8_t> make_mdl() {
    std::vector<std::uint8_t> b(280, 0);
    std::memcpy(b.data(), "IDST", 4);
    put32(b, 4, 48);
    put32(b, 8, 0x12345678u);
    std::memcpy(b.data() + 12, "models/props/crate.mdl", 22);
    put32(b, 76, static_cast<std::uint32_t>(b.size()));
    putfloat(b, 104, -16); putfloat(b, 108, -16); putfloat(b, 112, -16);
    putfloat(b, 116, 16); putfloat(b, 120, 16); putfloat(b, 124, 16);
    put32(b, 232, 1);  // one body part
    put32(b, 236, 240); // body-part table follows the 240-byte header
    put32(b, 240, 16); // body-part name is relative to this record
    put32(b, 244, 1);  // one model in the body part
    std::memcpy(b.data() + 256, "crate_body", 11);
    return b;
}

class MemoryFiles final : public sandbox::bsp::IFileSource {
public:
    std::vector<std::uint8_t> bytes = make_mdl();
    std::string last_path;
    std::size_t last_limit = 0;
    bool available = true;
    bool read_file(const std::string& path, std::size_t limit,
                   std::vector<std::uint8_t>& out) override {
        last_path = path;
        last_limit = limit;
        if (!available || bytes.size() > limit) return false;
        out = bytes;
        return true;
    }
};

int main() {
    StudioModelLoader loader;
    MemoryFiles files;
    StudioModelAsset asset;
    std::string error;
    assert(StudioModelLoader::is_safe_model_path("models/props/crate.mdl"));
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
