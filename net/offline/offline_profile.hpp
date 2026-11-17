// offline_profile.hpp — immutable paths and identity for independent offline worlds.
// Header-only so both the 3DS target and PC-side tests can use the same profile contract.
#pragma once

#include <cstdint>
#include <cstring>
#include <string>

namespace w3n {
namespace offline {

enum class ProfileId : uint8_t {
    Vanilla = 0,
    Turtle = 1,
};

struct ProfilePaths {
    ProfileId id;
    const char* key;
    const char* displayName;
    const char* root;
    const char* worldPack;
    const char* samplePack;
    const char* savePath;
    const char* aiModel;
    const char* languageModel;   // P7.2 conversational package (profile-specific)
    const char* assetRoot;
    const char* legacyWorldPack;  // Vanilla-only migration input; never used by Turtle.
    const char* legacySavePath;   // Vanilla-only migration input; never used by Turtle.
};

inline const ProfilePaths& profilePaths(ProfileId id) {
    static const ProfilePaths vanilla = {
        ProfileId::Vanilla,
        "vanilla",
        "Vanilla 1.12.1",
        "sdmc:/3ds/w3dproto/profiles/vanilla",
        "sdmc:/3ds/w3dproto/profiles/vanilla/world.w3do",
        "sdmc:/3ds/w3dproto/profiles/vanilla/world_sample.w3do",
        "sdmc:/3ds/w3dproto/profiles/vanilla/saves/profile.w3d",
        "sdmc:/3ds/w3dproto/profiles/vanilla/party.w3nn",
        "sdmc:/3ds/w3dproto/profiles/vanilla/party_en.w3lang",
        "sdmc:/3ds/w3dproto/profiles/vanilla/assets",
        "sdmc:/3ds/w3dproto/offline.w3do",
        "sdmc:/3ds/w3dproto/offline/profile.w3d"
    };
    static const ProfilePaths turtle = {
        ProfileId::Turtle,
        "turtle",
        "Turtle WoW",
        "sdmc:/3ds/w3dproto/profiles/turtle",
        "sdmc:/3ds/w3dproto/profiles/turtle/world.w3do",
        "sdmc:/3ds/w3dproto/profiles/turtle/world_sample.w3do",
        "sdmc:/3ds/w3dproto/profiles/turtle/saves/profile.w3d",
        "sdmc:/3ds/w3dproto/profiles/turtle/party.w3nn",
        "sdmc:/3ds/w3dproto/profiles/turtle/party_en.w3lang",
        "sdmc:/3ds/w3dproto/profiles/turtle/assets",
        nullptr,
        nullptr
    };
    return id == ProfileId::Turtle ? turtle : vanilla;
}

inline const char* profileKey(ProfileId id) {
    return profilePaths(id).key;
}

inline bool parseProfileId(const std::string& value, ProfileId& out) {
    if (value == "vanilla" || value == "1.12" || value == "1.12.1") {
        out = ProfileId::Vanilla;
        return true;
    }
    if (value == "turtle" || value == "turtle-wow" || value == "1.18") {
        out = ProfileId::Turtle;
        return true;
    }
    return false;
}

inline ProfileId otherProfile(ProfileId id) {
    return id == ProfileId::Vanilla ? ProfileId::Turtle : ProfileId::Vanilla;
}

} // namespace offline
} // namespace w3n
