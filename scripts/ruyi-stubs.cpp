// Ruyi stage-2 link stubs for ArmCpu's weak_import board hooks.
//
// ArmCpu references these symbols weak_import; on sheng they are provided
// by the board XNU patch (ml_arm_sleep hooks in osfmk/arm64/cpu.c), the
// ShengPlatformPower archive (sheng_system_sleeping) and the legacy
// display archive (native_legacy_panel_off / native_external_display_active
// / sheng_sched_has_active_gpu_render). Ruyi's minimal stage-2 set has
// none of those, and the arm64e kernel link rejects unresolved weak
// imports, so provide inert definitions:
// - hook pointers stay null; ArmCpu only installs psciIdleEnter into
//   them when boot-arg armcpu-psci-idle is set (we do not set it), and
//   without the board patch ml_arm_sleep never calls through them.
// - display/sleep state reads as 0 / no active GPU render, matching a
//   GOP-only bring-up with no GPU driver yet.
// Replace with real providers when ruyi gains platform-power/display
// components (stage 3).
extern "C" {

// boolean_t / cpu_id_t are int in the XNU ABI.
void (*arm64_platform_sleep_hook)(int boot_cpu) = nullptr;
int (*arm64_platform_idle_enter_hook)(int cpu_id, int no_local_timer,
                                      int (*migrate_local_timers)(void)) = nullptr;
void (*arm64_platform_idle_resume_hook)(int cpu_id) = nullptr;

volatile unsigned int native_legacy_panel_off = 0;
volatile unsigned int native_external_display_active = 0;
volatile unsigned int sheng_system_sleeping = 0;

bool sheng_sched_has_active_gpu_render(void) { return false; }

// Build #20/#23 hardware panic (2026-12-25): IOStorageFamily's
// IOMediaBSDClient constructor calls bdevsw_isfree(-1) during
// PE_init_iokit kext load and hits unixnu_fileset_unmapped, while
// bdevsw_add/bdevsw_remove/cdevsw_add_with_bdev mapped fine. The
// native kernel has bdevsw_isfree/cdevsw_isfree (near-identical
// bodies in bsd/kern/conf.c), but nothing in ruyi's minimal archive
// set references them, so the fileset matcher loses the name.
// Force-keep references so both symbols stay in the native kernel's
// export surface for prelink matching.
int bdevsw_isfree(int index);
int cdevsw_isfree(int index);
volatile void *ruyi_devsw_isfree_keep[2] = {
    reinterpret_cast<void *>(&bdevsw_isfree),
    reinterpret_cast<void *>(&cdevsw_isfree),
};

// Keep the entry-probe cave (patches/ruyi-entry-probe-cave.patch)
// from being dead-stripped: patch-xnu-entry-probe.py needs the zero
// padding after _start for its stage bars and panic screen.
extern char ruyi_probe_cave;
volatile void *ruyi_probe_cave_keep = &ruyi_probe_cave;

// Build #27 (2026-12-25): ShengUfs/source-storage archive compiled,
// but its diag units (BootDiagExport/BootLog/BootLatencyTrace/
// BootUiTraceProbe/BootWatchdogPolicy) weak_import sheng board
// diagnostics (panel/wifi/led/keyboard/fingerprint/DP/VT stats and
// hooks) that ruyi has no providers for, and the arm64e kernel link
// rejects unresolved weak imports. Inert definitions: stats read 0,
// control calls report 0, hook pointers stay null (callers assign
// their own). Replace when ruyi gains real board components.
volatile unsigned int sheng_idle_sigp_cleared = 0;
volatile unsigned int sheng_idle_sigp_refused = 0;
volatile unsigned int sheng_idle_enter[8] = {};
volatile unsigned int sheng_idle_disallowed[8] = {};
volatile unsigned int sheng_kb_backlight_level = 0;
volatile unsigned int sheng_led_mode = 0;
volatile unsigned int sheng_pm_settings_mask = 0;
volatile unsigned int sheng_power_mode = 0;
volatile int sheng_power_policy_stats[4] = {};
volatile unsigned int sheng_wifi_sleep_off_enabled = 0;
volatile unsigned int sheng_wifi_sleep_stats[6] = {};
volatile unsigned int vt_paravirt_stage = 0;
volatile unsigned int vt_paravirt_opens = 0;
volatile unsigned int vt_paravirt_messages = 0;
volatile unsigned int vt_paravirt_refused = 0;
volatile unsigned int vt_host_sessions = 0;
volatile unsigned int vt_host_frames_in = 0;
volatile unsigned int vt_host_frames_out = 0;
volatile unsigned int vt_host_frames_dropped = 0;
volatile unsigned int vt_host_errors = 0;
volatile unsigned int vt_host_error_stage = 0;

bool (*sheng_pmu_fixup)(void *) = nullptr;
void (*sheng_user_fault_hook)(int, const long long *, unsigned int) = nullptr;
void (*sheng_unnest_hook)(unsigned long long, unsigned long long) = nullptr;
void (*sheng_user_exit_hook)(int, int, unsigned int, unsigned long long,
                             const char *, const char *) = nullptr;
unsigned long long sheng_sb_wait_tid = 0;
void (*sheng_sb_wait_hook)(unsigned int, unsigned long long, unsigned int,
                           int, unsigned int) = nullptr;

unsigned long sheng_dp_format_report(char *, unsigned long) { return 0; }
int sheng_fp_status_text(char *, unsigned long) { return 0; }
void sheng_kb_backlight_apply(unsigned int) {}
void sheng_led_refresh(void) {}
int sheng_panel_power_control(int, int) { return 0; }
int sheng_panel_power_stats(unsigned int *) { return 0; }
void sheng_power_policy_set_mode(unsigned int, int) {}
const void *sheng_touch_trace_freeze(unsigned int *total) {
  if (total) *total = 0;
  return nullptr;
}
void sheng_wait_display_ready(unsigned int) {}
int sheng_wifi_aspm_control(int, int) { return 0; }

// Build #28 (2026-12-25): final link then surfaced BootDiagExport.o's
// own weak_imports (legacy-display ring/snap, touch, wifi/usb diag,
// cpufreq/display/dp control) -- same inert treatment. auth_ptr
// references in the link log mark the function symbols; the rest are
// stats variables (rings/snapshots sized generously, counts read 0).
volatile unsigned int native_legacy_ring[64] = {};
volatile unsigned int native_legacy_ring_cap = 0;
volatile unsigned int native_legacy_ring_count = 0;
volatile unsigned int native_legacy_snap[64] = {};
volatile unsigned int native_legacy_snap_count = 0;
volatile unsigned int native_legacy_vsync_count = 0;
volatile unsigned int native_legacy_vsync_ring[64] = {};
volatile unsigned int native_tftp_stats[8] = {};
volatile unsigned int native_touch_detect = 0;
volatile unsigned int native_touch_error = 0;
volatile unsigned int native_touch_filter = 0;
volatile unsigned int native_touch_frames = 0;
volatile unsigned int native_touch_report_count = 0;
volatile unsigned int native_touch_report_ring[64] = {};
volatile unsigned int native_touch_snapshot[64] = {};
volatile unsigned int native_touch_snapshot_request = 0;
volatile unsigned int native_touch_snapshot_seq = 0;
volatile unsigned int native_touch_stage_done = 0;
volatile unsigned int native_touch_wake_diag = 0;
volatile unsigned int native_wifi_aspm = 0;
volatile unsigned int sheng_charge_limit_pct = 0;

int native_touch_pin_level(void) { return 0; }
unsigned long nw_awdl_diag_rxcfg(char *, unsigned long) { return 0; }
unsigned long nw_wifi_diag_summary(char *, unsigned long) { return 0; }
unsigned long qcom_dwc3_format_diag(char *, unsigned long) { return 0; }
int sheng_battery_charge_limit_refresh(void) { return 0; }
int sheng_cpufreq_bright_save_control(int) { return 0; }
unsigned long sheng_cpufreq_lut_snapshot_copy(char *, unsigned long) {
  return 0;
}
int sheng_cpufreq_panel_off_park_control(int) { return 0; }
unsigned long sheng_cpufreq_snapshot_text(char *, unsigned long) {
  return 0;
}
int sheng_display_standby_control(int) { return 0; }
unsigned long sheng_display_standby_diag_row(char *, unsigned long) {
  return 0;
}
int sheng_dp_control(int) { return 0; }

}  // extern "C"
