#include <algorithm>
#include <charconv>
#include <iostream>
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

static unsigned Weight(std::string_view target)
{
  // Round hosted medians to five seconds. Boot.md records the runs and
  // explains the extra time allowed for software emulation.
  // Count every boot in the recipe and estimate host-only work locally.
  // Bling and CPURep run alone, so charge them for all four Make slots.
  constexpr std::pair<std::string_view,unsigned> weights[]{
      {"test-ac-callbacks", 10},
      {"test-account-home", 5},
      {"test-adam-heap", 10},
      {"test-adam-help", 15},
      {"test-adam-math", 5},
      {"test-adam-math-native", 15},
      {"test-adam-mem", 10},
      {"test-adam-startup", 15},
      {"test-adam-task", 5},
      {"test-address-fold", 10},
      {"test-ahci", 5},
      {"test-aot-asm-import-expr", 10},
      {"test-aot-asm-label-distances", 20},
      {"test-aot-data-heap", 15},
      {"test-aot-import-calls", 15},
      {"test-aot-import-data", 10},
      {"test-aot-import-power", 20},
      {"test-aot-module-order", 25},
      {"test-aot-typed-asm-import", 15},
      {"test-array-cast", 5},
      {"test-asm-calls", 5},
      {"test-asm-context", 5},
      {"test-asm-directives", 5},
      {"test-asm-float", 5},
      {"test-asm-grammar", 5},
      {"test-asm-label-chains", 25},
      {"test-asm-label-layout", 15},
      {"test-asm-label-products", 25},
      {"test-asm-label-sums", 15},
      {"test-assembler-demos", 20},
      {"test-assignment-address", 15},
      {"test-ata-partitions", 5},
      {"test-ata-recovery", 10},
      {"test-ata-report", 5},
      {"test-ata-whole-device", 5},
      {"test-atapi-retry-read", 10},
      {"test-autocomplete-reset", 10},
      {"test-backend", 15},
      {"test-big-guns", 15},
      {"test-bit-field", 5},
      {"test-bitmap-editor", 15},
      {"test-bitmap-native", 10},
      {"test-bitmap-points", 10},
      {"test-bitmap-transform", 10},
      {"test-black-diamond", 10},
      {"test-bling", 45},
      {"test-bling-include", 45},
      {"test-bmp-codecs", 10},
      {"test-boot-case-3072", 15},
      {"test-boot-case-4608", 10},
      {"test-boot-case-480", 5},
      {"test-boot-case-512", 30},
      {"test-boot-case-no-hpet", 10},
      {"test-boot-case-q35", 5},
      {"test-boot-case-secondary-slave", 25},
      {"test-boot-database", 15},
      {"test-boot-database-persistent", 25},
      {"test-boot-graphics", 30},
      {"test-boot-music", 55},
      {"test-boot-ram-dvd", 20},
      {"test-boot-ram-hd", 30},
      {"test-boot-sources-null", 10},
      {"test-boot-sources-rom-no", 10},
      {"test-boot-sources-rom-yes", 10},
      {"test-boot-startup-3072", 30},
      {"test-boot-startup-4608", 30},
      {"test-boot-startup-512", 85},
      {"test-boot-storage", 50},
      {"test-boot-tools", 15},
      {"test-bounce", 15},
      {"test-branch-layout", 5},
      {"test-break", 5},
      {"test-budget", 20},
      {"test-carry-demo", 10},
      {"test-cartesian", 10},
      {"test-castle-frankenstein", 15},
      {"test-cells-native", 10},
      {"test-char-animation", 10},
      {"test-circle-trace", 25},
      {"test-class-records", 5},
      {"test-click-callback", 15},
      {"test-cluster-entry", 10},
      {"test-color-conversions", 5},
      {"test-comm", 20},
      {"test-compiler-defines", 5},
      {"test-compiler-diagnostic", 25},
      {"test-compiler-failures-adam-core", 30},
      {"test-compiler-failures-adam-graphics-editor", 15},
      {"test-compiler-failures-adam-graphics-init", 15},
      {"test-compiler-failures-adam-graphics-sprites", 15},
      {"test-compiler-failures-desktop", 40},
      {"test-compiler-failures-module", 25},
      {"test-compiler-failures-opcodes", 5},
      {"test-compiler-headers", 15},
      {"test-compiler-init", 10},
      {"test-compiler-lectures", 15},
      {"test-compiler-parser-warning", 15},
      {"test-compiler-pass-trace", 5},
      {"test-compiler-trace", 5},
      {"test-compiler-warning", 15},
      {"test-computed-scalar-deref", 5},
      {"test-core-language-demos", 25},
      {"test-cpu-rep", 40},
      {"test-curve-native", 15},
      {"test-dc-callback-identity", 10},
      {"test-dc-native", 10},
      {"test-debug-distro", 5},
      {"test-debugger", 50},
      {"test-debugger-demos", 15},
      {"test-demo-blot", 15},
      {"test-demo-screen-capture", 15},
      {"test-demo-spline", 15},
      {"test-demo-tic-tac-toe", 45},
      {"test-dev-info", 10},
      {"test-dictionary-generator", 25},
      {"test-dictionary-install", 30},
      {"test-dictionary-marker", 20},
      {"test-dictionary-retry", 35},
      {"test-dictionary-write-failure", 30},
      {"test-digital-logic", 15},
      {"test-directory-reports", 15},
      {"test-disc-packets", 5},
      {"test-disk-cache-single", 5},
      {"test-disk-cache-smp", 5},
      {"test-disk-check", 5},
      {"test-disk-check-source", 5},
      {"test-disk-demos", 10},
      {"test-distro-dvd-boot", 20},
      {"test-distro-hd-startup", 10},
      {"test-distro-tour", 20},
      {"test-doc-bin-commands", 10},
      {"test-doc-border-labels", 15},
      {"test-doc-border-title", 15},
      {"test-doc-callbacks", 35},
      {"test-doc-clipboard", 30},
      {"test-doc-display", 15},
      {"test-doc-find", 40},
      {"test-doc-graphics", 45},
      {"test-doc-highlight", 15},
      {"test-doc-list", 20},
      {"test-doc-macro", 25},
      {"test-doc-plain-toggle", 5},
      {"test-doc-print", 5},
      {"test-doc-recalc-entries", 5},
      {"test-doc-run-key", 25},
      {"test-doc-song", 5},
      {"test-doc-sprite-hit", 5},
      {"test-doc-sprite-mesh", 5},
      {"test-doc-to-txt", 5},
      {"test-doc-tree", 15},
      {"test-doc-undo", 5},
      {"test-doc-widget-content", 30},
      {"test-doc-widget-controls", 25},
      {"test-doldoc-conversion", 15},
      {"test-doldoc-demos", 15},
      {"test-doldoc-editor", 35},
      {"test-doldoc-editor-hd", 35},
      {"test-doldoc-files-1", 10},
      {"test-doldoc-files-2", 10},
      {"test-doldoc-guides", 15},
      {"test-doldoc-guides-hd", 15},
      {"test-doldoc-index", 15},
      {"test-doldoc-manuals-1", 15},
      {"test-doldoc-manuals-2", 15},
      {"test-doldoc-search", 15},
      {"test-doldoc-sources", 55},
      {"test-doldoc-sources-hd", 50},
      {"test-doldoc-sprite-menu", 15},
      {"test-dont-probe", 5},
      {"test-drive-reports", 15},
      {"test-dsk-prt", 10},
      {"test-dsk-prt-source", 5},
      {"test-dun-gen", 15},
      {"test-dvd-installer-source", 10},
      {"test-dvd-loader-boundary", 5},
      {"test-dvd-supplementary", 20},
      {"test-dvd-volume-descriptor", 10},
      {"test-efi-memory", 5},
      {"test-efi-screen", 5},
      {"test-elephant-walk", 15},
      {"test-elijah", 20},
      {"test-endian", 5},
      {"test-extended-ascii", 15},
      {"test-extern-import-option", 10},
      {"test-f64-file-demos", 20},
      {"test-face-native", 15},
      {"test-fat-sector-cache", 5},
      {"test-fat32-image", 5},
      {"test-file-backed-redsea", 5},
      {"test-file-bmp", 5},
      {"test-file-diff", 15},
      {"test-file-manager", 45},
      {"test-file-templates", 15},
      {"test-fill-tri", 15},
      {"test-fixed-array-init", 10},
      {"test-fixed-point-lecture", 10},
      {"test-flap-bat", 20},
      {"test-float-branches", 10},
      {"test-float-equality", 15},
      {"test-flood-spans", 10},
      {"test-flood-spans-4", 15},
      {"test-font-editor", 20},
      {"test-format-missing-args", 5},
      {"test-frame-ptr", 5},
      {"test-function-records-layout", 5},
      {"test-function-records-source", 5},
      {"test-game-collision", 15},
      {"test-game-template", 10},
      {"test-global-initializers", 25},
      {"test-glyphs", 15},
      {"test-god-bible", 15},
      {"test-god-doodle", 10},
      {"test-god-input", 10},
      {"test-god-song", 10},
      {"test-god-text", 5},
      {"test-god-vocabulary", 5},
      {"test-gr-models", 20},
      {"test-grab-mouse", 5},
      {"test-grid-demo", 10},
      {"test-halogen", 15},
      {"test-hanoi", 10},
      {"test-hard-drive-boot", 5},
      {"test-hash-lookup", 5},
      {"test-hda", 5},
      {"test-heap-log-native", 20},
      {"test-help-idx", 5},
      {"test-help-symbols", 15},
      {"test-home-default-tools", 15},
      {"test-home-snippets", 25},
      {"test-home-startup", 10},
      {"test-horizontal-lines", 10},
      {"test-host-disc", 15},
      {"test-host-modules", 5},
      {"test-infile-demos", 25},
      {"test-ink-native", 15},
      {"test-ins-reg", 5},
      {"test-internal-types", 5},
      {"test-interrupt-demo", 10},
      {"test-iso9660-writer", 15},
      {"test-keep-away", 15},
      {"test-kernel-c", 5},
      {"test-kernel-cfg", 5},
      {"test-kernel-cfg-explicit-ide", 40},
      {"test-kernel-cfg-ide", 35},
      {"test-kernel-mp", 20},
      {"test-key-map", 5},
      {"test-keyboard-callbacks", 15},
      {"test-keyboard-lookup", 10},
      {"test-keyboard-shortcuts", 15},
      {"test-keyboard-sound-demos", 15},
      {"test-language-templates", 15},
      {"test-late-imports", 5},
      {"test-lattice", 20},
      {"test-launch-path", 10},
      {"test-lex-expression", 10},
      {"test-lex-literal", 10},
      {"test-lex-save-points", 10},
      {"test-life-aot", 15},
      {"test-life-demo", 10},
      {"test-light-table", 20},
      {"test-lines-demo", 10},
      {"test-list-utilities", 5},
      {"test-load-api", 5},
      {"test-load-pass2", 5},
      {"test-low-pass-filter", 10},
      {"test-mass-spring", 20},
      {"test-master-boot-install", 15},
      {"test-math-audio-demo", 10},
      {"test-matrix-native", 10},
      {"test-memory-dump", 5},
      {"test-memory-report", 20},
      {"test-menu-diagnostic", 30},
      {"test-mesh-native", 10},
      {"test-mini-compiler", 10},
      {"test-mixed-chain", 5},
      {"test-mount-partition", 10},
      {"test-mount-whole", 15},
      {"test-mouse-demo", 10},
      {"test-mouse-grid", 20},
      {"test-mouse-state", 20},
      {"test-mp-radix", 20},
      {"test-multicore-demos-1", 25},
      {"test-multicore-demos-4", 25},
      {"test-multicore-load", 20},
      {"test-multiproc-1", 10},
      {"test-multiproc-2", 10},
      {"test-multiproc-4", 15},
      {"test-native-imports", 5},
      {"test-native-install-wizard", 105},
      {"test-native-kernel-image", 120},
      {"test-native-link", 10},
      {"test-native-raw-compiler", 20},
      {"test-native-source-map", 15},
      {"test-neofetch", 10},
      {"test-nested-redsea", 5},
      {"test-net-of-dots", 10},
      {"test-ode-steps", 20},
      {"test-once", 5},
      {"test-opt-pass6", 5},
      {"test-optical-image", 5},
      {"test-optimizer", 5},
      {"test-ostest-apps", 30},
      {"test-ostest-build", 10},
      {"test-ostest-games", 30},
      {"test-ostest-multicore", 30},
      {"test-ostest-prefix-titanium", 45},
      {"test-palette-demo", 15},
      {"test-pan-text", 25},
      {"test-partition-boot-install", 30},
      {"test-pci-bios", 5},
      {"test-pci-interrupts-1", 10},
      {"test-pci-interrupts-4", 15},
      {"test-personal-menu", 15},
      {"test-pick-3d", 10},
      {"test-pick-demo", 15},
      {"test-pointer-right", 10},
      {"test-pole-zeros-1", 15},
      {"test-pole-zeros-4", 15},
      {"test-popup-menus", 15},
      {"test-post-install", 15},
      {"test-predator-prey-1", 15},
      {"test-predator-prey-4", 15},
      {"test-primes-1", 5},
      {"test-primes-4", 10},
      {"test-processor-services", 10},
      {"test-progress", 25},
      {"test-prompt-path", 5},
      {"test-psalmody", 20},
      {"test-qemu-start", 1},
      {"test-raindrops", 15},
      {"test-range-demos-1", 10},
      {"test-range-demos-4", 10},
      {"test-raw-graphics-demos", 15},
      {"test-raw-reports", 5},
      {"test-raw-vga", 10},
      {"test-reboot", 60},
      {"test-redsea-format", 10},
      {"test-register-allocation", 15},
      {"test-register-arithmetic", 10},
      {"test-registry", 5},
      {"test-ring3-demo", 15},
      {"test-rip-address", 5},
      {"test-rotate-tank", 30},
      {"test-screen-compose", 20},
      {"test-screen-overlay", 10},
      {"test-screencast-video", 10},
      {"test-scroll-bars", 15},
      {"test-search-demos", 25},
      {"test-shadow-demo", 10},
      {"test-shape-native", 10},
      {"test-size-offset", 10},
      {"test-slider-demo", 10},
      {"test-snd-wave", 10},
      {"test-sound-effects", 5},
      {"test-source-directives", 10},
      {"test-source-map", 25},
      {"test-span", 15},
      {"test-speedline-demo", 15},
      {"test-sprite-bitmap", 30},
      {"test-sprite-code", 55},
      {"test-sprite-codec", 15},
      {"test-sprite-collision", 20},
      {"test-sprite-control", 15},
      {"test-sprite-curves", 5},
      {"test-sprite-drawing", 45},
      {"test-sprite-geometry", 5},
      {"test-sprite-interpolation", 5},
      {"test-sprite-main", 20},
      {"test-sprite-mesh", 5},
      {"test-sprite-mesh-editor", 20},
      {"test-sprite-native", 15},
      {"test-sprite-outline", 15},
      {"test-sprite-plot-3d", 15},
      {"test-sprite-raw", 10},
      {"test-sprite-records", 10},
      {"test-sprite-resource-actions", 40},
      {"test-sprite-sidebar", 10},
      {"test-sprite-text", 5},
      {"test-sprite-transform", 10},
      {"test-stack-grow-demo", 10},
      {"test-staff-mode", 10},
      {"test-startos-exceptions", 15},
      {"test-startup-exec", 5},
      {"test-statement-diagnostics", 30},
      {"test-static-initializers", 20},
      {"test-stock-once-decline", 10},
      {"test-stock-once-install", 5},
      {"test-stock-once-tour", 40},
      {"test-storage-files", 5},
      {"test-storage-io", 10},
      {"test-storage-iso", 5},
      {"test-storage-lifecycle", 5},
      {"test-stream-context", 10},
      {"test-string-defines", 5},
      {"test-strings", 5},
      {"test-strut", 20},
      {"test-sun-moon", 15},
      {"test-sup1-after-egypt", 20},
      {"test-sup1-b17", 10},
      {"test-sup1-chess", 15},
      {"test-sup1-chess-include", 10},
      {"test-sup1-coach", 10},
      {"test-sup1-dining-stars", 15},
      {"test-sup1-flappy", 5},
      {"test-sup1-missile-defense", 5},
      {"test-sup1-missile-defense-include", 10},
      {"test-sup1-pilgrims", 15},
      {"test-sup1-pilgrims-include", 10},
      {"test-sup1-rocks", 10},
      {"test-sup1-rocks-include", 10},
      {"test-supplemental-awake", 15},
      {"test-supplemental-binrep", 10},
      {"test-supplemental-bmp-view", 15},
      {"test-supplemental-boot", 15},
      {"test-supplemental-cyrillic-font", 10},
      {"test-supplemental-debug-adam", 15},
      {"test-supplemental-editing", 10},
      {"test-supplemental-hd-compile", 15},
      {"test-supplemental-hymn-interpolation", 15},
      {"test-supplemental-hymns", 25},
      {"test-supplemental-hymns-hd", 25},
      {"test-supplemental-install", 54},
      {"test-supplemental-key-help", 10},
      {"test-supplemental-media", 20},
      {"test-supplemental-memory", 10},
      {"test-supplemental-movie-bmp", 15},
      {"test-supplemental-point-records", 10},
      {"test-supplemental-processor-defines", 10},
      {"test-supplemental-raw", 30},
      {"test-supplemental-reindent", 15},
      {"test-supplemental-runtime", 20},
      {"test-supplemental-sprite-conversion", 15},
      {"test-supplemental-synth", 15},
      {"test-supplemental-theme", 35},
      {"test-supplemental-words", 15},
      {"test-symbol-comparison", 10},
      {"test-system-defines", 5},
      {"test-task-cleanup-1", 10},
      {"test-task-cleanup-2", 15},
      {"test-task-output", 15},
      {"test-task-report", 25},
      {"test-task-shortcuts", 15},
      {"test-task-wait", 10},
      {"test-terminal-file-menu", 35},
      {"test-text-desktop", 10},
      {"test-text-foreground", 15},
      {"test-the-dead", 10},
      {"test-thin-line3", 15},
      {"test-thin-plot", 20},
      {"test-time-ins", 15},
      {"test-titanium", 20},
      {"test-to-the-front", 20},
      {"test-top-statements", 5},
      {"test-tosz", 5},
      {"test-tour-basics", 5},
      {"test-tour-debugging", 15},
      {"test-tour-filter", 15},
      {"test-tour-links", 20},
      {"test-tour-macros", 25},
      {"test-tour-masks", 15},
      {"test-tour-programs", 25},
      {"test-tour-search", 25},
      {"test-tour-source", 25},
      {"test-tour-suite", 15},
      {"test-tour-type", 15},
      {"test-training-native", 15},
      {"test-transform-demo", 25},
      {"test-tree-checkers", 15},
      {"test-uasm-aot", 5},
      {"test-uasm-funrep", 5},
      {"test-uasm-jit", 5},
      {"test-unary-types", 10},
      {"test-usb-hid", 5},
      {"test-user-terminal", 20},
      {"test-utility-commands", 10},
      {"test-vga-sprite-animations", 15},
      {"test-vmware-catalog-media", 10},
      {"test-vmware-clock-reader", 5},
      {"test-vmware-dvd", 5},
      {"test-vmware-fat-media", 5},
      {"test-vmware-fresh-reader", 5},
      {"test-vmware-menu", 5},
      {"test-vmware-paintings-reader", 5},
      {"test-void-args", 10},
      {"test-wait-cursor", 10},
      {"test-wallpaper-ctrl", 15},
      {"test-wallpaper-fish", 15},
      {"test-waveform", 5},
      {"test-web-log-demos", 15},
      {"test-webcam-window", 15},
      {"test-whap", 15},
      {"test-window-border-unwind", 15},
      {"test-window-doc-release-unwind", 20},
      {"test-window-grab", 15},
      {"test-window-grab-unwind", 15},
      {"test-window-overlays", 10},
      {"test-window-pixel-bounds", 15},
      {"test-window-pointer", 20},
      {"test-window-points", 10},
      {"test-window-pump", 20},
      {"test-window-startup", 15},
      {"test-window-zbuf", 10},
      {"test-word-defaults", 10},
      {"test-x-caliber", 15},
      {"test-zero-width", 5},
      {"test-zing", 10},
      {"test-zoom-planes", 15},
  };
  for (const auto &[name,seconds]:weights)
    if (target==name)
      return seconds;
  return default_seconds;
}

static unsigned PositiveNumber(std::string_view value)
{
  unsigned number=0;
  auto [end,error]=std::from_chars(value.data(),value.data()+value.size(),number);
  if (error!=std::errc{} || end!=value.data()+value.size() || !number)
    throw std::runtime_error("Invalid shard number: "+std::string(value));
  return number;
}

// Prepare the first group of guests before shorter tests can take all
// the Make slots. Leave test prerequisites to the normal test invocation.
static void PrintInputs(std::set<std::string> tests)
{
  std::set<std::string> inputs;
  for (std::string line;std::getline(std::cin,line);) {
    if (!line.starts_with("test-"))
      continue;
    const auto colon=line.find(':');
    if (colon==std::string::npos || !tests.erase(line.substr(0,colon)))
      continue;
    std::istringstream dependencies(line.substr(colon+1));
    for (std::string path;dependencies>>path;) {
      if (!path.starts_with("build/") && path!="host-paste")
        continue;
      constexpr std::string_view allowed="abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-._/";
      if (path.find_first_not_of(allowed)!=std::string::npos || path.find("..")!=std::string::npos)
        throw std::runtime_error("Unexpected build path: "+path);
      inputs.insert(path);
    }
  }
  if (!tests.empty())
    throw std::runtime_error("Missing Make target: "+*tests.begin());
  for (const auto &input:inputs)
    std::cout<<input<<' ';
  std::cout<<'\n';
}

int main(int argc,char **argv) try
{
  if (argc>=3 && std::string_view(argv[1])=="--inputs") {
    PrintInputs({argv+2,argv+argc});
    return 0;
  }
  const bool list_kvm=argc>=3 && std::string_view(argv[1])=="--kvm";
  if (argc!=3 && !list_kvm)
    throw std::runtime_error("Usage: TestPlan <shard number> <shard count> or TestPlan --inputs|--kvm <targets...>");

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
      constexpr std::string_view allowed="abcdefghijklmnopqrstuvwxyz0123456789-";
      if (!target.starts_with("test-") ||
          target.find_first_not_of(allowed)!=std::string::npos)
        throw std::runtime_error("Unexpected prerequisite of make test: "+target);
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
      total+=Weight(target);
    if (4ULL*shard_count*Weight(*installer)>=total) {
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
    return Weight(target);
  };
  std::stable_sort(tests.begin(),tests.end(),[&](const auto &a,const auto &b) {
    return priority(a)>priority(b);
  });
  struct Shard
  {
    unsigned seconds=0;
    unsigned heavy=0,accelerated=0;
    std::string targets;
  };
  std::vector<Shard> shards(shard_count);
  for (const auto &target:tests) {
    // Spread the measured time for four-CPU guests, installs and repeated DVD boots.
    const bool heavy=FourCPUs(target) || target=="test-native-install-wizard" ||
                     target=="test-supplemental-install" ||
                     target=="test-partition-boot-install" ||
                     target=="test-master-boot-install" ||
                     target.starts_with("test-compiler-failures-adam-");
    // Prefer the runner with fewer accelerated targets.
    const bool accelerated=kvm.contains(target);
    auto &shard=*std::ranges::min_element(shards,{},[=](const Shard &s) {
      return std::tuple{heavy?s.heavy:0U,accelerated?s.accelerated:0U,s.seconds};
    });
    shard.accelerated+=accelerated;
    if (heavy)
      shard.heavy+=Weight(target);
    if (!shard.targets.empty())
      shard.targets+=' ';
    shard.targets+=target;
    shard.seconds+=Weight(target);
  }

  std::cout<<shards[shard_number-1].targets<<'\n';
} catch (const std::exception &error) {
  std::cerr<<error.what()<<'\n';
  return 1;
}
