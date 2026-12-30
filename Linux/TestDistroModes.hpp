#pragma once

static bool DolDocMediaMode(std::string_view mode)
{
  return mode=="--doldoc-search" || mode=="--doldoc-files" || mode=="--doldoc-manuals" ||
         mode=="--doldoc-files-1" || mode=="--doldoc-files-2" ||
         mode=="--doldoc-manuals-1" || mode=="--doldoc-manuals-2";
}

static bool DolDocHelpMode(std::string_view mode)
{
  return mode=="--doldoc-help" || mode=="--doldoc-help-reference" ||
         mode=="--doldoc-index" || mode=="--doldoc-editor" || mode=="--doldoc-editor-hd" ||
         mode=="--doldoc-sources" || mode=="--doldoc-sources-hd" ||
         mode=="--doldoc-guides" || mode=="--doldoc-guides-hd";
}

static bool DistroHardDrive(std::string_view mode)
{
  return mode=="--doldoc-guides-hd" || mode=="--distro-hd-startup" ||
         mode=="--doldoc-editor-hd" || mode=="--doldoc-sources-hd" ||
         mode == "--distro-hd-boot" || mode == "--distro-hd-tour" || mode == "--original-startup-hd" ||
         mode == "--multicore-load" || mode=="--ostest-multicore" || mode=="--ostest-disk" ||
         mode == "--supplemental-hymns-hd" || mode == "--elijah-hd";
}

static bool IsDistroBootMode(std::string_view mode)
{
  return mode == "--to-the-front" || mode == "--to-the-front-reference" ||
      mode == "--multicore-load" || mode=="--ostest-disk" ||
      mode == "--ostest-build" || mode == "--ostest-build-reference" ||
      mode=="--ostest-multicore" || mode=="--ostest-multicore-reference" ||
      mode == "--ostest-run" || mode == "--ostest-run-reference" ||
      mode == "--ostest-apps" || mode == "--ostest-apps-reference" ||
      mode == "--ostest-games" || mode == "--ostest-games-reference" ||
      mode == "--ostest-games-fresh" || mode == "--ostest-games-fresh-reference" ||
      mode == "--ostest-prefix" || mode == "--ostest-prefix-reference" ||
      mode == "--ostest-prefix-titanium" || mode == "--ostest-prefix-titanium-reference" ||
      mode == "--void-args" || mode == "--void-args-reference" ||
      mode == "--account-home" || mode == "--account-home-reference" ||
      mode == "--digital-logic" || mode == "--digital-logic-reference" ||
      mode == "--raindrops" || mode == "--raindrops-reference" ||
      mode == "--mass-spring" || mode == "--mass-spring-reference" ||
      mode == "--span" || mode == "--span-reference" ||
      mode == "--game-collision" || mode == "--game-collision-reference" ||
      mode == "--whap" || mode == "--whap-reference" ||
      mode == "--halogen" || mode == "--halogen-reference" ||
      mode == "--the-dead" || mode == "--the-dead-reference" ||
      mode == "--flap-bat" || mode == "--flap-bat-reference" ||
      mode == "--keep-away" || mode == "--keep-away-reference" ||
      mode == "--titanium" || mode == "--titanium-reference" ||
      mode == "--x-caliber" || mode == "--x-caliber-reference" ||
      mode == "--big-guns" || mode == "--big-guns-reference" ||
      mode == "--dun-gen" || mode == "--dun-gen-reference" ||
      mode == "--castle-frankenstein" || mode == "--castle-frankenstein-reference" ||
      mode == "--black-diamond" || mode == "--black-diamond-reference" ||
      mode == "--tree-checkers" || mode == "--tree-checkers-reference" ||
      mode == "--strut" || mode == "--strut-reference" ||
      mode == "--zing" || mode == "--zing-reference" ||
      mode == "--elephant-walk" || mode == "--elephant-walk-reference" ||
      mode == "--sup1-b17" || mode == "--sup1-b17-reference" ||
      mode == "--sup1-coach" || mode == "--sup1-coach-reference" ||
      mode == "--sup1-flappy" || mode == "--sup1-flappy-reference" ||
      mode == "--sup1-missile-defense" || mode == "--sup1-missile-defense-reference" ||
      mode == "--sup1-rocks" || mode == "--sup1-rocks-reference" ||
      mode == "--sup1-chess" || mode == "--sup1-chess-reference" ||
      mode == "--sup1-dining-stars" || mode == "--sup1-dining-stars-reference" ||
      mode == "--sup1-pilgrims" || mode == "--sup1-pilgrims-reference" ||
      mode == "--sup1-pilgrims-include" || mode == "--sup1-chess-include" ||
      mode == "--sup1-missile-defense-include" || mode == "--sup1-rocks-include" ||
      mode == "--bling-include" ||
      mode == "--sup1-after-egypt" || mode == "--sup1-after-egypt-reference" ||
      mode == "--game-template" || mode == "--game-template-reference" ||
      mode == "--circle-trace" || mode == "--circle-trace-reference" ||
      mode == "--gr-models" || mode == "--gr-models-reference" ||
      mode == "--budget" || mode == "--budget-reference" ||
      mode == "--psalmody" || mode == "--psalmody-reference" ||
      mode == "--pan-text" || mode == "--pan-text-reference" ||
      mode == "--text-foreground" || mode == "--text-foreground-reference" ||
      mode == "--zoom-planes" || mode == "--zoom-planes-reference" ||
      mode == "--palette-demo" || mode == "--palette-demo-reference" ||
      mode == "--grid-demo" || mode == "--grid-demo-reference" ||
      mode == "--lines-demo" || mode == "--lines-demo-reference" ||
      mode == "--net-of-dots" || mode == "--net-of-dots-reference" ||
      mode == "--wallpaper-fish" || mode == "--wallpaper-fish-reference" ||
      mode == "--wallpaper-ctrl" || mode == "--wallpaper-ctrl-reference" ||
      mode == "--slider-demo" || mode == "--slider-demo-reference" ||
      mode == "--bling" || mode == "--bling-reference" || mode == "--home-snippets" ||
      mode == "--supplemental-theme" || mode == "--supplemental-theme-reference" ||
      mode == "--supplemental-hymns" || mode == "--supplemental-hymns-reference" ||
      mode == "--supplemental-awake" || mode == "--supplemental-awake-reference" ||
      mode == "--supplemental-hymns-hd" ||
      mode == "--fill-tri" || mode == "--fill-tri-reference" ||
      mode == "--float-branches" || mode == "--float-branches-reference" ||
      mode == "--adam-math-native" || mode == "--adam-math-native-reference" ||
      mode == "--training-native" || mode == "--training-native-reference" ||
      mode == "--ode-steps" || mode == "--ode-steps-reference" ||
      mode == "--matrix-native" || mode == "--matrix-native-reference" ||
      mode == "--curve-native" || mode == "--curve-native-reference" ||
      mode == "--dc-native" || mode == "--dc-native-reference" ||
      mode == "--face-native" || mode == "--face-native-reference" ||
      mode == "--ink-native" || mode == "--ink-native-reference" ||
      mode == "--cells-native" || mode == "--cells-native-reference" ||
      mode == "--shape-native" || mode == "--shape-native-reference" ||
      mode == "--bitmap-native" || mode == "--bitmap-native-reference" ||
      SpriteProbe(mode) ||
      mode == "--supplemental-hymn-interpolation" ||
      mode == "--supplemental-hymn-interpolation-reference" ||
      mode == "--adam-heap" || mode == "--adam-heap-reference" ||
      mode == "--cartesian" || mode == "--cartesian-reference" ||
      mode == "--task-report" || mode == "--task-report-reference" ||
      mode == "--memory-report" || mode == "--memory-report-reference" ||
      mode == "--heap-log-native" || mode == "--heap-log-native-reference" ||
      mode == "--directory-reports" || mode == "--directory-reports-reference" ||
      mode == "--mouse-state" || mode == "--mouse-state-reference" ||
      mode == "--window-overlays" || mode == "--window-overlays-reference" ||
      mode == "--window-pump" || mode == "--window-pump-reference" ||
      mode == "--window-startup" || mode == "--window-startup-reference" ||
      mode == "--doc-list" || mode == "--doc-list-reference" ||
      DolDocHelpMode(mode) || DolDocMediaMode(mode) || mode=="--distro-hd-startup" ||
      mode == "--adam-help" || mode == "--adam-help-reference" ||
      mode == "--life-demo" || mode == "--life-demo-reference" ||
      mode == "--life-aot" ||
      mode == "--click-callback" || mode == "--click-callback-reference" ||
      mode == "--doc-display" || mode == "--doc-display-reference" ||
      mode == "--drive-reports" || mode == "--drive-reports-reference" ||
      mode == "--shadow-demo" || mode == "--shadow-demo-reference" ||
      mode == "--char-animation" || mode == "--char-animation-reference" ||
      mode == "--font-editor" || mode == "--font-editor-reference" ||
      mode == "--sprite-plot-3d" || mode == "--sprite-plot-3d-reference" ||
      mode == "--sprite-outline" || mode == "--sprite-outline-reference" ||
      mode == "--sprite-collision" || mode == "--sprite-collision-reference" ||
      mode == "--lattice" || mode == "--lattice-reference" ||
      mode == "--rotate-tank" || mode == "--rotate-tank-reference" ||
      mode == "--common-ancestor" || mode == "--common-ancestor-reference" ||
      mode == "--speedline-demo" || mode == "--speedline-demo-reference" ||
      mode == "--wait-cursor" || mode == "--wait-cursor-reference" ||
      mode == "--pick-demo" || mode == "--pick-demo-reference" ||
      mode == "--pick-3d" || mode == "--pick-3d-reference" ||
      mode == "--light-table" || mode == "--light-table-reference" ||
      mode == "--sprite-raw" || mode == "--sprite-raw-reference" ||
      mode == "--low-pass-filter" || mode == "--low-pass-filter-reference" ||
      mode == "--bounce" || mode == "--bounce-reference" ||
      mode == "--hanoi" || mode == "--hanoi-reference" ||
      mode == "--mouse-demo" || mode == "--mouse-demo-reference" ||
      mode == "--clean-vga" || mode == "--clean-vga-reference" ||
      mode == "--dirty-vga" || mode == "--dirty-vga-reference" ||
      mode == "--dc-callback-identity" || mode == "--dc-callback-identity-reference" ||
      mode == "--screen-overlay" || mode == "--screen-overlay-reference" ||
      mode == "--screen-compose" || mode == "--screen-compose-reference" ||
      mode == "--horizontal-lines" || mode == "--horizontal-lines-reference" ||
      mode == "--bitmap-points" || mode == "--bitmap-points-reference" ||
      mode == "--window-points" || mode == "--window-points-reference" ||
      mode == "--bmp-codecs" || mode == "--bmp-codecs-reference" ||
      mode == "--marker-membership" || mode == "--marker-membership-reference" ||
      mode == "--bitmap-transform" || mode == "--bitmap-transform-reference" ||
      mode == "--bitmap-transform-upload" ||
      mode == "--math-audio-demo" || mode == "--math-audio-demo-reference" ||
      mode == "--keyboard-sound-demos" || mode == "--keyboard-sound-demos-reference" ||
      mode == "--sun-moon" || mode == "--sun-moon-reference" ||
      mode == "--flood-spans" || mode == "--flood-spans-reference" ||
      mode == "--vga-sprite-animations" || mode == "--vga-sprite-animations-reference" ||
      mode == "--compiler-lectures" || mode == "--compiler-lectures-reference" ||
      mode == "--mini-compiler" || mode == "--mini-compiler-reference" ||
      mode == "--fixed-point-lecture" || mode == "--fixed-point-lecture-reference" ||
      mode == "--assembler-demos" || mode == "--assembler-demos-reference" ||
      mode == "--infile-demos" || mode == "--infile-demos-reference" ||
      mode == "--f64-file-demos" || mode == "--f64-file-demos-reference" ||
      mode == "--carry-demo" || mode == "--carry-demo-reference" ||
      mode == "--time-ins" || mode == "--time-ins-reference" ||
      mode == "--interrupt-demo" || mode == "--interrupt-demo-reference" ||
      mode == "--doldoc-conversion" || mode == "--doldoc-conversion-reference" ||
      mode == "--doldoc-demos" || mode == "--doldoc-demos-reference" ||
      mode == "--doldoc-sprite-menu" || mode == "--doldoc-sprite-menu-reference" ||
      mode == "--disk-demos" || mode == "--disk-demos-reference" ||
      mode == "--file-templates" || mode == "--file-templates-reference" ||
      mode == "--supplemental-raw" || mode == "--supplemental-raw-reference" ||
      mode == "--supplemental-rezip" || mode == "--supplemental-rezip-reference" ||
      mode == "--supplemental-memory" || mode == "--supplemental-memory-reference" ||
      mode == "--supplemental-boot" || mode == "--supplemental-boot-reference" ||
      mode == "--supplemental-binrep" || mode == "--supplemental-binrep-reference" ||
      mode == "--supplemental-words" || mode == "--supplemental-words-reference" ||
      mode == "--compiler-headers" || mode == "--compiler-headers-reference" ||
      mode == "--tour-programs" || mode == "--tour-programs-reference" ||
      mode == "--tour-macros" || mode == "--tour-macros-reference" ||
      mode == "--tour-source" || mode == "--tour-source-reference" ||
      mode == "--tour-search" || mode == "--tour-search-reference" ||
      mode == "--tour-masks" || mode == "--tour-masks-reference" ||
      mode == "--tour-filter" || mode == "--tour-filter-reference" ||
      mode == "--tour-debugging" || mode == "--tour-debugging-reference" ||
      mode == "--tour-type" || mode == "--tour-type-reference" ||
      mode == "--tour-suite" || mode == "--tour-suite-reference" ||
      mode == "--supplemental-runtime" || mode == "--supplemental-runtime-reference" ||
      mode == "--supplemental-editing" || mode == "--supplemental-editing-reference" ||
      mode == "--supplemental-movie-bmp" || mode == "--supplemental-movie-bmp-reference" ||
      mode == "--supplemental-bmp-view" || mode == "--supplemental-bmp-view-reference" ||
      mode == "--supplemental-cyrillic-font" || mode == "--supplemental-cyrillic-font-reference" ||
      mode == "--supplemental-reindent" || mode == "--supplemental-reindent-reference" ||
      mode == "--supplemental-processor-defines" || mode == "--supplemental-processor-defines-reference" ||
      mode == "--supplemental-point-records" || mode == "--supplemental-point-records-reference" ||
      mode == "--supplemental-sprite-conversion" || mode == "--supplemental-sprite-conversion-reference" ||
      mode == "--supplemental-key-help" || mode == "--supplemental-key-help-reference" ||
      mode == "--supplemental-hd-compile" || mode == "--supplemental-hd-compile-reference" ||
      mode == "--supplemental-synth" || mode == "--supplemental-synth-reference" ||
      mode == "--supplemental-debug-adam" || mode == "--supplemental-debug-adam-reference" ||
      mode == "--language-templates" || mode == "--language-templates-reference" ||
      mode == "--search-demos" || mode == "--search-demos-reference" ||
      mode == "--web-log-demos" || mode == "--web-log-demos-reference" ||
      mode == "--debugger-demos" || mode == "--debugger-demos-reference" ||
      mode == "--dictionary-marker" || mode == "--dictionary-marker-reference" ||
      mode == "--autocomplete-reset" || mode == "--autocomplete-reset-reference" ||
      mode == "--statement-diagnostics" || mode == "--statement-diagnostics-reference" ||
      mode == "--core-language-demos" || mode == "--core-language-demos-reference" ||
      mode == "--keyboard-lookup" || mode == "--keyboard-lookup-reference" ||
      mode == "--global-initializers" || mode == "--global-initializers-reference" ||
      mode == "--word-defaults" || mode == "--word-defaults-reference" ||
      mode == "--static-initializers" || mode == "--static-initializers-reference" ||
      mode == "--aot-module-order" || mode == "--aot-module-order-reference" ||
      mode == "--aot-import-calls" || mode == "--aot-import-calls-reference" ||
      mode == "--aot-import-data" || mode == "--aot-import-data-reference" ||
      mode == "--aot-import-power" || mode == "--aot-import-power-reference" ||
      mode == "--aot-asm-import-expr" || mode == "--aot-asm-import-expr-reference" ||
      mode == "--aot-typed-asm-import" || mode == "--aot-typed-asm-import-reference" ||
      mode == "--aot-asm-label-distances" || mode == "--aot-asm-label-distances-reference" ||
      mode == "--asm-label-sums" || mode == "--asm-label-sums-reference" ||
      mode == "--asm-label-chains" || mode == "--asm-label-chains-reference" ||
      mode == "--asm-label-products" || mode == "--asm-label-products-reference" ||
      mode == "--asm-label-layout" || mode == "--asm-label-layout-reference" ||
      mode == "--pointer-right" || mode == "--pointer-right-reference" ||
      mode == "--assignment-address" || mode == "--assignment-address-reference" ||
      mode == "--register-arithmetic" || mode == "--register-arithmetic-reference" ||
      mode == "--help-symbols" || mode == "--help-symbols-reference" ||
      mode == "--float-equality" || mode == "--float-equality-reference" ||
      CommMode(mode) ||
      mode == "--scroll-bars" || mode == "--scroll-bars-reference" ||
      mode == "--raw-graphics-demos" || mode == "--raw-graphics-demos-reference" ||
      mode == "--distro-boot" || mode == "--distro-hd-boot" || mode == "--supplemental-install" ||
      mode == "--distro-tour" || mode == "--distro-hd-tour" ||
      mode == "--neofetch" || mode == "--neofetch-reference" ||
      mode == "--elijah" || mode == "--elijah-hd" ||
      mode == "--atapi-retry-read" || mode == "--atapi-retry-read-reference" ||
      mode == "--distro-boot-reference" || mode.starts_with("--ring3-demo") ||
      mode == "--stack-grow-demo" || mode == "--stack-grow-demo-reference" ||
      mode == "--home-default-tools" || mode == "--home-default-tools-reference" ||
      mode == "--post-install" || mode == "--post-install-reference" ||
      mode == "--original-startup" || mode == "--original-startup-reference" ||
      mode == "--original-startup-hd" || mode == "--invalid-startup-global";
}

static bool IsDistroBootCpuMode(std::string_view mode)
{
  if (mode.ends_with("-reference"))
    mode.remove_suffix(sizeof("-reference")-1);
  return mode=="--transform-demo" || mode=="--pole-zeros" ||
         mode=="--predator-prey" || mode=="--primes" || mode=="--mp-radix" ||
         mode=="--multicore-demos" || mode=="--range-demos" ||
         mode=="--task-cleanup" ||
         mode=="--pci-interrupts" || mode=="--flood-spans" ||
         mode=="--shadow-demo" || mode=="--task-report" || mode=="--memory-report" ||
         mode=="--heap-log-native";
}
