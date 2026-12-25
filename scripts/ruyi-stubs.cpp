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

}  // extern "C"
