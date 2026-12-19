#include "ps4_addon_script_source.hpp"

#include <cerrno>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <utility>
#include <vector>

namespace sandbox { namespace platform {
namespace {
constexpr std::size_t kMaxScriptBytes = 256u * 1024u;

void set_error(std::string* error, const char* message) {
    if (error) *error = message;
}

bool safe_component(const std::string& value) {
    if (value.empty() || value == "." || value == "..") return false;
    for (unsigned char c : value) {
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.'))
            return false;
    }
    return true;
}

bool safe_lua_path(const std::string& path, std::vector<std::string>& parts) {
    if (path.size() < 6 || path.size() > 240 || path[0] == '/' ||
        path.compare(0, 4, "lua/") != 0 ||
        path.compare(path.size() - 4, 4, ".lua") != 0)
        return false;
    std::size_t start = 0;
    while (start < path.size()) {
        const std::size_t slash = path.find('/', start);
        const std::size_t end = slash == std::string::npos ? path.size() : slash;
        const std::string part = path.substr(start, end - start);
        if (!safe_component(part)) return false;
        parts.push_back(part);
        if (slash == std::string::npos) break;
        start = slash + 1;
    }
    return parts.size() >= 2 && parts.front() == "lua";
}
}

Ps4AddonScriptSource::Ps4AddonScriptSource(std::string installed_addons_root)
    : root_(std::move(installed_addons_root)) {
    while (root_.size() > 1 && root_.back() == '/') root_.pop_back();
}

bool Ps4AddonScriptSource::read_script(const std::string& addon_id,
                                       const std::string& relative_path,
                                       std::string& source,
                                       std::string* error) {
    source.clear();
    if (error) error->clear();
    if (!game::is_valid_spawnable_id(addon_id)) {
        set_error(error, "invalid addon ID");
        return false;
    }
    std::vector<std::string> parts;
    if (!safe_lua_path(relative_path, parts)) {
        set_error(error, "unsafe Lua script path");
        return false;
    }

    int current = ::open(root_.c_str(), O_RDONLY | O_DIRECTORY
#ifdef O_NOFOLLOW
                         | O_NOFOLLOW
#endif
    );
    if (current < 0) {
        set_error(error, "could not open installed addon root");
        return false;
    }

    int next = ::openat(current, addon_id.c_str(), O_RDONLY | O_DIRECTORY
#ifdef O_NOFOLLOW
                        | O_NOFOLLOW
#endif
    );
    ::close(current);
    if (next < 0) {
        set_error(error, "could not open installed addon directory");
        return false;
    }
    current = next;

    for (std::size_t i = 0; i + 1 < parts.size(); ++i) {
        next = ::openat(current, parts[i].c_str(), O_RDONLY | O_DIRECTORY
#ifdef O_NOFOLLOW
                        | O_NOFOLLOW
#endif
        );
        ::close(current);
        if (next < 0) {
            set_error(error, "Lua script directory is missing or unsafe");
            return false;
        }
        current = next;
    }

    int file = ::openat(current, parts.back().c_str(), O_RDONLY
#ifdef O_NOFOLLOW
                        | O_NOFOLLOW
#endif
    );
    ::close(current);
    if (file < 0) {
        set_error(error, "could not open Lua script");
        return false;
    }

    struct stat info {};
    if (::fstat(file, &info) != 0 || !S_ISREG(info.st_mode) ||
        info.st_size < 0 ||
        static_cast<unsigned long long>(info.st_size) > kMaxScriptBytes) {
        ::close(file);
        set_error(error, "Lua script is not a regular file or exceeds 256 KiB");
        return false;
    }

    std::string contents(static_cast<std::size_t>(info.st_size), '\0');
    std::size_t offset = 0;
    while (offset < contents.size()) {
        const ssize_t count = ::read(file, &contents[0] + offset,
                                     contents.size() - offset);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) {
            ::close(file);
            set_error(error, "could not read complete Lua script");
            return false;
        }
        offset += static_cast<std::size_t>(count);
    }
    ::close(file);
    source.swap(contents);
    return true;
}

} } // namespace sandbox::platform
