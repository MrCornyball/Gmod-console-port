#pragma once

#include "../../engine/bsp/bsp_map_loader.hpp"

#include <string>

namespace sandbox { namespace platform {

class Ps4BspFileSource final : public bsp::IFileSource {
public:
    explicit Ps4BspFileSource(std::string content_root = "/app0");
    bool read_file(const std::string& relative_path, std::size_t maximum_bytes,
                   std::vector<std::uint8_t>& out) override;

private:
    std::string content_root_;
};

} } // namespace sandbox::platform
