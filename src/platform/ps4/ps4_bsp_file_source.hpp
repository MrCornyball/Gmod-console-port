#pragma once

#include "../../engine/bsp/bsp_map_loader.hpp"

#include <string>

namespace sandbox { namespace platform {

class Ps4BspFileSource final : public bsp::IFileSource {
public:
    explicit Ps4BspFileSource(std::string content_root = "/app0",
                              std::string addon_root = "/data/ps4_sandbox_addons");
    bool read_file(const std::string& relative_path, std::size_t maximum_bytes,
                   std::vector<std::uint8_t>& out) override;

private:
    std::string content_root_;
    std::string addon_root_;
};

} } // namespace sandbox::platform
