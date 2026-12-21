#pragma once

#include "../../Kernel/Compress.UHPP"
#include "../BootMedia.hpp"

#include <algorithm>
#include <map>
#include <set>

namespace RedSeaMedia {
using CFiles=std::map<std::string,Bytes>;

static bool SupplementalRoot(std::string_view name)
{
  return name.starts_with("Sup1") || name.starts_with("Sup2") ||
         name.starts_with("Sup3");
}

enum class CTree { SupplementalDisc, InstalledSupplementals, Distribution };

static bool IncludePath(std::string_view parent,std::string_view name,CTree tree)
{
  if (tree==CTree::Distribution) return true;
  if (tree==CTree::SupplementalDisc) return !parent.empty() || SupplementalRoot(name);
  if (parent.empty()) return name=="Home";
  if (parent=="Home/") return name=="Sup1" || name=="Sup2" || name=="Sup3" ||
                              name=="Supplemental";
  return true;
}

static void Require(bool ok,std::string_view why)
{
  if (!ok)
    throw std::runtime_error(std::string(why));
}

static std::span<const uint8_t> Extent(std::span<const uint8_t> image,
                                       uint64_t offset,uint64_t size)
{
  Require(offset<=image.size() && size<=image.size()-offset,
          "File extent outside media");
  return image.subspan(offset,size);
}

static void AddFile(CFiles &files,const std::string &path,
                    std::span<const uint8_t> data)
{
  Require(files.emplace(path,Bytes(data.begin(),data.end())).second,
          "Duplicate path: "+path);
}

static bool ValidName(std::string_view name)
{
  return !name.empty() && name!="." && name!=".." &&
         std::all_of(name.begin(),name.end(),[](char ch) {
           return (ch>='a' && ch<='z') || (ch>='A' && ch<='Z') ||
                  (ch>='0' && ch<='9') || ch=='_' || ch=='-' || ch=='.';
         });
}

// RedSea directory entries are 64 bytes (CDirEntry.start in KernelA.HH).
static void RedSeaFiles(const Bytes &image,uint64_t clus,
                        const std::string &parent,CFiles &files,
                        std::set<uint64_t> &dirs,CTree tree)
{
  Require(clus<image.size()/512 && dirs.insert(clus).second,
          "Invalid or repeated RedSea directory");
  const auto offset=clus*512;
  auto size=ReadLE(image,offset+48,8);
  Require(size>=512 && size%512==0,"Invalid RedSea directory size");
  const auto dir=Extent(image,offset,size);
  for (size_t pos=128;pos+64<=dir.size();pos+=64) {
    const auto *name=reinterpret_cast<const char *>(dir.data()+pos+2);
    const auto *end=std::find(name,name+38,'\0');
    Require(end!=name+38,"Unterminated RedSea name");
    if (name==end) break;
    const std::string part(name,end);
    if (!IncludePath(parent,part,tree)) continue;
    Require(ValidName(part),"Invalid media name: "+part);
    const auto path=parent+part;
    const auto attr=ReadLE(dir,pos,2), block=ReadLE(dir,pos+40,8);
    const auto length=ReadLE(dir,pos+48,8);
    Require(block<=image.size()/512,"Invalid RedSea cluster");
    if (attr&0x10)
      RedSeaFiles(image,block,path+"/",files,dirs,tree);
    else {
      Require((attr&0x400)!=0 ? path.ends_with(".Z") : !path.ends_with(".Z"),
              "RedSea compression flag differs from filename: "+path);
      AddFile(files,path,Extent(image,block*512,length));
    }
  }
}

static CFiles ReadRedSea(const Bytes &image,CTree tree)
{
  constexpr size_t boot=22*2048;
  Require(image.size()>=boot+512 && image[boot+3]==0x88 &&
          ReadLE(image,boot+8,8)==boot/512 &&
          ReadLE(image,boot+510,2)==0xAA55,"Not a RedSea DVD");
  CFiles files;
  std::set<uint64_t> dirs;
  RedSeaFiles(image,ReadLE(image,boot+24,8),"",files,dirs,tree);
  return files;
}

static Bytes Expand(const std::string &name,const Bytes &packed)
{
  if (!name.ends_with(".Z")) return packed;
  CArcCompress header{};
  Require(ArcReadHeader(packed.data(),packed.size(),header) &&
          header.compressed_size==packed.size() &&
          header.expanded_size<=64*1024*1024,
          "Invalid archive: "+name);
  Bytes expanded(header.expanded_size);
  CArcDecodeCtrl ctrl{};
  Require(ArcExpandBuf(packed.data(),packed.size(),expanded.data(),
                       expanded.size(),&ctrl),"Cannot expand "+name);
  return expanded;
}

static std::string SourceName(std::string name)
{
  if (name.ends_with(".Z")) name.resize(name.size()-2);
  return name;
}

} // namespace RedSeaMedia
