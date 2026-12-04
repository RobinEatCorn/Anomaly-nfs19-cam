// PE fingerprint of the running game image: the pure parser/formatter plus the
// one place that reads the headers through the host's memory service.
//
// Why not `anomaly.ue5.build`'s `build_id`: the production runtime disables the
// PE fingerprint, so that call returns an empty string (see the SDK reference
// for `anomaly.ue5.build`). The four header values below are enough to tell
// one HTGame.exe build from another and cost one 8 KiB read instead of
// hashing the whole code section.
#include "internal.hpp"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace nfs2015_chase_cam::detail {

namespace {

// The DOS header, the NT headers and the section table of this image all live
// in the first pages. 8 KiB covers a 10-section PE with room to spare; a PE
// with a longer header chain is treated as unknown rather than read twice.
constexpr std::size_t kPeHeaderSpanBytes = 0x2000;
constexpr std::uint16_t kPeMachineAmd64 = 0x8664;
constexpr std::uint16_t kPeOptionalMagicPe32Plus = 0x20B;
constexpr std::size_t kPeSectionHeaderBytes = 40;
constexpr std::size_t kPeMaximumSections = 96;

class HeaderReader final {
 public:
  HeaderReader(const std::uint8_t *bytes, const std::size_t size) noexcept
      : bytes_(bytes), size_(size) {}

  [[nodiscard]] bool U16(const std::size_t offset,
                         std::uint16_t &value) const noexcept {
    if (offset > size_ || size_ - offset < sizeof(value)) {
      return false;
    }
    value = static_cast<std::uint16_t>(bytes_[offset]) |
            static_cast<std::uint16_t>(bytes_[offset + 1] << 8U);
    return true;
  }

  [[nodiscard]] bool U32(const std::size_t offset,
                         std::uint32_t &value) const noexcept {
    if (offset > size_ || size_ - offset < sizeof(value)) {
      return false;
    }
    value = static_cast<std::uint32_t>(bytes_[offset]) |
            (static_cast<std::uint32_t>(bytes_[offset + 1]) << 8U) |
            (static_cast<std::uint32_t>(bytes_[offset + 2]) << 16U) |
            (static_cast<std::uint32_t>(bytes_[offset + 3]) << 24U);
    return true;
  }

  [[nodiscard]] bool Has(const std::size_t offset,
                         const std::size_t length) const noexcept {
    return offset <= size_ && size_ - offset >= length;
  }

 private:
  const std::uint8_t *bytes_{};
  std::size_t size_{};
};

bool EqualsIgnoreCase(const char *actual,
                      const char *expected) noexcept {
  if (actual == nullptr || expected == nullptr) {
    return false;
  }
  while (*expected != '\0') {
    char value = *actual;
    if (value == '\0') {
      return false;
    }
    if (value >= 'A' && value <= 'Z') {
      value = static_cast<char>(value - 'A' + 'a');
    }
    char wanted = *expected;
    if (wanted >= 'A' && wanted <= 'Z') {
      wanted = static_cast<char>(wanted - 'A' + 'a');
    }
    if (value != wanted) {
      return false;
    }
    ++actual;
    ++expected;
  }
  return *actual == '\0';
}

}  // namespace

bool ParsePeBuildFields(const std::uint8_t *headers, const std::size_t size,
                        PeBuildFields &fields) noexcept {
  fields = PeBuildFields{};
  if (headers == nullptr || size < 0x40) {
    return false;
  }
  if (headers[0] != 'M' || headers[1] != 'Z') {
    return false;
  }
  const HeaderReader reader(headers, size);
  std::uint32_t nt_offset = 0;
  if (!reader.U32(0x3C, nt_offset) || !reader.Has(nt_offset, 0x18)) {
    return false;
  }
  if (headers[nt_offset] != 'P' || headers[nt_offset + 1] != 'E' ||
      headers[nt_offset + 2] != '\0' || headers[nt_offset + 3] != '\0') {
    return false;
  }
  std::uint16_t sections = 0;
  std::uint16_t optional_size = 0;
  if (!reader.U16(nt_offset + 6, sections) ||
      !reader.U16(nt_offset + 20, optional_size)) {
    return false;
  }
  const std::size_t optional = nt_offset + 0x18;
  if (optional_size < 0x40 || !reader.Has(optional, optional_size)) {
    return false;
  }
  std::uint16_t magic = 0;
  if (!reader.U16(optional, magic) || magic != kPeOptionalMagicPe32Plus) {
    return false;
  }
  std::uint32_t base_of_code = 0;
  std::uint32_t image_size = 0;
  if (!reader.U32(optional + 20, base_of_code) ||
      !reader.U32(optional + 56, image_size)) {
    return false;
  }
  const std::size_t table = optional + optional_size;
  if (sections == 0 || sections > kPeMaximumSections ||
      !reader.Has(table, static_cast<std::size_t>(sections) *
                              kPeSectionHeaderBytes)) {
    return false;
  }
  // Pick the section BaseOfCode points into. The names in this image were all
  // rewritten to ".std", so matching a name would find nothing (or the wrong
  // section); the address in the optional header is the only anchor that still
  // describes the code.
  std::uint32_t code_virtual_size = 0;
  bool found = false;
  for (std::uint16_t index = 0; index < sections && !found; ++index) {
    const std::size_t entry =
        table + static_cast<std::size_t>(index) * kPeSectionHeaderBytes;
    std::uint32_t virtual_size = 0;
    std::uint32_t virtual_address = 0;
    std::uint32_t raw_size = 0;
    if (!reader.U32(entry + 8, virtual_size) ||
        !reader.U32(entry + 12, virtual_address) ||
        !reader.U32(entry + 16, raw_size)) {
      return false;
    }
    const std::uint32_t span = virtual_size > raw_size ? virtual_size : raw_size;
    if (base_of_code >= virtual_address &&
        base_of_code - virtual_address < span) {
      code_virtual_size = virtual_size;
      found = true;
    }
  }
  if (!found) {
    // No BaseOfCode, or it points outside every section: the first section is
    // the code section in every PE this plugin has seen.
    if (!reader.U32(table + 8, code_virtual_size)) {
      return false;
    }
  }
  std::uint16_t machine = 0;
  std::uint32_t timestamp = 0;
  if (!reader.U16(nt_offset + 4, machine) ||
      !reader.U32(nt_offset + 8, timestamp)) {
    return false;
  }
  if (machine == 0 || image_size == 0 || code_virtual_size == 0) {
    return false;
  }
  fields.machine = machine;
  fields.timestamp = timestamp;
  fields.image_size = image_size;
  fields.code_virtual_size = code_virtual_size;
  return true;
}

bool FormatBuildFingerprint(char *destination, const std::size_t capacity,
                            const PeBuildFields &fields) noexcept {
  if (destination == nullptr || capacity == 0 || fields.machine == 0 ||
      fields.image_size == 0 || fields.code_virtual_size == 0) {
    return false;
  }
  const int written = std::snprintf(
      destination, capacity, "%s-%s-%04x-%08x-%08x-%08x",
      kBuildFingerprintGame, kBuildFingerprintPlatform,
      static_cast<unsigned>(fields.machine), fields.timestamp, fields.image_size,
      fields.code_virtual_size);
  return written > 0 && static_cast<std::size_t>(written) < capacity;
}

const char *BuildFingerprintShortId(const char *id) noexcept {
  // "<game>-<platform>-<machine>-<timestamp>-<imageSize>-<codeSize>": the tail
  // from the timestamp on is what distinguishes two builds at a glance.
  if (id == nullptr) {
    return "";
  }
  std::size_t dashes = 0;
  for (const char *at = id; *at != '\0'; ++at) {
    if (*at != '-') {
      continue;
    }
    if (++dashes == 3) {
      return at + 1;
    }
  }
  return id;
}

BuildFingerprintState ClassifyBuildFingerprint(const char *id) noexcept {
  if (id == nullptr || id[0] == '\0') {
    return kBuildFingerprintUnknown;
  }
  for (const std::string_view verified : kVerifiedBuildFingerprints) {
    if (EqualsIgnoreCase(id, verified.data())) {
      return kBuildFingerprintVerified;
    }
  }
  return kBuildFingerprintUnverified;
}

bool EnsureBuildFingerprint(Context &context) noexcept {
  VehicleRuntime &runtime = context.vehicle_runtime;
  if (runtime.fingerprint_known) {
    return true;
  }
  if (runtime.fingerprint_attempts >= kBuildFingerprintMaxAttempts) {
    return false;
  }
  ++runtime.fingerprint_attempts;
  const auto base = reinterpret_cast<std::uintptr_t>(
      GetModuleHandleW(L"HTGame.exe"));
  if (base == 0) {
    if (!runtime.fingerprint_failure_logged) {
      runtime.fingerprint_failure_logged = true;
      Log(context, ANOMALY_CORE_LOG_LEVEL_V1_WARNING,
          "build fingerprint: GetModuleHandleW(HTGame.exe) failed; the "
          "version gate falls back to the profile hash only");
    }
    return false;
  }
  if (context.core == nullptr || context.core->read_memory == nullptr) {
    return false;
  }
  std::uint8_t headers[kPeHeaderSpanBytes]{};
  const AnomalyMutableByteSpanV1 destination{headers, sizeof(headers)};
  if (context.core
          ->read_memory(context.core->user, base, destination)
          .code != ANOMALY_STATUS_V1_OK) {
    if (!runtime.fingerprint_failure_logged) {
      runtime.fingerprint_failure_logged = true;
      Log(context, ANOMALY_CORE_LOG_LEVEL_V1_WARNING,
          "build fingerprint: PE headers unreadable; the version gate falls "
          "back to the profile hash only");
    }
    return false;
  }
  PeBuildFields fields;
  char id[64]{};
  if (!ParsePeBuildFields(headers, sizeof(headers), fields) ||
      !FormatBuildFingerprint(id, sizeof(id), fields)) {
    if (!runtime.fingerprint_failure_logged) {
      runtime.fingerprint_failure_logged = true;
      Log(context, ANOMALY_CORE_LOG_LEVEL_V1_WARNING,
          "build fingerprint: the image headers are not a PE32+ image this "
          "plugin can read; the version gate falls back to the profile hash "
          "only");
    }
    return false;
  }
  std::memcpy(runtime.fingerprint, id, sizeof(runtime.fingerprint));
  runtime.fingerprint[sizeof(runtime.fingerprint) - 1] = '\0';
  runtime.fingerprint_state = ClassifyBuildFingerprint(runtime.fingerprint);
  runtime.fingerprint_known = true;
  char message[160]{};
  std::snprintf(message, sizeof(message), "build fingerprint: %s (%s)",
                runtime.fingerprint,
                runtime.fingerprint_state == kBuildFingerprintVerified
                    ? "verified"
                    : "unverified");
  Log(context, ANOMALY_CORE_LOG_LEVEL_V1_INFO, message);
  return true;
}

}  // namespace nfs2015_chase_cam::detail
