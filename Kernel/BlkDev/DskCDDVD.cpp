#include "../KernelB.hpp"

extern "C" void PrintErrCpp(const char *fmt,int64_t argc,const uint64_t *argv,
                            const uintptr_t *frame);

struct CISOVolumeDescriptor
{
  CISOPriDesc header;
  uint8_t padding[DVD_BLK_SIZE-sizeof(CISOPriDesc)];
};

static_assert(sizeof(CISOVolumeDescriptor)==DVD_BLK_SIZE);

static uint32_t ISO9660Root(const CISOVolumeDescriptor &desc,uint64_t sectors)
{
  constexpr size_t root_offset=156;
  auto *record=reinterpret_cast<const uint8_t *>(&desc)+root_offset;
  if (record[0]==sizeof(CISODirEntry) && (record[25]&2) &&
      record[32]==1 && !record[33]) {
    CPalindromeU32 loc;
    MemCpy(&loc,record+2,sizeof(loc));
    if (loc.little && loc.little<sectors &&
        loc.little==__builtin_bswap32(loc.big))
      return loc.little;
    return 0;
  }
  // Older images use the TempleOS wrapper's descriptor layout.
  return desc.header.root_dir_record.loc.little;
}

bool ISOInit(CDrv &dv)
{
  constexpr unsigned spc=DVD_BLK_SIZE/BLK_SIZE;
  constexpr char publisher[] = "TempleOS RedSea";
  auto &bd=*dv.bd;
  const auto max_blk=bd.max_blk;
  const auto disc_sectors=(uint64_t(max_blk)+1)/spc;
  uint64_t drv_offset=19*spc;
  dv.fs_type=FSt_ISO9660;
  dv.spc=spc;
  dv.data_area=dv.root_clus=dv.drv_offset=bd.drv_offset=dv.size=0;
  dv.file_system_info_sect=0;
  CISOVolumeDescriptor descriptor;
  const auto &iso=descriptor.header;
  for (uint64_t lba = 16; lba < disc_sectors; lba++) {
    if (!ATAPIReadBlks2(bd,reinterpret_cast<uint8_t *>(&descriptor),lba,1))
      return false;
    // The reference selects only entry zero of its descriptor ID list.
    if (StrNCmpCpp(reinterpret_cast<const char *>(iso.id),"CD001",sizeof(iso.id))) {
      PrintErrCpp("File System Not Supported\n",0,nullptr,nullptr);
      return false;
    }
    switch (iso.type) {
      case ISOT_BOOT_RECORD:
        drv_offset+=3*spc;
        break;
      case ISOT_SUPPLEMENTARY_DESC: {
        const uint64_t total=uint64_t(iso.vol_space_size.little)*spc;
        if (!total || total>uint64_t(max_blk)+1)
          return false;
        if (StrNCmpCpp(reinterpret_cast<const char *>(iso.publisher_id),
                       publisher,sizeof(publisher))) {
          const uint64_t root=ISO9660Root(descriptor,total/spc);
          if (!root || root>=total/spc)
            return false;
          dv.root_clus=root;
          dv.size=total;
          dv.fat1=dv.fat2=0;
          DrvFATCacheDrop(dv);
          const auto *escape=reinterpret_cast<const uint8_t *>(&descriptor)+88;
          if (escape[0]=='%' && escape[1]=='/' &&
              (escape[2]=='@' || escape[2]=='C' || escape[2]=='E'))
            dv.file_system_info_sect=lba;
          return true;
        }
        if (drv_offset>=total)
          return false;
        bd.max_blk=total-1;
        bd.drv_offset=dv.drv_offset=drv_offset;
        if (RedSeaInit(dv))
          return true;
        bd.max_blk=max_blk;
        bd.drv_offset=dv.drv_offset=0;
        return false;
      }
      case ISOT_TERMINATOR:
        return false;
    }
  }
  return false;
}
