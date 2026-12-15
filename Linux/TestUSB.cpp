#include "../Kernel/SerialDev/KUSB.UHPP"
#include <cassert>
#include <cstdio>
#include <vector>

int main()
{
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
  assert(hid.protocol==2 && hid.size==4);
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
  std::puts("USB boot reports, composite interfaces and key transitions passed");
}
