#pragma once

constexpr std::string_view link_check_exceptions[]{"BadLink"};
constexpr std::string_view file_find_exceptions[]{"FUF"};
constexpr std::string_view touch_exceptions[]{"ScanFlag"};
constexpr std::string_view directory_call_exceptions[]{"File","File"};
constexpr std::string_view fm_chain_exceptions[]{"FMChain"};
constexpr std::string_view disk_call_exceptions[]{"Drv"};
constexpr CTextProbe tree_error_probes[]{
    {"tree-errors", "/TreeErrorProbe.HC", "", "Tree errors ", "DONE",
     "Tree errors F DONE\n", {}, true},
    {"directory-callers", "/DirectoryCallers.HC", "", "Directory callers ", "DONE",
     "Directory callers 7FF 7FF DONE\n", directory_call_exceptions, true},
    {"tree-frames", "/DirTreeFrames.HC", "", "Tree frames ", "DONE",
     "Tree frames 7FF DONE\n", {}, true},
    {"directory-releases", "/DirCommandFrames.HC", "", "Directory releases ", "DONE",
     "Directory releases 17733 DONE\n", {}, true},
    {"file-manager-chain", "/FileMgrChain.HC", "", "File manager chain ", "DONE",
     "File manager chain F DONE\n", fm_chain_exceptions, true},
    {"disk-callers", "/DiskCallers.HC", "", "Disk callers ", "DONE",
     "Disk callers F F 1 0 35 81C74348EDAA081B DONE\n", disk_call_exceptions, true}};
constexpr std::string_view entry_link_exceptions[]{"OutMem","OutMem"};
constexpr std::string_view link_heap_exceptions[]{
    "OutMem","OutMem","OutMem","OutMem","OutMem","OutMem",
    "OutMem","OutMem","OutMem","OutMem","OutMem"};
constexpr std::string_view directory_path_exceptions[]{
    "StrPrint","StrPrint","StrPrint","StrPrint","StrPrint","StrPrint","StrPrint"};
constexpr auto path_lookup_exceptions=[] {
  std::array<std::string_view,15> errors;
  for (size_t i=0;i<errors.size();i++)
    errors[i]=i<3?"Drv":i==6?"FUF":"StrPrint";
  return errors;
}();
constexpr std::string_view doc_load_exceptions[]{"ScanFlag","Drv"};
constexpr std::string_view dictionary_exceptions[]{"Compress","BlkDev"};
constexpr std::string_view pci_report_exceptions[]{"Compress"};
constexpr std::string_view ac_scan_exceptions[]{"Compress","Compress","Compress"};
constexpr std::string_view open_failure_exceptions[]{
    "Drv","Drv","Drv","Drv","File","Drv","Drv","Drv","Drv","Drv","Drv","Drv"};
constexpr auto delete_call_exceptions=[] {
  std::array<std::string_view,12> errors;
  errors.fill("BlkDev");
  return errors;
}();
constexpr auto copy_call_exceptions=[] {
  std::array<std::string_view,16> errors;
  errors.fill("BlkDev");
  return errors;
}();
constexpr auto whole_call_exceptions=[] {
  std::array<std::string_view,62> errors;
  for (size_t i=0;i<31;i++)
    errors[i]=errors[i+31]=i<3 || i==15 || i>=20?"Drv":i<7?"Compress":"BlkDev";
  return errors;
}();
constexpr std::string_view whole_full_exceptions[]{
    "Drv","Drv","Drv","Drv","Drv","Drv","Drv","Drv"};
constexpr std::string_view stream_buffer_exceptions[]{"BlkDev","BlkDev","BlkDev","BlkDev"};
constexpr auto stream_call_exceptions=[] {
  std::array<std::string_view,40> errors;
  errors.fill("Drv");
  for (unsigned i : {4,6,8,10,11,13,19})
    errors[i]=errors[i+20]="BlkDev";
  return errors;
}();
constexpr auto recovery_exceptions=[] {
  std::array<std::string_view,24> errors;
  size_t n=0;
  for (int i=0;i<3;i++)
    for (const auto *tag:{"BlkDev","BlkDev","Drv","BlkDev","BlkDev","Drv",i?"File":"Drv","Drv"})
      errors[n++]=tag;
  return errors;
}();
constexpr auto open_call_exceptions=[] {
  std::array<std::string_view,42> errors;
  size_t n=0;
  for (bool fat : {false,true})
    for (unsigned i=0;i<24;i++)
      if (i!=6 && i!=17 && i!=21) {
        bool write=i==4 || i==7 || i==8 || i==9 || i==16 || (18<=i && i<=20);
        errors[n++]=write?"BlkDev":fat && i==15?"File":"Drv";
      }
  return errors;
}();
constexpr auto fat_drive_exceptions=[] {
  // RedSea omits the FAT32 mirror and chain cases.
  std::array<std::string_view,56> errors;
  size_t n=0;
  for (bool fat : {false,true})
    for (unsigned i=0;i<32;i++)
      if (fat || i<4 || (6<=i && i<=9) || (12<=i && i<=13) || i>=18)
        errors[n++]=i<6 || (14<=i && i<=17) || (24<=i && i<=27)?"BlkDev":"Drv";
  return errors;
}();
constexpr std::string_view drive_delete_exceptions[]{
    "Drv","BlkDev","Drv","Drv","Drv","Drv"};
constexpr auto drive_command_exceptions=[] {
  std::array<std::string_view,46> errors;
  errors.fill("Drv");
  for (unsigned i=14;i<=20;i++) errors[i]="BlkDev";
  return errors;
}();
constexpr auto directory_lookup_exceptions=[] {
  std::array<std::string_view,52> errors;
  errors.fill("Drv");
  errors[16]=errors[42]="FUF";
  return errors;
}();
constexpr std::string_view private_image_exceptions[]{
    "Drv","Drv","Drv","Drv","Drv","Drv","Drv","Drv",
    "BlkDev","BlkDev","Drv","BlkDev","BlkDev","Drv","Drv","File"};
constexpr std::string_view iso_command_exceptions[]{"Drv","Drv","Drv","Drv","Drv"};
constexpr std::string_view iso_layout_exceptions[]{
    "Drv","Drv","BlkDev","Drv","Drv","BlkDev","BlkDev","BlkDev"};
constexpr auto drive_init_exceptions=[] {
  std::array<std::string_view,26> errors;
  errors.fill("Drv");
  errors[14]=errors[15]=errors[24]=errors[25]="BlkDev";
  return errors;
}();
constexpr std::string_view fat_private_exceptions[]{
    "Drv","Drv","BlkDev","BlkDev","Drv","BlkDev","Drv"};
constexpr auto utility_file_exceptions=[] {
  std::array<std::string_view,32> errors;
  errors.fill("Drv");
  errors[2]="DivZero";
  for (unsigned i=16;i<28;i++)
    errors[i]="BlkDev";
  return errors;
}();
constexpr auto ram_write_exceptions=[] {
  std::array<std::string_view,26> errors;
  errors.fill("BlkDev");
  return errors;
}();
constexpr std::string_view file_error_exceptions[]{
    "Compress","Compress","Compress","Compress","Compress","StrPrint","BlkDev"};
constexpr CTextProbe storage_services_probes[]{
    {"directory-path-errors", "/DirectoryPathErrorProbe.HC", "", "Directory path errors ",
     "DONE", "Directory path errors FF DONE\n", directory_path_exceptions, true},
    {"doc-load-state", "/DocLoadStateProbe.HC", "", "Doc load state ",
     "DONE", "Doc load state 3F DONE\n", doc_load_exceptions, true},
    {"file-error-state", "/FileErrorStateProbe.HC", "", "File error state ",
     "DONE", "File error state 3FF DONE\n", file_error_exceptions, true},
    {"resident-fallback", "/ResidentFallback.HC", "", "Resident spellings ",
     "DONE", "Resident spellings FF DONE\n", {}, true},
    {"resident-frames", "/ResidentFrames.HC", "", "Resident frames ",
     "DONE", "Resident frames FFFFF DONE\n", {}, true},
    {"ram-disk-lifetime", "/RamDiskLifetime.HC", "", "RAM disk lifetime ",
     "DONE", "RAM disk lifetime F DONE\n", {}, true},
    {"ram-disk-reset", "/RamDiskReset.HC", "", "RAM disk resets ",
     "DONE", "RAM disk resets FFFF FFFF DONE\n", {}, true},
    {"ram-reset-guards", "/RamDiskResetNative.HC", "", "RAM reset guards ",
     "DONE", "RAM reset guards FF DONE\n", {}, true, nullptr, true},
    {"fat32-ram", "/Fat32RAM.HC", "", "FAT32 RAM ",
     "DONE", "FAT32 RAM FFFF FFFF DONE\n", {}, true},
    {"stream-open-errors", "/StreamOpenErrors.HC", "", "Open failures ",
     "DONE", "Open failures 1FFF 1FFF 3F 3F DONE\n", open_failure_exceptions, true},
    {"stream-open-guards", "/StreamOpenNative.HC", "", "Open guards ",
     "DONE", "Open guards FF FF DONE\n", {}, true, nullptr, true},
    {"stream-buffer", "/StreamBuffer.HC", "", "Stream buffer ",
     "DONE", "Stream buffer FFFFFFFF FFFFFFFF DONE\n", stream_buffer_exceptions, true},
    {"stream-calls", "/StreamCalls.HC", "", "Stream calls ",
     "DONE", "Stream calls FFFFF FFFFF FFFFF FFFFF 3FFF DONE\n", stream_call_exceptions, true},
    {"stream-recovery", "/StreamRecovery.HC", "", "Stream recovery ",
     "DONE", "Stream recovery 1FFFFFFFFFFF 1FFFFFFFFFFF 1FFFFFFFFFFF DONE\n", recovery_exceptions, true},
    {"open-calls", "/OpenCalls.HC", "", "Open calls ",
     "DONE", "Open calls FFFFFFFFFFFF DDFFBFDDFFBF DDFFBFDDFFBF 1D03901D0390 FF7F DONE\n", open_call_exceptions, true},
    {"whole-file-full", "/WholeFileFull.HC", "", "Whole file full ",
     "DONE", "Whole file full FFFFFFFF FFFFFFFF DONE\n", whole_full_exceptions, true},
    {"whole-calls", "/WholeCalls.HC", "", "Whole calls ", "DONE",
     "Whole calls 7FFFFFFF 7FFFFFFF 7FFFFFFF 7FFFFFFF 7FFFFFFF 7FFFFFFF DONE\n", whole_call_exceptions, true},
    {"copy-calls", "/CopyCalls.HC", "", "Tree calls ", "DONE",
     "Tree calls FFFFFFFFFFFFFFFF FFFFFFFFFFFFFFFF FFF DONE\n", copy_call_exceptions, true},
    {"delete-calls", "/DeleteCalls.HC", "", "Delete calls ", "DONE",
     "Delete calls FFFFFFFFFFFF FFFFFFFFFFFF DONE\n", delete_call_exceptions, true},
    {"raw-sectors", "/RawSectorState.HC", "", "Raw sectors ",
     "DONE", "Raw sectors 7FF 1FFF FFF FFF DONE\n", {}, true},
    {"fat-drive-calls", "/FatDriveCalls.HC", "", "FAT calls ",
     "DONE", "FAT calls FFFC33CF FFFC33CF FFFFFFFF FFFFFFFF DONE\n", fat_drive_exceptions, true},
    {"init-calls", "/InitCalls.HC", "", "Init calls ", "DONE",
     "Init calls FFFFFFFFFF FFFFFFFFFF FFFFFFFFFF FFFFFFFFFF DONE\n", drive_init_exceptions, true},
    {"drive-delete", "/DriveDelete.HC", "", "Drive delete ", "DONE",
     "Drive delete 3FFFF 3FFFF 3FFFF 3FFFF DONE\n", drive_delete_exceptions, true},
    {"drive-commands", "/DriveCommands.HC", "", "Drive commands ", "DONE",
     "Drive commands 3FFFFFFFFFFF FF FFFFFFFF F DONE\n", drive_command_exceptions, true},
    {"directory-lookup", "/DirectoryLookup.HC", "", "Directory lookup ", "DONE",
     "Directory lookup FFFFFFFFFFF FFFFFFFFFFF FFFFFFFFFFF FFFFFFFFFFF\n"
     "Lookup calls FFFFFFFFFFF FFFFFFFFFFF 3F 3F DONE\n", directory_lookup_exceptions, true},
    {"lookup-frames", "/LookupFrames.HC", "", "Lookup frames ", "DONE",
     "Lookup frames 3FFFF 3FFFF FF DONE\n", {}, true},
    {"write-frames", "/WriteFrames.HC", "", "Write frames ", "DONE",
     "Write frames 1F 1F\nDirectory frames 1FF 1FF DONE\n", {}, true},
    {"private-images", "/PrivateImages.HC", "", "Private images ", "DONE",
     "Private images FFFFFFFFF FFFFFFFFF 2FF DONE\n", private_image_exceptions, true},
    {"fat-private", "/FatPrivate.HC", "", "Private FAT ",
     "DONE", "Private FAT 3FFFF FF DONE\n", fat_private_exceptions, true},
    {"ram-write-retry", "/RAMWriteRetry.HC", "", "RAM write retries ",
     "DONE", "RAM write retries FFF FFF FFF DONE\n", ram_write_exceptions, true},
    {"ac-scan-errors", "/ACScanErrors.HC", "", "AC scan errors ",
     "DONE", "AC scan errors FFFF F DONE\n", ac_scan_exceptions, true},
    {"dictionary-errors", "/DictionaryErrors.HC", "", "Dictionary errors ",
     "DONE", "Dictionary errors 7 DONE\n", dictionary_exceptions, true},
    {"pci-report-errors", "/PCIReportErrors.HC", "", "PCI reports ",
     "DONE", "PCI reports 3FF DONE\n", pci_report_exceptions, true},
    {"kernel-choices", "/KCfgNative.HC", "", "Kernel choices ",
     "DONE", "Kernel choices FFFF DONE\n", {}, true},
    {"boot-calculations", "/KCfgSizes.HC", "", "Boot calculations ",
     "DONE", "Boot calculations FFF DONE\n", {}, true},
    {"boot-casts", "/KCfgCasts.HC", "", "Boot casts ",
     "DONE", "Boot casts FFFF DONE\n", {}, true},
    {"drive-services", "/DriveServicesProbe.HC", "", "Drive services ",
     "Drive services ", "Drive services 7FF\n", {}, true},
    {"path-names", "/PathNamesProbe.HC", "", "Path names ",
     "Path names ", "Path names 7FFF\n", {}, true},
    {"directory-services", "/DirectoryServicesProbe.HC", "", "Directory services ",
     "Directory services ", "Directory services FFF\n", {}, true},
    {"directory-listing", "/DirectoryListing.HC", "", "Directory listing ", "DONE",
     "Directory listing 7FFFF 7FFFF 7FFFF 7FFFF DONE\n", {}, true},
    {"directory-cleanup", "/DirectoryCleanup.HC", "", "Directory cleanup ", "DONE",
     "Directory cleanup 7F 7F DONE\n", {}, true},
    {"path-frames", "/PathFrames.HC", "", "Path frames ", "DONE",
     "Path frames 7FFFFF DONE\n", {}, true},
    {"path-lookup", "/PathLookup.HC", "", "Path lookup ", "DONE",
     "Path lookup 7FFF 7FFF 7FFF FFF FFF DONE\n", path_lookup_exceptions, true},
    {"iso-commands", "/ISOCommands.HC", "", "ISO commands ", "DONE",
     "ISO commands FFFFFF 1FFFF 1FFFF F DONE\n", iso_command_exceptions, true},
    {"iso-layout", "/ISOLayout.HC", "", "ISO layout ", "DONE",
     "ISO layout 1FFFFFFFF 1FFFFFFFF F 1 1FF DONE\n", iso_layout_exceptions, true},
    {"file-utilities", "/FileUtilitiesProbe.HC", "", "File utilities ",
     "File utilities done", "File utilities 1FF\nFile utilities done\n", {}, true},
    {"file-reports", "/FileReportsProbe.HC", "", "File reports ",
     "File reports done", "File reports 3FF 5 3 2\nFile reports done\n", {}, true},
    {"archive-stream", "/ArchiveStreamProbe.HC", "", "Archive layout ",
     "Archive stream done", "Archive layout 98456 16 152 65688 11 8\n"
     "Archive stream 2 14418 574AC5CB 3FF\n"
     "Archive stream 3 16158 2A90155A 3FF\n"
     "Archive stream done\n", {}, true},
    {"link-user", "/LinkUserStart.HC", "", "Link user ", "DONE",
     "Link user 1 DONE\n", {}, true, nullptr, true},
    {"link-check", "/LinkChkProbe.HC", "", "Link check ", "Link check done",
     "Link check 7F 3 0 0\nLink check done\n", link_check_exceptions, true},
    {"link-heap","/LinkHeapProbe.HC","","Link heap ","DONE",
     "Link heap FFF DONE\n",link_heap_exceptions,true},
    {"entry-links","/DocEntryLinkProbe.HC","","Entry links ","DONE",
     "Entry links 1FF DONE\n",entry_link_exceptions,true},
    {"link-calls","/LinkNameFrames.HC","","Link calls ","DONE",
     "Link calls 7FF DONE\n",{},true},
    {"entry-locks","/DocEntryLockProbe.HC","","Entry locks ","DONE",
     "Entry locks 7 DONE\n",entry_link_exceptions,true,nullptr,true},
    {"ed-lite", "/EdLiteProbe.HC", "", "EdLite checks ", "EdLite checks ",
     "EdLite checks 3F\n", {}, true},
    {"to-doldoc", "/ToDolDocProbe.HC", "", "ToDolDoc checks ", "ToDolDoc checks ",
     "ToDolDoc checks 3F\n", {}, true},
    {"doc-conversion-aot", "/DocConversionAOTProbe.HC", "", "Doc conversion compile ",
     "Doc conversion load ",
     "Doc conversion compile 0\nDTX done FF\nDoc conversion load 1\n",
     {}, true, nullptr, true},
    {"ode", "/ODEProbe.HC", "", "ODE checks ", "ODE checks ",
     "ODE checks 1FFF\n", {}, true},
    {"file-find", "/FindProbe.HC", "", "File find checks ", "File find checks ",
     "File find checks 7F\n", file_find_exceptions, true},
    {"doc-utils", "/DocUtilsProbe.HC", "", "Doc utilities ", "Doc utilities ",
     "Doc utilities 7F\n", {}, true},
    {"str-utils", "/StrUtilsProbe.HC", "", "String utilities ", "String utilities ",
     "String utilities 7F\n", {}, true},
    {"utility-files", "/UtilityFiles.HC", "", "Utility files ",
     "DONE", "Utility files 3FFFFFFFF 1FFF DONE\n", utility_file_exceptions, true},
    {"touch", "/TouchProbe.HC", "", "B:/TouchProbe/A.TXT", "DONE",
     "B:/TouchProbe/A.TXT                              +R+H+C\nTouch checks FF DONE\n", touch_exceptions, true},
    {"scale-indent-allocation", "/ScaleIndentAllocationProbe.HC", "",
     "ScaleIndent allocation ", "ScaleIndent allocation ",
     "ScaleIndent allocation 1\n", {}, true, nullptr, true},
    tree_error_probes[0],tree_error_probes[1],tree_error_probes[2]};

static std::span<const CTextProbe> StorageServiceProbes(std::string_view mode)
{
  if (mode.starts_with("--tree-errors"))
    return tree_error_probes;
  constexpr std::span<const CTextProbe> all=storage_services_probes;
  constexpr auto first_tool=std::ranges::find_if(all,[](const CTextProbe &probe) {
    return std::string_view(probe.source)=="/DriveServicesProbe.HC";
  });
  static_assert(first_tool!=all.begin() && first_tool!=all.end());
  if (mode=="--storage-io")
    return all.first(first_tool-all.begin());
  constexpr auto tools=all.subspan(first_tool-all.begin());
  constexpr auto images=std::ranges::find_if(tools,[](const CTextProbe &probe) {
    return std::string_view(probe.source)=="/ISOCommands.HC";
  });
  constexpr size_t start=images-tools.begin();
  static_assert(start+1<tools.size() && std::string_view(tools[start+1].source)=="/ISOLayout.HC");
  if (mode=="--storage-iso")
    return tools.subspan(start,2);
  if (mode=="--storage-files") {
    static constexpr auto files=[=] {
      std::array<CTextProbe,tools.size()-2> result{};
      std::copy(images+2,tools.end(),std::copy(tools.begin(),images,result.begin()));
      return result;
    }();
    return files;
  }
  if (mode=="--storage-tools")
    return tools;
  return all;
}
