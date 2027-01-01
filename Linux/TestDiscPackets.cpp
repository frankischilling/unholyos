#include "../Kernel/BlkDev/DskCDDVDImage.UHPP"
#include "../Kernel/BlkDev/DskATA.UHPP"
#include <array>
#include <cassert>
#include <cstddef>

using CPacket=std::array<uint16_t,6>;

struct CTestPackets
{
  std::array<CPacket,16> seen{};
  size_t count=0,fail_at=0;
  int failure=0;
  uint16_t profile=0x0008;
  uint8_t *write_buf=nullptr;
  int64_t write_bytes=0;

  int Send(const uint16_t (&cmd)[6],void *buf,int64_t bytes,uint64_t time)
  {
    assert(count<seen.size() && time>0);
    for (size_t i=0;i<6;i++)
      seen[count][i]=cmd[i];
    if (++count==fail_at)
      return failure;
    if (cmd[0]==0x4600) {
      assert(bytes==-8 && buf);
      auto *result=static_cast<uint8_t *>(buf);
      result[6]=profile>>8;
      result[7]=profile;
    } else if (cmd[0]==0xAA00) {
      assert(bytes==write_bytes && buf==write_buf);
    } else {
      assert(!buf && !bytes);
    }
    return 0;
  }
};

static void TestReadRetry()
{
  for (uint32_t sectors:{1U,0x800U,0x1002U})
    for (unsigned success=1;success<=5;success++) {
      unsigned attempts=0;
      bool okay=ATAPIReadRetry(sectors,[&](uint64_t ms) {
        ++attempts;
        assert(ms==(attempts==4?0:7000+4*sectors));
        return attempts==success;
      });
      assert(okay==(success<=4));
      assert(attempts==(okay?success:4));
    }
}

static void TestWriteData()
{
  uint8_t buf[2048];
  // Ignore a zero-length phase, discard low count bits, and clamp the last phase.
  constexpr uint16_t avail[]{0,3,770,256,4096};
  constexpr int64_t words[]{192,64,256},blocks[]{1,0,2};
  unsigned phase=0,transfer=0;
  int64_t offset=0;
  ATAPIWriteData(buf,sizeof(buf),[&] {
    assert(phase<std::size(avail));
    return avail[phase++];
  },[&](const uint8_t *src,int64_t n,int64_t cnt) {
    assert(transfer<std::size(words) && src==buf+offset);
    assert(n==words[transfer] && cnt==blocks[transfer]);
    offset+=n*4;
    transfer++;
  });
  assert(phase==std::size(avail) && transfer==std::size(words) && offset==sizeof(buf));
}

static void TestDVDReader()
{
  uint8_t a=0,b=0;
  CDualBuf d{&a,&b,1,1,260,nullptr,nullptr};
  int64_t limit=200,reads=0,waits=0;
  DVDImageReadBlocks(d,[&] {return limit;},[&] {
    // Neither slot may change until the consumer releases one.
    assert(d.in_buf==3 && d.out_buf==1 && a==2 && b==1);
    if (++waits==2) d.out_buf++;
    return true;
  },[&](uint8_t *buf,int64_t blk,int64_t n) {
    assert(d.in_buf==reads+1 && buf==(reads&1?&a:&b));
    assert(blk==128*reads && n==(reads<2?128:4));
    *buf=++reads;
    return true;
  });
  assert(reads==3 && waits==2 && d.in_buf==4 && d.out_buf==2 && d.cnt==260);
  assert(a==2 && b==3);

  // Stop a blocked producer. Never publish a cancelled or failed read.
  auto fail=[&](uint8_t *buf,int64_t blk,int64_t n) {
    assert(buf==&a && !blk && n==3);
    reads++;
    return false;
  };
  limit=3;
  auto cancel=[&] {waits++; return false;};
  DVDImageReadBlocks(d,[&] {return limit;},cancel,fail);
  assert(reads==3 && waits==3 && d.in_buf==4);
  d.out_buf++;
  DVDImageReadBlocks(d,[&] {return limit;},cancel,fail);
  assert(reads==4 && waits==3 && d.in_buf==4);
  DVDImageReadBlocks(d,[] {return 0;},cancel,fail);
  assert(reads==4 && waits==3 && d.in_buf==4);

  // The HolyC producer keeps the zero limit it read before yielding.
  d.in_buf=d.out_buf=0;
  d.cnt=1;
  limit=0;
  reads=waits=0;
  DVDImageReadBlocks(d,[&] {return limit;},[&] {
    assert(!waits && d.in_buf==2 && !d.out_buf);
    ++waits;
    d.out_buf=2;
    limit=1;
    return true;
  },[&](uint8_t *buf,int64_t blk,int64_t n) {
    assert(buf==(reads&1?&b:&a) && !blk && n==(reads==3));
    ++reads;
    return true;
  },true);
  assert(reads==4 && waits==1 && d.in_buf==4 && d.out_buf==2);
}

int main()
{
  TestDVDReader();
  TestReadRetry();
  TestWriteData();
  CTestPackets test;
  auto send=[&](const uint16_t (&cmd)[6],void *buf,int64_t bytes,uint64_t time) {
    return test.Send(cmd,buf,bytes,time);
  };
  assert(!ATAPIWritableProfile(send));
  assert((test.seen[0]==CPacket{0x4600,0,0,0,0x0800,0}));
  test={};
  test.profile=0x001B; // DVD+R
  assert(ATAPIWritableProfile(send));
  test={.fail_at=1,.failure=1};
  assert(ATAPIWritableProfile(send)); // Pre-MMC-2 drive may reject the query.
  test={.fail_at=1,.failure=-1};
  assert(!ATAPIWritableProfile(send));

  uint8_t buf[2048];
  test={.fail_at=2,.failure=1,.write_buf=buf,.write_bytes=sizeof(buf)};
  assert(ATAPIWriteBlks(send,buf,0x01020304,1,sizeof(buf)));
  assert(test.count==4);
  assert((test.seen[0]==CPacket{0x2B00,0x0102,0x0304,0,0,0}));
  assert((test.seen[1]==CPacket{0x0400,0x0102,0x0304,0,1,0}));
  assert(test.seen[2]==test.seen[0]);
  assert((test.seen[3]==CPacket{0xAA00,0x0102,0x0304,0,1,0}));
  test={.fail_at=4,.failure=1};
  assert(!ATAPIWriteBlks(send,buf,0,1,sizeof(buf)) && test.count==4);
  test={.fail_at=1,.failure=-1};
  assert(!ATAPIWriteBlks(send,buf,0,1,sizeof(buf)) && test.count==1);

  const CPacket closing[]{
    {0x3500,0,0,0,0,0},
    {0x5B00,0x0100,0,0,0,0},
    {0x5B00,0x0100,1,0,0,0},
    {0x3500,0,0,0,0,0},
    {0x5B00,0x0200,0,0,0,0},
    {0x3500,0,0,0,0,0},
    {0x5B00,0x0300,0,0,0,0},
    {0x3500,0,0,0,0,0},
  };
  for (const auto media : {MT_CD,MT_DVD}) {
    test={};
    unsigned tracks=0;
    assert(ATAPICloseDisc(send,media,[&] {tracks++;}));
    assert(tracks==2 && test.count==(media==MT_DVD?8:6));
    for (size_t i=0;i<test.count;i++)
      assert(test.seen[i]==closing[i]);
  }
  test={.fail_at=3,.failure=1};
  assert(!ATAPICloseDisc(send,MT_DVD,[] {}) && test.count==3);
}
