// PE fingerprint of the running game image (NTE 1.5.14 follow-up).
//
// The version gate used to compare only the Anomaly NTE profile hash, and that
// proves nothing about the game binary: the 1.5.14 update shipped a rebuilt
// image (engine files 5.6.1.0; the engine's own entry points moved together,
// the layout this plugin reads did not change) while the profile stayed
// byte-identical, so the gate kept reporting `ready`. The fingerprint below is
// taken from the image's own PE headers and is cheap enough to compute once at
// startup: Machine, TimeDateStamp, SizeOfImage and the code section's
// VirtualSize.
//
// The id follows Anomaly's own PE fingerprint
// (`nte-win64-<timestamp>-<imageSize>-<code section digest, first 16 hex>`) with
// that digest replaced by the section's VirtualSize, so the two ids can be
// compared field by field.
#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs2015_chase_cam::detail {

// The two words every fingerprint starts with: the game id the manifest
// declares and the platform the ABI targets.
inline constexpr const char *kBuildFingerprintGame = "nte";
inline constexpr const char *kBuildFingerprintPlatform = "win64";

// The four header values the fingerprint is built from.
struct PeBuildFields final {
  std::uint16_t machine{};
  std::uint32_t timestamp{};
  std::uint32_t image_size{};
  // VirtualSize of the code section, i.e. the section BaseOfCode points into.
  // HTGame.exe ships every section named ".std", so the section cannot be
  // found by name; the optional header's BaseOfCode is the only usable anchor.
  std::uint32_t code_virtual_size{};
};

enum BuildFingerprintState : std::uint8_t {
  // Not computed yet, or the headers could not be read. The gate then falls
  // back to the profile hash exactly as it did before 1.5.14.
  kBuildFingerprintUnknown = 0,
  // In kVerifiedBuildFingerprints: this exact image has been verified.
  kBuildFingerprintVerified = 1,
  // Computed and not in the list: a build this plugin has never been checked
  // against.
  kBuildFingerprintUnverified = 2,
};

enum GateDecision : std::uint8_t {
  // The image itself is known good: ready, whatever the profile hash says.
  kGateDecisionVerified = 0,
  // The image is unknown but the profile hash is in the allowlist: ready with
  // a warning. The layout is unproven for this exe; the runtime chain
  // cross-check and the vehicle read-failure counters are the only guard.
  kGateDecisionUnverifiedProfile = 1,
  // Neither side is known: fail closed, install no camera hooks.
  kGateDecisionReject = 2,
};

// Parse the DOS header, the NT headers and the section table out of the first
// bytes of the image. `size` is the number of bytes actually available at
// `headers`; nothing outside it is ever read.
[[nodiscard]] bool ParsePeBuildFields(const std::uint8_t *headers,
                                      std::size_t size,
                                      PeBuildFields &fields) noexcept;

// "<game>-<platform>-<machine:04x>-<timestamp:08x>-<imageSize:08x>-<codeVirtualSize:08x>",
// for example "nte-win64-8664-69cc3d0c-1161a000-0b8be7bc". Returns false when
// the buffer cannot hold the whole id.
[[nodiscard]] bool FormatBuildFingerprint(char *destination,
                                          std::size_t capacity,
                                          const PeBuildFields &fields) noexcept;

// The machine/timestamp/imageSize/VirtualSize tail of an id, for the panel.
// Returns `id` itself when it does not have the expected shape.
[[nodiscard]] const char *BuildFingerprintShortId(const char *id) noexcept;

// Classify an id against kVerifiedBuildFingerprints (case-insensitive).
[[nodiscard]] BuildFingerprintState ClassifyBuildFingerprint(
    const char *id) noexcept;

// The three-step gate policy, in one place so the test can pin it:
//   1. verified fingerprint                        -> ready
//   2. unknown fingerprint, accepted profile hash   -> ready + warning
//   3. neither                                      -> fail closed
[[nodiscard]] constexpr GateDecision DecideProfileGate(
    const bool fingerprint_verified,
    const bool profile_accepted) noexcept {
  if (fingerprint_verified) {
    return kGateDecisionVerified;
  }
  return profile_accepted ? kGateDecisionUnverifiedProfile
                          : kGateDecisionReject;
}

}  // namespace nfs2015_chase_cam::detail
