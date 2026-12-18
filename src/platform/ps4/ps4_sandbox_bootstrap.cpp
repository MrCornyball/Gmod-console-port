#include "ps4_sandbox_bootstrap.hpp"

#include <orbis/libkernel.h>
#include <orbis/UserService.h>

#include <memory>
#include <utility>

namespace sandbox { namespace platform {

Ps4SandboxBootstrap::Ps4SandboxBootstrap(std::string content_root)
    : files_(std::move(content_root)) {}

Ps4SandboxBootstrap::~Ps4SandboxBootstrap() {
    stop();
}

bool Ps4SandboxBootstrap::start_for_initial_user(const std::string& map_path,
                                                     std::string* error) {
    OrbisUserServiceInitializeParams parameters{};
    parameters.priority = ORBIS_KERNEL_PRIO_FIFO_LOWEST;
    if (sceUserServiceInitialize(&parameters) < ORBIS_OK) {
        if (error) *error = "PS4 user service initialization failed";
        return false;
    }
    std::int32_t user_id = -1;
    if (sceUserServiceGetInitialUser(&user_id) < ORBIS_OK || user_id < 0) {
        if (error) *error = "no active PS4 user is available";
        return false;
    }
    return start(user_id, map_path, error);
}

bool Ps4SandboxBootstrap::start(std::int32_t user_id,
                                const std::string& map_path,
                                std::string* error) {
    if (application_ || pad_.is_open()) {
        if (error) *error = "PS4 sandbox is already running";
        return false;
    }
    if (!pad_.open(user_id)) {
        if (error) *error = "DualShock 4 initialization failed";
        return false;
    }

    std::unique_ptr<game::SandboxApplication> candidate(
        new game::SandboxApplication(files_, pad_));
    if (!candidate->start(map_path, error)) {
        candidate->stop();
        pad_.close();
        return false;
    }
    application_ = std::move(candidate);
    if (error) error->clear();
    return true;
}

void Ps4SandboxBootstrap::stop() {
    if (application_) {
        application_->stop();
        application_.reset();
    }
    pad_.close();
}

bool Ps4SandboxBootstrap::tick(float frame_seconds,
                               game::SandboxFrameResult& result,
                               game::SandboxCamera& camera) {
    return application_ && application_->tick(frame_seconds, result, camera);
}

} } // namespace sandbox::platform
