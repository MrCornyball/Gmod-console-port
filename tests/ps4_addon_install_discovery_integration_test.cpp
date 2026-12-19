#include "../src/game/addon_installer.hpp"
#include "../src/platform/ps4/ps4_addon_sha256.hpp"
#include "../src/platform/ps4/ps4_addon_storage.hpp"
#include "../src/platform/ps4/ps4_installed_addon_source.hpp"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

using namespace sandbox::game;
using namespace sandbox::platform;

int main() {
    char pattern[] = "/tmp/ps4-addon-install-discovery-XXXXXX";
    char* root = ::mkdtemp(pattern);
    assert(root != nullptr);

    AddonManifest manifest;
    manifest.id = "local.props";
    manifest.name = "Local Props";
    manifest.author = "Tester";
    manifest.version = "1.0.0";
    AddonFileEntry file;
    file.path = "lua/autorun/init.lua";
    file.sha256 = "3a6eb0790f39ac87c94f3856b2dd2c5d110e6811602261a9a923d3bb23adc8b7";
    file.size_bytes = 4;
    manifest.files.push_back(file);
    std::vector<AddonPayload> payloads(1);
    payloads[0].path = file.path;
    payloads[0].bytes = "data";

    Ps4AddonSha256Verifier verifier;
    Ps4AddonStorageTransaction storage(root);
    AddonInstaller installer(1, verifier, storage);
    std::string error;
    assert(installer.install(manifest, payloads, &error));

    Ps4InstalledAddonSource discovery(root);
    std::vector<AddonManifest> found;
    assert(discovery.list_installed(found, &error));
    assert(found.size() == 1);
    assert(found[0].id == manifest.id);
    assert(found[0].name == manifest.name);
    assert(found[0].author == manifest.author);
    assert(found[0].version == manifest.version);
    assert(found[0].files.size() == 1);
    assert(found[0].files[0].path == file.path);

    const std::string addon = std::string(root) + "/local.props";
    assert(::unlink((addon + "/addon.manifest").c_str()) == 0);
    assert(::unlink((addon + "/lua/autorun/init.lua").c_str()) == 0);
    assert(::rmdir((addon + "/lua/autorun").c_str()) == 0);
    assert(::rmdir((addon + "/lua").c_str()) == 0);
    assert(::rmdir(addon.c_str()) == 0);
    assert(::rmdir(root) == 0);
    return 0;
}
