#include "../src/engine/bsp/bsp_map_loader.hpp"

#include <cassert>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

using namespace sandbox::bsp;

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
static std::vector<std::uint8_t> make_map() {
    const std::string entities =
        "{\n\"classname\" \"worldspawn\"\n}\n"
        "{\n\"classname\" \"info_player_start\"\n"
        "\"origin\" \"0 0 0\"\n}\n";
    const std::size_t vertex = kHeaderSize + entities.size() + 1;
    const std::size_t edge = vertex + 36;
    const std::size_t surfedge = edge + 12;
    const std::size_t face = surfedge + 12;
    const std::size_t model = face + 56;
    std::vector<std::uint8_t> b(model + 48, 0);
    std::memcpy(b.data(), "VBSP", 4);
    put32(b, 4, 20);
    std::memcpy(b.data() + kHeaderSize, entities.c_str(), entities.size() + 1);
    put32(b, 8, static_cast<std::uint32_t>(kHeaderSize));
    put32(b, 12, static_cast<std::uint32_t>(entities.size() + 1));

    put32(b, 8 + 3*16, static_cast<std::uint32_t>(vertex));
    put32(b, 8 + 3*16 + 4, 36);
    putfloat(b, vertex, 0); putfloat(b, vertex+4, 0); putfloat(b, vertex+8, 0);
    putfloat(b, vertex+12, 1); putfloat(b, vertex+16, 0); putfloat(b, vertex+20, 0);
    putfloat(b, vertex+24, 0); putfloat(b, vertex+28, 1); putfloat(b, vertex+32, 0);

    put32(b, 8 + 12*16, static_cast<std::uint32_t>(edge));
    put32(b, 8 + 12*16 + 4, 12);
    put16(b, edge, 0); put16(b, edge+2, 1);
    put16(b, edge+4, 1); put16(b, edge+6, 2);
    put16(b, edge+8, 2); put16(b, edge+10, 0);

    put32(b, 8 + 13*16, static_cast<std::uint32_t>(surfedge));
    put32(b, 8 + 13*16 + 4, 12);
    put32(b, surfedge, 0); put32(b, surfedge+4, 1); put32(b, surfedge+8, 2);

    put32(b, 8 + 7*16, static_cast<std::uint32_t>(face));
    put32(b, 8 + 7*16 + 4, 56);
    put32(b, face+4, 0); put16(b, face+8, 3);

    put32(b, 8 + 14*16, static_cast<std::uint32_t>(model));
    put32(b, 8 + 14*16 + 4, 48);
    putfloat(b, model, -10); putfloat(b, model+4, -10); putfloat(b, model+8, -1);
    putfloat(b, model+12, 10); putfloat(b, model+16, 10); putfloat(b, model+20, 1);
    put32(b, model+36, 0); put32(b, model+40, 0); put32(b, model+44, 1);
    return b;
}

class MemoryFiles final : public IFileSource {
public:
    std::vector<std::uint8_t> bytes = make_map();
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
    MapLoader loader;
    MemoryFiles files;
    MapAsset asset;
    std::string error;
    assert(MapLoader::is_safe_map_path("maps/gm_construct.bsp"));
    assert(!MapLoader::is_safe_map_path("../gm_construct.bsp"));
    assert(!MapLoader::is_safe_map_path("maps/../../data/file.bsp"));
    assert(!MapLoader::is_safe_map_path("maps\\gm_construct.bsp"));
    assert(!MapLoader::is_safe_map_path("maps/not-a-map.txt"));

    assert(loader.load(files, "maps/gm_construct.bsp", asset, &error));
    assert(error.empty());
    assert(files.last_path == "maps/gm_construct.bsp");
    assert(files.last_limit == MapLoader::maximum_map_bytes());
    assert(asset.source_path == "maps/gm_construct.bsp");
    assert(asset.document.has_world_model());
    assert(asset.document.player_spawns().size() == 1);
    assert(asset.world_mesh.vertices.size() == 3);
    assert(asset.world_mesh.indices.size() == 3);

    files.available = false;
    assert(!loader.load(files, "maps/gm_construct.bsp", asset, &error));
    assert(error == "map file could not be read");

    files.available = true;
    files.bytes.assign(8, 0);
    assert(!loader.load(files, "maps/gm_construct.bsp", asset, &error));
    assert(error == "truncated BSP header");
    return 0;
}
