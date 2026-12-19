#include "ps4_addon_state_store.hpp"

#include <cerrno>
#include <cstdio>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <set>
#include <string>
#include <utility>

namespace sandbox { namespace platform {
namespace {
constexpr std::size_t kMaxStateBytes = 64u * 1024u;
constexpr std::size_t kMaxStates = 512u;

void set_error(std::string* error, const char* message) {
    if (error) *error = message;
}

bool valid_id(const std::string& id) {
    if (id.empty() || id.size() > 128 || id[0] == '.' ||
        id[0] == '-' || id[0] == '_') return false;
    for (unsigned char c : id) {
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.'))
            return false;
    }
    return true;
}

bool read_all(int fd, std::string& contents, std::size_t size) {
    contents.assign(size, '\0');
    std::size_t offset = 0;
    while (offset < size) {
        const ssize_t count = ::read(fd, &contents[0] + offset, size - offset);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) return false;
        offset += static_cast<std::size_t>(count);
    }
    return true;
}

bool write_all(int fd, const std::string& contents) {
    std::size_t offset = 0;
    while (offset < contents.size()) {
        const ssize_t count = ::write(fd, contents.data() + offset,
                                      contents.size() - offset);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) return false;
        offset += static_cast<std::size_t>(count);
    }
    return true;
}
} // namespace

Ps4AddonStateStore::Ps4AddonStateStore(std::string file_path)
    : path_(std::move(file_path)) {}

bool Ps4AddonStateStore::load(std::vector<game::AddonUserState>& states,
                              std::string* error) {
    if (error) error->clear();
    const int fd = ::open(path_.c_str(), O_RDONLY
#ifdef O_NOFOLLOW
                          | O_NOFOLLOW
#endif
    );
    if (fd < 0) {
        if (errno == ENOENT) {
            states.clear();
            return true;
        }
        set_error(error, "could not open addon state file");
        return false;
    }
    struct stat info {};
    if (::fstat(fd, &info) != 0 || !S_ISREG(info.st_mode) ||
        info.st_size < 0 ||
        static_cast<unsigned long long>(info.st_size) > kMaxStateBytes) {
        ::close(fd);
        set_error(error, "addon state file is invalid or too large");
        return false;
    }
    std::string contents;
    if (!read_all(fd, contents, static_cast<std::size_t>(info.st_size))) {
        ::close(fd);
        set_error(error, "could not read addon state file");
        return false;
    }
    ::close(fd);

    std::vector<game::AddonUserState> parsed;
    std::set<std::string> seen;
    std::size_t start = 0;
    while (start < contents.size()) {
        const std::size_t newline = contents.find('\n', start);
        const std::size_t end = newline == std::string::npos
            ? contents.size() : newline;
        const std::string line = contents.substr(start, end - start);
        start = newline == std::string::npos ? contents.size() : newline + 1;
        if (line.empty()) continue;
        const std::size_t a = line.find('|');
        const std::size_t b = a == std::string::npos
            ? std::string::npos : line.find('|', a + 1);
        if (a == std::string::npos || b == std::string::npos ||
            line.find('|', b + 1) != std::string::npos) {
            set_error(error, "addon state row is malformed");
            return false;
        }
        game::AddonUserState state;
        state.addon_id = line.substr(0, a);
        const std::string enabled = line.substr(a + 1, b - a - 1);
        const std::string favorite = line.substr(b + 1);
        if (!valid_id(state.addon_id) ||
            (enabled != "0" && enabled != "1") ||
            (favorite != "0" && favorite != "1") ||
            !seen.insert(state.addon_id).second ||
            parsed.size() >= kMaxStates) {
            set_error(error, "addon state row contains invalid or duplicate values");
            return false;
        }
        state.enabled = enabled == "1";
        state.favorite = favorite == "1";
        parsed.push_back(std::move(state));
    }
    states.swap(parsed);
    return true;
}

bool Ps4AddonStateStore::save(const std::vector<game::AddonUserState>& states,
                              std::string* error) {
    if (error) error->clear();
    if (path_.empty() || states.size() > kMaxStates) {
        set_error(error, "addon state path or entry count is invalid");
        return false;
    }
    std::string contents;
    std::set<std::string> seen;
    for (const game::AddonUserState& state : states) {
        if (!valid_id(state.addon_id) || !seen.insert(state.addon_id).second) {
            set_error(error, "addon state contains an invalid or duplicate ID");
            return false;
        }
        contents += state.addon_id;
        contents += state.enabled ? "|1|" : "|0|";
        contents += state.favorite ? "1\n" : "0\n";
    }
    if (contents.size() > kMaxStateBytes) {
        set_error(error, "addon state data exceeds its size limit");
        return false;
    }
    const std::string temporary = path_ + ".tmp";
    ::unlink(temporary.c_str());
    const int fd = ::open(temporary.c_str(), O_WRONLY | O_CREAT | O_EXCL
#ifdef O_NOFOLLOW
                          | O_NOFOLLOW
#endif
                          , 0600);
    if (fd < 0) {
        set_error(error, "could not create temporary addon state file");
        return false;
    }
    const bool written = write_all(fd, contents) && ::fsync(fd) == 0;
    const int close_result = ::close(fd);
    if (!written || close_result != 0 || ::rename(temporary.c_str(), path_.c_str()) != 0) {
        ::unlink(temporary.c_str());
        set_error(error, "could not commit addon state file");
        return false;
    }
    return true;
}

} } // namespace sandbox::platform
