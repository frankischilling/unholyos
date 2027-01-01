#pragma once

inline constexpr std::string_view file_backed_redsea_exceptions[]{
    "Drv", "Drv", "Drv", "Drv", "BlkDev", "File", "Drv", "BlkDev"};
inline constexpr std::string_view image_mount_exceptions[]{"Drv","Drv","Drv","File"};
inline constexpr std::string_view format_progress_exceptions[]{
    "Drv","Drv","Drv","BlkDev","BlkDev","BlkDev","BlkDev","BlkDev","BlkDev","BlkDev"};

inline constexpr CTextProbe file_backed_redsea_probes[]{
    {"file-backed-redsea", "/FileBackedRedSeaProbe.HC", "",
     "File backed RedSea ", "File backed RedSea ",
     "File backed RedSea 1FF\n", {}, true},
    {"file-backed-redsea-write", "/FileBackedRedSeaWriteProbe.HC", "",
     "File backed RedSea write ", "File backed RedSea write ",
     "File backed RedSea write 7FF\n", {}, true},
    {"image-mount-errors", "/ImageMountErrors.HC", "", "Image mount errors ",
     "DONE", "Image mount errors FFFF DONE\n", image_mount_exceptions, true},
    {"mount-frames", "/MountFrames.HC", "", "Mount frames ",
     "DONE", "Mount frames 3FFF DONE\n", {}, true},
    {"format-progress", "/FormatProgress.HC", "", "Format progress ",
     "DONE", "Format progress FFFFFF DONE\n", format_progress_exceptions, true},
    {"file-backed-redsea-native", "/FileBackedRedSeaNativeProbe.HC", "",
     "File backed RedSea native ", "File backed RedSea native ",
     "File backed RedSea native 7FF\n", file_backed_redsea_exceptions, true}};

inline constexpr std::string_view nested_redsea_exceptions[]{"BlkDev"};
inline constexpr std::string_view image_transfer_exceptions[]{"Drv","Drv","Drv","Drv"};
inline constexpr std::string_view image_error_exceptions[]{
    "BlkDev","Drv","Drv","BlkDev","Drv","Drv","BlkDev","Drv","Drv","Drv",
    "Drv","Drv","Drv","Drv","BlkDev","BlkDev"};
inline constexpr CTextProbe nested_redsea_probes[]{
    {"nested-redsea", "/NestedRedSeaProbe.HC", "", "Nested RedSea ",
     "Nested RedSea ", "Nested RedSea 7F\n", {}, true},
    {"image-transfers", "/ImageTransfers.HC", "", "Image transfers ",
     "DONE", "Image transfers FFFFFFFFFFFF DONE\n", image_transfer_exceptions, true},
    {"image-read-edges", "/ImageReadEdges.HC", "", "Image read edges ",
     "DONE", "Image read edges FFFFFF DONE\n", {}, true},
    {"image-reset", "/ImageReset.HC", "", "Image reset ",
     "DONE", "Image reset 1FFF DONE\n", {}, true},
    {"image-errors", "/ImageErrors.HC", "", "Image errors ",
     "DONE", "Image errors 7FFFFF FFFF DONE\n", image_error_exceptions, true},
    {"redsea-free-list", "/RedSeaFreeListProbe.HC", "", "RedSea free list ",
     "RedSea free list ", "RedSea free list 7F\n", {}, true},
    {"redsea-bitmap", "/RedSeaBitmapProbe.HC", "", "RedSea bitmap ",
     "DONE", "RedSea bitmap 7FF 7FF DONE\n", {}, true},
    {"redsea-iso-image", "/RedSeaISOImageProbe.HC", "", "RedSea ISO image ",
     "RedSea ISO image ", "RedSea ISO image FF\n", {}, true},
    {"nested-redsea-native", "/NestedRedSeaNativeProbe.HC", "", "Nested RedSea native ",
     "Nested RedSea native ", "Nested RedSea native 7F\n", nested_redsea_exceptions, true}};

inline constexpr CTextProbe fat32_image_probes[]{
    {"fat32-image", "/Fat32ImageProbe.HC", "", "FAT32 image ",
     "FAT32 image ", "FAT32 image 7F\n", {}, true},
    {"fat32-image-reboot", "/Fat32ImageProbe.HC", "", "FAT32 image reboot ",
     "FAT32 image reboot ", "FAT32 image reboot 7\n", {}, true}};

inline constexpr CTextProbe optical_image_probes[]{
    {"optical-image", "/OpticalImageProbe.HC", "",
     "Optical image ", "DONE", "Optical image 3FFFFF DONE\n", {}, true},
    {"optical-letters", "/OpticalLetters.HC", "", "Optical letters ",
     "DONE", "Optical letters FFF DONE\n", {}, true}};
