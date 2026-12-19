#include "../src/game/addon_local_package_importer.hpp"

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
static std::string package() {
    const std::string path = "lua/autorun/local.lua";
    const std::string payload = "data";
    const std::string manifest =
        "id=local.props\nname=Local Props\nauthor=Tester\nversion=1.0.0\n"
        "format_version=1\ngame_api_version=1\nfile=" + path + "|" +
        std::string(64, 'a') + "|4\n";
    std::string bytes = "SBOXADD1";
    put_u32(bytes, static_cast<std::uint32_t>(manifest.size()));
    bytes += manifest;
    put_u32(bytes, 1);
    put_u16(bytes, static_cast<std::uint16_t>(path.size()));
    bytes += path;
    put_u32(bytes, static_cast<std::uint32_t>(payload.size()));
    bytes += payload;
    return bytes;
}
class Hash final : public IAddonHashVerifier {
public:
    bool matches_sha256(const std::string& bytes, const std::string& hash) override {
        return bytes == "data" && hash == std::string(64, 'a');
    }
};
class Storage final : public IAddonStorageTransaction {
public:
    bool active = false;
    int commits = 0;
    bool begin(const std::string&, const std::string&) override {
        active = true; return true;
    }
    bool write_file(const std::string& path, const std::string& bytes) override {
        if (!active) return false;
        if (path == "addon.manifest") return bytes.find("id=local.props\n") == 0;
        return path == "lua/autorun/local.lua" && bytes == "data";
    }
    bool commit() override {
        if (!active) return false;
        active = false; ++commits; return true;
    }
    void rollback() override { active = false; }
};
int main() {
    AddonCatalogModel catalog(1);
    Hash hash;
    Storage storage;
    AddonInstaller installer(1, hash, storage);
    AddonLocalPackageImporter importer(catalog, 1, installer);
    AddonCatalogItem item;
    std::string error;

    assert(importer.install(package(), &item, &error));
    assert(item.manifest.id == "local.props");
    assert(item.installed && item.enabled && item.compatible);
    assert(catalog.find("local.props") != nullptr);
    assert(catalog.find("local.props")->installed);
    assert(storage.commits == 1);

    assert(!importer.install(package(), nullptr, &error));
    assert(error.find("already installed") != std::string::npos);
    assert(storage.commits == 1);

    // A package pre-listed by the PS4 browser is catalogued but not installed.
    AddonCatalogModel listed_catalog(1);
    AddonCatalogItem listed;
    listed.manifest.id = "local.props";
    listed.manifest.name = "Local Props";
    listed.manifest.author = "Tester";
    listed.manifest.version = "1.0.0";
    listed.manifest.files.push_back({"lua/autorun/local.lua", std::string(64, 'a'), 4});
    listed.description = "LOCAL PACKAGE";
    listed.package_size_bytes = 4;
    assert(listed_catalog.add(listed, &error));
    assert(listed_catalog.set_favorite("local.props", true));
    AddonInstaller listed_installer(1, hash, storage);
    AddonLocalPackageImporter listed_importer(listed_catalog, 1, listed_installer);
    AddonCatalogItem imported;
    assert(listed_importer.install(package(), &imported, &error));
    const AddonCatalogItem* promoted = listed_catalog.find("local.props");
    assert(promoted && promoted->installed && promoted->enabled && promoted->favorite);
    assert(imported.installed && imported.favorite);
    assert(storage.commits == 2);

    // A changed package version cannot silently replace the catalog listing.
    std::string changed_package = package();
    const std::string old_version = "version=1.0.0";
    const std::size_t version_pos = changed_package.find(old_version);
    assert(version_pos != std::string::npos);
    changed_package.replace(version_pos, old_version.size(), "version=2.0.0");
    assert(!listed_importer.install(changed_package, nullptr, &error));
    assert(error.find("does not match") != std::string::npos);
    assert(storage.commits == 2);

    assert(!importer.install("bad archive", nullptr, &error));
    assert(storage.commits == 2);
    return 0;
}
