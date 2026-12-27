#pragma once

#include "../../Kernel/KCfgBoot.UHPP"
#include "../../Kernel/KStart16.UHPP"

#include <cstring>

// VMInstallDrv sends the same three devices to KCfgNew on both partitions.
// Build the expected bytes from the source DVD without calling the packer.
static void VerifyNativeKernel(const CFiles &dvd,const CFiles &disk,char letter)
{
  auto expected=FindFile(dvd,"0000Boot/0000Kernel.BIN.C");
  const std::string name="Kernel.BIN.C";
  const auto &kernel=FindFile(disk,name);
  const auto cfg=BIN_HEADER_SIZE+3+ReadLE(expected,BIN_HEADER_SIZE+1,2)-16;
  Require(HasBytes(expected,4,"TOSB") && HasBytes(expected,cfg,"CFG5") &&
          ReadLE(expected,cfg+12,2)==sizeof(CKCfgBoot),"Unexpected installer kernel");
  const auto pos=ReadLE(expected,cfg+4,4)-BOOT_RAM_BASE;
  CKCfgBoot b;
  std::memcpy(&b,Extent(expected,pos,sizeof(b)).data(),sizeof(b));
  Require(b.boot_drv_let=='T' && !b.devices[0].let,"Expected a fresh DVD configuration");
  b.boot_drv_let=letter;
  b.mount_primary_hd=0;
  auto &ram=b.devices[0],&hd=b.devices[1],&dvd_drive=b.devices[2];
  ram.let='B';
  ram.type=BDT_RAM;
  ram.blocks={0x20000,0x20000,0x80000000};
  hd.let='C';
  hd.type=BDT_ATA;
  hd.prt_num=INT64_MIN;
  hd.ports={0x1F0,0x3F4};
  dvd_drive.let='T';
  dvd_drive.type=BDT_ATAPI;
  dvd_drive.prt_num=INT64_MIN;
  dvd_drive.ports={0x170,0x374};
  std::memcpy(expected.data()+pos,&b,sizeof(b));
  Require(kernel==expected,"Installed kernel differs from the configured DVD kernel");
  std::cout<<"Verified "<<kernel.size()<<" configured kernel bytes on "<<letter<<"\n";
}
