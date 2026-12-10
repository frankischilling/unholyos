#pragma once

#include "../../../Kernel/KStart16.hpp"

constexpr size_t ISO_CATALOG_LBA=20, ISO_LOADER_LBA=21;
constexpr size_t ISO_DRV_OFFSET=(ISO_LOADER_LBA+1)*DVD_BLK_SIZE/BLK_SIZE;

struct CDvdExtent
{
  size_t lba,sectors,shift;
};

constexpr bool DvdExtentFits(const CDvdExtent &extent)
{
  constexpr size_t limit=BOOT_DVD_RELOC_BASE-BOOT_RAM_BASE;
  return extent.lba<=UINT32_MAX && extent.sectors && extent.shift<=3 &&
         extent.sectors<=limit/DVD_BLK_SIZE &&
         extent.sectors-1<=UINT32_MAX-extent.lba;
}

enum CDvdExtentResult
{
  DVD_EXTENT_OK,DVD_EXTENT_MARKER,DVD_EXTENT_RANGE
};

CDvdExtent DvdExtent(size_t clus,size_t size);
void RedSeaISO9660(uint8_t *disc,uint32_t iso_size,uint32_t root_clus);
bool RedSeaISO9660Write(CDrv &dv);
extern "C" void RedSeaISO9660Cpp(const char *iso_filename,uint8_t drv_let);
CDvdExtentResult RedSeaISO9660Stage1(uint8_t *loader,const CDvdExtent &extent);
CDvdExtentResult DvdPrepareStage1(uint8_t *loader,const CDvdExtent &extent);
