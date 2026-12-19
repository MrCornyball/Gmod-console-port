#include "../src/platform/ps4/ps4_addon_script_source.hpp"

#include <cassert>
#include <cerrno>
#include <cstdlib>
#include <fstream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

using sandbox::platform::Ps4AddonScriptSource;

static void write_file(const std::string& path, const std::string& data) {
    std::ofstream file(path.c_str(), std::ios::binary);
    assert(file.good());
    file << data;
    assert(file.good());
}

int main() {
    char temp[] = "/tmp/ps4-addon-script-source-XXXXXX";
    char* root = ::mkdtemp(temp);
    assert(root);
    const std::string base(root);
    assert(::mkdir((base + "/community.test").c_str(), 0700) == 0);
    assert(::mkdir((base + "/community.test/lua").c_str(), 0700) == 0);
    assert(::mkdir((base + "/community.test/lua/autorun").c_str(), 0700) == 0);
    write_file(base + "/community.test/lua/autorun/init.lua", "return true");

    Ps4AddonScriptSource source(base);
    std::string bytes, error;
    assert(source.read_script("community.test", "lua/autorun/init.lua", bytes, &error));
    assert(bytes == "return true");

    assert(!source.read_script("../escape", "lua/autorun/init.lua", bytes, &error));
    assert(!source.read_script("community.test", "../secret.lua", bytes, &error));
    assert(!source.read_script("community.test", "lua/autorun/readme.txt", bytes, &error));

    assert(::symlink("/etc/passwd",
        (base + "/community.test/lua/autorun/link.lua").c_str()) == 0);
    assert(!source.read_script("community.test", "lua/autorun/link.lua", bytes, &error));

    // A symlink used as an intermediate directory must not be followed either.
    assert(::symlink("/etc", (base + "/community.test/lua/external").c_str()) == 0);
    assert(!source.read_script("community.test", "lua/external/passwd", bytes, &error));

    // Nor may the configured addon root itself be a symlink.
    const std::string root_link = base + "-link";
    assert(::symlink(base.c_str(), root_link.c_str()) == 0);
    Ps4AddonScriptSource linked_root(root_link);
    assert(!linked_root.read_script("community.test", "lua/autorun/init.lua", bytes, &error));

    std::string huge(256u * 1024u + 1u, 'x');
    write_file(base + "/community.test/lua/autorun/huge.lua", huge);
    assert(!source.read_script("community.test", "lua/autorun/huge.lua", bytes, &error));

    ::unlink(root_link.c_str());
    ::unlink((base + "/community.test/lua/external").c_str());
    ::unlink((base + "/community.test/lua/autorun/huge.lua").c_str());
    ::unlink((base + "/community.test/lua/autorun/link.lua").c_str());
    ::unlink((base + "/community.test/lua/autorun/init.lua").c_str());
    ::rmdir((base + "/community.test/lua/autorun").c_str());
    ::rmdir((base + "/community.test/lua").c_str());
    ::rmdir((base + "/community.test").c_str());
    ::rmdir(base.c_str());
    return 0;
}
