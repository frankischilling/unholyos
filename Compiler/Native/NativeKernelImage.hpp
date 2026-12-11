#pragma once

#include "NativeLink.hpp"

// Convert a fixed-address linked kernel ELF to its DVD TOSB image.
extern "C" uint8_t *NativeKernelImageCpp(const uint8_t *elf,size_t elf_size,
                                        size_t *size,int64_t *error,void *heap);
extern "C" int64_t NativeKernelImageFileCpp(const char *elf,const char *output,
                                           void *heap);
