// Temporary build-verification trace for the NTE 1.5.14 game update.
//
// The plugin can fail in four different places before the player sees anything:
// the profile gate, the GWorld/pawn chain, the vehicle presence read, or the
// two camera detours never being entered. The runtime log already reports the
// gate and the hook installation, so this line reports the rest of the chain
// that only the plugin can see, in one place, with counters that already exist.
//
// It is read-only: every field is loaded from Context, nothing is written back
// into the camera path. The `diagnosticTrace` setting owns the switch: while it
// is off nothing is printed at all, and the throttle state is cleared so a
// later enable starts from a fresh first line instead of a stale window.
#include "internal.hpp"

#include <cstdint>
#include <cstdio>

namespace nfs2015_chase_cam::detail {

namespace {

const char *ChainLabel(const std::uint8_t state) noexcept {
  switch (state) {
    case kVehicleRuntimeReady:
      return "ready";
    case kVehicleRuntimeFailed:
      return "failed";
    default:
      return "wait";
  }
}

const char *GuardLabel(const std::uint8_t reason) noexcept {
  switch (reason) {
    case kChaseGuardAllow:
      return "allow";
    case kChaseGuardDenyCineCamera:
      return "cine";
    case kChaseGuardDenyLiveTag:
      return "live-tag";
    case kChaseGuardDenyPublishedTag:
      return "pub-tag";
    default:
      return "?";
  }
}

}  // namespace

void RunDiagnosticTrace(Context &context) noexcept {
  DiagnosticTraceState &trace = context.diag_trace;
  if (!context.diagnostic_trace.load(std::memory_order_acquire)) {
    // No line, ever, while the switch is off. Also drop the latched first-line
    // and throttle state, so turning the switch back on prints one fresh first
    // line and cannot replay a window that started before the switch.
    if (trace.first_line_done || trace.next_line_elapsed != 0.0) {
      trace = DiagnosticTraceState{};
    }
    return;
  }
  const bool first = !trace.first_line_done;
  // Hard throttle: at most one line per window. The state is re-read when the
  // window opens, so a transition inside the window is still reported, one
  // window later, with its current values.
  if (!first && context.elapsed < trace.next_line_elapsed) {
    return;
  }

  const VehicleRuntime &runtime = context.vehicle_runtime;
  const bool version_gate =
      runtime.version_gate.load(std::memory_order_acquire);
  const std::uint8_t profile_state = runtime.profile_state;
  const std::uint8_t build_state = runtime.fingerprint_state;
  const std::uint8_t chain_state = runtime.resolve_state;
  const std::uint32_t chain_code = runtime.resolve_code;
  const bool vehicle_present =
      runtime.vehicle_present.load(std::memory_order_acquire);
  const bool vehicle_known =
      runtime.vehicle_sample_ns.load(std::memory_order_acquire) != 0;
  const bool view_active =
      context.view_active.load(std::memory_order_acquire);
  const std::uint8_t guard = ChaseCameraGuardReason(context);
  // The detour counters are written from the hooked engine calls, so they are
  // the only witness that the hooks were actually entered this session.
  const std::uint64_t view_point_calls =
      context.diag.detour_calls.load(std::memory_order_relaxed);
  const std::uint64_t scene_calls =
      context.diag.scene_detour_calls.load(std::memory_order_relaxed);
  const std::uint64_t applies =
      context.diag.view_applies.load(std::memory_order_relaxed);
  const std::uint64_t tag_veto =
      context.diag.tag_veto_frames.load(std::memory_order_relaxed);
  const std::uint64_t extrapolated =
      context.diag.extrapolated_frames.load(std::memory_order_relaxed);
  const std::uint64_t cut_applied =
      context.diag.cut_applied.load(std::memory_order_relaxed);

  // Age of the last sample the Game tick published for the scene advance. A
  // growing value means the tick stopped publishing while the detour kept
  // running; a negative value means no sample was ever published.
  double sample_age_ms = -1.0;
  nfs2015_chase::CarSample latest;
  if (ReadLatestCarSample(context, latest) && latest.time_ns > 0) {
    const std::int64_t age_ns = NowNanoseconds() - latest.time_ns;
    if (age_ns >= 0) {
      sample_age_ms = static_cast<double>(age_ns) * 1e-6;
    }
  }

  const bool changed = first || version_gate != trace.last_version_gate ||
                       profile_state != trace.last_profile_state ||
                       build_state != trace.last_build_state ||
                       chain_state != trace.last_resolve_state ||
                       vehicle_present != trace.last_vehicle_present ||
                       vehicle_known != trace.last_vehicle_known ||
                       view_active != trace.last_view_active ||
                       guard != trace.last_guard;
  // Quiet session: nothing to say. Once a vehicle is seen or either detour has
  // been entered, the line becomes a heartbeat, so a frozen counter is visible
  // instead of silent.
  const bool interesting =
      vehicle_present || view_point_calls > 0 || scene_calls > 0;
  if (!changed && !interesting) {
    return;
  }

  char body[448]{};
  std::snprintf(
      body, sizeof(body),
      "gate=%d profile=%u build=%u chain=%s/%u code=%u chain_mm=%.0f veh=%d "
      "veh_known=%d vp_calls=%llu sv_calls=%llu applies=%llu tag_veto=%llu "
      "view_active=%d guard=%u/%s extrap=%llu cut_applied=%llu snap=%d/0x%X "
      "sample_age_ms=%.0f epoch=%llu",
      version_gate ? 1 : 0, static_cast<unsigned>(profile_state),
      static_cast<unsigned>(build_state),
      ChainLabel(chain_state), static_cast<unsigned>(chain_state),
      static_cast<unsigned>(chain_code), runtime.chain_max_cm * 10.0,
      vehicle_present ? 1 : 0, vehicle_known ? 1 : 0,
      static_cast<unsigned long long>(view_point_calls),
      static_cast<unsigned long long>(scene_calls),
      static_cast<unsigned long long>(applies),
      static_cast<unsigned long long>(tag_veto), view_active ? 1 : 0,
      static_cast<unsigned>(guard), GuardLabel(guard),
      static_cast<unsigned long long>(extrapolated),
      static_cast<unsigned long long>(cut_applied),
      context.view_snap ? 1 : 0, static_cast<unsigned>(context.view_snap_reasons),
      sample_age_ms, static_cast<unsigned long long>(context.sample_epoch));

  char line[640]{};
  if (first) {
    // The first line is unconditional and carries the addresses, so the log
    // answers "which functions did the plugin hook in this process".
    std::snprintf(
        line, sizeof(line),
        "chase-diag first: hook_vp=%llu target_vp=0x%llX hook_sv=%llu "
        "target_sv=0x%llX %s",
        static_cast<unsigned long long>(
            context.game_view_point_hook_id.load(std::memory_order_relaxed)),
        static_cast<unsigned long long>(
            context.game_view_point_hook_target.load(std::memory_order_relaxed)),
        static_cast<unsigned long long>(
            context.scene_view_init_hook_id.load(std::memory_order_relaxed)),
        static_cast<unsigned long long>(context.scene_view_init_hook_target.load(
            std::memory_order_relaxed)),
        body);
    trace.first_line_done = true;
  } else {
    std::snprintf(line, sizeof(line), "chase-diag: %s", body);
  }

  trace.next_line_elapsed = context.elapsed + kDiagnosticTraceSeconds;
  trace.last_version_gate = version_gate;
  trace.last_profile_state = profile_state;
  trace.last_build_state = build_state;
  trace.last_resolve_state = chain_state;
  trace.last_vehicle_present = vehicle_present;
  trace.last_vehicle_known = vehicle_known;
  trace.last_view_active = view_active;
  trace.last_guard = guard;

  Log(context, ANOMALY_CORE_LOG_LEVEL_V1_INFO, std::string_view(line));
}

}  // namespace nfs2015_chase_cam::detail
