#pragma once

#include "BootMedia.hpp"

#include <algorithm>
#include <array>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

namespace fs=std::filesystem;

static void Check(bool ok,const char *message)
{
  if (!ok)
    throw std::runtime_error(message);
}

static std::string Source(const char *name)
{
  auto bytes=FileRead(fs::path("Linux/Fixtures")/name);
  return {bytes.begin(),bytes.end()};
}

inline std::string ProbeSerialSource()
{
  return R"(U0 ProbeSerial(U8 *s)
{
  OutU8(0x3FB,3);
  while (*s) {
    while (!(InU8(0x3FD)&32)) {}
    OutU8(0x3F8,*s++);
  }
}
)";
}

// Keep the stock kernel, compiler and Adam. Run the probes after RegInit,
// before any interactive registration or installation questions.
inline std::string StockStartup()
{
  auto start=Source("DocLinkSources/StartOS.HC");
  const auto cut=start.find("if (!ins_reg.registered)");
  Check(cut!=start.npos,"Missing stock startup");
  start.resize(cut);
  start+=R"(
Option(OPTf_WARN_PAREN,OFF);
Option(OPTf_WARN_DUP_TYPES,OFF);
LBts(&sys_run_level,RLf_HOME);
)";
  return start+ProbeSerialSource();
}

// Stock StartOS reads DolDoc markup before HolyC sees the string. Escape
// dollar signs too, so links and control bytes survive the transfer.
[[maybe_unused]] static std::string StockFile(const char *source,const char *path)
{
  const auto data=FileRead(source);
  std::ostringstream save;
  save<<"FileWrite("<<std::quoted(path)<<",\"";
  for (size_t i=0;i<data.size();i++) {
    unsigned ch=data[i];
    if (i && !(i%96))
      save<<"\"\n\"";
    if (ch<32 || ch>126 || ch=='$' || ch=='"' || ch=='\\')
      save<<"\\x"<<std::hex<<std::setw(2)<<std::setfill('0')<<ch;
    else
      save<<char(ch);
  }
  save<<"\","<<std::dec<<data.size()<<");\n";
  return save.str();
}

static void Write64(Bytes &disc,size_t pos,uint64_t value)
{
  for (int i=0;i<8;i++)
    disc.at(pos+i)=value>>(i*8);
}

// The V5.03 DVD ends with StartOS.HC.Z. Redirect that entry in the copy.
// A packed replacement keeps the original name and compression flag.
inline void PrepareStockDVD(const fs::path &input,const fs::path &output,
                            const std::string &start,const Bytes &image={},bool packed=false)
{
  Check(!fs::exists(output),"Choose a new output file for the test DVD");
  auto disc=FileRead(input);
  constexpr size_t base=88*512,root=98*512,bitmap=base+512;
  Check(disc.size()==17350656 && disc[base+3]==0x88 && ReadLE(disc,base+8,8)==88 &&
        ReadLE(disc,base+16,8)==disc.size()/512-88 && ReadLE(disc,base+24,8)==98 &&
        ReadLE(disc,base+32,8)==9 && ReadLE(disc,root+48,8)==1536,
        "Expected the TempleOS V5.03 DVD layout");
  size_t entry=root;
  while (entry<root+1536 && !HasBytes(disc,entry+2,"StartOS.HC.Z"))
    entry+=64;
  auto original=Source("StartOS.HC.Z");
  Check(entry<root+1536 && ReadLE(disc,entry,2)==0xC00 &&
        ReadLE(disc,entry+40,8)==33883 && ReadLE(disc,entry+48,8)==original.size() &&
        HasBytes(disc,33883*512,original),"Unexpected stock StartOS.HC.Z");
  const size_t first=disc.size()/512;
  disc.insert(disc.end(),start.begin(),start.end());
  disc.resize(CeilDiv(disc.size(),2048)*2048);
  if (!image.empty()) {
    // Mount the same contiguous RedSea image in each guest. A disc
    // refresh rereads the volume size from the ISO descriptors.
    size_t file=root+128;
    while (file<root+1536 && disc[file+2]) file+=64;
    Check(file<root+1536 && !(image.size()%2048),"Invalid embedded image or directory");
    const size_t block=disc.size()/512;
    Check(block+image.size()/512-97<=9*4096,"Embedded image exceeds the DVD bitmap");
    std::fill_n(disc.begin()+file,64,0);
    disc[file+1]=8;
    constexpr std::string_view name="Embedded.ISO.C";
    std::copy(name.begin(),name.end(),disc.begin()+file+2);
    Write64(disc,file+40,block);
    Write64(disc,file+48,image.size());
    disc.insert(disc.end(),image.begin(),image.end());
    for (size_t i=block-97;i<disc.size()/512-97;i++)
      disc[bitmap+i/8]|=1u<<(i%8);
    uint32_t sectors=disc.size()/2048;
    for (size_t lba:{16,18})
      Write64(disc,lba*2048+80,sectors|(uint64_t(__builtin_bswap32(sectors))<<32));
  }
  const size_t end=disc.size()/512;
  Check(end-97<=9*4096,"Probes exceed the DVD bitmap");
  for (size_t i=first-97;i<first-97+CeilDiv(start.size(),512);i++)
    disc[bitmap+i/8]|=1u<<(i%8);
  Write64(disc,base+16,end-88);
  if (!packed) {
    disc[entry+1]=8;
    disc[entry+12]=disc[entry+13]=0;
  }
  Write64(disc,entry+40,first);
  Write64(disc,entry+48,start.size());
  std::ofstream out(output,std::ios::binary);
  out.write(reinterpret_cast<const char *>(disc.data()),disc.size());
  out.close();
  Check(bool(out),"Cannot write the test DVD");
}
