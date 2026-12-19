#include "../src/platform/ps4/ps4_bsp_file_source.hpp"

#include <cassert>
#include <cstdlib>
#include <fstream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

using sandbox::platform::Ps4BspFileSource;

static void make_dir(const std::string& path) {
    assert(::mkdir(path.c_str(), 0700) == 0);
}
static void write_file(const std::string& path, const std::string& bytes) {
    std::ofstream file(path.c_str(), std::ios::binary);
    assert(file.good());
    file << bytes;
    assert(file.good());
}

int main() {
    char temp[] = "/tmp/ps4-bsp-file-source-XXXXXX";
    char* root = ::mkdtemp(temp);
    assert(root);
    const std::string base(root);
    const std::string content = base + "/app0";
    const std::string addons = base + "/addons";
    make_dir(content);
    make_dir(content + "/models");
    make_dir(content + "/maps");
    make_dir(addons);
    make_dir(addons + "/sample.addon");
    make_dir(addons + "/sample.addon/models");
    write_file(content + "/models/builtin.mdl", "builtin");
    write_file(content + "/maps/test.bsp", "map");
    write_file(addons + "/sample.addon/models/custom.mdl", "addon-model");

    Ps4BspFileSource source(content, addons);
    std::vector<std::uint8_t> bytes;
    assert(source.read_file("models/builtin.mdl", 64, bytes));
    assert(std::string(bytes.begin(), bytes.end()) == "builtin");
    assert(source.read_file("addons/sample.addon/models/custom.mdl", 64, bytes));
    assert(std::string(bytes.begin(), bytes.end()) == "addon-model");
    assert(source.read_file("maps/test.bsp", 64, bytes));
    assert(std::string(bytes.begin(), bytes.end()) == "map");
    assert(!source.read_file("addons/../outside/models/custom.mdl", 64, bytes));
    assert(!source.read_file("/addons/sample.addon/models/custom.mdl", 64, bytes));
    assert(!source.read_file("addons/sample.addon/models/custom.mdl", 4, bytes));

    assert(::symlink("/etc/passwd",
        (addons + "/sample.addon/models/link.mdl").c_str()) == 0);
    assert(!source.read_file("addons/sample.addon/models/link.mdl", 4096, bytes));
    assert(::symlink("/etc",
        (addons + "/sample.addon/models/external").c_str()) == 0);
    assert(!source.read_file("addons/sample.addon/models/external/passwd", 4096, bytes));

    ::unlink((addons + "/sample.addon/models/external").c_str());
    ::unlink((addons + "/sample.addon/models/link.mdl").c_str());
    ::unlink((addons + "/sample.addon/models/custom.mdl").c_str());
    ::rmdir((addons + "/sample.addon/models").c_str());
    ::rmdir((addons + "/sample.addon").c_str());
    ::rmdir(addons.c_str());
    ::unlink((content + "/models_builtin.mdl").c_str());
    ::unlink((content + "/maps_test.bsp").c_str());
    ::rmdir(content.c_str());
    ::rmdir(base.c_str());
    return 0;
}
