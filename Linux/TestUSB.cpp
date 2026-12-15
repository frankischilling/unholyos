#include "../Kernel/SerialDev/KUSB.UHPP"
#include "../Kernel/SerialDev/KUSBStorage.UHPP"
#include <cassert>
#include <cstdio>
#include <vector>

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

int main()
{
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
  std::puts("USB boot reports, wheel, composite interfaces and key transitions passed");
}
