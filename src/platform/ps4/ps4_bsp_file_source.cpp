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
bool safe_component(const std::string& value) {
    if (value.empty() || value == "." || value == "..") return false;
    for (unsigned char c : value) {
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.'))
            return false;
    }
    return true;
}

bool split_safe_path(const std::string& path,
                     std::vector<std::string>& parts) {
    if (path.empty() || path.size() > 240 || path[0] == '/' ||
        path.back() == '/' || path.find('\\\\') != std::string::npos ||
        path.find(':') != std::string::npos)
        return false;
    std::size_t start = 0;
    while (start < path.size()) {
        const std::size_t slash = path.find('/', start);
        const std::size_t end = slash == std::string::npos ? path.size() : slash;
        const std::string component = path.substr(start, end - start);
        if (!safe_component(component)) return false;
        parts.push_back(component);
        if (slash == std::string::npos) break;
        start = slash + 1;
    }
    return !parts.empty();
}

bool read_regular_file(int fd, std::size_t maximum_bytes,
                       std::vector<std::uint8_t>& out) {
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

bool read_installed_addon_file(const std::string& root,
                               const std::vector<std::string>& parts,
                               std::size_t maximum_bytes,
                               std::vector<std::uint8_t>& out) {
    if (parts.size() < 3 || parts[0] != "addons" ||
        !safe_component(parts[1]) || root.empty())
        return false;

    int current = ::open(root.c_str(), O_RDONLY | O_DIRECTORY
#ifdef O_NOFOLLOW
                         | O_NOFOLLOW
#endif
    );
    if (current < 0) return false;

    int next = ::openat(current, parts[1].c_str(), O_RDONLY | O_DIRECTORY
#ifdef O_NOFOLLOW
                        | O_NOFOLLOW
#endif
    );
    ::close(current);
    if (next < 0) return false;
    current = next;

    for (std::size_t i = 2; i + 1 < parts.size(); ++i) {
        next = ::openat(current, parts[i].c_str(), O_RDONLY | O_DIRECTORY
#ifdef O_NOFOLLOW
                        | O_NOFOLLOW
#endif
        );
        ::close(current);
        if (next < 0) return false;
        current = next;
    }

    const int file = ::openat(current, parts.back().c_str(), O_RDONLY
#ifdef O_NOFOLLOW
                              | O_NOFOLLOW
#endif
    );
    ::close(current);
    return file >= 0 && read_regular_file(file, maximum_bytes, out);
}
} // namespace

Ps4BspFileSource::Ps4BspFileSource(std::string content_root,
                                   std::string addon_root)
    : content_root_(std::move(content_root)),
      addon_root_(std::move(addon_root)) {
    while (content_root_.size() > 1 && content_root_.back() == '/')
        content_root_.pop_back();
    while (addon_root_.size() > 1 && addon_root_.back() == '/')
        addon_root_.pop_back();
}

bool Ps4BspFileSource::read_file(const std::string& relative_path,
                                 std::size_t maximum_bytes,
                                 std::vector<std::uint8_t>& out) {
    if (content_root_.empty() || maximum_bytes == 0) return false;
    std::vector<std::string> parts;
    if (!split_safe_path(relative_path, parts)) return false;

    if (parts[0] == "addons")
        return read_installed_addon_file(addon_root_, parts, maximum_bytes, out);

    const std::string full_path = content_root_ + "/" + relative_path;
    const int fd = ::open(full_path.c_str(), O_RDONLY
#ifdef O_NOFOLLOW
                          | O_NOFOLLOW
#endif
    );
    return fd >= 0 && read_regular_file(fd, maximum_bytes, out);
}

} } // namespace sandbox::platform
