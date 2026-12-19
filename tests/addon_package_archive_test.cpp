#include "../src/game/addon_package_archive.hpp"

#include <cassert>
#include <cstdint>
#include <string>
#include <vector>

using namespace sandbox::game;

static void put_u16(std::string& out, std::uint16_t value) {
    out.push_back(static_cast<char>(value & 0xffu));
    out.push_back(static_cast<char>((value >> 8) & 0xffu));
}
static void put_u32(std::string& out, std::uint32_t value) {
    for (unsigned shift = 0; shift < 32; shift += 8)
        out.push_back(static_cast<char>((value >> shift) & 0xffu));
}
static std::string make_package() {
    const std::string path = "lua/autorun/init.lua";
    const std::string data = "data";
    const std::string manifest =
        "id=community.props\nname=Props\nauthor=Tester\nversion=1.0.0\n"
        "format_version=1\ngame_api_version=1\nfile=" + path + "|" +
        std::string(64, 'a') + "|4\n";
    std::string bytes = "SBOXADD1";
    put_u32(bytes, static_cast<std::uint32_t>(manifest.size()));
    bytes += manifest;
    put_u32(bytes, 1);
    put_u16(bytes, static_cast<std::uint16_t>(path.size()));
    bytes += path;
    put_u32(bytes, static_cast<std::uint32_t>(data.size()));
    bytes += data;
    return bytes;
}
int main() {
    const std::string package = make_package();
    AddonManifest manifest;
    std::vector<AddonPayload> payloads;
    std::string error;
    assert(AddonPackageArchive::parse(package, 1, manifest, payloads, &error));
    assert(manifest.id == "community.props");
    assert(manifest.files.size() == 1);
    assert(payloads.size() == 1 && payloads[0].path == "lua/autorun/init.lua");
    assert(payloads[0].bytes == "data");

    AddonManifest unchanged = manifest;
    std::vector<AddonPayload> unchanged_payloads = payloads;
    std::string bad = package;
    bad[0] = 'X';
    assert(!AddonPackageArchive::parse(bad, 1, manifest, payloads, &error));
    assert(manifest.id == unchanged.id && payloads[0].bytes == unchanged_payloads[0].bytes);

    bad = package;
    bad.push_back('!');
    assert(!AddonPackageArchive::parse(bad, 1, manifest, payloads, &error));
    bad = package;
    bad[8] = static_cast<char>(0xff);
    bad[9] = static_cast<char>(0xff);
    bad[10] = static_cast<char>(0xff);
    bad[11] = static_cast<char>(0x7f);
    assert(!AddonPackageArchive::parse(bad, 1, manifest, payloads, &error));
    bad = package;
    // Change payload length from four bytes to three.
    const std::size_t payload_size_offset = count_offset + 4 +
        std::string("lua/autorun/init.lua").size();
    bad[payload_size_offset] = 3;
    assert(!AddonPackageArchive::parse(bad, 1, manifest, payloads, &error));
    bad = package;
    // Corrupt the encoded payload count.
    const std::size_t count_offset = 12 + std::string(
        "id=community.props\nname=Props\nauthor=Tester\nversion=1.0.0\n"
        "format_version=1\ngame_api_version=1\nfile=lua/autorun/init.lua|" +
        std::string(64, 'a') + "|4\n").size();
    bad[count_offset] = 2;
    assert(!AddonPackageArchive::parse(bad, 1, manifest, payloads, &error));
    return 0;
}
