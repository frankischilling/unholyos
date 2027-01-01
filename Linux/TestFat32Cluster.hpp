#pragma once

constexpr std::string_view fat_reject_exceptions[]{"BlkDev"};
constexpr std::string_view fat_reject_writes[]{"BlkDev","BlkDev","BlkDev","BlkDev"};
constexpr std::string_view fat_reject_io[]{
    "Drv","Drv","Drv","BlkDev","BlkDev","BlkDev","BlkDev"};
constexpr CTextProbe fat_reject_probe{
    "fat32-reject","/Fat32RejectProbe.HC","","FAT32 reject probe ","3F",
    "Del FRAG.BIN\nMake Directory:C:/NEW\nFAT32 reject probe 3F\n",fat_reject_io};
constexpr std::string_view fat_whole_exceptions[]{"FUF","FUF"};
constexpr std::string_view fat_walk_exceptions[]{"BlkDev","Drv","Drv"};
constexpr std::string_view fat_chain_exceptions[]{"BlkDev","BlkDev","BlkDev"};
constexpr std::string_view fat_open_exceptions[]{"File","File","Drv","Drv"};
constexpr std::string_view fat_cluster_protect_exceptions[]{
    "BlkDev","BlkDev","BlkDev","Drv","BlkDev","BlkDev","BlkDev","BlkDev"};
constexpr std::string_view fat_dir_write_exceptions[]{"BlkDev"};
constexpr CTextProbe fat_cluster_protect_probes[]{
    {"fat32-cluster-protect", "/Fat32ClusterProtectProbe.HC", "", "FAT32 cluster protection ",
     "DONE", "FAT32 cluster protection FFFFF DONE\n", fat_cluster_protect_exceptions, true},
    {"fat32-alloc-order", "/Fat32AllocOrderProbe.HC", "", "FAT allocation order ",
     "DONE", "FAT allocation order FFFFF DONE\n", fat_reject_writes, true},
    {"fat32-free-order", "/Fat32FreeOrderProbe.HC", "", "FAT release order ",
     "DONE", "FAT release order FFFF DONE\n", {}, true},
    {"fat32-dir-write", "/Fat32DirWriteProbe.HC", "", "FAT32 directory write ",
     "DONE", "FAT32 directory write 7 DONE\n", fat_dir_write_exceptions, true}};
constexpr std::string_view iso_init_exceptions[]{"Drv","Drv"};
constexpr std::string_view dvd_transfer_exceptions[]{
    "Drv","BlkDev","Drv","Drv","Drv","BlkDev","Drv"};
constexpr std::string_view dvd_heap_exceptions[]{
    "Drv","BlkDev","BlkDev","Drv","Drv","Drv","BlkDev","Drv","BlkDev"};
constexpr CTextProbe drive_init_probes[]{
    {"drive-init", "/DriveInitProbe.HC", "", "Drive init ", "DONE", "Drive init F F 7 DONE\n", {}, true},
    {"ata-sectors", "/AtaSectorState.HC", "", "ATA sectors ", "DONE", "ATA sectors FFFF DONE\n", {}, true},
    {"iso-init", "/ISOInitProbe.HC", "", "ISO init ", "DONE", "ISO init 3F DONE\n", iso_init_exceptions, true},
    {"format-entry", "/FormatEntryProbe.HC", "", "Format entry ", "DONE", "Format entry F DONE\n", {}, true},
    {"dvd-reader", "/DVDReaderProbe.HC", "", "DVD reader ", "DONE", "DVD reader F F 3 DONE\n", {}, true},
    {"dvd-transfers","/DVDTransferErrors.HC","","DVD transfers ","DONE",
     "DVD transfers 3FFFF 1FFF DONE\n",dvd_transfer_exceptions,true},
    {"dvd-heap","/DVDHeapProbe.HC","","DVD heap ","DONE",
     "DVD heap 3FFF DONE\n",dvd_heap_exceptions,true},
    {"drive-table", "/DriveTableProbe.HC", "", "Drive table ", "DONE", "Drive table 1F DONE\n", {}, true}};

constexpr std::string_view fat_retry_exceptions[]{"Drv","Drv","Drv","Drv","Drv","Drv","Drv"};
constexpr CTextProbe fat_retry_probe{
    "fat32-run-retry","/Fat32RunRetryProbe.HC","","FAT32 run retry ","DONE",
    "FAT32 run retry 7FFFFF 256 256 128 DONE\n",fat_retry_exceptions,true};
constexpr CTextProbe fat_long_slot_probe{
    "fat32-long-slot","/Fat32LongSlotProbe.HC","","FAT32 long slots ","DONE",
    "FAT32 long slots 7FFF DONE\n",{},true};
constexpr CTextProbe fat_dir_slot_probe{
    "fat32-dir-slot","/Fat32DirSlotProbe.HC","","FAT32 directory slots ","DONE",
    "FAT32 directory slots FFFF DONE\n",{},true};
constexpr CTextProbe fat_replace_probe{
    "fat32-replace","/Fat32ReplaceProbe.HC","","FAT32 replacement ","DONE",
    "FAT32 replacement FFFFFFF 1F DONE\n",{},true};
constexpr CTextProbe fat_info_probe{
    "fat32-info", "/Fat32InfoProbe.HC", "", "FAT32 FSInfo ", "DONE",
    "FAT32 FSInfo 7 DONE\n"};
constexpr CTextProbe fat_sector_working_probe{
    "fat-sector-native", "/FatSectorCacheNativeProbe.HC", "",
    "FAT sector native ", "FAT sector native ", "FAT sector native 25\n", {}, true};
constexpr CTextProbe vmware_fat_probes[]{
    drive_init_probes[0], drive_init_probes[1],
    {"ata-groups","/AtaWriteGroups.HC","","ATA groups ","DONE","ATA groups F DONE\n",{},true},
    fat_info_probe, fat_sector_working_probe,
    {"fat-sector-restore", "/FatSectorRestore.HC", "", "Restore FSInfo ", "DONE",
     "Restore FSInfo 7 DONE\n", {}, true}};
constexpr CTextProbe fat_cluster_probes[]{
    {"fat-entries", "/FATEntryProbe.HC", "", "FAT entries ",
     "DONE", "FAT entries 3FF DONE\n", {}, true},
    {"fat-records", "/FATRecordProbe.HC", "", "FAT records ",
     "DONE", "FAT records 3FF DONE\n", {}, true},
    {"fat32-whole", "/Fat32WholeProbe.HC", "", "FAT32 whole reads ",
     "DONE", "FAT32 whole reads FFFFFFF DONE\n", fat_whole_exceptions},
    {"dir-lookup", "/DirLookupProbe.HC", "", "Directory lookups ",
     "DONE", "Directory lookups FF DONE\n", {}, true},
    {"directory-chain", "/DirChainProbe.HC", "", "Directory chain ",
     "DONE", "Directory chain F DONE\n", {}, true},
    fat_long_slot_probe,
    {"fat32-names", "/Fat32NamesProbe.HC", "", "FAT32 names ",
     "DONE", "FAT32 names 3FF DONE\n", {}, true},
    fat_dir_slot_probe,
    fat_replace_probe,
    {"fat32-walk", "/Fat32WalkProbe.HC", "", "FAT32 stream walk ",
     "DONE", "FAT32 stream walk FFFFF DONE\n", fat_walk_exceptions, true},
    {"fat32-buffer", "/Fat32BufferProbe.HC", "", "FAT32 stream buffer ",
     "DONE", "FAT32 stream buffer 7FFF 56 56 F F DONE\n", {}, true},
    {"fat32-chain-cache", "/Fat32ChainCacheProbe.HC", "", "FAT32 chain cache ",
     "DONE", "FAT32 chain cache 7FF DONE\n", fat_chain_exceptions, true},
    {"fat32-cluster", "/Fat32ClusterProbe.HC", "", "FAT32 cluster entry ",
     "FAT32 cluster entry ", "FAT32 cluster entry FFFFF\n", fat_open_exceptions, true},
    fat_cluster_protect_probes[0], fat_cluster_protect_probes[1],
    fat_cluster_protect_probes[2], fat_cluster_protect_probes[3],
    {"fat32-touch", "/Fat32TouchProbe.HC", "", "C:/SUB/Touch Mixed Name.TXT", "DONE",
     "C:/SUB/Touch Mixed Name.TXT                      +R+H\nFAT32 Touch checks F DONE\n", {}, true},
    fat_info_probe,
    {"fat32-flush", "/Fat32FlushProbe.HC", "", "FAT32 flush ", "DONE",
     "FAT32 flush 7F DONE\n", stream_cluster_exceptions, true},
    fat_retry_probe,
    {"raw-directories", "/DirRawProbe.HC", "", "Raw directories ",
     "DONE", "Raw directories 1FF 1FF DONE\n", fat_whole_exceptions, true},
    {"directory-copies", "/DirCopyProbe.HC", "", "Directory copies ",
     "DONE", "Directory copies FF FF DONE\n", {}, true}};
