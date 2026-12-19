#include "../src/platform/ps4/ps4_local_addon_archive_transport.hpp"

#include <cassert>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <utility>
#include <vector>
#include <sys/stat.h>
#include <unistd.h>

using namespace sandbox::platform;

int main() {
    char pattern[] = "/tmp/ps4-local-addon-XXXXXX";
    char* root = ::mkdtemp(pattern);
    assert(root != nullptr);
    const std::string path = std::string(root) + "/local.props-1.0.0.sbox";
    {
        std::ofstream out(path.c_str(), std::ios::binary);
        out << "SBOXADD1";
    }
    Ps4LocalAddonArchiveTransport transport(root);
    std::string bytes, error;
    std::vector<std::pair<std::string, std::string>> packages;
    assert(transport.list_archives(packages, &error));
    assert(packages.size() == 1);
    assert(packages[0].first == "local.props" && packages[0].second == "1.0.0");
    assert(transport.fetch_archive("local.props", "1.0.0", 1024, bytes, &error));
    assert(bytes == "SBOXADD1");
    assert(!transport.fetch_archive("../escape", "1.0.0", 1024, bytes, &error));
    assert(!transport.fetch_archive("local.props", "1.0.0", 4, bytes, &error));
    assert(!transport.fetch_archive("missing", "1.0.0", 1024, bytes, &error));
    const std::string outside = std::string(root) + "-outside";
    { std::ofstream out(outside.c_str(), std::ios::binary); out << "SBOXADD1"; }
    assert(::unlink(path.c_str()) == 0);
    assert(::symlink(outside.c_str(), path.c_str()) == 0);
    assert(!transport.fetch_archive("local.props", "1.0.0", 1024, bytes, &error));
    assert(transport.list_archives(packages, &error));
    assert(packages.empty());
    ::unlink(path.c_str());
    ::unlink(outside.c_str());
    ::rmdir(root);
    return 0;
}
