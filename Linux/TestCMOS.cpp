#include "../Kernel/KernelB.UHPP"

#include <cstdio>
#include <cstdlib>
#include <cstring>

static CSema semas[SEMA_SEMAS_NUM];
CSema *sys_semas=semas;
CDate local_time_offset;

static const unsigned *event,*finish;
static bool locked;

static void Check(bool ok,const char *message)
{
  if (!ok) {
    std::fprintf(stderr,"CMOS failure: %s\n",message);
    std::exit(1);
  }
}

struct CClockLock
{
  explicit CClockLock(uint64_t &flags)
  {
    Check(!locked && &flags==&semas[SEMA_SYS_DATE].flags,"wrong date lock");
    locked=true;
  }
  ~CClockLock() { locked=false; }
};

static void SelectRegister(uint16_t port,uint8_t reg)
{
  Check(locked && port==0x70 && event<finish && *event++==(0x100U|reg),
        "unexpected register select");
}

static uint8_t ReadRegister(uint16_t port)
{
  Check(locked && port==0x71 && event<finish && *event<0x100,"unexpected port read");
  return *event++;
}

// Replace the privileged operations only in this host test.
#define CMemLock CClockLock
#define OutU8 SelectRegister
#define InU8 ReadRegister
#include "../Kernel/KDate.UCPP"
#undef InU8
#undef OutU8
#undef CMemLock

template<size_t N>
static void Sample(const unsigned (&trace)[N],CDateStruct expected)
{
  event=trace;
  finish=trace+N;
  CDateStruct ds;
  std::memset(&ds,0xFF,sizeof(ds));
  NowDateTimeStruct(ds);
  Check(event==finish && !locked,"incomplete clock transaction");
  Check(!std::memcmp(&ds,&expected,sizeof(ds)),"unexpected date");
}

int main()
{
  // Bit 8 marks a write to the selector. The first sample crosses a tick.
  Sample({0x10A,0x80,0x80,0,
          0x100,0x59,0x102,0x59,0x104,0x23,0x106,6,0x107,0x31,0x108,0x12,0x109,0x23,
          0x10A,0x80,0x80,0,
          0x100,0,0x102,0,0x104,0,0x106,0,0x107,1,0x108,1,0x109,0x24,
          0x10A,0,0x10B,0},{0,0,0,0,0,0,1,1,2024});
  Sample({0x10A,0,0x100,57,0x102,41,0x104,17,0x106,5,0x107,29,0x108,2,0x109,24,
          0x10A,0,0x10B,4},{0,0,57,41,17,5,29,2,2024});
  Sample({0x10A,0,0x100,60,0x102,61,0x104,24,0x106,7,0x107,32,0x108,13,0x109,255,
          0x10A,0,0x10B,4},{0,0,59,59,23,6,31,12,2255});
  std::puts("CMOS busy, rollover, BCD and binary checks passed");
}
