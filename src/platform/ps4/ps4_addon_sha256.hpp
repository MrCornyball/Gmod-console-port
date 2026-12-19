#pragma once

#include "../../game/addon_installer.hpp"

namespace sandbox { namespace platform {

// Portable SHA-256 verifier used by the PS4 addon installer.
class Ps4AddonSha256Verifier final : public game::IAddonHashVerifier {
public:
    bool matches_sha256(const std::string& bytes,
                        const std::string& expected_hex) override;
};

} } // namespace sandbox::platform
