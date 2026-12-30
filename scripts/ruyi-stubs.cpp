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
// sheng_wait_display_ready: defined by LegacyDisplayProbe (storage12).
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

// Build #29 (2026-12-25): the arm64e linker only reports ~40
// undefined weak_imports at a time, alphabetically, so #27/#28/#29
// each surfaced the next batch from BootDiagExport.o (adreno/aks/
// als/cpufreq/gop/gpu/legacy diag). Instead of iterating batches,
// weak-define every weak_import referenced by the 12 source-storage
// package units (pinned sheng commit 5f4c6cc) that ruyi does not
// already stub. Weak definitions lose to any real strong provider
// (kernel core, ShengUfs/RamBlock, the package units themselves),
// so only genuinely absent board diagnostics get the inert stub:
// stats variables read as zero, functions return 0. Generated by
// scanning the package extern weak_import declarations; function
// vs variable classification follows those declarations.
// String-returning stubs (boot_progress_tag/boot_ptime_name/
// native_ufs_stats_text) return "ruyi", not 0: storage7 (log=1)
// data-aborted in strlen(NULL) via strlcpy(buf, boot_progress_tag(),
// 32) in the BootLog writer, which does not NULL-check the tag.
__attribute__((weak, visibility("hidden"))) unsigned long long NativeAdrenoGpuContextInputBits(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long armcpu_psci_idle_control(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char armcpu_sleep_deep[256] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long armcpu_sleep_psci_control(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char armcpu_sleep_stats[256] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long armcpu_stats_row(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long boot_cache_input_ready(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long boot_cache_loader_log_capture(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char boot_client_count[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char boot_client_ring[256] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long boot_client_sampler_start(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char boot_client_target_count[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char boot_client_targets[320] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char boot_cpu_count[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char boot_cpu_ring[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char boot_diag_alloc[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char boot_diag_errors[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char boot_diag_files[256] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long boot_diag_scan(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long boot_diag_shot_tick(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char boot_diag_skipped[256] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long boot_diag_stream(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long boot_kcpu_rows(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long boot_kcpu_scan(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long boot_log_startup_result(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char boot_progress_banner_rows[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char boot_progress_banner_text[5944] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char boot_progress_ext[448] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char boot_progress_ext_wide[288] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char boot_progress_page_text[5824] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char boot_progress_panic_text[2112] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long boot_progress_profile_rows(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long boot_progress_spawn_rows(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long boot_progress_tag(...) { return (unsigned long long)(unsigned long)"ruyi"; }
__attribute__((weak, visibility("hidden"), aligned(16))) char boot_ptime_count[256] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long boot_ptime_name(...) { return (unsigned long long)(unsigned long)"ruyi"; }
__attribute__((weak, visibility("hidden"), aligned(16))) char boot_ptime_ring[256] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long boot_reset_bootloader(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long boot_reset_mark_bootloader(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long boot_reset_probe(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long boot_reset_watchdog(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long boot_reset_watchdog_stop(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char boot_reset_wdt_sleep[256] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long boot_stuck_rows(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long boot_stuck_scan(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long boot_ui_trace_begin(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long boot_ui_trace_hot_rows(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long boot_ui_trace_publish(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long boot_ui_trace_role_peer(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long boot_ui_trace_role_rows(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long boot_ui_trace_task(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long boot_user_stack_here(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char cs_native4k_bytes[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char cs_native4k_chunk_ticks[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char cs_native4k_chunks_made[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char cs_native4k_digest_bytes[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char cs_native4k_digest_cpu[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char cs_native4k_digest_wall[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char cs_native4k_hash_ticks[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char cs_native4k_read_ticks[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char cs_native4k_ready_blobs[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char cs_native4k_record_ticks[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char cs_text_fixup_applied[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char cs_text_fixup_parsed[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char iris_media_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char max_mem[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char max_mem_actual[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char ml_outside_memory_pages[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char ml_outside_memory_refused[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char ml_timebase_scale_den[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char ml_timebase_scale_num[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_bo_contig[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_bo_hook[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_bo_memory[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_bo_owners[832] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_bo_sizes[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_cache_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_cached_read32[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_client_bytes[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_client_log[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_client_stats[304] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_client_text[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_coherent_skips[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_cp_aperture[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_cp_image[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_dram_read32[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_export_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_fault_owner[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_fault_place[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_fence_pending[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_fence_phys[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_fence_wait[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_fence_wake[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_freed_outside[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_global_fault[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_ib_log[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_ib_log_count[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_import_diag[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_import_fail_offset[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_import_fail_pa[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_import_live[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_import_memory[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_import_owners[832] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_import_persistent[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_import_stage[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_impw_seed_skip[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_io_coherent[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_job_time[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_kernel_alloc_fail[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_long_jobs[576] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_maint_all[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_maint_kind[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_maint_phase[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_maint_scoped[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_maint_walk[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_map_fail[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_map_met[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_metal_askers[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_metal_rows[4672] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_method_stats[768] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_mount_fail[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_obs3_stats[480] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_pool_fallbacks[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_pool_scrubbing[320] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_pool_state[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_pool_stats_uncached[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_pool_views[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_pool_zero[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_preempt_nudges[256] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long native_adreno_preempt_stats(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_prio_count[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_prio_log[1600] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_reassert_ticks[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_recover_trace[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_recovery[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_recovery_fault[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_ring_log[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_ring_log_count[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_slow_jobs[1088] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_stall[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_stall_fault[320] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_stall_find[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_stall_hang[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_stall_kick[272] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_stall_log_count[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_stall_mem[536] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_stall_ring[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_submit_ibs[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_submit_us[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_switch_count[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_switch_timeout[544] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_switch_timeouts[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_sync_audit[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_sync_skips[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_table_pages[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_table_switches[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_tl[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_tl_cap[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_tl_count[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_unstick[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_view_diag[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_view_owners[832] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_vm_fail[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_vm_kind_us[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_vm_phase_us[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_wait_outer[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_walk_coherent[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_wc_audit[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_window_overflow[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adreno_wptr_fence[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adsp_audio[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adsp_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_adsp_text[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_aes_bad_requests[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_aes_bytes[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_aes_completed[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_aes_fairplay_89c_uses[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_aes_fairplay_key_uses[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_aes_key_queries[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_aes_last_refused_query[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_aes_last_unsupported_bits[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_aes_last_unsupported_selector[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_aes_nonce_key_uses[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_aes_refused_queries[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_aes_registered[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_aes_ticks[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_aes_unsupported_key[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_aks_calls[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_aks_last_overflow_sel[256] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long native_aks_lock_state(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char native_aks_opens[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_aks_overflow_calls[256] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long native_aks_per_user_not_found(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char native_aks_ring[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_aks_ring_seq[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_aks_sel_count[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_aks_sel_rc[256] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long native_aks_state_enabled(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char native_aks_user_calls[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_aks_user_sel_count[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_aks_user_sel_rc[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_als_ev_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_als_hid_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_als_pkt_log[704] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_als_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_audio_amps[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_audio_clock[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_audio_pa[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_audio_passed[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_audio_requests[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_audio_service[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_audio_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_audio_sync[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_backlight_bl_en[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_backlight_request[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_backlight_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_battery_raw[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_battery_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_bluetooth_boot_rx[4160] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_bluetooth_boot_rx_length[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_bluetooth_boot_state[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_bluetooth_boot_tail[2112] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_bluetooth_boot_tail_length[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_bluetooth_boot_text[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_bluetooth_boot_text_length[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_bluetooth_discovery[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_bluetooth_ibs[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_bluetooth_processes[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_bluetooth_stats[320] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_buttons_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_charge_thermal_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_charger_auth_stats[320] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_charger_pmic[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_charger_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_cpufreq_boosts[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_cpufreq_count[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_cpufreq_frame[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_cpufreq_gov[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_cpufreq_ramp[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_cpufreq_ring[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_cpufreq_row[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_cpufreq_throttle[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_cryptex_os_stage[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_cryptex_os_status[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_data_flush_blocks[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_data_flush_ticks[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_data_flushes[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_data_io_gate_ticks[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_data_io_max_ticks[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_data_io_read_bytes[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_data_io_read_ticks[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_data_io_reads[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_data_io_write_bytes[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_data_io_write_ticks[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_data_io_writes[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_data_persist_errors[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_data_persist_first_lba[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_data_persist_gpt[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_data_persist_gpt_after[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_data_persist_header[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_data_persist_loaded[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_data_persist_pages[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_data_persist_present[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_data_persist_state[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_data_persist_syncs[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_data_persist_writes[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_data_timer_flushes[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_data_write_back[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_devauth_addon_waits[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_devauth_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_dpu9_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_dpu9_ubwc_diag[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_dpu9_ubwc_mode[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_dpu_more[384] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_dpu_pipes[496] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_dpu_stats[256] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long native_dpu_ubwc_ready(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char native_fastrpc_misses[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_fastrpc_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gestalt_cache_status[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gop_virtual[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gop_wait_reasons[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gop_wait_ring[1600] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gop_wait_ring_count[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gop_wait_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_addon2_stage[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_addon2_status[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_addon3_stage[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_addon3_status[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_addon4_stage[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_addon4_status[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_addon5_stage[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_addon5_status[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_addon_error[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_addon_failed[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_addon_files[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_addon_released[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_addon_same[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_addon_stage[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_addon_status[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_addon_written[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_coherence_row[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_dcvs[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_dcvs_extra[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_dcvs_log_count[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_dcvs_reasons[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_dcvs_windows[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_fault_irq[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_idle_sleeps[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_idle_spins[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_idle_timeouts[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_ifpc[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_llcc[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_perf_vote[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_pool_board[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_pool_reserved_kib[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_power_stage[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_preempt[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_restart[256] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long native_gpu_role_thread(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_row_count[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_row_log[2144] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long native_gpu_trace_snapshot(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char native_gpu_walk_row[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_hid_input_events[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_hid_input_props[1088] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_hid_input_registry[2112] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_hid_input_results[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_iokit_busy_text[832] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_keyboard_accel[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_keyboard_auth[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_keyboard_census[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_keyboard_hid_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_keyboard_lid_closed[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_keyboard_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_keyboard_touch_range[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_keyevents_refused_opens[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_keyevents_stage[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_legacy_c2_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_legacy_center_half[256] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long native_legacy_clients_dump(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char native_legacy_direct[256] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long native_legacy_direct_snapshot(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char native_legacy_e1_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_legacy_frame_lag[256] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long native_legacy_phase1_e1_snapshot(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long native_legacy_phase1_latch_snapshot(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long native_legacy_phase1_snapshot(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long native_legacy_prepare_report(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long native_legacy_properties_now(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char native_legacy_rej_class[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_legacy_rej_options[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_legacy_rej_reason[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_legacy_rej_rects[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_legacy_rej_size[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_legacy_rej_state[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_legacy_rej_surface[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_legacy_rej_surfaces[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_legacy_scan_return[256] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long native_legacy_state_words(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char native_legacy_surfaces[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_legacy_swap_accepted_count[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_legacy_swap_rejected_count[256] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long native_legacy_swap_timeline(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char native_legacy_swapstat[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_lookup_count[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_lookup_log[17984] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_ls_store_status[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_mic_capture[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_mic_regs[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_mic_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_owner_app_cryptex_stage[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_owner_app_cryptex_status[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_pmic_rtc[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_pmic_rtc_offset[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_qrtr_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_qrtr_text[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_staged_apps_dirs[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_staged_apps_error[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_staged_apps_failed[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_staged_apps_files[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_staged_apps_mib[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_staged_apps_path[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_staged_apps_stage[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_staged_union_stage[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_staged_union_status[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_swipe_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_touch_cost[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_touch_doze[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_touch_edge_install[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_touch_edge_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_touch_extent[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_touch_hid_multi[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_touch_hold[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_touch_irq_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_touch_jitter[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_touch_spi_wait[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_touch_stroke_count[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_touch_strokes[960] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long native_ufs_ah8_control(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char native_ufs_block_reads[256] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long native_ufs_dme_get(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char native_ufs_dpu_check[256] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long native_ufs_dpu_live(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char native_ufs_dpu_smmu[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_ufs_dpu_state[256] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long native_ufs_export_blocks(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long native_ufs_export_write(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long native_ufs_extra_fault(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char native_ufs_irq_mode[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_ufs_irq_sleeps[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_ufs_irqs[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_ufs_list_mode[256] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long native_ufs_log_open(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long native_ufs_log_panic(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long native_ufs_log_sync(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long native_ufs_log_write(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long native_ufs_part_find(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long native_ufs_part_read(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char native_ufs_read_ticks[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_ufs_readv_enabled[256] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long native_ufs_set_spin(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long native_ufs_set_zero_copy(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long native_ufs_slot_stats(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long native_ufs_stats_text(...) { return (unsigned long long)(unsigned long)"ruyi"; }
__attribute__((weak, visibility("hidden"))) unsigned long long native_ufs_store_gpt_check(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char native_ufs_store_max_ticks[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_ufs_store_rd_ops[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_ufs_store_rd_ticks[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_ufs_store_sync_ops[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_ufs_store_sync_ticks[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_ufs_store_wr_ops[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_ufs_store_wr_ticks[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_ufs_verify_ticks[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_usb_stats[496] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_video_alloc[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_video_fw_error[1264] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_video_fw_errors[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_video_fw_lines[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_video_fw_text[464] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_video_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_video_text[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_vmm_hide_hits[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_wifi_cfg[320] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_wifi_chip[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_wifi_dump[928] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_wifi_ep[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_wifi_ev[448] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_wifi_ldo[256] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long native_wifi_logf(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char native_wifi_mhi[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_wifi_mhi_ms[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_wifi_note[14400] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_wifi_note_n[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_wifi_pmic[3840] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_wifi_pon[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_wifi_stats[296] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_wifi_text[57408] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char native_wifi_text_n[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char nw_wifi_where[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char page_shift[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char qbt_transport_activity[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char sane_size[256] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long sheng_audio_diag(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long sheng_bluetooth_hci_dump(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long sheng_board_clock_row(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long sheng_charger_pmic_sample(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char sheng_edge_cross_type_steals[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char sheng_edge_idle_beside_excess[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char sheng_edge_idle_beside_queued[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char sheng_exc_count[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char sheng_exc_ring[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char sheng_prof_cpu[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char sheng_prof_head[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char sheng_prof_ring[8256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char sheng_sigp_recovered[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char sheng_sleep_stats[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char sheng_software_aes_state[256] = {};
__attribute__((weak, visibility("hidden"))) unsigned long long sheng_thermal_level_row(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long sheng_thermal_row(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long sheng_thermal_sample(...) { return 0; }
__attribute__((weak, visibility("hidden"))) unsigned long long sheng_wifi_rx_rows(...) { return 0; }
__attribute__((weak, visibility("hidden"), aligned(16))) char unixnu_dt_miss_seq[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char unixnu_dt_misses[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char unixnu_uc_calls[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char unixnu_uc_other_selectors[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char unixnu_uc_sel_calls[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char unixnu_uc_sel_failures[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char unixnu_uc_sel_last_failure[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char unixnu_uc_seq[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char vm_page_active_count[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char vm_page_free_count[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char vm_page_inactive_count[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char vm_page_wire_count[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char vt_host_error_value[256] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char vt_host_trace[7232] = {};
__attribute__((weak, visibility("hidden"), aligned(16))) char vt_host_trace_count[256] = {};

// Build #31: final link's last undefined symbol. NativeRamBlock
// (libShengSourceStorage.a) calls ml_static_mfree_prepare; on sheng
// the provider is LegacyDisplaySupport27.c in the legacy-display
// archive, which ruyi's minimal set lacks. Same inert definition as
// sheng's non-macOS stub: return false (prepare not done, caller
// falls back). Weak so a real provider wins if legacy-display lands.
__attribute__((weak, visibility("hidden"))) bool ml_static_mfree_prepare(unsigned long long vaddr,
                                                   unsigned long long size) {
    (void)vaddr;
    (void)size;
    return false;
}

// Build #32/#34 (2026-12-26): final link passed, but prelink died
// with "Chained fixup imports are not supported" in both runs.
// #32 added nw_wifi_stats (the only referenced weak_import with no
// definition anywhere; BootLog.c/BootDiagExport.c address-check it)
// as a plain weak definition and #34 failed identically, so the
// imports are the plain-weak definitions themselves: a non-hidden
// weak definition is coalescable, so ld leaves every weak_import
// reference to it as a chained-fixup import, which emit_prelink
// rejects. Upstream's BootLogDefaults (build-sheng-source-storage.py
// weak_defaults) uses weak+hidden for exactly this: hidden weak
// definitions bind locally in the static kernel link and create no
// import, while a real strong provider still wins. All weak stubs
// in this file therefore carry visibility("hidden").
__attribute__((weak, visibility("hidden"), aligned(16))) char nw_wifi_stats[64] = {};

// ShengPowerPolicy.h weak_imports BootDiagExport.c includes but ruyi
// does not stub yet (declared, currently unreferenced; define inert
// hidden-weak so a future reference cannot become a chained import).
__attribute__((weak, visibility("hidden"))) void sheng_power_policy_probe(...) {}
__attribute__((weak, visibility("hidden"))) void sheng_power_policy_set_ac(...) {}
__attribute__((weak, visibility("hidden"))) void sheng_cpufreq_sleep_quiesce(...) {}
__attribute__((weak, visibility("hidden"))) void sheng_gpu_sleep_quiesce(...) {}
__attribute__((weak, visibility("hidden"))) void sheng_audio_sleep_quiesce(...) {}
__attribute__((weak, visibility("hidden"))) void sheng_bt_sleep_quiesce(...) {}
__attribute__((weak, visibility("hidden"))) void sheng_backlight_policy_refresh(...) {}
__attribute__((weak, visibility("hidden"))) void sheng_led_probe(...) {}

// storage12: extern "C" probe stubs called by LegacyDisplayProbe.
void sheng_dpu_probe(void) {}
void sheng_fingerprint_probe(void) {}
void sheng_dpu9_backend_probe(void) {}
void sheng_display_standby_probe(void) {}
void sheng_video_probe(void) {}
void sheng_camera_probe(void) {}
void sheng_keyboard_probe(void) {}
void sheng_sleep_probe(void) {}
void sheng_dp_probe(void) {}
void *sheng_external_display_allocate(void) { return nullptr; }

}  // extern "C"


extern "C" void ruyi_external_display_static_init_stub(void)
    __asm__("__GLOBAL__sub_I_ShengExternalDisplay.cpp");
extern "C" void ruyi_external_display_static_init_stub(void) {}

// storage12 legacy-display archive references sheng probe/platform
// providers ruyi does not build (HID/touch/audio/wifi/... probes,
// GPU trace, display standby, DPU vblank). Inert definitions so the
// kernel links; LegacyDisplayProbe calls them unconditionally.
extern "C" {
int native_gpu_trace_enabled(void) { return 0; }
void native_gpu_trace_record(unsigned int, unsigned int, const unsigned long long *, unsigned int) {}
void native_hid_input_probe(void) {}
void native_touch_probe(void) {}
void sheng_adsp_probe(void) {}
void sheng_audio_probe(void) {}
void sheng_backlight_display(bool) {}
void sheng_backlight_probe(void) {}
void sheng_battery_probe(void) {}
void sheng_bluetooth_probe(void) {}
void sheng_board_clock_probe(void) {}
void sheng_buttons_probe(void) {}
void sheng_cpufreq_probe(void) {}
int sheng_display_standby_mmio_ready(void) { return 0; }
void sheng_display_standby_notify(bool) {}
int sheng_display_standby_wait_awake(void) { return 0; }
void sheng_dpu_vblank_arm(bool) {}
unsigned long long sheng_dpu_vblank_last_abs(void) { return 0; }
int sheng_dpu_vblank_register(void (*)(void *), void *) { return 0; }
void sheng_gpu_note_display_wait(void) {}
void sheng_gpu_pool_probe(void) {}
void sheng_gpu_power_probe(void) {}
void sheng_thermal_level_probe(void) {}
void sheng_thermal_probe(void) {}
void sheng_usb_probe(void) {}
void sheng_wifi_probe(void) {}
bool native_dpu_ubwc_companion_matches(unsigned long long, const void *, bool) { return false; }
}
extern "C" {
bool native_adreno_arm_display_watch(void *) { return false; }
bool native_adreno_both_rings_fences(unsigned int *, unsigned int *, unsigned int *, unsigned int *) { return false; }
void native_adreno_disarm_display_watch(void) {}
bool native_adreno_fences(unsigned int *, unsigned int *) { return false; }
bool native_adreno_fences_detail(void *) { return false; }
void native_adreno_register_display_wake(void *) {}
bool native_adreno_ring_done_lockfree(void *) { return false; }
bool native_adreno_scanout_released(void) { return true; }
bool native_adreno_surface_fence(void *, unsigned int *) { return false; }
bool native_dpu_query_ubwc_surface(void *, void *) { return false; }
bool native_dpu_retain_ubwc_companion(void *) { return false; }
void native_dpu_set_scanout_slot(unsigned int, unsigned long long) {}
}
