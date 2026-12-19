#include "../src/game/addon_manifest.hpp"

#include <cassert>
#include <string>

using namespace sandbox::game;

static AddonManifest valid_manifest() {
    AddonManifest manifest;
    manifest.id = "community.props_pack";
    manifest.name = "Community Props Pack";
    manifest.author = "Sandbox Creator";
    manifest.version = "1.2.0";
    AddonFileEntry file;
    file.path = "lua/autorun/props_pack.lua";
    file.sha256 = std::string(64, 'a');
    file.size_bytes = 1024;
    manifest.files.push_back(file);
    return manifest;
}

int main() {
    std::string error;
    AddonManifest manifest = valid_manifest();
    assert(validate_addon_manifest(manifest, 1, &error));
    assert(error.empty());

    AddonManifest bad = manifest;
    bad.name = "Injected\\nauthor=attacker";
    assert(!validate_addon_manifest(bad, 1));
    bad = manifest;
    bad.version = "1.2";
    assert(!validate_addon_manifest(bad, 1));
    bad = manifest;
    bad.game_api_version = 2;
    assert(!validate_addon_manifest(bad, 1));
    bad = manifest;
    bad.files[0].path = "../escape.lua";
    assert(!validate_addon_manifest(bad, 1));
    bad = manifest;
    bad.files[0].path = "bin/payload.so";
    assert(!validate_addon_manifest(bad, 1));
    bad = manifest;
    bad.files[0].path = "bin/payload.prx";
    assert(!validate_addon_manifest(bad, 1));
    bad = manifest;
    bad.files[0].sha256 = "not-a-hash";
    assert(!validate_addon_manifest(bad, 1));
    bad = manifest;
    bad.files.push_back(bad.files[0]);
    assert(!validate_addon_manifest(bad, 1));
    bad = manifest;
    bad.files[0].size_bytes = kAddonMaxFileBytes + 1;
    assert(!validate_addon_manifest(bad, 1));
    bad = manifest;
    bad.files[0].size_bytes = 0;
    assert(!validate_addon_manifest(bad, 1));
    bad = manifest;
    bad.files.clear();
    assert(!validate_addon_manifest(bad, 1));
    return 0;
}
