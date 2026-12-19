#include "../src/platform/ps4/ps4_addon_storage.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

using sandbox::platform::Ps4AddonStorageTransaction;
static std::string read_file(const std::string& p) {
    std::ifstream in(p.c_str(), std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), {});
}
int main() {
    const std::string root = std::string("/tmp/ps4-addon-storage-") + std::to_string(getpid());
    ::mkdir(root.c_str(), 0700);
    {
        Ps4AddonStorageTransaction tx(root);
        assert(tx.begin("test.addon", "1.0.0"));
        assert(tx.write_file("lua/autorun/init.lua", "first"));
        assert(tx.commit());
        assert(read_file(root + "/test.addon/lua/autorun/init.lua") == "first");
    }
    {
        Ps4AddonStorageTransaction tx(root);
        assert(tx.begin("test.addon", "1.1.0"));
        assert(tx.write_file("lua/autorun/init.lua", "second"));
        assert(tx.commit());
        assert(read_file(root + "/test.addon/lua/autorun/init.lua") == "second");
    }
    {
        Ps4AddonStorageTransaction tx(root);
        assert(tx.begin("test.addon", "1.2.0"));
        assert(tx.write_file("../escape.lua", "bad") == false);
        tx.rollback();
        assert(read_file(root + "/test.addon/lua/autorun/init.lua") == "second");
    }
    {
        Ps4AddonStorageTransaction tx(root);
        assert(tx.begin("test.addon", "1.3.0"));
        assert(tx.write_file("lua/autorun/init.lua", "third"));
        tx.rollback();
        assert(read_file(root + "/test.addon/lua/autorun/init.lua") == "second");
    }
    std::remove((root + "/test.addon/lua/autorun/init.lua").c_str());
    ::rmdir((root + "/test.addon/lua/autorun").c_str());
    ::rmdir((root + "/test.addon/lua").c_str());
    ::rmdir((root + "/test.addon").c_str());
    ::rmdir(root.c_str());
    return 0;
}
