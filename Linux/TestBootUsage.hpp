#pragma once

static void PrintBootUsage(const char *program)
{
  std::cerr << "Usage: " << program
            << " qemu image.iso kernel [startup-test.iso]\n"
            << "       " << program
            << " --boot-startup qemu startup-test.iso kernel memory-MiB\n"
            << "       " << program
            << " --boot-case qemu image.iso kernel {512|3072|4608|no-hpet|secondary-slave|q35}\n"
            << "       " << program
            << " --q35-no-compiler qemu image.iso kernel\n"
            << "       " << program
            << " --compiler-failures qemu image.iso kernel\n"
            << "       " << program
            << " --compiler-defines[-reference] qemu image.iso [capture-dir]\n"
            << "       " << program
            << " --string-defines[-reference] qemu image.iso [capture-dir]\n"
            << "       " << program
            << " --system-defines[-reference] qemu image.iso [capture-dir]\n"
            << "       " << program
            << " --color-conversions[-reference] qemu image.iso [capture-dir]\n"
            << "       " << program
            << " --format-missing-args[-reference] qemu image.iso [capture-dir]\n"
            << "       " << program
            << " --internal-types[-reference] qemu image.iso [capture-dir]\n"
            << "       " << program
            << " --class-records[-reference] qemu image.iso [capture-dir]\n"
            << " --memory-dump[-reference] qemu image.iso [capture-dir]\n"
            << " --bit-field[-reference] qemu image.iso [capture-dir]\n"
            << " --function-records[-reference] qemu image.iso [capture-dir]\n"
            << " --var-init-runtime-reference qemu image.iso [capture-dir]\n"
            << " --function-records-layout[-reference] qemu image.iso [capture-dir]\n"
            << " --list-utilities[-reference] qemu image.iso [capture-dir]\n"
            << " --optimizer[-reference] qemu image.iso [capture-dir]\n"
            << " --optimizer-aot qemu image.iso [capture-dir]\n"
            << " --register-allocation[-reference] qemu image.iso [capture-dir]\n"
            << " --register-allocation-aot qemu image.iso [capture-dir]\n"
            << " --address-fold[-reference] qemu image.iso [capture-dir]\n"
            << " --address-fold-aot qemu image.iso [capture-dir]\n"
            << " --backend[-reference] qemu image.iso [capture-dir]\n"
            << " --backend-aot qemu image.iso [capture-dir]\n"
            << " --divide-fault[-aot][-reference] qemu image.iso [capture-dir]\n"
            << " --adam-math qemu image.iso [capture-dir]\n"
            << " --adam-math-reference qemu image.iso [capture-dir]\n"
            << " --adam-math-aot qemu image.iso [capture-dir]\n"
            << " --adam-mem qemu image.iso [capture-dir]\n"
            << " --adam-mem-reference qemu image.iso [capture-dir]\n"
            << " --adam-mem-aot qemu image.iso [capture-dir]\n"
            << " --adam-mem-large[-reference|-aot] qemu image.iso [capture-dir]\n"
            << " --adam-task[-reference|-aot] qemu image.iso [capture-dir]\n"
            << " --dev-info[-source][-reference] | --pci-bios[-reference] qemu image.iso [capture-dir]\n"
            << " --cpu-rep[-reference] qemu image.iso [capture-dir]\n"
            << " --endian[-reference] qemu image.iso [capture-dir]\n"
            << " --registry[-reference] qemu image.iso [capture-dir]\n"
            << " --once[-reference] qemu image.iso [capture-dir]\n"
            << " --popup-menus[-reference] qemu image.iso [capture-dir]\n"
            << " --ins-reg[-reference] qemu image.iso [capture-dir]\n"
            << " --startup-exec[-reference] qemu image.iso [capture-dir]\n"
            << " --training-input-reference qemu image.iso [capture-dir]\n"
            << " --file-editor-reference qemu image.iso [capture-dir]\n"
            << " --key-map[-reference] qemu image.iso [capture-dir]\n"
            << " --god-input[-reference] qemu image.iso [capture-dir]\n"
            << " --god-vocabulary[-reference] qemu image.iso [capture-dir]\n"
            << " --god-song[-reference] qemu image.iso [capture-dir]\n"
            << " --god-bible[-reference] qemu image.iso [capture-dir]\n"
            << " --god-doodle[-reference] qemu image.iso [capture-dir]\n"
            << " --help-idx[-reference] qemu image.iso [capture-dir]\n"
            << " --source-map[-reference] qemu image.iso [capture-dir]\n"
            << " --native-source-map[-reference] qemu image.iso [capture-dir]\n"
            << "       " << program
            << " --raw-vga[-reference] qemu image.iso [capture-dir]\n"
            << " --debugger[-reference] qemu image.iso [capture-dir]\n"
            << " --unhandled-exception[-reference] qemu image.iso [capture-dir]\n"
            << " --task-shortcuts[-reference] qemu image.iso [capture-dir]\n"
            << " --keyboard-shortcuts[-reference] qemu image.iso [capture-dir]\n"
            << " --keyboard-callbacks[-reference] qemu image.iso [capture-dir]\n"
            << " --extended-ascii[-reference] qemu image.iso [capture-dir]\n"
            << " --mouse-grid[-reference] qemu image.iso [capture-dir]\n"
            << " --user-terminal[-reference] qemu image.iso [capture-dir]\n"
            << " --reboot[-reference] qemu image.iso [capture-dir]\n"
            << " --raw-reports[-reference] qemu image.iso [capture-dir]\n"
            << " --dictionary-reference qemu image.iso [capture-dir]\n"
            << " --dictionary-install[-reference] qemu image.iso disk.img [capture-dir]\n"
            << " --dictionary-retry|--dictionary-write-failure qemu image.iso disk.img [capture-dir]\n"
            << " --ata-write|--ata-retry-read|--ata-retry-write qemu image.iso disk.img\n"
            << " --dictionary-generator[-reference|-holyc][-check] qemu image.iso disk.img [capture-dir]\n"
            << " --menu-diagnostic[-reference] qemu image.iso [capture-dir]\n"
            << " --compiler-diagnostic[-reference] qemu image.iso [capture-dir]\n"
            << " --extern-import-option[-reference] qemu image.iso [capture-dir]\n"
            << " --aot-data-heap[-reference] qemu image.iso [capture-dir]\n"
            << " --aot-heap-static-init[-reference] qemu image.iso [capture-dir]\n"
            << " --array-cast[-reference] qemu image.iso [capture-dir]\n"
            << " --mixed-chain[-reference] qemu image.iso [capture-dir]\n"
            << " --compiler-warning[-reference] qemu image.iso [capture-dir]\n"
            << " --stock-once qemu image.iso [capture-dir]\n"
            << " --tour-basics[-reference] qemu image.iso [capture-dir]\n"
            << " --file-manager[-reference] qemu image.iso [capture-dir]\n"
            << " --tour-links[-reference] qemu image.iso [capture-dir]\n"
            << " --doc-widget-content[-reference] qemu image.iso [capture-dir]\n"
            << " --doc-widget-controls[-reference] qemu image.iso [capture-dir]\n"
            << " --sprite-resource-actions[-reference] qemu image.iso [capture-dir]\n"
            << " --uasm[-reference] qemu image.iso [capture-dir]\n"
            << " --uasm-order[-reference] qemu image.iso [capture-dir]\n"
            << " --uasm-listing[-reference] qemu image.iso [capture-dir]\n"
            << " --uasm-operand[-reference] qemu image.iso [capture-dir]\n"
            << " --uasm-funrep[-reference] qemu image.iso [capture-dir]\n"
            << " --uasm-aot qemu image.iso [capture-dir]\n"
            << " --storage-services[-reference] qemu image.iso [capture-dir]\n"
            << " --file-bmp qemu image.iso [capture-dir]\n"
            << " --doc-callbacks[-reference] qemu image.iso [capture-dir]\n"
            << " --doc-callbacks-aot qemu image.iso [capture-dir]\n"
            << " --file-diff[-reference] qemu image.iso [capture-dir]\n"
            << " --file-bmp-reference qemu templeos.iso FileBMP.HC capture-dir\n"
            << " --cluster-entry[-reference] qemu image.iso [capture-dir]\n"
            << " --disk-cache[-reference] qemu image.iso [capture-dir]\n"
            << " --storage-lifecycle[-reference] qemu image.iso [capture-dir]\n"
            << " --file-backed-redsea[-reference] qemu image.iso [capture-dir]\n"
            << " --nested-redsea[-reference] qemu image.iso [capture-dir]\n"
            << " --optical-image qemu image.iso [capture-dir]\n"
            << " --fat32-image[-reference] qemu image.iso disk.img [capture-dir]\n"
            << " --fat32-cluster[-reference] qemu image.iso disk.img [capture-dir]\n"
            << " --ata-partitions[-reference] qemu image.iso disk.img [capture-dir]\n"
            << " --ata-whole-device[-reference] qemu image.iso [capture-dir]\n"
            << " --dsk-prt[-reference] qemu image.iso [capture-dir]\n"
            << " --mount[-reference] qemu image.iso [capture-dir]\n"
            << " --ata-report[-reference] qemu image.iso [capture-dir]\n"
            << " --disk-check[-reference] qemu image.iso disk.img [capture-dir]\n"
            << " --fat-sector-cache[-reference] qemu image.iso disk.img [capture-dir]\n"
            << "       " << program
            << " --host-module[-reference] qemu image.iso module.BIN [capture-dir]\n"
            << "       " << program
            << " --native-import qemu image.iso module.BIN [capture-dir]\n"
            << "       " << program
            << " --native-import-reference qemu image.iso module.BIN bridge.BIN [capture-dir]\n"
            << "       " << program
            << " --late-import[-reference] qemu image.iso consumer.BIN provider.BIN [capture-dir]\n"
            << "       " << program
            << " --load-api[-reference] qemu image.iso consumer.BIN provider.BIN [capture-dir]\n"
            << "       " << program
            << " --load-pass2[-reference] qemu image.iso consumer.BIN provider.BIN [capture-dir]\n"
            << "       " << program
            << " --digits qemu image.iso [capture-dir]\n"
            << "       " << program
            << " --user-task qemu image.iso [capture-dir]\n"
            << "       " << program
            << " --character-graphics[-reference] qemu image.iso [capture-dir]\n"
            << "       " << program << " --music[-reference] qemu image.iso [capture-dir]\n"
            << "       " << program
            << " --music-precision[-reference] qemu image.iso [capture-dir]\n"
            << " --doc-to-txt[-reference] qemu image.iso [capture-dir]\n"
            << " --doc-plain-toggle[-reference] qemu image.iso [capture-dir]\n"
            << " --doc-run-key[-reference] qemu image.iso [capture-dir]\n"
            << " --doc-song[-reference] qemu image.iso [capture-dir]\n"
            << " --waveform[-reference] qemu image.iso [capture-dir]\n"
            << " --snd-wave qemu image.iso [capture-dir]\n"
            << " --snd-file qemu image.iso [capture-dir]\n"
            << " --snd-wave-reference qemu image.iso SndMath.HC capture-dir\n"
            << " --snd-file-reference qemu image.iso source-snd-dir capture-dir\n"
            << " --host-disc[-reference] qemu image.iso [capture-dir]\n"
            << " --doc-graphics[-reference] qemu image.iso [capture-dir]\n"
            << " --doc-highlight[-reference] qemu image.iso [capture-dir]\n"
            << " --doc-clipboard[-reference] qemu image.iso [capture-dir]\n"
            << " --doc-macro[-reference] qemu image.iso [capture-dir]\n"
            << " --doc-find[-reference] qemu image.iso [capture-dir]\n"
            << " --doc-renum-asm[-reference] qemu image.iso [capture-dir]\n"
            << " --doc-undo[-reference] qemu image.iso [capture-dir]\n"
            << " --doc-border-labels[-reference] qemu image.iso [capture-dir]\n"
            << "       " << program
            << " --doc-border-title[-reference] qemu image.iso [capture-dir]\n"
            << "       " << program
            << " --terminal-file-menu[-reference] qemu image.iso [capture-dir]\n"
            << " --sound-effects[-reference] qemu image.iso [capture-dir]\n"
            << " --digital-logic[-reference] qemu image.iso capture-dir\n"
            << " --hash-lookup[-reference] qemu image.iso [capture-dir]\n"
            << " --processor-services[-reference] qemu image.iso [capture-dir]\n"
            << " --frame-ptr[-reference] qemu image.iso [capture-dir]\n"
            << "       " << program
            << " --tic-tac-toe[-reference] qemu image.iso [capture-dir]\n"
            << "       " << program
            << " --break[-reference] qemu image.iso [capture-dir]\n"
            << "       " << program
            << " --screen-capture[-reference] qemu image.iso [capture-dir]\n"
            << " --screencast-video[-reference] qemu image.iso [capture-dir]\n"
            << " --sprite-mesh[-reference] qemu image.iso [capture-dir]\n"
            << " --sprite-curves[-reference] qemu image.iso [capture-dir]\n"
            << " --sprite-text[-reference] qemu image.iso [capture-dir]\n"
            << " --sprite-geometry[-reference] qemu image.iso [capture-dir]\n"
            << " --sprite-interpolation[-reference] qemu image.iso [capture-dir]\n"
            << " --doc-sprite-hit[-reference] qemu image.iso [capture-dir]\n"
            << " --doc-sprite-mesh[-reference] qemu image.iso [capture-dir]\n"
            << " --grab-mouse[-reference] qemu image.iso [capture-dir]\n"
            << " --sprite-code[-reference] qemu image.iso [capture-dir]\n"
            << " --multiproc[-reference] qemu image.iso cpus [capture-dir]\n"
            << "       " << program
            << " --spline[-reference] qemu image.iso [capture-dir]\n"
            << "       " << program
            << " --flood-fill-reference qemu image.iso [capture-dir]\n"
            << "       " << program
            << " --math-helpers[-reference] qemu image.iso [capture-dir]\n"
            << "       " << program
            << " --strings[-reference] qemu image.iso [capture-dir]\n"
            << "       " << program
            << " --assert-warning[-reference] qemu image.iso [capture-dir]\n"
            << "       " << program
            << " --sprite-flood-reference qemu image.iso [capture-dir]\n"
            << "       " << program
            << " --blot[-reference] qemu image.iso [capture-dir]\n";
}
