#include "../Kernel/SerialDev/KUSB.UHPP"
#include "../Kernel/SerialDev/KUSBStorage.UHPP"
#include "../Kernel/SerialDev/KUSBVideo.UHPP"
#include "../Kernel/SerialDev/KUSBW541.UHPP"
#include "../Kernel/SerialDev/Mouse.UHPP"
#include "../Kernel/SerialDev/Keyboard.UHPP"
#include <cassert>
#include <cstdio>
#include <vector>

static void TestPS2()
{
  static uint64_t hpet,tsc;
  auto timer=[] {return hpet;};
  auto cycles=[] {return tsc;};
  for (bool flush:{false,true}) {
    hpet=UINT64_MAX-7;
    tsc=0;
    const CKbdWait primary(1001,8000,timer,cycles,flush);
    tsc+=10000;
    hpet+=flush?30:125;
    assert(primary.Pending());
    hpet++;
    assert(!primary.Pending());
    tsc=UINT64_MAX-7;
    const CKbdWait fallback(0,8000,timer,cycles,flush);
    hpet+=10000;
    tsc+=flush?239:999;
    assert(fallback.Pending());
    tsc++;
    assert(!fallback.Pending());
  }

  unsigned attempts=0,flushes=0;
  assert(KbdMsRetry([&](uint8_t &ack) {
    ++attempts;
    if (attempts==2)
      return false;
    ack=attempts==5?0xFA:0xFE;
    return true;
  },[&] {++flushes;}));
  assert(attempts==5 && flushes==1);
  attempts=flushes=0;
  assert(!KbdMsRetry([&](uint8_t &) {++attempts;return false;},
                     [&] {++flushes;}));
  assert(attempts==5 && flushes==5);

  // Try an immediate reply, a late reply and a missing reply across wrap.
  for (unsigned ready:{1u,79u,0u}) {
    uint64_t ticks=UINT64_MAX-7;
    unsigned reads=0;
    MsHardResetWait([&](uint8_t &v) {
      ++ticks;
      v=0xFC;
      return ++reads==ready;
    },[&] {return ticks;},8);
    assert(reads==(ready?ready+1:81));
  }

  for (unsigned c=0;c<256;c++) {
    assert((KbdMsConfig(c,false)&0x73)==0x61);
    assert((KbdMsConfig(c,true)&0x73)==0x43);
    assert((KbdMsConfig(c,true)&0x8C)==(c&0x8C));
  }
  unsigned reads=0;
  std::vector<unsigned> sent;
  auto send=[&](uint8_t cmd) {sent.push_back(cmd);return cmd!=0xF6;};
  assert(MsHardRelative(send,[&](uint8_t &v) {
    if (++reads<6)
      return false;
    v=reads==6?0xAA:0;
    return true;
  }));
  assert(reads==7 && (sent==std::vector<unsigned>{0xFF,0xF6,0xF4}));
  reads=0;
  assert(!MsHardRelative([](uint8_t cmd) {return cmd!=0xF4;},
                         [&](uint8_t &) {reads++;return false;}));
  assert(reads==16);
}

static void TestCameraConnect()
{
  constexpr unsigned power=0x200,empty=0x2A0,attached=0x201;
  unsigned ms=0;
  unsigned handoffs=0;
  std::vector<unsigned> writes;
  auto check=[&](auto status,bool switchable=false,bool route_ok=true,bool power_ok=true) {
    ms=0;
    handoffs=0;
    writes.clear();
    return W541Connect(switchable,[&] {
                         return power_ok && !writes.empty() && !writes.back()
                             ?status(ms)&~power:status(ms);
                       },
                       [&](unsigned value) {writes.push_back(value);},
                       [&](unsigned delay) {ms+=delay;},
                       [&] {++handoffs;ms+=200;return route_ok;});
  };
  using C=CW541Connect;
  assert(check([&](unsigned) {return attached;})==C::Attached);
  assert(ms==100 && writes==std::vector<unsigned>{power});
  assert(check([&](unsigned t) {return t<50 || t>=150?attached:empty;})==C::Attached);
  assert(ms==250 && writes.size()==1);
  assert(check([&](unsigned t) {return t>=2500?attached:empty;})==C::Attached);
  assert(ms==2600 && writes.size()==3);
  assert(check([&](unsigned) {return writes.size()==3?attached:empty;},true)==C::Attached);
  assert(ms==2325 && (writes==std::vector<unsigned>{power,0,power}));
  assert(handoffs==0);
  assert(check([&](unsigned) {return empty;})==C::Empty);
  assert(ms==4200 && (writes==std::vector<unsigned>{power,0,power}));
  assert(check([&](unsigned) {return empty|16;},true)==C::Empty);
  assert(ms==6000 && writes.size()==1);
  assert(handoffs==0);
  assert(check([&](unsigned) {return empty|8;})==C::Empty);
  assert(ms==0 && writes.empty());

  assert(check([&](unsigned) {return handoffs?attached:empty;},true)==C::Attached);
  assert(ms==4525 && handoffs==1 && (writes==std::vector<unsigned>{power,0,power,power}));
  assert(check([&](unsigned) {return empty;},true)==C::Empty);
  assert(ms==6400 && handoffs==1);
  assert(check([&](unsigned) {return empty;},true,false)==C::RoutingFailed);
  assert(ms==4400 && handoffs==1 && writes.size()==3);
  assert(check([&](unsigned t) {return t<2000?empty:attached;},true)==C::Attached);
  assert(ms==2100 && handoffs==0);
  assert(check([&](unsigned) {return empty;},false,true,false)==C::Empty);
  assert(ms==4050 && (writes==std::vector<unsigned>{power,0}));
  assert(check([&](unsigned) {return handoffs?attached:empty;},true,true,false)==C::Attached);
  assert(ms==4375 && handoffs==1 && (writes==std::vector<unsigned>{power,0,power}));
}

static void TestCameraRoute()
{
  constexpr uint32_t other=0x5A55U&~W541_CAMERA_ROUTE;
  uint32_t route=other|W541_CAMERA_ROUTE;
  unsigned writes=0;
  auto read=[&] {return route;};
  auto write=[&](uint32_t v) {++writes;route=v;};
  assert(W541Route(true,read,write) && !writes);
  assert(W541Route(false,read,write) && route==other && writes==1);
  assert(W541Route(true,read,write) && route==(other|W541_CAMERA_ROUTE) && writes==2);
  assert(!W541Route(false,read,[](uint32_t) {}));
}

static void TestW541Hub()
{
  constexpr uint8_t ecdt[W541_ECDT_SIZE]{
    0x45,0x43,0x44,0x54,0x52,0,0,0,1,0xEC,0x4C,0x45,0x4E,0x4F,0x56,0x4F,
    0x54,0x50,0x2D,0x47,0x4E,0x20,0x20,0x20,0x80,0x22,0,0,0x50,0x54,0x45,0x43,
    2,0,0,0,1,8,0,0,0x66,0,0,0,0,0,0,0,1,8,0,0,0x62,0,0,0,0,0,0,0,0,0,0,0,
    0x11,0x5C,0x5F,0x53,0x42,0x2E,0x50,0x43,0x49,0x30,0x2E,0x4C,0x50,0x43,0x2E,0x45,0x43,0
  };
  assert(W541ECDT(ecdt));
  std::vector<uint8_t> wrong(ecdt,ecdt+sizeof(ecdt));
  wrong[16]++; wrong[9]--;
  assert(!W541ECDT(wrong.data()));
  wrong.assign(ecdt,ecdt+sizeof(ecdt));
  wrong[52]++; wrong[9]--;
  assert(!W541ECDT(wrong.data()));
  wrong.assign(ecdt,ecdt+sizeof(ecdt));
  wrong[24]++;
  assert(!W541ECDT(wrong.data()));

  std::vector<unsigned> ops;
  unsigned waits=0,reads=0;
  auto on=[&](uint8_t before,unsigned fail_at=0) {
    ops.clear();
    waits=reads=0;
    return W541PowerHub([&](uint8_t mask,uint8_t expected) {
      assert(mask==3 && expected<=1);
      return ++waits!=fail_at;
    },[&](uint8_t v) {ops.push_back(0x100|v);},
      [&](uint8_t v) {ops.push_back(v);},
      [&] {return reads++?uint8_t(before|0x10):before;});
  };
  auto p=on(0xA8);
  assert(p.before==0xA8 && p.after==0xB8);
  assert((ops==std::vector<unsigned>{0x180,0x3B,0x181,0x3B,0xB8,0x180,0x3B}));
  p=on(0x18);
  assert(p.before==0x18 && p.after==0x18 && (ops==std::vector<unsigned>{0x180,0x3B}));
  p=on(0x08,1);
  assert(p.after<0 && ops.empty());
  p=on(0x08,6);
  assert(p.before==0x08 && p.after<0 &&
         (ops==std::vector<unsigned>{0x180,0x3B,0x181,0x3B}));
}

static void TestW541HostRouting()
{
  uint32_t usb2=0x10000800,usb3=0x20000000;
  std::vector<unsigned> writes;
  auto read=[&](uint8_t reg)->uint32_t {
    switch (reg) {
      case 0xD0: return usb2;
      case 0xD4: return 0x7FFF;
      case 0xD8: return usb3;
      case 0xDC: return 0x3F;
      default: return UINT32_MAX;
    }
  };
  auto write=[&](uint8_t reg,uint32_t value) {
    writes.push_back(reg);
    (reg==0xD0?usb2:usb3)=value;
  };
  assert(W541HostRouting(read,write));
  assert((writes==std::vector<unsigned>{0xD8,0xD0}));
  assert(usb2==0x10007FFF && usb3==0x2000003F);
  writes.clear();
  assert(W541HostRouting(read,write) && writes.empty());
  usb3=0;
  assert(!W541HostRouting(read,[](uint8_t,uint32_t) {}));
}

static void TestCameraWrap()
{
  constexpr unsigned slots=1024;
  CXVideoRing<slots> ring;
  unsigned link=0,owned[slots]{},cycle=1;
  auto queue=[&] {
    assert(!ring.Full());
    if (ring.AtLink())
      link=ring.cycle;
    owned[ring.producer]=ring.cycle;
    ring.Advance();
  };
  while (!ring.Full())
    queue();
  assert(ring.producer==slots-2 && !link);
  for (unsigned i=0;i<256*(slots-1);i++) {
    unsigned pos=i%(slots-1);
    assert(ring.consumer==pos && owned[pos]==cycle);
    ring.Complete();
    queue();
    // The CPU can see completion of the last buffer before the host
    // controller fetches the link. Its cycle must still match.
    if (pos==slots-2) {
      assert(link==cycle);
      cycle^=1;
    }
    assert(ring.Full() && owned[ring.producer]!=ring.cycle);
  }
}

static void TestCameraPause()
{
  constexpr uint32_t stream=(1<<24)|(3<<16)|(32<<10)|1;
  constexpr uint32_t next=0x8120;
  static_assert(XVideoCompletion(34<<10,0,0,next)==XVideoEvent::Port);
  static_assert(XVideoCompletion(stream,15<<24,0,next)==XVideoEvent::Overrun);
  static_assert(XVideoCompletion(stream,1<<24,next,next)==XVideoEvent::Transfer);
  static_assert(XVideoCompletion(stream,13<<24,next,next)==XVideoEvent::Transfer);
  static_assert(XVideoCompletion(stream,1<<24,next+16,next)==XVideoEvent::Invalid);
  static_assert(XVideoCompletion(stream,1<<24,0x100008120,next)==XVideoEvent::Invalid);
  static_assert(XVideoCompletion(stream^(1<<16),15<<24,0,next)==XVideoEvent::Invalid);
  CUSBVideoFrame frame{};
  uint8_t image[4]{},first[]{2,0,1,2},last[]{2,2,3,4},fresh[]{2,3,5,6,7,8};
  assert(!frame.Packet(first,sizeof(first),image,4));
  frame.bad=true;
  assert(!frame.Packet(last,sizeof(last),image,4));
  assert(frame.Packet(fresh,sizeof(fresh),image,4));
  assert(image[0]==5 && image[3]==8);
}

static void TestScratch()
{
  static_assert(XScratchCount(0x84000054)==16);
  static_assert(XScratchCount(0x04000054)==0);
  static_assert(XScratchCount(0x08200000)==33);
  static_assert(XScratchCount(0xFFE00000)==1023);
  uint64_t pages[16]{};
  assert(!XScratchInit(pages,17,4096));
  assert(!XScratchInit(pages,16,4097));
  assert(!XScratchInit(pages,16,0xFFFF1000));
  assert(XScratchInit(pages,0,4096) && !pages[0]);
  assert(XScratchInit(pages,16,0xFFFF0000));
  for (unsigned i=0;i<16;i++)
    assert(pages[i]==0xFFFF0000+4096*i);
}

static void TestWheel()
{
  // Report descriptor read from the iMac's PixArt 093A:2510.
  uint8_t pixart[]{
    5,1,9,2,0xA1,1,9,1,0xA1,0,5,9,0x19,1,0x29,3,
    0x15,0,0x25,1,0x95,8,0x75,1,0x81,2,5,1,9,0x30,9,0x31,
    9,0x38,0x15,0x81,0x25,0x7F,0x75,8,0x95,3,0x81,6,0xC0,0xC0
  };
  assert(USBWheelReport(pixart,sizeof(pixart)));
  for (unsigned n=0;n<sizeof(pixart);n++)
    assert(!USBWheelReport(pixart,n));
  pixart[33]=0x32;
  assert(!USBWheelReport(pixart,sizeof(pixart)));
  pixart[33]=0x38;
  pixart[34]=0x85;
  assert(!USBWheelReport(pixart,sizeof(pixart)));

  uint8_t report[]{5,0xFD,4,0};
  std::vector<unsigned> packet;
  auto send=[&](uint8_t b) {packet.push_back(b);};
  USBMousePacket(report,false,send);
  assert((packet==std::vector<unsigned>{0x3D,0xFD,0xFC}));
  for (int z=-128;z<=127;z++) {
    packet.clear();
    report[3]=uint8_t(z);
    USBMousePacket(report,true,send);
    assert(packet.size()>=4 && packet.size()%4==0 && packet.size()<=76);
    int delta=0;
    for (unsigned i=0;i<packet.size();i+=4) {
      assert(packet[i]==(i?0x0D:0x3D) && packet[i+1]==(i?0:0xFD) &&
             packet[i+2]==(i?0:0xFC) && packet[i+3]<16);
      delta+=int(packet[i+3]&7)-int(packet[i+3]&8);
    }
    assert(delta==-z);
  }
}

static void TestISight()
{
  uint8_t format[]{
    9,4,1,0,0,14,2,0,0,
    27,36,4,2,7,'Y','U','Y','2',0,0,16,0,128,0,0,170,0,56,155,113,16,1,0,0,0,0,
    26,36,5,3,0,64,1,240,0,0,0,0,0,0,0,0,0,0,88,2,0,21,22,5,0,0,
    9,4,1,2,1,14,2,0,0,7,5,130,5,0,2,1,
    9,4,1,4,1,14,2,0,0,7,5,130,5,0,11,1
  };
  for (unsigned i=0;i<sizeof(format);i++)
    assert(!ISightMode(format,i,600).alt);
  assert(ISightMode(format,sizeof(format),512).alt==2);
  auto mode=ISightMode(format,sizeof(format),600);
  assert(mode.alt==4 && mode.packet==768 && mode.mult==2);
  assert(!ISightMode(format,sizeof(format),1537).alt);
  format[12]=1;
  format[73]=0x81;
  format[89]=0x81;
  assert(W541Mode(format,sizeof(format),512).alt==2);
  assert(W541Mode(format,sizeof(format),600).alt==4);
  assert(!ISightMode(format,sizeof(format),512).alt);
  format[12]=2;
  format[73]=format[89]=0x82;
  format[14]='X';
  assert(!ISightMode(format,sizeof(format),512).alt);
  CUSBVideoTD td{};
  td.Init(0x100000,mode);
  assert(td.page[0]==0x100201 && td.page[1]==0x101B00 && td.page[2]==0x102002);
  assert(td.transaction[7]==(0x86000000U|7*1536));
  CUSBVideoFrame frame{};
  uint8_t a[]{2,0,16,128},b[]{2,2,235,128},out[4]{};
  assert(!frame.Packet(a,4,out,4));
  assert(frame.Packet(b,4,out,4) && out[0]==16 && out[2]==235);
  assert(!frame.Packet(b,4,out,4));
  a[1]=65;
  b[1]=3;
  assert(!frame.Packet(a,4,out,4) && !frame.Packet(b,4,out,4));
  a[1]=0;
  b[1]=2;
  assert(!frame.Packet(a,4,out,4) && !frame.Packet(a,4,out,4));
  assert(!frame.Packet(b,4,out,4));
  assert(!frame.Packet(a,1,out,4));
  uint8_t pair[]{16,128,235,128},bgr[7]{0,0,0,0,0,0,42};
  USBVideoBGR(bgr,pair,4);
  assert(!bgr[0] && !bgr[1] && !bgr[2] && bgr[3]==255 && bgr[4]==255 &&
         bgr[5]==255 && bgr[6]==42);
  assert(USBVideoColor(16,128,128,false)==0);
  assert(USBVideoColor(235,128,128,true)==0xFFFFFF);
  assert(USBVideoColor(81,90,240,false)==0xFF0000);
  assert(USBVideoColor(81,90,240,true)==0xFF);
}

int main()
{
  TestPS2();
  TestScratch();
  TestCameraConnect();
  TestCameraRoute();
  TestW541Hub();
  TestW541HostRouting();
  TestCameraWrap();
  TestCameraPause();
  TestISight();
  assert(USBLEDReport(1<<12)==2 && USBLEDReport(1<<13)==1 &&
         USBLEDReport(1<<14)==4 && USBLEDReport(0xFFFFFFFF)==7);
  uint8_t cfg[]{9,4,1,0,2,8,6,80,0,7,5,0x81,2,64,0,0,7,5,2,2,64,0,0};
  assert(USBPreferHid(true,false));
  assert(!USBPreferHid(false,true) && !USBPreferHid(true,true) && !USBPreferHid(false,false));
  CUSBHid hub{};
  uint8_t ports[]{9,4,0,0,1,9,0,0,0,7,5,0x81,3,2,0,12};
  assert(USBHubFind(ports,sizeof(ports),hub) && hub.size==2 && hub.endpoint==1);
  for (unsigned i=0;i<sizeof(ports);i++)
    assert(!USBHubFind(ports,i,hub));
  ports[7]=2;
  assert(!USBHubFind(ports,sizeof(ports),hub));
  CUSBBulk bulk{};
  assert(USBBulkFind(cfg,sizeof(cfg),bulk) && bulk.input==1 && bulk.output==2);
  for (unsigned i=0;i<sizeof(cfg);i++)
    assert(!USBBulkFind(cfg,i,bulk));
  cfg[18]=0x82;
  assert(!USBBulkFind(cfg,sizeof(cfg),bulk));
  // DataTraveler 0930:653D layout with full-speed packet sizes.
  uint8_t kingston[]{9,2,39,0,1,1,0,128,100,9,4,0,0,3,8,6,80,0,
                     7,5,0x81,2,64,0,0,7,5,2,2,64,0,0,7,5,0x83,3,8,0,16};
  assert(USBBulkFind(kingston,sizeof(kingston),bulk) && bulk.input==1 && bulk.output==2);
  for (unsigned i=0;i<sizeof(kingston);i++)
    assert(!USBBulkFind(kingston,i,bulk));
  kingston[22]=kingston[29]=0;
  kingston[23]=kingston[30]=2;
  assert(!USBBulkFind(kingston,sizeof(kingston),bulk));
  assert(USBBulkFind(kingston,sizeof(kingston),bulk,true) && bulk.input==1 && bulk.output==2);
  kingston[22]=kingston[29]=64;
  kingston[23]=kingston[30]=0;
  assert(!USBBulkFind(kingston,sizeof(kingston),bulk,true));
  kingston[34]=0x81;
  assert(!USBBulkFind(kingston,sizeof(kingston),bulk));
  kingston[34]=0x83;
  kingston[35]=2;
  kingston[36]=64;
  assert(!USBBulkFind(kingston,sizeof(kingston),bulk));
  auto ready=USBCommand(7,0,0,0),sense=USBCommand(8,3,0,0);
  assert(ready.len==6 && !ready.bytes && !ready.op && !ready.block);
  assert(sense.len==6 && sense.flags==128 && sense.bytes==18 && sense.op==3 &&
         reinterpret_cast<const uint8_t *>(&sense)[19]==18);
  auto cmd=USBCommand(9,0x28,0x12345678,128);
  assert(cmd.block==0x78563412 && cmd.bytes==65536 && cmd.count==0x8000 && cmd.flags==128);
  CUSBCSW status{0x53425355,9,0,0};
  assert(status.Valid(cmd));
  status.tag=8;
  assert(!status.Valid(cmd));
  uint8_t invalid[18]{0xF0,0,5,0,0,0,0,11,0,0,0,0,0x20};
  assert(USBUnsupportedSync(0x653D0930,invalid));
  assert(!USBUnsupportedSync(0x653D0931,invalid));
  invalid[0]=0x71;
  assert(!USBUnsupportedSync(0x653D0930,invalid));
  invalid[0]=0x70;
  invalid[2]=3;
  assert(!USBUnsupportedSync(0x653D0930,invalid));
  invalid[2]=5;
  invalid[12]=0x24;
  assert(!USBUnsupportedSync(0x653D0930,invalid));
  TestWheel();
  // The iMac's HP keyboard exposes a second, non-boot HID interface.
  uint8_t config[]{
    9,2,59,0,2,1,0,128,50,
    9,4,0,0,1,3,1,1,0,9,33,17,1,0,1,34,63,0,7,5,129,3,8,0,10,
    9,4,1,0,1,3,0,0,0,9,33,17,1,0,1,34,63,0,7,5,130,3,3,0,10
  };
  CUSBHid hid{};
  assert(USBHidFind(config,sizeof(config),hid));
  assert(hid.protocol==1 && !hid.interface && hid.endpoint==1 && hid.size==8);
  for (unsigned n=0;n<34;n++)
    assert(!USBHidFind(config,n,hid));
  config[31]=4;
  assert(!USBHidFind(config,sizeof(config),hid));
  config[16]=2;
  assert(USBHidFind(config,sizeof(config),hid));
  assert(hid.protocol==2 && hid.size==4 && hid.report_bytes==63);
  config[29]=1;
  assert(!USBHidFind(config,sizeof(config),hid));
  config[18]=0;
  assert(!USBHidFind(config,sizeof(config),hid));

  uint8_t idle[8]{},six[8]{0,0,35},star[8]{2,0,37},seven[8]{0,0,36};
  uint8_t held[8]{0,0,4,5},reordered[8]{0,0,5,4},rollover[8]{0,0,1};
  std::vector<unsigned> keys;
  auto send=[&](uint8_t usage,bool up) {
    keys.push_back(USBScanCode(usage)|(up?256:0));
  };
  assert(!USBKeys(held,rollover,send));
  assert(USBKeys(held,reordered,send) && keys.empty());
  assert(USBKeys(idle,six,send) && USBKeys(six,star,send));
  assert(USBKeys(star,star,send) && USBKeys(star,seven,send));
  assert(USBKeys(seven,idle,send));
  const std::vector<unsigned> expected{7,263,42,9,265,298,8,264};
  assert(keys==expected && USBScanCode(40)==28 && USBScanCode(79)==0xCD);
  assert(USBScanCode(228)==0x9D && !USBScanCode(255));
  std::puts("USB input, iSight and W541 modes, transfers, frame assembly and color checks passed");
}
