#include <algorithm>
#include <charconv>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

static unsigned Weight(std::string_view target)
{
  // Mean TestBoot times from the GCC and Clang main runs on 2026-12-11,
  // rounded to five seconds. Sum all invocations belonging to a Make target.
  // The hymn previews and theme use local QEMU timings.
  // Boot and compiler failure weights use the Dec 15 Clang measurements
  // with bulk reads of stopped guest RAM. FixedPoint uses hosted timings.
  // Dec 15 local GCC runs with faster setup cover the assembler label
  // tests, AOT imports and module order, and the supplemental runtime.
  // Supplementary DVD and document highlighting use Dec 15 hosted times.
  // Disk boots, source maps, the raw compiler and float branches use
  // the Dec 15 local timings with shorter command intervals.
  // Mouse timings use the Dec 15 local runs. Bling and CPURep run alone
  // on their shards, so charge them for all four Make slots.
  // Dec 18 runs 50322940370 and 50322940458 supplied the new desktop,
  // multicore and tour estimates and refreshed the two exclusive tests.
  // Runs 50341953706 and 50341953827 measured function records and
  // processor services with a separate compiler project for each module.
  constexpr std::pair<std::string_view,unsigned> weights[]{
      {"test-account-home", 5},
      {"test-adam-help", 15},
      {"test-adam-math", 5},
      {"test-adam-mem", 15},
      {"test-adam-task", 5},
      {"test-address-fold", 5},
      {"test-aot-asm-import-expr", 25},
      {"test-aot-asm-label-distances", 35},
      {"test-aot-data-heap", 30},
      {"test-aot-import-calls", 30},
      {"test-aot-import-data", 25},
      {"test-aot-import-power", 30},
      {"test-aot-module-order", 40},
      {"test-aot-typed-asm-import", 40},
      {"test-array-cast", 10},
      {"test-asm-calls", 5},
      {"test-asm-context", 5},
      {"test-asm-directives", 5},
      {"test-asm-float", 5},
      {"test-asm-grammar", 5},
      {"test-asm-label-chains", 60},
      {"test-asm-label-layout", 30},
      {"test-asm-label-products", 55},
      {"test-asm-label-sums", 35},
      {"test-assembler-demos", 25},
      {"test-ata-partitions", 10},
      {"test-ata-recovery", 10},
      {"test-ata-report", 5},
      {"test-ata-whole-device", 5},
      {"test-atapi-retry-read", 15},
      {"test-autocomplete-reset", 15},
      {"test-backend", 10},
      {"test-big-guns", 15},
      {"test-bit-field", 5},
      {"test-bitmap-points", 20},
      {"test-bitmap-transform", 15},
      {"test-bling", 65},
      {"test-bling-include", 65},
      {"test-boot-case-3072", 5},
      {"test-boot-case-4608", 5},
      {"test-boot-case-480", 10},
      {"test-boot-case-512", 50},
      {"test-boot-case-no-hpet", 5},
      {"test-boot-case-q35", 5},
      {"test-boot-case-secondary-slave", 20},
      {"test-boot-database", 50},
      {"test-boot-database-persistent", 85},
      {"test-boot-graphics", 30},
      {"test-boot-music", 55},
      {"test-boot-ram-dvd", 25},
      {"test-boot-ram-hd", 15},
      {"test-boot-startup-3072", 45},
      {"test-boot-startup-4608", 40},
      {"test-boot-startup-512", 120},
      {"test-boot-storage", 45},
      {"test-bounce", 15},
      {"test-break", 5},
      {"test-carry-demo", 15},
      {"test-cartesian", 10},
      {"test-circle-trace", 35},
      {"test-class-records", 5},
      {"test-cluster-entry", 5},
      {"test-color-conversions", 5},
      {"test-comm", 25},
      {"test-compiler-defines", 5},
      {"test-compiler-failures-adam", 25},
      {"test-compiler-failures-desktop", 50},
      {"test-compiler-failures-module", 5},
      {"test-compiler-failures-opcodes", 5},
      {"test-compiler-headers", 20},
      {"test-compiler-init", 5},
      {"test-compiler-lectures", 30},
      {"test-compiler-parser-warning", 10},
      {"test-compiler-pass-trace", 5},
      {"test-compiler-trace", 5},
      {"test-compiler-warning", 30},
      {"test-computed-scalar-deref", 5},
      {"test-core-language-demos", 35},
      {"test-cpu-rep", 35},
      {"test-debug-distro", 10},
      {"test-debugger", 40},
      {"test-debugger-demos", 40},
      {"test-demo-blot", 5},
      {"test-demo-screen-capture", 10},
      {"test-demo-spline", 10},
      {"test-demo-tic-tac-toe", 45},
      {"test-dev-info", 5},
      {"test-dictionary-generator", 25},
      {"test-dictionary-install", 25},
      {"test-dictionary-recovery", 45},
      {"test-digital-logic", 15},
      {"test-directory-reports", 15},
      {"test-disk-cache", 5},
      {"test-disk-check", 5},
      {"test-disk-check-source", 5},
      {"test-disk-demos", 25},
      {"test-distro-boot", 110},
      {"test-distro-tour", 30},
      {"test-boot-sources", 35},
      {"test-doc-border-labels", 5},
      {"test-doc-callbacks", 25},
      {"test-doc-clipboard", 65},
      {"test-doc-display", 15},
      {"test-doc-find", 60},
      {"test-doc-graphics", 65},
      {"test-doc-highlight", 30},
      {"test-doc-list", 30},
      {"test-doc-plain-toggle", 15},
      {"test-doc-print", 5},
      {"test-doc-recalc-entries", 5},
      {"test-doc-run-key", 30},
      {"test-doc-song", 5},
      {"test-doc-sprite-hit", 5},
      {"test-doc-sprite-mesh", 5},
      {"test-doc-to-txt", 5},
      {"test-doc-tree", 5},
      {"test-doc-undo", 5},
      {"test-doc-widget-content", 45},
      {"test-doc-widget-controls", 45},
      {"test-doldoc-conversion", 25},
      {"test-doldoc-demos", 25},
      {"test-doldoc-help", 50},
      {"test-doldoc-sprite-menu", 30},
      {"test-dont-probe", 5},
      {"test-dsk-prt", 5},
      {"test-dsk-prt-source", 5},
      {"test-dvd-installer-source", 5},
      {"test-dvd-loader-boundary", 5},
      {"test-dvd-supplementary", 90},
      {"test-dvd-volume-descriptor", 25},
      {"test-elephant-walk", 25},
      {"test-endian", 5},
      {"test-extended-ascii", 5},
      {"test-f64-file-demos", 25},
      {"test-fat-sector-cache", 5},
      {"test-fat32-image", 5},
      {"test-file-backed-redsea", 5},
      {"test-file-bmp", 5},
      {"test-file-diff", 15},
      {"test-file-manager", 65},
      {"test-fixed-array-init", 5},
      {"test-fixed-point-lecture", 75},
      {"test-flap-bat", 25},
      {"test-float-branches", 25},
      {"test-float-equality", 15},
      {"test-flood-spans", 30},
      {"test-flood-spans-4", 25},
      {"test-font-editor", 30},
      {"test-format-missing-args", 5},
      {"test-frame-ptr", 10},
      {"test-function-records-layout", 5},
      {"test-function-records-source", 25},
      {"test-game-collision", 15},
      {"test-global-initializers", 45},
      {"test-god-bible", 15},
      {"test-god-doodle", 5},
      {"test-god-input", 5},
      {"test-god-song", 5},
      {"test-god-text", 5},
      {"test-god-vocabulary", 5},
      {"test-gr-models", 30},
      {"test-grab-mouse", 5},
      {"test-hanoi", 15},
      {"test-hard-drive-boot", 5},
      {"test-hash-lookup", 10},
      {"test-heap-log-native", 35},
      {"test-help-idx", 5},
      {"test-home-default-tools", 15},
      {"test-home-snippets", 30},
      {"test-home-startup", 5},
      {"test-horizontal-lines", 15},
      {"test-host-disc", 10},
      {"test-host-modules", 5},
      {"test-infile-demos", 35},
      {"test-ins-reg", 5},
      {"test-internal-types", 5},
      {"test-interrupt-demo", 30},
      {"test-iso9660-writer", 15},
      {"test-keep-away", 25},
      {"test-kernel-c", 5},
      {"test-kernel-cfg-explicit-ide", 15},
      {"test-kernel-cfg-ide", 15},
      {"test-kernel-mp", 15},
      {"test-key-map", 5},
      {"test-keyboard-callbacks", 10},
      {"test-keyboard-lookup", 15},
      {"test-keyboard-shortcuts", 10},
      {"test-keyboard-sound-demos", 25},
      {"test-late-imports", 5},
      {"test-lattice", 30},
      {"test-launch-path", 5},
      {"test-lex-expression", 5},
      {"test-lex-literal", 5},
      {"test-lex-save-points", 5},
      {"test-life-demo", 25},
      {"test-light-table", 25},
      {"test-lines-demo", 15},
      {"test-list-utilities", 5},
      {"test-load-api", 5},
      {"test-load-pass2", 5},
      {"test-low-pass-filter", 15},
      {"test-master-boot-install", 10},
      {"test-math-audio-demo", 15},
      {"test-memory-dump", 5},
      {"test-memory-report", 35},
      {"test-menu-diagnostic", 10},
      {"test-mixed-chain", 10},
      {"test-mount-partition", 15},
      {"test-mount-whole", 30},
      {"test-mouse-demo", 15},
      {"test-mouse-grid", 10},
      {"test-mouse-state", 15},
      {"test-mp-radix", 25},
      {"test-multicore-demos-1", 30},
      {"test-multicore-demos-4", 55},
      {"test-multicore-load", 45},
      {"test-multiproc-1", 10},
      {"test-multiproc-2", 15},
      {"test-multiproc-4", 15},
      {"test-native-imports", 5},
      {"test-native-install-wizard", 115},
      {"test-native-kernel-image", 25},
      {"test-native-link", 15},
      {"test-native-raw-compiler", 40},
      {"test-native-source-map", 5},
      {"test-nested-redsea", 5},
      {"test-ode-steps", 35},
      {"test-once", 5},
      {"test-optical-image", 5},
      {"test-optimizer", 5},
      {"test-ostest-apps", 40},
      {"test-ostest-build", 15},
      {"test-ostest-games", 45},
      {"test-ostest-multicore", 65},
      {"test-ostest-prefix-titanium", 100},
      {"test-palette-demo", 10},
      {"test-pan-text", 25},
      {"test-pci-bios", 5},
      {"test-personal-menu", 5},
      {"test-pick-3d", 15},
      {"test-pick-demo", 15},
      {"test-pointer-right", 30},
      {"test-pole-zeros-1", 35},
      {"test-pole-zeros-4", 35},
      {"test-popup-menus", 15},
      {"test-post-install", 15},
      {"test-predator-prey-1", 35},
      {"test-predator-prey-4", 75},
      {"test-primes-1", 10},
      {"test-primes-4", 10},
      // Runs 50785465025 and 50785465019 took 107 and 123 seconds.
      {"test-processor-services", 115},
      {"test-progress", 40},
      {"test-prompt-path", 5},
      {"test-raindrops", 15},
      {"test-range-demos-1", 30},
      {"test-raw-graphics-demos", 25},
      {"test-raw-reports", 5},
      {"test-raw-vga", 10},
      {"test-redsea-format", 10},
      {"test-register-allocation", 10},
      {"test-registry", 5},
      {"test-rip-address", 5},
      {"test-rotate-tank", 60},
      {"test-screen-compose", 10},
      {"test-screen-overlay", 25},
      {"test-screencast-video", 15},
      {"test-search-demos", 25},
      {"test-size-offset", 5},
      {"test-snd-wave", 5},
      {"test-sound-effects", 5},
      {"test-source-directives", 5},
      {"test-source-map", 55},
      {"test-span", 30},
      {"test-speedline-demo", 15},
      {"test-sprite-bitmap", 40},
      {"test-sprite-code", 100},
      {"test-sprite-curves", 5},
      {"test-sprite-drawing", 65},
      {"test-sprite-geometry", 5},
      {"test-sprite-interpolation", 5},
      {"test-sprite-mesh", 5},
      {"test-sprite-mesh-editor", 30},
      {"test-sprite-outline", 25},
      {"test-sprite-resource-actions", 50},
      {"test-sprite-text", 5},
      {"test-stack-grow-demo", 15},
      {"test-staff-mode", 15},
      {"test-startos-exceptions", 20},
      {"test-startup-exec", 5},
      {"test-statement-diagnostics", 45},
      {"test-static-initializers", 40},
      {"test-stock-once", 45},
      {"test-storage-lifecycle", 5},
      {"test-storage-services", 5},
      {"test-stream-context", 5},
      {"test-string-defines", 5},
      {"test-strings", 5},
      {"test-strut", 25},
      {"test-sup1-after-egypt", 30},
      {"test-sup1-chess", 15},
      {"test-sup1-chess-include", 15},
      {"test-sup1-missile-defense", 15},
      {"test-sup1-missile-defense-include", 15},
      {"test-sup1-pilgrims", 15},
      {"test-sup1-pilgrims-include", 15},
      {"test-sup1-rocks", 15},
      {"test-sup1-rocks-include", 15},
      {"test-supplemental-bmp-view", 25},
      {"test-supplemental-boot", 15},
      {"test-supplemental-editing", 20},
      {"test-supplemental-debug-adam", 40},
      {"test-supplemental-hd-compile", 25},
      {"test-supplemental-hymns", 35},
      {"test-supplemental-hymns-hd", 35},
      {"test-supplemental-install", 50},
      {"test-supplemental-key-help", 15},
      {"test-supplemental-point-records", 15},
      {"test-supplemental-processor-defines", 20},
      {"test-supplemental-runtime", 40},
      {"test-supplemental-theme", 55},
      {"test-supplemental-words", 15},
      {"test-system-defines", 5},
      {"test-task-cleanup-1", 20},
      {"test-task-cleanup-2", 20},
      {"test-task-output", 5},
      {"test-task-report", 35},
      {"test-task-shortcuts", 10},
      {"test-task-wait", 5},
      {"test-terminal-file-menu", 55},
      {"test-text-desktop", 15},
      {"test-text-foreground", 40},
      {"test-the-dead", 15},
      {"test-time-ins", 15},
      {"test-titanium", 30},
      {"test-to-the-front", 25},
      {"test-top-statements", 10},
      {"test-tour-basics", 5},
      {"test-tour-debugging", 35},
      {"test-tour-filter", 35},
      {"test-tour-macros", 45},
      {"test-tour-masks", 25},
      {"test-tour-programs", 30},
      {"test-tour-search", 70},
      {"test-tour-source", 45},
      {"test-tour-suite", 15},
      {"test-tour-type", 15},
      {"test-transform-demo", 40},
      {"test-tree-checkers", 15},
      {"test-uasm-aot", 5},
      {"test-uasm-funrep", 5},
      {"test-uasm-jit", 5},
      {"test-unary-types", 5},
      {"test-user-terminal", 15},
      {"test-vmware-catalog-media", 15},
      {"test-vmware-clock-reader", 5},
      {"test-vmware-dvd", 5},
      {"test-vmware-fat-media", 5},
      {"test-vmware-fresh-reader", 5},
      {"test-vmware-paintings-reader", 5},
      {"test-vmware-menu", 5},
      {"test-void-args", 25},
      {"test-wallpaper-ctrl", 25},
      {"test-wallpaper-fish", 15},
      {"test-waveform", 5},
      {"test-web-log-demos", 25},
      {"test-whap", 15},
      {"test-webcam-window", 15},
      {"test-window-border-unwind", 10},
      {"test-window-doc-release-unwind", 15},
      {"test-window-grab", 35},
      {"test-window-grab-unwind", 10},
      {"test-window-overlays", 20},
      {"test-window-pixel-bounds", 10},
      {"test-window-pointer", 15},
      {"test-window-pump", 20},
      {"test-window-startup", 20},
      {"test-window-zbuf", 25},
      {"test-x-caliber", 25},
      {"test-zero-width", 5},
      {"test-zing", 15},
      {"test-zoom-planes", 35},
  };
  for (const auto &[name,seconds]:weights)
    if (target==name)
      return seconds;
  return 20;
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
  if (argc!=3)
    throw std::runtime_error("Usage: TestPlan <shard number> <shard count> or TestPlan --inputs <targets...>");
  const unsigned shard_number=PositiveNumber(argv[1]);
  const unsigned shard_count=PositiveNumber(argv[2]);
  if (shard_number>shard_count)
    throw std::runtime_error("Shard number exceeds shard count");

  std::vector<std::string> tests;
  std::set<std::string> seen;
  for (std::string line;std::getline(std::cin,line);) {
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

  if (shard_count>tests.size())
    throw std::runtime_error("Shard count exceeds the number of tests");

  std::stable_sort(tests.begin(),tests.end(),[](const auto &a,const auto &b) {
    return Weight(a)>Weight(b);
  });
  struct Shard
  {
    unsigned seconds=0;
    std::string targets;
  };
  std::vector<Shard> shards(shard_count);
  for (const auto &target:tests) {
    auto &shard=*std::ranges::min_element(shards,{},&Shard::seconds);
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
