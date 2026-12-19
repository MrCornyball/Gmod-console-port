#pragma once

#include "ps4_bsp_file_source.hpp"
#include "ps4_installed_addon_source.hpp"
#include "ps4_addon_state_store.hpp"
#include "ps4_addon_sha256.hpp"
#include "ps4_addon_storage.hpp"
#include "ps4_local_addon_archive_transport.hpp"
#include "ps4_addon_script_source.hpp"
#include "../../game/ps4_pad_input.hpp"
#include "../../game/sandbox_application.hpp"
#include "../../game/lua_addon_script_runtime.hpp"

#include <cstdint>
#include <memory>
#include <string>

namespace sandbox { namespace platform {

// Owns the PS4 map source, DualShock adapter, and gameplay application.
// The executable entry point supplies the active PS4 user ID and drives tick().
class Ps4SandboxBootstrap {
public:
    explicit Ps4SandboxBootstrap(std::string content_root = "/app0");
    ~Ps4SandboxBootstrap();

    Ps4SandboxBootstrap(const Ps4SandboxBootstrap&) = delete;
    Ps4SandboxBootstrap& operator=(const Ps4SandboxBootstrap&) = delete;

    bool start(std::int32_t user_id, const std::string& map_path,
               std::string* error = nullptr);
    bool start_for_initial_user(const std::string& map_path,
                                std::string* error = nullptr);
    bool install_local_addon(const std::string& addon_id,
                             const std::string& version,
                             std::string* error = nullptr);
    void stop();
    bool tick(float frame_seconds, game::SandboxFrameResult& result,
              game::SandboxCamera& camera);

    bool ready() const { return static_cast<bool>(application_); }
    game::SandboxApplication* application() { return application_.get(); }

private:
    void discover_local_packages();

    Ps4BspFileSource files_;
    Ps4InstalledAddonSource installed_addons_;
    Ps4AddonStateStore addon_state_store_;
    Ps4AddonSha256Verifier addon_hash_verifier_;
    Ps4AddonStorageTransaction addon_storage_;
    Ps4LocalAddonArchiveTransport local_addon_packages_;
    Ps4AddonScriptSource addon_scripts_;
    game::LuaAddonScriptRuntime lua_runtime_;
    game::Ps4PadInput pad_;
    std::unique_ptr<game::SandboxApplication> application_;
};

} } // namespace sandbox::platform
