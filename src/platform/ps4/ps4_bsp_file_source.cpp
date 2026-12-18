#include "ps4_bsp_file_source.hpp"

#include <cerrno>
#include <cstdint>
#include <fcntl.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace sandbox { namespace platform {
namespace {
bool safe_relative_map_path(const std::string& path) {
    return bsp::MapLoader::is_safe_map_path(path);
}
}

Ps4BspFileSource::Ps4BspFileSource(std::string content_root)
    : content_root_(std::move(content_root)) {
    while (content_root_.size() > 1 && content_root_.back() == '/')
        content_root_.pop_back();
}

bool Ps4BspFileSource::read_file(const std::string& relative_path,
                                 std::size_t maximum_bytes,
                                 std::vector<std::uint8_t>& out) {
    if (!safe_relative_map_path(relative_path) || content_root_.empty() ||
        maximum_bytes == 0)
        return false;

    const std::string full_path = content_root_ + "/" + relative_path;
    const int fd = ::open(full_path.c_str(), O_RDONLY);
    if (fd < 0) return false;

    struct stat info {};
    if (::fstat(fd, &info) != 0 || !S_ISREG(info.st_mode) ||
        info.st_size <= 0 ||
        static_cast<unsigned long long>(info.st_size) >
            static_cast<unsigned long long>(maximum_bytes)) {
        ::close(fd);
        return false;
    }

    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(info.st_size));
    std::size_t offset = 0;
    while (offset < bytes.size()) {
        const ssize_t count = ::read(fd, bytes.data() + offset, bytes.size() - offset);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) {
            ::close(fd);
            return false;
        }
        offset += static_cast<std::size_t>(count);
    }
    ::close(fd);
    out = std::move(bytes);
    return true;
}

} } // namespace sandbox::platform
