#include "../src/game/addon_archive_package_source.hpp"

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
static std::string package_for(const std::string& id, const std::string& version) {
    const std::string path = "lua/autorun/init.lua";
    const std::string data = "data";
    const std::string manifest = "id=" + id + "\nname=Props\nauthor=Tester\nversion=" +
        version + "\nformat_version=1\ngame_api_version=1\nfile=" + path + "|" +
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
class FakeTransport final : public IAddonArchiveTransport {
public:
    std::string bytes;
    bool succeeds = true;
    int calls = 0;
    std::size_t requested_limit = 0;
    bool fetch_archive(const std::string&, const std::string&,
                       std::size_t max_response_bytes,
                       std::string& out, std::string* error) override {
        requested_limit = max_response_bytes;
        ++calls;
        if (!succeeds) {
            if (error) *error = "offline";
            return false;
        }
        out = bytes;
        return true;
    }
};
int main() {
    FakeTransport transport;
    transport.bytes = package_for("community.props", "1.0.0");
    AddonArchivePackageSource source(transport, 1);
    AddonManifest manifest;
    std::vector<AddonPayload> payloads;
    std::string error;
    assert(source.fetch("community.props", "1.0.0", manifest, payloads, &error));
    assert(transport.calls == 1);
    assert(transport.requested_limit == kAddonMaxArchiveBytes);
    assert(manifest.id == "community.props" && manifest.version == "1.0.0");
    assert(payloads.size() == 1 && payloads[0].bytes == "data");

    assert(!source.fetch("different.id", "1.0.0", manifest, payloads, &error));
    assert(error.find("identity") != std::string::npos);
    transport.bytes = "not-a-package";
    assert(!source.fetch("community.props", "1.0.0", manifest, payloads, &error));
    transport.succeeds = false;
    assert(!source.fetch("community.props", "1.0.0", manifest, payloads, &error));
    assert(error == "offline");
    return 0;
}
