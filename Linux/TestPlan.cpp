#include <algorithm>
#include <charconv>
#include <iostream>
#include <iterator>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

static constexpr unsigned default_seconds=20;

static bool FourCPUs(std::string_view target)
{
  // Some recipes boot one CPU, then four. CPURep already runs alone.
  return target.ends_with("-4") || target=="test-mp-radix" ||
         target=="test-multicore-load" || target=="test-ostest-multicore" ||
         target=="test-ostest-disk" || target=="test-disk-cache-smp" ||
         target=="test-kernel-mp" || target=="test-reboot" || target=="test-task-wait" ||
         target=="test-boot-ram-dvd" || target=="test-boot-ram-hd" ||
         target=="test-transform-demo" || target=="test-task-report" ||
         target=="test-heap-log-native" || target=="test-memory-report" ||
         target=="test-native-kernel-image";
}

// Scheduling hints only. TestBoot checks the actual machine and media.
enum {DVD=1,DVD_DEBUG=2,PROBES=4,PROBES_DEBUG=8,TEST_DVD=16,
      KVM_DVD=32,KVM_DVD_DEBUG=64,KVM_PROBES=128,KVM_TEST=256};
static constexpr unsigned cold_boot_seconds=10,kvm_boot_seconds=8;

struct CTestEstimate
{
  std::string_view name;
  unsigned seconds,desktop=0;
};

static CTestEstimate Estimate(std::string_view target)
{
  // Boot.md lists the measurements and the cases with extra time.
  // Each runner pays for the first boot of each desktop separately.
  // Count every boot in the recipe and estimate host-only work locally.
  // Bling and CPURep run alone, so charge them for all four Make slots.
  static constexpr CTestEstimate weights[]{
      {"test-ac-callbacks", 4, TEST_DVD},
      {"test-account-home", 10},
      {"test-adam-heap", 5, DVD_DEBUG},
      {"test-adam-help", 5, DVD},
      {"test-adam-math", 5},
      {"test-adam-math-native", 3, DVD_DEBUG},
      {"test-adam-mem", 10},
      {"test-adam-startup", 15},
      {"test-adam-task", 5},
      {"test-address-fold", 5},
      {"test-ahci", 5},
      {"test-aot-asm-import-expr", 5, KVM_DVD},
      {"test-aot-asm-label-distances", 10, KVM_DVD},
      {"test-aot-data-heap", 8},
      {"test-aot-import-calls", 10, KVM_DVD},
      {"test-aot-import-data", 10, KVM_DVD},
      {"test-aot-import-power", 5, KVM_DVD},
      {"test-aot-module-order", 10, KVM_DVD},
      {"test-aot-typed-asm-import", 10, KVM_DVD},
      {"test-array-cast", 5},
      {"test-asm-calls", 5},
      {"test-asm-context", 5},
      {"test-asm-directives", 5},
      {"test-asm-float", 5},
      {"test-asm-grammar", 5},
      {"test-asm-label-chains", 15, KVM_DVD},
      {"test-asm-label-layout", 5, KVM_DVD},
      {"test-asm-label-products", 10, KVM_DVD},
      {"test-asm-label-sums", 10, KVM_DVD},
      {"test-assembler-demos", 10, KVM_DVD},
      {"test-assignment-address", 5, KVM_DVD_DEBUG},
      {"test-ata-partitions", 10},
      {"test-ata-recovery", 10},
      {"test-ata-report", 5},
      {"test-ata-whole-device", 5},
      {"test-atapi-retry-read", 10},
      {"test-autocomplete-reset", 5, DVD},
      {"test-backend", 8},
      {"test-big-guns", 10, DVD},
      {"test-bit-field", 5},
      {"test-bitmap-editor", 2, DVD_DEBUG},
      {"test-bitmap-native", 2, DVD_DEBUG},
      {"test-bitmap-points", 5, DVD_DEBUG},
      {"test-bitmap-transform", 2, PROBES},
      {"test-black-diamond", 5, DVD},
      {"test-bling", 40},
      {"test-bling-include", 40},
      {"test-bmp-codecs", 3, DVD_DEBUG},
      {"test-boot-case-3072", 10},
      {"test-boot-case-4608", 10},
      {"test-boot-case-480", 5},
      {"test-boot-case-512", 30},
      {"test-boot-case-no-hpet", 10},
      {"test-boot-case-q35", 5},
      {"test-boot-case-secondary-slave", 25},
      {"test-boot-database", 10, KVM_TEST},
      {"test-boot-database-persistent", 35},
      {"test-boot-graphics", 18},
      {"test-boot-music", 45, TEST_DVD},
      {"test-boot-ram-dvd", 15},
      {"test-boot-ram-hd", 25},
      {"test-boot-sources-null", 10},
      {"test-boot-sources-rom-no", 5},
      {"test-boot-sources-rom-yes", 10},
      {"test-boot-startup-3072", 25},
      {"test-boot-startup-4608", 25},
      {"test-boot-startup-512", 70},
      {"test-boot-storage", 60},
      {"test-boot-tools", 15},
      {"test-bounce", 5, DVD},
      {"test-branch-layout", 5},
      {"test-break", 5},
      {"test-budget", 5, KVM_DVD},
      {"test-carry-demo", 5, DVD},
      {"test-cartesian", 3, KVM_DVD},
      {"test-castle-frankenstein", 5, DVD},
      {"test-cells-native", 2, DVD_DEBUG},
      {"test-char-animation", 5, DVD},
      {"test-circle-trace", 12, KVM_DVD},
      {"test-class-records", 5},
      {"test-click-callback", 10, DVD},
      {"test-cluster-entry", 15},
      {"test-color-conversions", 5},
      {"test-comm", 20},
      {"test-compiler-defines", 5},
      {"test-compiler-diagnostic", 4, KVM_TEST},
      {"test-compiler-failures-adam-core", 25},
      {"test-compiler-failures-adam-graphics-editor", 20},
      {"test-compiler-failures-adam-graphics-init", 15},
      {"test-compiler-failures-adam-graphics-sprites", 15},
      {"test-compiler-failures-desktop", 30},
      {"test-compiler-failures-module", 25},
      {"test-compiler-failures-opcodes", 5},
      {"test-compiler-headers", 5, KVM_DVD_DEBUG},
      {"test-compiler-init", 5},
      {"test-compiler-lectures", 5, KVM_DVD},
      {"test-compiler-parser-warning", 7},
      {"test-compiler-pass-trace", 5},
      {"test-compiler-trace", 5},
      {"test-compiler-warning", 15},
      {"test-computed-scalar-deref", 5},
      {"test-core-language-demos", 3, DVD},
      {"test-cpu-rep", 40},
      {"test-curve-native", 3, DVD_DEBUG},
      {"test-dc-callback-identity", 2, DVD_DEBUG},
      {"test-dc-native", 5, DVD_DEBUG},
      {"test-debug-distro", 5},
      {"test-debugger", 29, KVM_TEST},
      {"test-debugger-demos", 10, KVM_DVD_DEBUG},
      {"test-demo-blot", 4, TEST_DVD},
      {"test-demo-screen-capture", 4, TEST_DVD},
      {"test-demo-spline", 4, TEST_DVD},
      {"test-demo-tic-tac-toe", 37, KVM_TEST},
      {"test-dev-info", 6},
      {"test-dictionary-generator", 25},
      {"test-dictionary-install", 15},
      {"test-dictionary-marker", 3, PROBES},
      {"test-dictionary-retry", 25},
      {"test-dictionary-write-failure", 15},
      {"test-digital-logic", 5, DVD},
      {"test-directory-reports", 4, DVD_DEBUG},
      {"test-disc-packets", 5},
      {"test-disk-cache-single", 5},
      {"test-disk-cache-smp", 5},
      {"test-disk-check", 5},
      {"test-disk-check-source", 5},
      {"test-disk-demos", 10, PROBES},
      {"test-distro-dvd-boot", 20},
      {"test-distro-hd-startup", 15},
      {"test-distro-tour", 20},
      {"test-doc-bin-commands", 4, TEST_DVD},
      {"test-doc-border-labels", 4, TEST_DVD},
      {"test-doc-border-title", 10, KVM_TEST},
      {"test-doc-callbacks", 18},
      {"test-doc-clipboard", 30},
      {"test-doc-display", 4, DVD_DEBUG},
      {"test-doc-find", 32},
      {"test-doc-graphics", 32, KVM_TEST},
      {"test-doc-highlight", 4, TEST_DVD},
      {"test-doc-list", 10, KVM_DVD},
      {"test-doc-macro", 14, KVM_TEST},
      {"test-doc-plain-toggle", 5},
      {"test-doc-print", 5},
      {"test-doc-recalc-entries", 5},
      {"test-doc-run-key", 27},
      {"test-doc-song", 3},
      {"test-doc-sprite-hit", 5},
      {"test-doc-sprite-mesh", 5},
      {"test-doc-to-txt", 5},
      {"test-doc-tree", 20},
      {"test-doc-undo", 5},
      {"test-doc-widget-content", 20, KVM_TEST},
      {"test-doc-widget-controls", 17, KVM_TEST},
      {"test-doldoc-conversion", 5, DVD},
      {"test-doldoc-demos", 5, DVD},
      {"test-doldoc-editor", 30, KVM_DVD_DEBUG},
      {"test-doldoc-editor-hd", 35},
      {"test-doldoc-files-1", 5, KVM_DVD_DEBUG},
      {"test-doldoc-files-2", 5, KVM_DVD_DEBUG},
      {"test-doldoc-guides", 10, KVM_DVD_DEBUG},
      {"test-doldoc-guides-hd", 20},
      {"test-doldoc-index", 5, KVM_DVD_DEBUG},
      {"test-doldoc-manuals-1", 5, KVM_DVD_DEBUG},
      {"test-doldoc-manuals-2", 5, KVM_DVD_DEBUG},
      {"test-doldoc-search", 15, KVM_DVD_DEBUG},
      {"test-doldoc-sources", 20, KVM_DVD_DEBUG},
      {"test-doldoc-sources-hd", 20},
      {"test-doldoc-sprite-menu", 10, KVM_DVD},
      {"test-dont-probe", 5},
      {"test-drive-reports", 5, DVD},
      {"test-dsk-prt", 5},
      {"test-dsk-prt-source", 5},
      {"test-dun-gen", 5, DVD},
      {"test-dvd-installer-source", 10},
      {"test-dvd-loader-boundary", 5},
      {"test-dvd-supplementary", 20},
      {"test-dvd-volume-descriptor", 15},
      {"test-efi-memory", 5},
      {"test-efi-screen", 5},
      {"test-elephant-walk", 5, DVD},
      {"test-elijah", 15, DVD},
      {"test-endian", 5},
      {"test-extended-ascii", 3, TEST_DVD},
      {"test-extern-import-option", 6},
      {"test-f64-file-demos", 5, KVM_DVD},
      {"test-face-native", 3, DVD_DEBUG},
      {"test-fat-sector-cache", 5},
      {"test-fat32-image", 5},
      {"test-file-backed-redsea", 5},
      {"test-file-bmp", 5},
      {"test-file-diff", 10},
      {"test-file-manager", 37, KVM_TEST},
      {"test-file-templates", 3, PROBES},
      {"test-fill-tri", 4, KVM_DVD},
      {"test-fixed-array-init", 5},
      {"test-fixed-point-lecture", 10, KVM_DVD},
      {"test-flap-bat", 5, DVD},
      {"test-float-branches", 5, DVD_DEBUG},
      {"test-float-equality", 10, PROBES},
      {"test-flood-spans", 10, PROBES_DEBUG},
      {"test-flood-spans-4", 15},
      {"test-font-editor", 6, KVM_DVD},
      {"test-format-missing-args", 5},
      {"test-frame-ptr", 5},
      {"test-function-records-layout", 5},
      {"test-function-records-source", 5},
      {"test-game-collision", 5, DVD},
      {"test-game-template", 2, KVM_DVD},
      {"test-global-initializers", 10, KVM_DVD},
      {"test-glyphs", 3, PROBES_DEBUG},
      {"test-god-bible", 4},
      {"test-god-doodle", 10},
      {"test-god-input", 7},
      {"test-god-song", 7},
      {"test-god-text", 5},
      {"test-god-vocabulary", 3},
      {"test-gr-models", 10, KVM_DVD},
      {"test-grab-mouse", 5},
      {"test-grid-demo", 5, DVD},
      {"test-halogen", 5, DVD},
      {"test-hanoi", 5, DVD},
      {"test-hard-drive-boot", 10},
      {"test-hash-lookup", 5},
      {"test-hda", 5},
      {"test-heap-log-native", 16, KVM_DVD_DEBUG},
      {"test-help-idx", 5},
      {"test-help-symbols", 5, DVD_DEBUG},
      {"test-home-default-tools", 10},
      {"test-home-snippets", 5, DVD},
      {"test-home-startup", 10},
      {"test-horizontal-lines", 2, PROBES},
      {"test-host-disc", 4, TEST_DVD},
      {"test-host-modules", 5},
      {"test-infile-demos", 10, KVM_DVD},
      {"test-ink-native", 3, DVD_DEBUG},
      {"test-ins-reg", 5},
      {"test-internal-types", 5},
      {"test-interrupt-demo", 5, DVD},
      {"test-iso9660-writer", 10},
      {"test-keep-away", 5, DVD},
      {"test-kernel-c", 5},
      {"test-kernel-cfg", 5},
      {"test-kernel-cfg-explicit-ide", 25},
      {"test-kernel-cfg-ide", 20},
      {"test-kernel-mp", 20},
      {"test-key-map", 5},
      {"test-keyboard-callbacks", 4, TEST_DVD},
      {"test-keyboard-lookup", 5, DVD_DEBUG},
      {"test-keyboard-shortcuts", 4, TEST_DVD},
      {"test-keyboard-sound-demos", 5, DVD},
      {"test-language-templates", 3, PROBES},
      {"test-late-imports", 5},
      {"test-lattice", 2, DVD},
      {"test-launch-path", 5},
      {"test-lex-expression", 5},
      {"test-lex-literal", 5},
      {"test-lex-save-points", 5},
      {"test-life-aot", 5, DVD_DEBUG},
      {"test-life-demo", 5, DVD},
      {"test-light-table", 15},
      {"test-lines-demo", 3, PROBES},
      {"test-list-utilities", 5},
      {"test-load-api", 5},
      {"test-load-pass2", 5},
      {"test-low-pass-filter", 5, DVD},
      {"test-mass-spring", 7, DVD},
      {"test-master-boot-install", 15},
      {"test-math-audio-demo", 5, DVD},
      {"test-matrix-native", 5, DVD_DEBUG},
      {"test-memory-dump", 5},
      {"test-memory-report", 10, KVM_DVD_DEBUG},
      {"test-menu-diagnostic", 5, KVM_TEST},
      {"test-mesh-native", 5, DVD_DEBUG},
      {"test-mini-compiler", 2, DVD},
      {"test-mixed-chain", 5},
      {"test-mount-partition", 15},
      {"test-mount-whole", 20},
      {"test-mouse-demo", 5, DVD},
      {"test-mouse-grid", 4, TEST_DVD},
      {"test-mouse-state", 5, DVD_DEBUG},
      {"test-mp-radix", 10},
      {"test-multicore-demos-1", 4, KVM_DVD},
      {"test-multicore-demos-4", 15},
      {"test-multicore-load", 15},
      {"test-multiproc-1", 5},
      {"test-multiproc-2", 10},
      {"test-multiproc-4", 10},
      {"test-native-imports", 5},
      {"test-native-install-wizard", 105},
      {"test-native-kernel-image", 120},
      {"test-native-link", 15},
      {"test-native-raw-compiler", 20},
      {"test-native-source-map", 7},
      {"test-neofetch", 2, DVD},
      {"test-nested-redsea", 5},
      {"test-net-of-dots", 5, DVD},
      {"test-ode-steps", 5, DVD_DEBUG},
      {"test-once", 5},
      {"test-opt-pass6", 5},
      {"test-optical-image", 5},
      {"test-optimizer", 5},
      {"test-ostest-apps", 30},
      {"test-ostest-build", 15},
      {"test-ostest-games", 30},
      {"test-ostest-multicore", 25},
      {"test-ostest-prefix-titanium", 45},
      {"test-palette-demo", 3, DVD},
      {"test-pan-text", 3, KVM_DVD},
      {"test-partition-boot-install", 30},
      {"test-pci-bios", 5},
      {"test-pci-interrupts-1", 3, PROBES},
      {"test-pci-interrupts-4", 15},
      {"test-personal-menu", 4, KVM_TEST},
      {"test-pick-3d", 3, DVD},
      {"test-pick-demo", 3, DVD},
      {"test-pointer-right", 5, DVD},
      {"test-pole-zeros-1", 5, KVM_DVD},
      {"test-pole-zeros-4", 15},
      {"test-popup-menus", 9},
      {"test-post-install", 10},
      {"test-predator-prey-1", 5, KVM_DVD},
      {"test-predator-prey-4", 15},
      {"test-primes-1", 5, DVD},
      {"test-primes-4", 10},
      {"test-processor-services", 5},
      {"test-progress", 21, KVM_TEST},
      {"test-prompt-path", 5},
      {"test-psalmody", 5, DVD},
      {"test-qemu-start", 1},
      {"test-raindrops", 5, DVD},
      {"test-range-demos-1", 2, KVM_DVD},
      {"test-range-demos-4", 12},
      {"test-raw-graphics-demos", 10, DVD},
      {"test-raw-reports", 5},
      {"test-raw-vga", 5},
      {"test-reboot", 55},
      {"test-redsea-format", 10},
      {"test-register-allocation", 10},
      {"test-register-arithmetic", 5, KVM_DVD_DEBUG},
      {"test-registry", 5},
      {"test-ring3-demo", 5, DVD},
      {"test-rip-address", 5},
      {"test-rotate-tank", 15, KVM_DVD},
      {"test-screen-compose", 3, PROBES},
      {"test-screen-overlay", 5, KVM_DVD},
      {"test-screencast-video", 15},
      {"test-scroll-bars", 4, DVD},
      {"test-search-demos", 10, KVM_PROBES},
      {"test-shadow-demo", 5, DVD},
      {"test-shape-native", 5, DVD_DEBUG},
      {"test-size-offset", 5},
      {"test-slider-demo", 5, DVD},
      {"test-snd-wave", 10},
      {"test-sound-effects", 3},
      {"test-source-directives", 5},
      {"test-source-map", 25},
      {"test-span", 6, KVM_DVD},
      {"test-speedline-demo", 3, DVD},
      {"test-sprite-bitmap", 25},
      {"test-sprite-code", 55},
      {"test-sprite-codec", 3, DVD_DEBUG},
      {"test-sprite-collision", 5, DVD},
      {"test-sprite-control", 4, DVD_DEBUG},
      {"test-sprite-curves", 5},
      {"test-sprite-drawing", 40},
      {"test-sprite-geometry", 5},
      {"test-sprite-interpolation", 5},
      {"test-sprite-main", 7, KVM_DVD_DEBUG},
      {"test-sprite-mesh", 5},
      {"test-sprite-mesh-editor", 15},
      {"test-sprite-native", 3, DVD_DEBUG},
      {"test-sprite-outline", 5, DVD_DEBUG},
      {"test-sprite-plot-3d", 5, DVD},
      {"test-sprite-raw", 3, KVM_DVD},
      {"test-sprite-records", 2, DVD_DEBUG},
      {"test-sprite-resource-actions", 20, KVM_TEST},
      {"test-sprite-sidebar", 2, KVM_DVD_DEBUG},
      {"test-sprite-text", 5},
      {"test-sprite-transform", 5, DVD_DEBUG},
      {"test-stack-grow-demo", 5, DVD},
      {"test-staff-mode", 15},
      {"test-startos-dvd", 20},
      {"test-startos-exceptions", 15},
      {"test-startos-hd", 25},
      {"test-startup-exec", 5},
      {"test-statement-diagnostics", 25, KVM_DVD},
      {"test-static-initializers", 10, DVD},
      {"test-stock-once-decline", 10},
      {"test-stock-once-install", 5},
      {"test-stock-once-tour", 35},
      {"test-storage-files", 5},
      {"test-storage-io", 10},
      {"test-storage-iso", 5},
      {"test-storage-lifecycle", 5},
      {"test-stream-context", 5},
      {"test-string-defines", 5},
      {"test-strings", 5},
      {"test-strut", 5, DVD},
      {"test-sun-moon", 5, DVD},
      {"test-sup1-after-egypt", 10, KVM_DVD},
      {"test-sup1-b17", 5, KVM_DVD},
      {"test-sup1-chess", 2, KVM_DVD},
      {"test-sup1-chess-include", 2, KVM_DVD},
      {"test-sup1-coach", 2, KVM_DVD},
      {"test-sup1-dining-stars", 5, KVM_DVD},
      {"test-sup1-flappy", 5, KVM_DVD},
      {"test-sup1-missile-defense", 2, KVM_DVD},
      {"test-sup1-missile-defense-include", 2, KVM_DVD},
      {"test-sup1-pilgrims", 3, KVM_DVD},
      {"test-sup1-pilgrims-include", 5, KVM_DVD},
      {"test-sup1-rocks", 2, KVM_DVD},
      {"test-sup1-rocks-include", 5, KVM_DVD},
      {"test-supplemental-awake", 2, DVD_DEBUG},
      {"test-supplemental-binrep", 4, PROBES},
      {"test-supplemental-bmp-view", 5, DVD},
      {"test-supplemental-boot", 15},
      {"test-supplemental-cyrillic-font", 5, DVD_DEBUG},
      {"test-supplemental-debug-adam", 5, DVD},
      {"test-supplemental-editing", 3, PROBES},
      {"test-supplemental-hd-compile", 5, DVD_DEBUG},
      {"test-supplemental-hymn-interpolation", 3, DVD_DEBUG},
      {"test-supplemental-hymns", 15, KVM_DVD_DEBUG},
      {"test-supplemental-hymns-hd", 20},
      {"test-supplemental-install", 60},
      {"test-supplemental-key-help", 5, PROBES},
      {"test-supplemental-media", 20},
      {"test-supplemental-memory", 5, KVM_PROBES},
      {"test-supplemental-movie-bmp", 3, PROBES_DEBUG},
      {"test-supplemental-point-records", 5, DVD_DEBUG},
      {"test-supplemental-processor-defines", 5, DVD},
      {"test-supplemental-raw", 20, PROBES},
      {"test-supplemental-reindent", 2, PROBES},
      {"test-supplemental-runtime", 15, KVM_PROBES},
      {"test-supplemental-sprite-conversion", 5, PROBES_DEBUG},
      {"test-supplemental-synth", 5, DVD_DEBUG},
      {"test-supplemental-theme", 25, KVM_DVD},
      {"test-supplemental-words", 3, DVD_DEBUG},
      {"test-symbol-comparison", 15},
      {"test-system-defines", 5},
      {"test-task-cleanup-1", 5, KVM_DVD_DEBUG},
      {"test-task-cleanup-2", 15},
      {"test-task-output", 12},
      {"test-task-report", 15, KVM_DVD},
      {"test-task-shortcuts", 4, KVM_TEST},
      {"test-task-wait", 5},
      {"test-terminal-file-menu", 30, KVM_TEST},
      {"test-text-desktop", 10},
      {"test-text-foreground", 4, DVD_DEBUG},
      {"test-the-dead", 5, DVD},
      {"test-thin-line3", 4, PROBES_DEBUG},
      {"test-thin-plot", 3, PROBES_DEBUG},
      {"test-time-ins", 2, KVM_DVD},
      {"test-titanium", 5, DVD},
      {"test-to-the-front", 7, KVM_DVD},
      {"test-top-statements", 5},
      {"test-tosz", 5},
      {"test-tour-basics", 5},
      {"test-tour-debugging", 5, KVM_DVD},
      {"test-tour-filter", 5, DVD},
      {"test-tour-links", 15},
      {"test-tour-macros", 20, KVM_DVD},
      {"test-tour-masks", 5, DVD_DEBUG},
      {"test-tour-programs", 15, DVD_DEBUG},
      {"test-tour-search", 25, KVM_DVD},
      {"test-tour-source", 15, DVD_DEBUG},
      {"test-tour-suite", 5, DVD},
      {"test-tour-type", 8, KVM_DVD},
      {"test-training-native", 2, DVD_DEBUG},
      {"test-transform-demo", 15, DVD},
      {"test-tree-checkers", 5, DVD},
      {"test-uasm-aot", 5},
      {"test-uasm-funrep", 5},
      {"test-uasm-jit", 5},
      {"test-unary-types", 5},
      {"test-usb-hid", 5},
      {"test-user-terminal", 8, KVM_TEST},
      {"test-utility-commands", 4, TEST_DVD},
      {"test-vga-sprite-animations", 5, DVD},
      {"test-vmware-catalog-media", 10},
      {"test-vmware-clock-reader", 5},
      {"test-vmware-dvd", 5},
      {"test-vmware-fat-media", 5},
      {"test-vmware-fresh-reader", 5},
      {"test-vmware-menu", 5},
      {"test-vmware-paintings-reader", 5},
      {"test-void-args", 10, PROBES_DEBUG},
      {"test-wait-cursor", 3, DVD},
      {"test-wallpaper-ctrl", 5, DVD},
      {"test-wallpaper-fish", 5, DVD},
      {"test-waveform", 3},
      {"test-web-log-demos", 10, PROBES},
      {"test-webcam-window", 2, KVM_TEST},
      {"test-whap", 5, DVD},
      {"test-window-border-unwind", 3, KVM_TEST},
      {"test-window-doc-release-unwind", 7, KVM_TEST},
      {"test-window-grab", 5, KVM_DVD},
      {"test-window-grab-unwind", 4, KVM_TEST},
      {"test-window-overlays", 2, DVD_DEBUG},
      {"test-window-pixel-bounds", 3, KVM_TEST},
      {"test-window-pointer", 7, KVM_TEST},
      {"test-window-points", 2, DVD_DEBUG},
      {"test-window-pump", 4, KVM_DVD_DEBUG},
      {"test-window-startup", 10},
      {"test-window-zbuf", 10, KVM_DVD},
      {"test-word-defaults", 3, PROBES_DEBUG},
      {"test-x-caliber", 5, DVD},
      {"test-zero-width", 5},
      {"test-zing", 5, DVD},
      {"test-zoom-planes", 5, DVD},
  };
  static_assert(std::ranges::is_sorted(weights,{},&CTestEstimate::name));
  auto test=std::ranges::lower_bound(weights,target,{},&CTestEstimate::name);
  if (test!=std::end(weights) && test->name==target)
    return *test;
  return {target,default_seconds};
}

static unsigned PositiveNumber(std::string_view value)
{
  unsigned number=0;
  auto [end,error]=std::from_chars(value.data(),value.data()+value.size(),number);
  if (error!=std::errc{} || end!=value.data()+value.size() || !number)
    throw std::runtime_error("Invalid shard number: "+std::string(value));
  return number;
}

static void CheckTarget(std::string_view target)
{
  constexpr std::string_view allowed="abcdefghijklmnopqrstuvwxyz0123456789-";
  if (!target.starts_with("test-") || target.find_first_not_of(allowed)!=target.npos)
    throw std::runtime_error("Unexpected prerequisite of make test: "+std::string(target));
}

static void PrintInputs(const std::vector<std::string> &tests,unsigned jobs)
{
  std::set<std::string> missing(tests.begin(),tests.end());
  std::map<std::string,std::vector<std::string>> inputs;
  for (const auto &test:missing)
    CheckTarget(test);
  for (std::string line;std::getline(std::cin,line);) {
    if (!line.starts_with("test-"))
      continue;
    const auto colon=line.find(':');
    const auto name=line.substr(0,colon);
    if (colon==std::string::npos || !missing.erase(name))
      continue;
    std::istringstream dependencies(line.substr(colon+1));
    for (std::string path;dependencies>>path;) {
      if (!path.starts_with("build/") && path!="host-paste")
        continue;
      constexpr std::string_view allowed="abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-._/";
      if (path.find_first_not_of(allowed)!=std::string::npos || path.find("..")!=std::string::npos)
        throw std::runtime_error("Unexpected build path: "+path);
      inputs[name].push_back(path);
    }
  }
  if (!missing.empty())
    throw std::runtime_error("Missing Make target: "+*missing.begin());

  auto files=[&](size_t count) {
    std::set<std::string> paths;
    for (size_t i=0;i<std::min(count,tests.size());i++) {
      const auto &deps=inputs[tests[i]];
      paths.insert(deps.begin(),deps.end());
    }
    return paths;
  };
  if (!jobs) {
    for (const auto &input:files(tests.size()))
      std::cout<<input<<' ';
    std::cout<<'\n';
    return;
  }

  // Make can start a whole queue of short tests while the first guest
  // waits for a different DVD. Release the shared inputs together.
  auto first=files(jobs);
  std::cout<<".PHONY: ci-first ci-next\nci-first:";
  for (const auto &input:first)
    std::cout<<' '<<input;
  std::cout<<"\nci-next:";
  for (const auto &input:files(2ULL*jobs))
    std::cout<<' '<<input;
  std::cout<<'\n';
  // The driver is common to nearly every guest. Allow tests on other
  // media to run as soon as their own prerequisites are ready.
  first.erase("build/Linux/TestBoot");
  for (const auto &test:tests)
    if (std::ranges::any_of(inputs[test],[&](const auto &path){return first.contains(path);}))
      std::cout<<test<<": | ci-first\n";
}

int main(int argc,char **argv) try
{
  if (argc>=3 && std::string_view(argv[1])=="--inputs") {
    PrintInputs({argv+2,argv+argc},0);
    return 0;
  }
  if (argc>=4 && std::string_view(argv[1])=="--queue") {
    PrintInputs({argv+3,argv+argc},PositiveNumber(argv[2]));
    return 0;
  }
  const bool list_kvm=argc>=3 && std::string_view(argv[1])=="--kvm";
  if (argc!=3 && !list_kvm)
    throw std::runtime_error("Usage: TestPlan <shard number> <shard count> or "
                             "TestPlan --inputs|--kvm <targets...> or TestPlan --queue <jobs> <targets...>");

  std::vector<std::string> tests;
  std::set<std::string> seen,kvm;
  for (std::string line;std::getline(std::cin,line);) {
    constexpr std::string_view key="CI_KVM_TESTS :=";
    if (line.starts_with(key)) {
      std::istringstream names(line.substr(key.size()));
      for (std::string name;names>>name;)
        kvm.insert(name);
      continue;
    }
    if (!line.starts_with("test:"))
      continue;
    std::istringstream dependencies(line.substr(5));
    for (std::string target;dependencies>>target;) {
      CheckTarget(target);
      if (seen.insert(target).second)
        tests.push_back(target);
    }
  }
  if (tests.empty())
    throw std::runtime_error("GNU Make database did not list any tests");

  for (const auto &name:kvm)
    if (!seen.contains(name))
      throw std::runtime_error("Unknown CI_KVM_TESTS target: "+name);
  if (list_kvm) {
    if (kvm.empty())
      throw std::runtime_error("Missing CI_KVM_TESTS in the Make database");
    for (int i=2;i<argc;i++)
      if (kvm.contains(argv[i]))
        std::cout<<argv[i]<<'\n';
    return 0;
  }

  unsigned shard_number=PositiveNumber(argv[1]);
  unsigned shard_count=PositiveNumber(argv[2]);
  if (shard_number>shard_count)
    throw std::runtime_error("Shard number exceeds shard count");
  if (shard_count>tests.size())
    throw std::runtime_error("Shard count exceeds the number of tests");

  // The installer issues one IDE command per sector. Give it a runner
  // when its time alone covers an average runner with four Make slots.
  auto installer=std::ranges::find(tests,"test-native-install-wizard");
  if (shard_count>1 && installer!=tests.end()) {
    size_t total=0;
    for (const auto &target:tests)
      total+=Estimate(target).seconds;
    if (4ULL*shard_count*Estimate(*installer).seconds>=total) {
      if (shard_number==1) {
        std::cout<<*installer<<'\n';
        return 0;
      }
      tests.erase(installer);
      --shard_number;
      --shard_count;
    }
  }

  // Start the longest software fallbacks early. Use measured times
  // when assigning the rest of each runner's work.
  const auto priority=[](const std::string &target) {
    if (target=="test-native-install-wizard") return 170U;
    if (target=="test-fixed-point-lecture") return 150U;
    if (target=="test-tour-search") return 75U;
    if (target=="test-processor-services" || target=="test-predator-prey-4")
      return 90U;
    const auto test=Estimate(target);
    // Give both kinds of desktop a head start. Leave short, independent
    // tests until last so they can fill the remaining slots.
    const unsigned head_start=test.desktop?8:0;
    return test.seconds+head_start;
  };
  std::stable_sort(tests.begin(),tests.end(),[&](const auto &a,const auto &b) {
    return priority(a)>priority(b);
  });
  struct Shard
  {
    unsigned seconds=0;
    unsigned heavy=0,accelerated=0,desktops=0;
    std::vector<std::string_view> targets;
  };
  std::vector<Shard> shards(shard_count);
  const auto accelerated_share=kvm.size()/shard_count;
  for (const auto &target:tests) {
    // Spread the measured time for four-CPU guests, installs and repeated DVD boots.
    const bool heavy=FourCPUs(target) || target=="test-native-install-wizard" ||
                     target=="test-supplemental-install" ||
                     target=="test-partition-boot-install" ||
                     target=="test-master-boot-install" ||
                     target.starts_with("test-compiler-failures-adam-");
    // Prefer the runner with fewer accelerated targets.
    const bool accelerated=kvm.contains(target);
    const auto test=Estimate(target);
    auto &shard=*std::ranges::min_element(shards,{},[=](const Shard &s) {
      // The first KVM boot includes the desktop save. Prefer a matching
      // runner until it has seven more accelerated tests than the others.
      const bool match=test.desktop&s.desktops;
      const bool cold=test.desktop>=KVM_DVD && !match;
      const bool other=test.desktop && test.desktop<KVM_DVD &&
                       (s.desktops&(KVM_DVD-1)) && !match;
      const bool full=accelerated && s.accelerated>=accelerated_share;
      return std::tuple{heavy?s.heavy:0U,full,
                        accelerated?s.accelerated+(cold && !full?7U:0U):0U,
                        s.seconds+(other?80U:0U)};
    });
    shard.accelerated+=accelerated;
    if (heavy)
      shard.heavy+=test.seconds;
    shard.seconds+=test.seconds;
    shard.targets.push_back(target);
    if (test.desktop && !(shard.desktops&test.desktop)) {
      shard.seconds+=test.desktop>=KVM_DVD?kvm_boot_seconds:cold_boot_seconds;
      // Start the first copy of each desktop next to the longest test.
      if (shard.targets.size()>2)
        std::rotate(shard.targets.begin()+1,shard.targets.end()-1,shard.targets.end());
    }
    shard.desktops|=test.desktop;
  }

  auto &targets=shards[shard_number-1].targets;
  // Fill the four Make slots with independent work while the first
  // desktop boots. A second copy would have to boot from scratch.
  unsigned started=0;
  for (size_t i=0;i<4 && i<targets.size();i++) {
    auto first=targets.begin()+i;
    auto next=std::find_if(first,targets.end(),[&](auto name) {
      return !(Estimate(name).desktop&started);
    });
    if (next==targets.end())
      break;
    std::rotate(first,next,next+1);
    started|=Estimate(*first).desktop;
  }
  for (size_t i=0;i<targets.size();i++)
    std::cout<<(i?" ":"")<<targets[i];
  std::cout<<'\n';
} catch (const std::exception &error) {
  std::cerr<<error.what()<<'\n';
  return 1;
}
