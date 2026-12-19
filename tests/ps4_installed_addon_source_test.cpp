#include "../src/platform/ps4/ps4_installed_addon_source.hpp"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

using sandbox::game::AddonManifest;
using sandbox::platform::Ps4InstalledAddonSource;

static void write_manifest(const std::string& folder, const std::string& id) {
    std::ofstream out((folder + "/addon.manifest").c_str(), std::ios::binary);
    out << "id=" << id << "\n"
        << "name=Test Addon\n"
        << "author=Local\n"
        << "version=1.0.0\n"
        << "format_version=1\n"
        << "game_api_version=1\n"
        << "file=lua/autorun/test.lua|"
        << std::string(64, 'a') << "|4\n";
}

int main() {
    char temporary[] = "/tmp/ps4-addon-source-XXXXXX";
    char* base = ::mkdtemp(temporary);
    assert(base != nullptr);
    const std::string root = std::string(base) + "/addons";
    Ps4InstalledAddonSource source(root);
    std::vector<AddonManifest> manifests;
    std::string error;

    // A missing addon root is created automatically and is a valid empty scan.
    assert(source.list_installed(manifests, &error));
    assert(manifests.empty());

    const std::string addon = root + "/community.sample";
    assert(::mkdir(addon.c_str(), 0700) == 0);
    assert(::mkdir((addon + "/lua").c_str(), 0700) == 0);
    assert(::mkdir((addon + "/lua/autorun").c_str(), 0700) == 0);
    {
        std::ofstream payload((addon + "/lua/autorun/test.lua").c_str(),
                              std::ios::binary);
        payload << "test";
    }
    write_manifest(addon, "community.sample");
    assert(source.list_installed(manifests, &error));
    assert(manifests.size() == 1);
    assert(manifests[0].id == "community.sample");
    assert(manifests[0].files.size() == 1);
    assert(manifests[0].files[0].size_bytes == 4);

    // A missing declared payload invalidates the installed addon.
    assert(::unlink((addon + "/lua/autorun/test.lua").c_str()) == 0);
    assert(!source.list_installed(manifests, &error));
    {
        std::ofstream payload((addon + "/lua/autorun/test.lua").c_str(),
                              std::ios::binary);
        payload << "test";
    }
    assert(source.list_installed(manifests, &error));

    // Symlinked addon folders are ignored rather than followed.
    const std::string link = root + "/community.link";
    assert(::symlink(addon.c_str(), link.c_str()) == 0);
    assert(source.list_installed(manifests, &error));
    assert(manifests.size() == 1);

    // Directory/manifest identity mismatch is rejected.
    const std::string wrong = root + "/community.wrong";
    assert(::mkdir(wrong.c_str(), 0700) == 0);
    write_manifest(wrong, "community.other");
    assert(!source.list_installed(manifests, &error));
    assert(!error.empty());

    ::unlink((wrong + "/addon.manifest").c_str());
    ::rmdir(wrong.c_str());
    ::unlink(link.c_str());
    ::unlink((addon + "/addon.manifest").c_str());
    ::unlink((addon + "/lua/autorun/test.lua").c_str());
    ::rmdir((addon + "/lua/autorun").c_str());
    ::rmdir((addon + "/lua").c_str());
    ::rmdir(addon.c_str());
    ::rmdir(root.c_str());
    ::rmdir(base);
    return 0;
}
