#pragma once

#include "VMwareProbe.hpp"

#include "../Kernel/Compress.UHPP"

// Only replace the unmodified Once.HC on a private copy of the live DVD.
static void CheckOnce(const Bytes &disc,size_t entry)
{
  const auto block=ReadLE(disc,entry+40,8),length=ReadLE(disc,entry+48,8);
  Check(block<disc.size()/512 && length<=disc.size()-block*512,
        "Invalid Once.HC.Z extent");
  const auto *src=disc.data()+block*512;
  const auto original=FileRead("Linux/Fixtures/DocLinkSources/Once.HC");
  CArcCompress header{};
  CArcDecodeCtrl ctrl{};
  Bytes expanded(original.size());
  Check(ArcReadHeader(src,length,header) && header.compressed_size==length &&
        header.expanded_size==original.size() &&
        ArcExpandBuf(src,length,expanded.data(),expanded.size(),&ctrl) && expanded==original,
        "Unexpected Once on the input DVD");
}

static Bytes OnceDVD(const fs::path &input,const std::string &script,bool stock)
{
  auto disc=FileRead(input);
  constexpr size_t base=88*512;
  const size_t first=disc.size()/512;
  Check(first>90 && disc.size()%2048==0 && disc[base+3]==0x88 &&
        ReadLE(disc,base+8,8)==88 && ReadLE(disc,base+16,8)==first-88,
        "Expected a RedSea boot DVD");
  const auto bitmap=ReadLE(disc,base+32,8),root_blk=ReadLE(disc,base+24,8);
  Check(bitmap && bitmap<first-89 && root_blk==89+bitmap && root_blk<first,
        "Invalid DVD root cluster");
  const size_t root=root_blk*512,size=ReadLE(disc,root+48,8);
  Check(size>=192 && size%64==0 && size<=disc.size()-root,
        "Invalid DVD root size");
  size_t entry=0;
  for (size_t i=root+128;i<root+size;i+=64) {
    if (HasBytes(disc,i+2,"Once.HC") &&
        (!disc[i+9] || (HasBytes(disc,i+9,".Z") && !disc[i+11]))) {
      Check(!entry && disc[i+9] && ReadLE(disc,i,2)==0xC00,
            "Expected one compressed Once.HC.Z");
      if (stock)
        Check(disc.size()==17350656 && root_blk==98 &&
              ReadLE(disc,i+40,8)==33881 && ReadLE(disc,i+48,8)==760,
              "Unexpected Once on the reference DVD");
      else
        CheckOnce(disc,i);
      entry=i;
    }
  }
  Check(entry,"No slot for the startup probe");
  std::fill_n(disc.begin()+entry,40,0);
  disc[entry+1]=8; // RS_ATTR_CONTIGUOUS
  constexpr std::string_view name="Once.HC";
  std::copy(name.begin(),name.end(),disc.begin()+entry+2);
  Write64(disc,entry+40,first);
  Write64(disc,entry+48,script.size());
  disc.insert(disc.end(),script.begin(),script.end());
  disc.resize(CeilDiv(disc.size(),2048)*2048);
  const size_t end=disc.size()/512;
  Check(end-88-bitmap<=bitmap*4096,"DVD bitmap cannot hold the probe");
  for (size_t i=first-88-bitmap;i<first-88-bitmap+CeilDiv(script.size(),512);i++)
    disc[base+512+i/8]|=1u<<(i%8);
  Write64(disc,base+16,end-88);
  // Both ISO9660 volume descriptors carry the size in both byte orders.
  for (size_t sector:{16,18}) {
    const size_t pos=sector*2048;
    Check(HasBytes(disc,pos+1,"CD001") && ReadLE(disc,pos+80,4)==first/4,
          "Unexpected ISO9660 volume size");
    for (size_t i=0;i<4;i++)
      disc[pos+80+i]=disc[pos+87-i]=(end/4)>>(i*8);
  }
  return disc;
}

static void WriteDVD(const fs::path &path,const Bytes &disc)
{
  std::ofstream out(path,std::ios::binary);
  out.write(reinterpret_cast<const char *>(disc.data()),disc.size());
  out.close();
  Check(bool(out),"Could not write the probe DVD");
}
