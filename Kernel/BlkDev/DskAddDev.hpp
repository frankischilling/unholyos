#pragma once

#include "../KernelA.hpp"

struct CMBRPrt
{
  uint8_t active, start_head;
  uint16_t start_cyl;
  uint8_t type, end_head;
  uint16_t end_cyl;
  uint32_t offset, size;
};

struct [[gnu::packed]] CMasterBoot
{
  uint8_t code[440];
  uint32_t media_id;
  uint16_t zero;
  CMBRPrt p[4];
  uint16_t signature;
};

static_assert(sizeof(CMBRPrt) == 16 && offsetof(CMBRPrt, type) == 4 &&
              offsetof(CMBRPrt, offset) == 8 && offsetof(CMBRPrt, size) == 12);
static_assert(sizeof(CMasterBoot) == BLK_SIZE &&
              offsetof(CMasterBoot, p) == 446 &&
              offsetof(CMasterBoot, signature) == 510);

struct CATAPartition
{
  uint64_t table, offset, prt_num;
  uint32_t size;
  uint8_t slot, type;
};

struct CATAPartitionTable
{
  uint64_t blk;
  CMasterBoot mbr;
};

bool ATAPartitions(CBlkDev &bd, CATAPartition (&parts)[DRVS_NUM],
                   size_t &count);
bool ATARepartition(CBlkDev &bd, const CATAPartitionTable *tables,
                    size_t table_count, size_t partition_count);
bool ATAPartitionInit(CDrv &dv, uint16_t fs_type);
bool MBRFAT32Type(uint8_t type);

inline bool BlkDevSameController(const CBlkDev &bd,const CBlkDev &other)
{
  return bd.base0==other.base0 &&
         (bd.type==BDT_ATA || bd.type==BDT_ATAPI) &&
         (other.type==BDT_ATA || other.type==BDT_ATAPI);
}
