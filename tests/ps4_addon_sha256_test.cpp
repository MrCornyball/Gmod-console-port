#include "../src/platform/ps4/ps4_addon_sha256.hpp"
#include <cassert>
using sandbox::platform::Ps4AddonSha256Verifier;
int main() {
    Ps4AddonSha256Verifier verifier;
    assert(verifier.matches_sha256("", "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
    assert(verifier.matches_sha256("abc", "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
    assert(verifier.matches_sha256("data", "3a6eb0790f39ac87c94f3856b2dd2c5d110e6811602261a9a923d3bb23adc8b7"));
    assert(!verifier.matches_sha256("abc", "0000000000000000000000000000000000000000000000000000000000000000"));
    return 0;
}
