// Acceptance test for the build fingerprint and the three-step version gate.
//
// It pins three things without a PE file fixture:
//   - the header parser reads Machine / TimeDateStamp / SizeOfImage / code
//     section VirtualSize, finds the code section through BaseOfCode (this
//     image renamed every section to ".std", so a name lookup cannot work) and
//     rejects malformed headers instead of reading past the buffer,
//   - the id is the documented `game-platform-machine-timestamp-imageSize-
//     codeVirtualSize` string, with the timestamp and sizes zero padded,
//   - DecideProfileGate implements the policy: a verified image opens the gate
//     on its own, an unknown image only with an allowed profile hash, and two
//     unknowns reject.
//
// The expected id below is the verified 1.5.14 build, so a formatter change
// that would stop matching it fails here. The section layout in the synthetic
// header page is unrelated to the real image: only the four fields the
// fingerprint reads are taken from it.
#include "../src/build_fingerprint.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

using nfs2015_chase_cam::detail::BuildFingerprintState;
using nfs2015_chase_cam::detail::BuildFingerprintShortId;
using nfs2015_chase_cam::detail::ClassifyBuildFingerprint;
using nfs2015_chase_cam::detail::DecideProfileGate;
using nfs2015_chase_cam::detail::FormatBuildFingerprint;
using nfs2015_chase_cam::detail::GateDecision;
using nfs2015_chase_cam::detail::kBuildFingerprintUnverified;
using nfs2015_chase_cam::detail::kBuildFingerprintVerified;
using nfs2015_chase_cam::detail::kGateDecisionReject;
using nfs2015_chase_cam::detail::kGateDecisionUnverifiedProfile;
using nfs2015_chase_cam::detail::kGateDecisionVerified;
using nfs2015_chase_cam::detail::ParsePeBuildFields;
using nfs2015_chase_cam::detail::PeBuildFields;

void Fail(const char *label, const char *detail) {
  std::fprintf(stderr, "FAIL %s: %s\n", label, detail);
  std::exit(1);
}

void Expect(const char *label, const bool condition) {
  if (!condition) {
    Fail(label, "condition was false");
  }
  std::printf("ok   %s\n", label);
}

void ExpectText(const char *label, const char *actual, const char *expected) {
  if (actual == nullptr || std::strcmp(actual, expected) != 0) {
    std::fprintf(stderr, "FAIL %s: got \"%s\" (expected \"%s\")\n", label,
                 actual == nullptr ? "(null)" : actual, expected);
    std::exit(1);
  }
  std::printf("ok   %-46s %s\n", label, actual);
}

// --- a synthetic PE32+ header page ------------------------------------------
//
// The four fingerprint fields carry the verified build's values; the section
// addresses are arbitrary. The section names are ".std" on purpose: the images
// this plugin has seen ship renamed sections, so the parser must not depend on
// the name.
constexpr std::uint16_t kMachine = 0x8664;
constexpr std::uint32_t kTimestamp = 0x69CC3D0CU;
constexpr std::uint32_t kImageSize = 0x1161A000U;
constexpr std::uint32_t kCodeVirtualSize = 0x0B8BE7BCU;
constexpr std::uint32_t kDataVirtualSize = 0x00001000U;
constexpr std::size_t kHeaderBytes = 0x2000;
constexpr std::size_t kNtOffset = 0x80;
constexpr std::uint16_t kOptionalSize = 0xF0;

void PutU16(std::uint8_t *buffer, std::size_t at, std::uint16_t value) {
  buffer[at] = static_cast<std::uint8_t>(value & 0xFFU);
  buffer[at + 1] = static_cast<std::uint8_t>((value >> 8U) & 0xFFU);
}

void PutU32(std::uint8_t *buffer, std::size_t at, std::uint32_t value) {
  for (std::size_t index = 0; index < 4; ++index) {
    buffer[at + index] =
        static_cast<std::uint8_t>((value >> (index * 8U)) & 0xFFU);
  }
}

// BaseOfCode deliberately points into the second section, so a parser that
// just takes the first section would fail the assertion.
constexpr std::uint32_t kCodeSectionAddress = 0x00002000U;
constexpr std::uint32_t kBaseOfCode = kCodeSectionAddress + 0x100U;

void BuildHeaders(std::uint8_t *buffer) {
  std::memset(buffer, 0, kHeaderBytes);
  buffer[0] = 'M';
  buffer[1] = 'Z';
  PutU32(buffer, 0x3C, static_cast<std::uint32_t>(kNtOffset));
  buffer[kNtOffset] = 'P';
  buffer[kNtOffset + 1] = 'E';
  PutU16(buffer, kNtOffset + 4, kMachine);
  PutU16(buffer, kNtOffset + 6, 2);  // two sections
  PutU32(buffer, kNtOffset + 8, kTimestamp);
  PutU16(buffer, kNtOffset + 20, kOptionalSize);
  const std::size_t optional = kNtOffset + 0x18;
  PutU16(buffer, optional, 0x20B);  // PE32+
  PutU32(buffer, optional + 20, kBaseOfCode);
  PutU32(buffer, optional + 56, kImageSize);
  const std::size_t table = optional + kOptionalSize;
  // Section 0: the decoy that a name- or index-based parser would pick.
  std::memcpy(buffer + table, ".std", 4);
  PutU32(buffer, table + 8, kDataVirtualSize);
  PutU32(buffer, table + 12, 0x00001000U);
  PutU32(buffer, table + 16, 0x00001000U);
  // Section 1: the code section BaseOfCode points into.
  std::memcpy(buffer + table + 40, ".std", 4);
  PutU32(buffer, table + 40 + 8, kCodeVirtualSize);
  PutU32(buffer, table + 40 + 12, kBaseOfCode & ~0xFFFU);
  PutU32(buffer, table + 40 + 16, kCodeVirtualSize - 0x100U);
}

void CheckParser() {
  std::uint8_t headers[kHeaderBytes];
  BuildHeaders(headers);
  PeBuildFields fields;
  Expect("the synthetic PE32+ headers parse",
         ParsePeBuildFields(headers, sizeof(headers), fields));
  Expect("Machine is 0x8664", fields.machine == kMachine);
  Expect("TimeDateStamp is read", fields.timestamp == kTimestamp);
  Expect("SizeOfImage is read", fields.image_size == kImageSize);
  Expect("the code section comes from BaseOfCode, not from the first section",
         fields.code_virtual_size == kCodeVirtualSize);

  std::uint8_t dos_only[0x40]{};
  dos_only[0] = 'M';
  dos_only[1] = 'Z';
  Expect("a DOS header without NT headers is rejected",
         !ParsePeBuildFields(dos_only, sizeof(dos_only), fields));

  std::uint8_t bad_magic[kHeaderBytes];
  BuildHeaders(bad_magic);
  PutU16(bad_magic, kNtOffset + 0x18, 0x10B);  // PE32, not PE32+
  Expect("a PE32 (not PE32+) image is rejected",
         !ParsePeBuildFields(bad_magic, sizeof(bad_magic), fields));

  std::uint8_t truncated[kHeaderBytes];
  BuildHeaders(truncated);
  PutU16(truncated, kNtOffset + 6, 200);  // section table past the buffer
  Expect("a section table past the buffer is rejected",
         !ParsePeBuildFields(truncated, 0x100, fields));

  std::uint8_t no_mz[kHeaderBytes];
  BuildHeaders(no_mz);
  no_mz[0] = 'X';
  Expect("a buffer without MZ is rejected",
         !ParsePeBuildFields(no_mz, sizeof(no_mz), fields));
  Expect("a null buffer is rejected", !ParsePeBuildFields(nullptr, 0, fields));
}

void CheckFormatter() {
  const PeBuildFields fields{kMachine, kTimestamp, kImageSize,
                             kCodeVirtualSize};
  char id[64]{};
  Expect("the id formats", FormatBuildFingerprint(id, sizeof(id), fields));
  ExpectText("the id matches the verified 1.5.14 build", id,
             "nte-win64-8664-69cc3d0c-1161a000-0b8be7bc");
  ExpectText("the panel shows the timestamp and sizes",
             BuildFingerprintShortId(id),
             "69cc3d0c-1161a000-0b8be7bc");
  char tiny[16]{};
  Expect("a buffer that cannot hold the id is refused",
         !FormatBuildFingerprint(tiny, sizeof(tiny), fields));
}

void CheckClassification() {
  Expect("the 1.5.14 image is verified",
         ClassifyBuildFingerprint("nte-win64-8664-69cc3d0c-1161a000-0b8be7bc") ==
             kBuildFingerprintVerified);
  Expect("classification ignores case",
         ClassifyBuildFingerprint("NTE-WIN64-8664-69CC3D0C-1161A000-0B8BE7BC") ==
             kBuildFingerprintVerified);
  Expect("another timestamp is unverified",
         ClassifyBuildFingerprint("nte-win64-8664-69cc3d0d-1161a000-0b8be7bc") ==
             kBuildFingerprintUnverified);
  Expect("an empty id is unknown",
         ClassifyBuildFingerprint("") ==
             nfs2015_chase_cam::detail::kBuildFingerprintUnknown);
  Expect("a null id is unknown",
         ClassifyBuildFingerprint(nullptr) ==
             nfs2015_chase_cam::detail::kBuildFingerprintUnknown);
}

void CheckGatePolicy() {
  // 1. verified build: ready, whatever the profile says.
  Expect("verified build + accepted profile opens the gate",
         DecideProfileGate(true, true) == kGateDecisionVerified);
  Expect("verified build + unknown profile still opens the gate",
         DecideProfileGate(true, false) == kGateDecisionVerified);
  // 2. unknown build: only the allowlisted profile opens it, with a warning.
  Expect("unknown build + accepted profile opens the gate unverified",
         DecideProfileGate(false, true) == kGateDecisionUnverifiedProfile);
  // 3. neither: fail closed.
  Expect("unknown build + unknown profile rejects the gate",
         DecideProfileGate(false, false) == kGateDecisionReject);
}

}  // namespace

int main() {
  CheckParser();
  CheckFormatter();
  CheckClassification();
  CheckGatePolicy();
  std::printf("\nall build fingerprint checks passed\n");
  return 0;
}
