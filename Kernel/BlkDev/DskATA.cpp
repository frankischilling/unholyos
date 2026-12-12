#include "../KernelB.hpp"

constexpr uint8_t ATA_NOP = 0, ATA_READ = 0x20, ATA_WRITE = 0x30,
                  ATA_PACKET = 0xA0,
                  ATA_FLUSH = 0xE7, ATA_ID_DEV = 0xEC;
constexpr uint8_t ATAS_ERR = 1, ATAS_DRQ = 8, ATAS_DF = 0x20,
                  ATAS_DRDY = 0x40, ATAS_BSY = 0x80;
constexpr uint16_t ATAR0_DATA = 0, ATAR0_FEAT = 1, ATAR0_LCYL = 4,
                   ATAR0_HCYL = 5, ATAR0_SEL = 6, ATAR0_STAT = 7, ATAR0_CMD = 7,
                   ATAR0_REASON = 2, ATAR1_CTRL = 2;
constexpr uint8_t ATA_CTRL = 0x08, ATA_SRST = 0x04;
constexpr unsigned ATA_PIO_RETRIES = 3;

// Both units and all partitions on a controller share its command registers.
// PIO does not yield to another guest task while the command is in progress.
static uint64_t ata_channel_flags[2];

class CATAChannelLock
{
public:
  explicit CATAChannelLock(const CBlkDev &bd)
      : flags(ata_channel_flags[bd.base0==0x170])
  {
    while (__atomic_exchange_n(&flags,1,__ATOMIC_ACQUIRE))
      asm volatile("pause");
  }
  ~CATAChannelLock()
  {
    __atomic_store_n(&flags,0,__ATOMIC_RELEASE);
  }
  CATAChannelLock(const CATAChannelLock &)=delete;
  CATAChannelLock &operator=(const CATAChannelLock &)=delete;
private:
  uint64_t &flags;
};

static uint64_t ATANow()
{
  return cnts.HPET_freq ? HPET() : SysTimerRead();
}

static uint64_t ATADeadline(uint64_t milliseconds)
{
  uint64_t rate = cnts.HPET_freq ? cnts.HPET_freq : SYS_TIMER_FREQ;
  return ATANow() + (milliseconds / 1000) * rate +
         (milliseconds % 1000) * rate / 1000;
}

static void ATASel(const CBlkDev &bd)
{
  OutU8(bd.base0 + ATAR0_SEL, 0xE0 | (bd.unit << 4));
  for (unsigned i = 0; i < 4; i++)
    InU8(bd.base0 + ATAR0_STAT);
}

static void ATACmd(const CBlkDev &bd, uint8_t cmd)
{
  OutU8(bd.base0 + ATAR0_FEAT, 0);
  OutU8(bd.base0 + ATAR0_CMD, cmd);
  PortNop();
}

static int ATAWait(const CBlkDev &bd, uint64_t deadline, uint8_t mask)
{
  // The PIT interrupt counter cannot advance during early mount with IF clear.
  // Retain a finite polling bound in addition to the clock deadline.
  unsigned polls=0;
  do {
    for (unsigned i = 0; i < 3; i++) {
      uint8_t status = InU8(bd.base0 + ATAR0_STAT);
      if (status == 0xFF)
        return -1;
      if (!(status & ATAS_BSY) &&
          (!mask || (status & (mask | ATAS_ERR | ATAS_DF))))
        return status;
    }
    asm volatile("pause");
  } while (++polls<0x200000 && ATANow() < deadline);
  return -1;
}

static bool ATAWaitDRQ(const CBlkDev &bd, uint64_t deadline)
{
  int status = ATAWait(bd, deadline, ATAS_DRQ);
  return status >= 0 && (status & (ATAS_DRQ | ATAS_ERR | ATAS_DF)) == ATAS_DRQ;
}

static bool ATAGetRes(const CBlkDev &bd, uint64_t deadline, uint8_t *buf,
                      size_t bytes, uint16_t fixed_avail = 0)
{
  uint16_t port = bd.base0 + ATAR0_DATA;
  while (bytes) {
    if (!ATAWaitDRQ(bd, deadline))
      return false;
    size_t avail = fixed_avail;
    if (!avail) {
      uint16_t hi = InU8(bd.base0 + ATAR0_HCYL);
      avail = (hi << 8) | InU8(bd.base0 + ATAR0_LCYL);
      if (!avail)
        return false;
    }
    size_t take = avail < bytes ? avail : bytes;
    auto *dest = buf;
    if (!(take & 3)) {
      size_t count = take / 4;
      asm volatile("rep insl" : "+D"(dest), "+c"(count) : "d"(port) : "memory");
    } else {
      size_t count = take / 2;
      asm volatile("rep insw" : "+D"(dest), "+c"(count) : "d"(port) : "memory");
      if (take & 1)
        *dest = InU16(port);
    }
    for (size_t i = (take + 1) / 2; i < (avail + 1) / 2; i++)
      InU16(port);
    buf += take;
    bytes -= take;
  }
  int status = ATAWait(bd, deadline, 0);
  return status >= 0 && !(status & (ATAS_DRQ | ATAS_ERR | ATAS_DF));
}

uint32_t ATAProbe(const CBlkDev &bd)
{
  CATAChannelLock lock(bd);
  ATASel(bd);
  uint64_t deadline = ATADeadline(100);
  if (ATAWait(bd, deadline, 0) <= 0)
    return BDT_NULL;
  ATACmd(bd, ATA_ID_DEV);
  int status = ATAWait(bd, deadline, 0);
  if (status < 0)
    return BDT_NULL;
  if (status & ATAS_ERR) {
    uint8_t lo = InU8(bd.base0 + ATAR0_LCYL);
    uint8_t hi = InU8(bd.base0 + ATAR0_HCYL);
    return lo == 0x14 && hi == 0xEB ? BDT_ATAPI : BDT_NULL;
  }
  uint8_t id[BLK_SIZE];
  return (status & ATAS_DRQ) &&
                 ATAGetRes(bd, deadline, id, sizeof(id), sizeof(id))
             ? BDT_ATA
             : BDT_NULL;
}

extern "C" int64_t ATAProbeCpp(int64_t base0,int64_t base1,int64_t unit)
{
  CBlkDev bd{};
  bd.base0=base0;
  bd.base1=base1;
  bd.unit=unit;
  return ATAProbe(bd);
}

static bool ATAIdentify(const CBlkDev &bd, uint16_t (&id)[256])
{
  ATASel(bd);
  uint64_t deadline=ATADeadline(1000);
  if (ATAWait(bd,deadline,0)<=0)
    return false;
  ATACmd(bd,ATA_ID_DEV);
  return ATAGetRes(bd,deadline,reinterpret_cast<uint8_t *>(id),sizeof(id),
                   sizeof(id));
}

bool ATAReadCapacity(CBlkDev &bd)
{
  CATAChannelLock lock(bd);
  uint16_t id[256];
  if (!ATAIdentify(bd,id) || !(id[49] & (1<<9)))
    return false;
  uint32_t sectors=uint32_t(id[60]) | uint32_t(id[61])<<16;
  if (!sectors)
    return false;
  bd.max_blk=(sectors>0x10000000?0x10000000:sectors)-1;
  bd.blk_size=BLK_SIZE;
  bd.max_reads=bd.max_writes=128;
  return true;
}

bool ATAIdentifyRecord(CBlkDev &bd)
{
  uint16_t id[256];
  {
    CATAChannelLock lock(bd);
    if (!ATAIdentify(bd,id))
      return false;
  }
  auto *record=reinterpret_cast<uint16_t *>(
      MAlloc(sizeof(id),adam_task->data_heap));
  if (!record)
    return false;
  MemCpy(record,id,sizeof(id));
  Free(bd.dev_id_record);
  bd.dev_id_record=record;
  return true;
}

static bool ATAPIOReady(const CBlkDev &bd, uint64_t deadline,
                        uint8_t ready = ATAS_DRDY)
{
  const auto status = ATAWait(bd, deadline, 0);
  return status >= 0 && (status & (ATAS_DRQ | ATAS_DF | ready)) == ready;
}

static bool ATARecoverPIO(const CBlkDev &bd, uint8_t ready = ATAS_DRDY)
{
  // An idle drive accepts a new command after ERR. Reset if the failed
  // transfer still owns the channel or the device cannot accept commands.
  if (ATAPIOReady(bd, ATADeadline(1000), ready))
    return true;
  if (!bd.base1)
    return false;
  const auto ctrl = bd.base1 + ATAR1_CTRL;
  OutU8(ctrl, ATA_CTRL | ATA_SRST);
  BusyCpp(20);
  OutU8(ctrl, ATA_CTRL);
  BusyCpp(2000);
  ATASel(bd);
  return ATAPIOReady(bd, ATADeadline(5000), ready);
}

static bool ATABlkSel(const CBlkDev &bd,uint32_t lba,uint8_t cnt,uint64_t deadline)
{
  if (!cnt || uint64_t(lba)+cnt>0x10000000 ||
      uint64_t(lba)+cnt>uint64_t(bd.max_blk)+1)
    return false;
  ATASel(bd);
  if (!ATAPIOReady(bd,deadline))
    return false;
  OutU8(bd.base0+ATAR0_SEL,0xE0 | bd.unit<<4 | (lba>>24));
  OutU8(bd.base0+2,cnt);
  OutU8(bd.base0+3,lba);
  OutU8(bd.base0+4,lba>>8);
  OutU8(bd.base0+5,lba>>16);
  return true;
}

static bool ATABlks(CBlkDev *bd,uint8_t *buf,int64_t blk,int64_t cnt,bool write)
{
  if (!BlkDevRegistered(bd) || !BlkDevLockTarget(bd) ||
      uint64_t(blk)>UINT64_MAX/BLK_SIZE || uint64_t(cnt)>SIZE_MAX/BLK_SIZE)
    return false;
  CDiskLock lock(*bd);
  if (bd->type!=BDT_ATA || !BlkDevRegistered(bd)) return false;
  const auto pos=uint64_t(blk)*BLK_SIZE;
  const auto bytes=size_t(cnt)*BLK_SIZE;
  if (write)
    return BlkDevWriteBytes(*bd,buf,pos,bytes,nullptr,true);
  return BlkDevReadBytes(*bd,buf,pos,bytes);
}

extern "C" void ATAReadBlksCpp(CBlkDev *bd,uint8_t *buf,int64_t blk,int64_t cnt)
{
  if (!ATABlks(bd,buf,blk,cnt,false))
    RaiseHolyC(0x7665446B6C42); // BlkDev
}

static bool ATAReadBlks(CBlkDev &bd,uint8_t *buf,uint32_t lba,uint8_t cnt)
{
  for (unsigned retry = 0; retry <= ATA_PIO_RETRIES; ++retry) {
    const auto deadline = ATADeadline(1000 + uint64_t(cnt) * 10);
    if (ATABlkSel(bd, lba, cnt, deadline)) {
      ATACmd(bd, ATA_READ);
      if (ATAGetRes(bd, deadline, buf, size_t(cnt) * BLK_SIZE, BLK_SIZE)) {
        __atomic_add_fetch(&blkdev.read_cnt, cnt, __ATOMIC_RELAXED);
        bd.flags &= ~BDF_LAST_WAS_WRITE;
        return true;
      }
    }
    if (!ATARecoverPIO(bd))
      break;
  }
  return false;
}

bool ATAReadBytes(CBlkDev &bd,uint8_t *buf,uint64_t pos,size_t bytes)
{
  if (bd.max_blk<0 || bd.max_blk>=0x10000000 || bd.blk_size!=BLK_SIZE)
    return false;
  uint64_t limit=(uint64_t(bd.max_blk)+1)*BLK_SIZE;
  if (pos>limit || bytes>limit-pos)
    return false;
  CATAChannelLock lock(bd);
  uint8_t sector[BLK_SIZE];
  while (bytes) {
    size_t offset=pos%BLK_SIZE,take;
    if (!offset && bytes>=BLK_SIZE) {
      auto cnt=bytes/BLK_SIZE>128?128:bytes/BLK_SIZE;
      if (!ATAReadBlks(bd,buf,pos/BLK_SIZE,cnt))
        return false;
      take=cnt*BLK_SIZE;
    } else {
      if (!ATAReadBlks(bd,sector,pos/BLK_SIZE,1))
        return false;
      take=BLK_SIZE-offset;
      if (take>bytes)
        take=bytes;
      MemCpy(buf,sector+offset,take);
    }
    pos+=take;
    buf+=take;
    bytes-=take;
  }
  return true;
}

static bool ATAWriteBlksOnce(CBlkDev &bd,const uint8_t *buf,uint32_t lba,uint8_t cnt,
                             bool count_writes)
{
  if (!ATABlkSel(bd,lba,cnt,ATADeadline(1000)))
    return false;
  ATACmd(bd,ATA_WRITE);
  bd.flags|=BDF_LAST_WAS_WRITE;
  uint16_t port=bd.base0+ATAR0_DATA;
  for (unsigned i=0;i<cnt;i++) {
    if (!ATAWaitDRQ(bd,ATADeadline(1000)))
      return false;
    // ATAWriteBlks sends one sector per DRQ with RepOutU32.
    size_t U32s_avail = BLK_SIZE / sizeof(uint32_t);
    asm volatile("cld; rep outsl"
                 : "+S"(buf), "+c"(U32s_avail)
                 : "d"(port)
                 : "memory");
    // Allow the next sector's BSY/DRQ transition before polling it.
    for (unsigned j=0;j<4;j++)
      InU8(bd.base0+ATAR0_STAT);
  }
  int status=ATAWait(bd,ATADeadline(1000),0);
  if (status<=0 || (status&(ATAS_DRQ|ATAS_ERR|ATAS_DF)))
    return false;
  if (count_writes)
    __atomic_add_fetch(&blkdev.write_cnt,cnt,__ATOMIC_RELAXED);
  return true;
}

static bool ATAWriteBlks(CBlkDev &bd,const uint8_t *buf,uint32_t lba,uint8_t cnt,
                         bool count_writes)
{
  for (unsigned retry = 0; retry <= ATA_PIO_RETRIES; ++retry) {
    if (ATAWriteBlksOnce(bd,buf,lba,cnt,count_writes))
      return true;
    if (!ATARecoverPIO(bd))
      break;
  }
  return false;
}

extern "C" void ATAWriteBlksCpp(CBlkDev *bd,uint8_t *buf,int64_t blk,int64_t cnt)
{
  if (!ATABlks(bd,buf,blk,cnt,true))
    RaiseHolyC(0x7665446B6C42); // BlkDev
}

bool ATAWriteBytes(CBlkDev &bd,const uint8_t *buf,uint64_t pos,size_t bytes,
                   bool count_writes)
{
  if (bd.max_blk<0 || bd.max_blk>=0x10000000)
    return false;
  uint64_t limit=(uint64_t(bd.max_blk)+1)*BLK_SIZE;
  if (bd.type!=BDT_ATA || bd.blk_size!=BLK_SIZE ||
      (bd.flags&BDF_READ_ONLY && !(bd.flags&BDF_READ_ONLY_OVERRIDE)) ||
      pos>limit || bytes>limit-pos)
    return false;
  if (!bytes)
    return true;
  CATAChannelLock lock(bd);
  uint8_t sector[BLK_SIZE];
  while (bytes) {
    size_t offset=pos%BLK_SIZE,take;
    if (!offset && bytes>=BLK_SIZE) {
      auto cnt=bytes/BLK_SIZE>128?128:bytes/BLK_SIZE;
      if (!ATAWriteBlks(bd,buf,pos/BLK_SIZE,cnt,count_writes))
        return false;
      take=cnt*BLK_SIZE;
    } else {
      if (!ATAReadBlks(bd,sector,pos/BLK_SIZE,1))
        return false;
      take=BLK_SIZE-offset;
      if (take>bytes)
        take=bytes;
      MemCpy(sector+offset,buf,take);
      if (!ATAWriteBlks(bd,sector,pos/BLK_SIZE,1,count_writes))
        return false;
    }
    pos+=take;
    buf+=take;
    bytes-=take;
  }
  // Success means the controller has finished writing its cache as well.
  ATACmd(bd,ATA_FLUSH);
  int status=ATAWait(bd,ATADeadline(5000),0);
  if (status>0 && !(status&(ATAS_DRQ|ATAS_ERR|ATAS_DF)))
    return true;
  ATARecoverPIO(bd);
  return false;
}

static bool ATAPIWritePktWord(const CBlkDev &bd, uint64_t deadline,
                              const uint16_t (&packet)[6])
{
  for (uint16_t word : packet) {
    if (!ATAWaitDRQ(bd, deadline))
      return false;
    OutU16(bd.base0 + ATAR0_DATA, __builtin_bswap16(word));
  }
  return true;
}

static int ATAPIDiscPacket(const CBlkDev &bd,const uint16_t (&packet)[6],
                           void *buf,int64_t bytes,uint64_t milliseconds)
{
  auto deadline=ATADeadline(milliseconds);
  auto recover=[&] {
    ATARecoverPIO(bd,0);
    return -1;
  };
  ATASel(bd);
  int status=ATAWait(bd,deadline,0);
  if (status<0 || (status&ATAS_DRQ))
    return recover();
  uint16_t limit=bytes>0 || packet[0]==0x0400 ? DVD_BLK_SIZE : -bytes;
  OutU8(bd.base0+ATAR0_LCYL,limit);
  OutU8(bd.base0+ATAR0_HCYL,limit>>8);
  ATACmd(bd,ATA_PACKET);
  if (!ATAWaitDRQ(bd,deadline) || (InU8(bd.base0+ATAR0_REASON)&3)!=1 ||
      !ATAPIWritePktWord(bd,deadline,packet))
    return recover();
  if (bytes<0) {
    if (ATAGetRes(bd,deadline,static_cast<uint8_t *>(buf),-bytes))
      return 0;
    status=ATAWait(bd,deadline,0);
    return status>=0 && (status&ATAS_ERR)?1:recover();
  }

  auto *src=static_cast<const uint8_t *>(buf);
  while ((status=ATAWait(bd,deadline,0))>=0) {
    if (status&ATAS_ERR)
      return 1;
    if (status&ATAS_DF)
      break;
    if (!(status&ATAS_DRQ))
      return bytes || (InU8(bd.base0+ATAR0_REASON)&3)!=3 ? -1 : 0;
    uint16_t hi=InU8(bd.base0+ATAR0_HCYL);
    unsigned n=(hi<<8)|InU8(bd.base0+ATAR0_LCYL);
    if (!n || n>bytes || (n&1) || (InU8(bd.base0+ATAR0_REASON)&3))
      break;
    size_t words=n/2;
    // ATAPI PIO specifies words. A word transfer also works on devices
    // whose data register does not support 32-bit port accesses.
    asm volatile("cld; rep outsw" : "+S"(src), "+c"(words)
                 : "d"(bd.base0+ATAR0_DATA) : "memory");
    bytes-=n;
    __atomic_add_fetch(&blkdev.write_cnt,n/BLK_SIZE,__ATOMIC_RELAXED);
  }
  return recover();
}

extern "C" int ATAPIDiscPacketCpp(const CBlkDev &bd,const uint16_t (&packet)[6],
                                  void *buf,int64_t bytes,uint64_t milliseconds)
{
  CATAChannelLock lock(bd);
  return ATAPIDiscPacket(bd,packet,buf,bytes,milliseconds);
}

static bool ATAPIStartStop(const CBlkDev &bd,uint64_t deadline,bool start,
                           CBlkDev *report=nullptr)
{
  ATASel(bd);
  ATACmd(bd, ATA_PACKET);
  if (report) {
    const auto now=tSCpp();
    MemCpy(reinterpret_cast<uint8_t *>(report)+offsetof(CBlkDev,last_time),
           &now,sizeof(now));
  }
  const uint16_t pkt[6]{0x1B00, 0, uint16_t(start ? 0x100 : 0), 0, 0, 0};
  return ATAPIWritePktWord(bd, deadline, pkt) && ATAWait(bd, deadline, 0) >= 0;
}

bool ATAPIStartStop(const CBlkDev &bd, bool start)
{
  CATAChannelLock lock(bd);
  return ATAPIStartStop(bd, ATADeadline(5000), start);
}

extern "C" bool ATAPIStartStopCpp(CBlkDev *bd,uint64_t timeout,uint8_t start)
{
  if (!bd)
    return false;
  CATAChannelLock lock(*bd);
  uint64_t deadline=UINT64_MAX;
  if (F64CompareBits(timeout,0)==1) {
    const auto rate=cnts.HPET_freq?cnts.HPET_freq:SYS_TIMER_FREQ;
    const auto ticks=F64ToI64(F64MulBits(timeout,F64FromI64(rate)),0x0800);
    if (ticks>=0)
      deadline=uint64_t(ticks)+(cnts.HPET_freq?cnts.HPET_initial:0);
  }
  return ATAPIStartStop(*bd,deadline,start,bd);
}

bool ATAPIPreventRemoval(const CBlkDev &bd, bool prevent)
{
  CATAChannelLock lock(bd);
  uint64_t deadline=ATADeadline(5000);
  ATASel(bd);
  if (ATAWait(bd,deadline,0)<0)
    return false;
  ATACmd(bd,ATA_PACKET);
  const uint16_t pkt[6]{0x1E00,0,uint16_t(prevent?0x100:0),0,0,0};
  if (!ATAPIWritePktWord(bd,deadline,pkt))
    return false;
  int status=ATAWait(bd,deadline,0);
  return status>=0 && !(status&(ATAS_DRQ|ATAS_ERR|ATAS_DF));
}

static bool ATAPIWaitReady(const CBlkDev &bd, uint64_t deadline)
{
  ATASel(bd);
  if (ATAWait(bd, deadline, 0) < 0)
    return false;
  ATACmd(bd, ATA_NOP);
  return ATAWait(bd, deadline, 0) >= 0 && ATAPIStartStop(bd, deadline, true);
}

bool ATAPIReadCapacity(CBlkDev &bd)
{
  CATAChannelLock lock(bd);
  uint32_t data[2];
  constexpr uint16_t capacity[6]{0x2500,0,0,0,0,0};
  constexpr uint8_t not_ready=2,unit_attention=6;
  constexpr uint8_t medium_changed=0x28,medium_not_present=0x3A;
  int result=ATAPIDiscPacket(bd,capacity,data,-int64_t(sizeof(data)),7000);
  unsigned retried=0;
  while (result==1) {
    // A swap can report removal followed by insertion on successive commands.
    uint8_t sense[18];
    constexpr uint16_t request_sense[6]{0x0300,0,sizeof(sense)<<8,0,0,0};
    if (ATAPIDiscPacket(bd,request_sense,sense,-int64_t(sizeof(sense)),5000) ||
        (sense[0]&0x7E)!=0x70)
      return false;
    const auto key=sense[2]&15;
    if (!((key==unit_attention && sense[12]==medium_changed) ||
          (key==not_ready && sense[12]==medium_not_present)) || (retried&(1U<<key)))
      return false;
    retried|=1U<<key;
    result=ATAPIDiscPacket(bd,capacity,data,-int64_t(sizeof(data)),7000);
  }
  if (result)
    return false;
  if (__builtin_bswap32(data[1]) != DVD_BLK_SIZE)
    return false;
  bd.blk_size=DVD_BLK_SIZE;
  uint64_t sectors = uint64_t{__builtin_bswap32(data[0])} + 1;
  bd.max_blk = sectors * (DVD_BLK_SIZE / BLK_SIZE) - 1;
  return true;
}

static bool ATAPIReadBlksOnce(const CBlkDev &bd, uint8_t *buf, uint32_t lba,
                              uint32_t count)
{
  uint64_t deadline = ATADeadline(7000 + uint64_t{count} * 4);
  if (!ATAPIWaitReady(bd, deadline))
    return false;
  ATASel(bd);
  OutU8(bd.base0 + ATAR0_LCYL, bd.blk_size & 255);
  OutU8(bd.base0 + ATAR0_HCYL, bd.blk_size >> 8);
  ATACmd(bd, ATA_PACKET);
  const uint16_t pkt[6]{0xA800,          uint16_t(lba >> 16),
                        uint16_t(lba),   uint16_t(count >> 16),
                        uint16_t(count), 0};
  return ATAPIWritePktWord(bd, deadline, pkt) &&
         ATAGetRes(bd, deadline, buf, size_t{count} * bd.blk_size);
}

bool ATAPIReadBlks2(const CBlkDev &bd, uint8_t *buf, uint32_t lba,
                    uint32_t count)
{
  if (!count || uint64_t{lba} + count - 1 > UINT32_MAX)
    return false;
  CATAChannelLock lock(bd);
  for (unsigned retry = 0; retry <= ATA_PIO_RETRIES; ++retry) {
    if (ATAPIReadBlksOnce(bd, buf, lba, count)) {
      __atomic_add_fetch(&blkdev.read_cnt, uint64_t{count} * bd.blk_size / BLK_SIZE,
                         __ATOMIC_RELAXED);
      return true;
    }
    // Packet devices can accept a command with the ready bit clear.
    if (!ATARecoverPIO(bd, 0))
      break;
  }
  return false;
}

bool ATAPIReadBytes(const CBlkDev &bd, uint8_t *buf, uint64_t pos, size_t bytes)
{
  uint64_t limit = (uint64_t(bd.max_blk) + 1) * BLK_SIZE;
  if (pos > limit || bytes > limit - pos)
    return false;
  uint8_t sector[DVD_BLK_SIZE];
  while (bytes) {
    uint32_t lba = pos / DVD_BLK_SIZE;
    size_t offset = pos % DVD_BLK_SIZE;
    size_t take, left = DVD_BLK_SIZE - offset;
    if (!offset && bytes >= DVD_BLK_SIZE) {
      size_t sectors = bytes / DVD_BLK_SIZE;
      uint32_t count = sectors < 0x800 ? sectors : 0x800;
      if (!ATAPIReadBlks2(bd, buf, lba, count))
        return false;
      take = size_t{count} * DVD_BLK_SIZE;
    } else {
      if (!ATAPIReadBlks2(bd, sector, lba, 1))
        return false;
      take = bytes < left ? bytes : left;
      MemCpy(buf, sector + offset, take);
    }
    bytes -= take;
    pos += take;
    buf += take;
  }
  return true;
}
