#include "RedSeaMedia.hpp"
#include <iostream>

namespace fs=std::filesystem;
using namespace RedSeaMedia;

// Read the FAT32 volume independently of the image writer. The installer may
// allocate fragmented chains, so follow the FAT rather than assuming adjacency.
class CFatMedia
{
  const Bytes &image;
  const CTree tree;
  uint64_t fat, data, cluster_bytes, root, clusters;
  std::set<uint64_t> dirs;

  Bytes Chain(uint64_t clus) const
  {
    Bytes bytes;
    std::set<uint64_t> seen;
    while (clus<0x0FFFFFF8) {
      Require(clus>=2 && clus-2<clusters && seen.insert(clus).second,
              "Invalid FAT32 chain");
      auto block=Extent(image,data+(clus-2)*cluster_bytes,cluster_bytes);
      bytes.insert(bytes.end(),block.begin(),block.end());
      clus=ReadLE(image,fat+clus*4,4)&0x0FFFFFFF;
    }
    return bytes;
  }

  static std::string ShortName(std::span<const uint8_t> entry)
  {
    std::string name,ext;
    for (size_t i=0;i<11;i++) {
      char ch=entry[i];
      if (ch==' ') continue;
      if (ch>='A' && ch<='Z' && (entry[12]&(i<8?8:16))) ch+='a'-'A';
      (i<8?name:ext)+=ch;
    }
    if (!ext.empty()) name+="."+ext;
    return name;
  }

  void Directory(uint64_t clus,const std::string &parent,CFiles &files)
  {
    Require(dirs.insert(clus).second,"Repeated FAT32 directory");
    const auto bytes=Chain(clus);
    std::map<unsigned,std::string> long_parts;
    for (size_t pos=0;pos+32<=bytes.size();pos+=32) {
      auto entry=std::span(bytes).subspan(pos,32);
      if (!entry[0]) break;
      if (entry[0]==0xE5) {
        long_parts.clear();
        continue;
      }
      const auto attr=entry[11];
      if (attr==0x0F) {
        const auto ord=entry[0]&0x1F;
        if (entry[0]&0x40) long_parts.clear();
        Require(ord>0 && ord<=20,"Invalid FAT32 long-name ordinal");
        std::string part;
        constexpr unsigned offsets[]{1,3,5,7,9,14,16,18,20,22,24,28,30};
        for (auto offset:offsets) {
          const auto ch=ReadLE(entry,offset,2);
          if (!ch || ch==0xFFFF) break;
          // Supplemental names are ASCII. Ignore unrelated non-ASCII names.
          part+=ch<128?static_cast<char>(ch):'?';
        }
        Require(long_parts.emplace(ord,part).second,"Repeated FAT32 long-name slot");
        continue;
      }
      std::string name;
      if (long_parts.empty())
        name=ShortName(entry);
      else {
        for (const auto &[ord,part]:long_parts) {
          Require(ord<=long_parts.size(),"Missing FAT32 long-name slot");
          name+=part;
        }
      }
      long_parts.clear();
      if ((attr&8) || name=="." || name==".." ||
          !IncludePath(parent,name,tree))
        continue;
      Require(ValidName(name),"Invalid media name: "+name);
      const auto path=parent+name;
      const auto block=ReadLE(entry,20,2)<<16 | ReadLE(entry,26,2);
      if (attr&16)
        Directory(block,path+"/",files);
      else {
        const auto size=ReadLE(entry,28,4);
        auto file=size?Chain(block):Bytes{};
        Require(size<=file.size(),"Truncated FAT32 file: "+path);
        AddFile(files,path,std::span(file).first(size));
      }
    }
  }

public:
  CFatMedia(const Bytes &bytes,unsigned partition,CTree selection):
    image(bytes),tree(selection)
  {
    Require(partition<4 && image.size()>=512 &&
            ReadLE(image,510,2)==0xAA55,"Invalid MBR");
    const auto base=ReadLE(image,446+16*partition+8,4)*512;
    const auto boot=Extent(image,base,512);
    const auto reserved=ReadLE(boot,14,2);
    const uint64_t copies=boot[16];
    const auto fat_sects=ReadLE(boot,36,4), total=ReadLE(boot,32,4);
    Require(ReadLE(boot,11,2)==512 && boot[13] && copies &&
            fat_sects && total>reserved+copies*fat_sects &&
            ReadLE(boot,510,2)==0xAA55,"Invalid FAT32 volume");
    Extent(image,base,total*512);
    fat=base+reserved*512;
    data=fat+copies*fat_sects*512;
    cluster_bytes=boot[13]*512;
    root=ReadLE(boot,44,4);
    clusters=(total-reserved-copies*fat_sects)/boot[13];
    Require(clusters+2<=fat_sects*128,"FAT32 table too small");
  }

  CFiles Files()
  {
    CFiles files;
    Directory(root,"",files);
    return files;
  }
};

static void Extract(const CFiles &files,const fs::path &dest)
{
  for (const auto &[name,packed]:files) {
    const auto source=SourceName(name);
    auto path=dest/source;
    Require(!fs::exists(path),"Refusing to replace "+path.string());
    const auto bytes=Expand(name,packed);
    fs::create_directories(path.parent_path());
    std::ofstream out(path,std::ios::binary);
    out.write(reinterpret_cast<const char *>(bytes.data()),bytes.size());
    out.close();
    Require(bool(out),"Cannot write "+path.string());
    std::cout<<(name.ends_with(".Z")?"SUPPLEMENTAL_COMPRESSED":"SUPPLEMENTAL_RAW")
             <<" += "<<source<<'\n';
  }
}

static void Verify(const CFiles &files,int argc,char **argv)
{
  std::set<std::string> expected;
  for (int i=0;i<argc;) {
    const std::string_view option=argv[i++];
    Require((option=="--file-at" || option=="--compress-at") && i+1<argc,
            "Expected --file-at or --compress-at path source");
    const std::string name=argv[i++];
    const auto source=FileRead(argv[i++]);
    Require((option=="--compress-at")==name.ends_with(".Z") &&
            expected.insert(name).second,"Invalid manifest path: "+name);
    const auto found=files.find(name);
    Require(found!=files.end(),"Missing supplemental file: "+name);
    Require(Expand(name,found->second)==source,"Supplemental payload differs: "+name);
  }
  Require(expected.size()==files.size(),"Unexpected supplemental files on media");
  std::cout<<"Verified "<<files.size()<<" supplemental files\n";
}

static void VerifyOriginals(const fs::path &directory,int argc,char **argv)
{
  Require(!directory.empty(),"Set UNHOLYOS_SUPPLEMENTAL_MEDIA to the original disc directory");
  CFiles files;
  for (unsigned disc=1;disc<=3;disc++) {
    const auto prefix="Sup"+std::to_string(disc);
    const auto image=FileRead(directory/("TOS_Supplemental"+std::to_string(disc)+".ISO.C"));
    const auto original=ReadRedSea(image,CTree::SupplementalDisc);
    Require(!original.empty(),"Empty supplemental disc "+std::to_string(disc));
    for (const auto &[name,data]:original) {
      Require(name.starts_with(prefix),"Wrong supplemental disc for "+name);
      AddFile(files,name,data);
    }
  }
  Verify(files,argc,argv);
}

static const Bytes &FindFile(const CFiles &files,const std::string &name)
{
  const auto it=files.find(name);
  Require(it!=files.end(),"Missing file: "+name);
  return it->second;
}

#include "VerifyPrograms.hpp"
#include "VerifyReferenceFiles.hpp"

static void VerifyDistribution(const CFiles &dvd)
{
  Require(!dvd.empty(),"Empty distribution DVD");
  VerifyDownloads(dvd);
  const std::string root="Home/Snippets/";
  std::set<std::string> linked;
  for (const auto &[path,data]:dvd) {
    Require(!path.starts_with("Linux/"),"Host file on distribution DVD: "+path);
    if (!path.starts_with(root))
      continue;
    Require(data==FileRead(path),"Snippet differs from source: "+path);
    if (!path.ends_with(".DD"))
      continue;
    const std::string guide(data.begin(),data.end());
    Require(guide.find("~/unholyos-snippets/")==guide.npos,"External snippet path in "+path);
    for (size_t pos=0;(pos=guide.find("A=\"",pos))!=guide.npos;) {
      pos+=3;
      const auto end=guide.find('"',pos);
      const auto link=guide.substr(pos,end-pos);
      Require(end!=guide.npos && (link.starts_with("FI:::/") || link.starts_with("PI:::/")),
              "Invalid snippet link in "+path+": "+link);
      const auto target=link.substr(6);
      Require(dvd.contains(target) || dvd.contains(target+".Z"),"Broken link in "+path+": "+link);
      linked.insert(target);
      pos=end+1;
    }
  }
  for (const char *file:{"README.DD","CdAlias.HC","DelAlias.HC","EdAlias.HC","Stretch.HC",
                         "Mac.HC","PhotoBooth.HC","FileManager/Tests.HC","PlotCSV/Example.CSV"})
    FindFile(dvd,root+file);
  for (const auto &[path,data]:dvd)
    if (path.starts_with(root))
      Require(linked.contains(path),"Unlinked snippet: "+path);
}

static void VerifyProbes(CFiles dvd,const CFiles &probes,int argc,char **argv)
{
  VerifyDistribution(dvd);
  for (int i=0;i<argc;i++)
    AddFile(dvd,argv[i],FileRead(argv[i]));
  for (const auto &[name,data]:dvd)
    Require(FindFile(probes,name)==data,"Probe DVD differs: "+name);
  Require(dvd.size()==probes.size(),"Unexpected files on probe DVD");
  std::cout<<"Verified distribution DVD and "<<argc<<" test files\n";
}

#include "VerifyDocLinks.hpp"

static void VerifyBootDisk(const CFiles &dvd,const CFiles &disk,
                           const fs::path &kernel,const fs::path &map)
{
  VerifyDistribution(dvd);
  VerifyPrograms(dvd);
  // A text-only comparison misses damage after the DolDoc NUL separator.
  for (const std::string name:{"Demo/AcctExample/PersonalMenu.DD.Z",
                               "Demo/AcctExample/TOS/TOSTheme.HC.Z","Doc/Hash.DD.Z"}) {
    Require(FindFile(dvd,name)==FileRead(name),"Wrong DVD archive: "+name);
    Require(!dvd.contains(name.substr(0,name.size()-2)),"Duplicate document: "+name);
  }
  Require(!dvd.contains("Demo/DolDoc/DemoDoc.DD") &&
          Expand("DemoDoc.DD.Z",FindFile(dvd,"Demo/DolDoc/DemoDoc.DD.Z"))==
              FileRead("Demo/DolDoc/DemoDoc.DD"),"Expected one compressed DemoDoc");
  const fs::path root="Linux/Fixtures/DocLinkSources";
  size_t sources=0;
  for (const auto *dir:{"Kernel","Compiler"})
    for (const auto &entry:fs::recursive_directory_iterator(root/dir)) {
      const auto ext=entry.path().extension();
      if (!entry.is_regular_file() || (ext!=".HC" && ext!=".HH" && ext!=".PRJ"))
        continue;
      const auto path=entry.path().lexically_relative(root).generic_string();
      const auto name=path+".Z";
      const auto original=FileRead(entry.path());
      const auto installed=Expand(name,FindFile(dvd,name));
      if (path=="Kernel/KernelA.HH")
        VerifyProjectHeader(installed,original);
      else
        Require(installed==original,"Wrong project source: "+name);
      Require(Expand(name,FindFile(dvd,"Doc/Source/"+name))==original,
              "Wrong DolDoc source: "+name);
      Require(!dvd.contains(path),"Duplicate uncompressed project source: "+path);
      sources++;
    }
  Require(sources==111,"Incomplete kernel or compiler project");
  std::cout<<"Verified "<<sources<<" HolyC project files and their DolDoc copies\n";
  for (const std::string file:{"Adam/AExts.HC","Adam/AMath.HC","Adam/Training.HC",
                              "Adam/AMem.HC","Adam/TaskRep.HC"})
    Require(!dvd.contains(file) && Expand(file+".Z",FindFile(dvd,file+".Z"))==FileRead(file),
            "Wrong debug Adam source: "+file);
  for (const std::string path:{"Adam/Gr/Gr.HH","Adam/Gr/GrExt.HC","Adam/DolDoc/DocGr.HC"})
    Require(!dvd.contains(path+".Z") && FindFile(dvd,path)==FileRead(path),
            "Wrong graphics source: "+path);
  size_t adam_sources=0;
  for (const auto &entry:fs::recursive_directory_iterator(root/"Adam")) {
    const auto ext=entry.path().extension();
    if (!entry.is_regular_file() || (ext!=".HC" && ext!=".HH"))
      continue;
    const auto path=entry.path().lexically_relative(root).generic_string();
    const auto original=FileRead(entry.path());
    const auto name=path+".Z";
    Require(dvd.contains(path)!=dvd.contains(name),"Missing or duplicate Adam source: "+path);
    Require(DistributionBytes(dvd,path)==original,"Wrong Adam source: "+path);
    Require(Expand(name,FindFile(dvd,"Doc/Source/"+name))==original,
            "Wrong archived Adam source: "+path);
    adam_sources++;
  }
  Require(adam_sources==87,"Incomplete Adam source archive");
  std::cout<<"Verified "<<adam_sources<<" Adam sources and their DolDoc copies\n";
  for (const auto *name:{"Adam/Opt/Boot/BootDVD.asm","Adam/Opt/Boot/BootEFI.asm",
                         "Adam/Opt/Boot/BootEFI.UCPP","Compiler/Native/NativeLink.asm",
                         "Compiler/Native/NativeLink.UCPP","Compiler/Native/NativeLink.UHPP",
                         "Compiler/Native/NativeLinkFile.UCPP","Compiler/Native/NativeKernelImage.asm",
                         "Compiler/Native/NativeKernelImage.UCPP","Compiler/Native/NativeKernelImage.UHPP",
                         "Compiler/Native/NativeKernelImageIO.UCPP",
                         "Kernel/KCfg.inc","Kernel/KCfgImage.UHPP","Kernel/KCfgMembers.inc",
                         "Kernel/KCfg.UCPP","Kernel/KCfg.asm","Kernel/KCfg.BIN"})
    Require(dvd.contains(name),std::string("Missing boot or tool source: ")+name);
  Require(FindFile(dvd,"Kernel/KCfg.HH")==FileRead("Kernel/KCfg.HH"),
          "Wrong HolyC kernel configuration interface");
  VerifyDocLinks(dvd);
  size_t native=0;
  for (const auto &[name,data]:dvd) {
    if (name=="0000Boot/0000Kernel.BIN.C") continue;
    if (name.ends_with(".UCPP") || name.ends_with(".UHPP") || name.ends_with(".asm") ||
        name.ends_with(".inc")) {
      // DirLongNameFill reads 13 characters from the first slot and 12 from the second.
      Require(fs::path(name).filename().string().size()<=25,"Native source name too long for FAT32: "+name);
      Require(data==FileRead(name),"Native source differs on the DVD: "+name);
      native++;
    }
    const auto &file=FindFile(disk,name);
    if (name=="Kernel/Kernel.MAP.Z")
      Require(Expand(name,file)==FileRead(map),"Wrong hard disk kernel map");
    else
      Require(file==data,"Hard disk bytes differ: "+name);
  }
  Require(FindFile(disk,"Kernel.BIN.C")==FileRead(kernel),"Wrong hard disk kernel");
  Require(!FindFile(disk,"0000Boot/BootMHD2.BIN.C").empty(),"Empty master boot menu");
  Require(FindFile(disk,"0000Boot/OldMBR.BIN.C").size()==512,"Invalid saved MBR");
  Require(disk.size()==dvd.size()+2,"Unexpected files on hard disk");
  std::cout<<"Verified "<<native<<" native sources on DVD and hard disk\n";
  std::cout<<"Verified "<<disk.size()<<" distribution hard disk files\n";
}

#include "VerifyNativeInstall.hpp"

static void VerifyCopy(const CFiles &dvd,const CFiles &files,bool wizard,char native=0)
{
  size_t rebuilt=0;
  for (const auto &[name,data]:dvd) {
    const auto &copy=FindFile(files,name);
    // Adam/Opt/Boot/BootHDIns.HC MakeAll replaces these three DVD files.
    if (wizard && !native && (name=="Compiler/Compiler.BIN.Z" ||
                   name=="Compiler/Compiler.MAP.Z" || name=="Kernel/Kernel.MAP.Z")) {
      Require(copy!=data,"Installer did not rebuild "+name);
      const auto output=Expand(name,copy);
      Require(!output.empty(),"Empty build output: "+name);
      if (name=="Compiler/Compiler.BIN.Z")
        Require(HasBytes(output,4,"TOSB"),"Invalid compiler module");
      rebuilt++;
    } else
      Require(copy==data,"Installed bytes differ: "+name);
  }
  if (wizard) {
    if (native)
      VerifyNativeKernel(dvd,files,native);
    else
      Require(rebuilt==3,"Installer DVD lacks compiler or map files");
    // Misc/OSInstall.HC InstallDrv also populates a new Home directory.
    Require(FindFile(files,"Home/DoDistro.HC.Z")==FindFile(dvd,"Misc/DoDistro.HC.Z"),
            "Home/DoDistro.HC.Z differs from DVD");
    Require(FindFile(files,"Home/MakeHome.HC.Z")==FindFile(dvd,"MakeHome.HC.Z"),
            "Home/MakeHome.HC.Z differs from DVD");
    Require(!FindFile(files,"Kernel.BIN.C").empty(),"Missing boot kernel");
  }
  std::cout<<"Verified "<<dvd.size()-rebuilt<<" copied and "<<rebuilt<<" rebuilt files\n";
}

#include "VerifyWorkstationSuite.hpp"

int main(int argc,char **argv)
{
  try {
    Require(argc>=4,"Usage: SupplementalMedia extract ISO destination\n"
                     "       SupplementalMedia verify-originals directory --file-at path source ...\n"
                     "       SupplementalMedia verify-suite disk suite fixture\n"
                     "       SupplementalMedia verify-suite-result disk suite serial-log\n"
                     "       SupplementalMedia verify-programs ISO reference-directory stock-ISO\n"
                     "       SupplementalMedia verify-reference ISO reference-directory stock-ISO\n"
                     "       SupplementalMedia verify-iso ISO --file-at path source ...\n"
                     "       SupplementalMedia verify-fat disk partition --file-at path source ...\n"
                     "       SupplementalMedia verify-probes ISO probe-ISO fixture ...\n"
                     "       SupplementalMedia verify-hd ISO disk kernel map\n"
                     "       SupplementalMedia verify-copy ISO disk\n"
                     "       SupplementalMedia verify-install ISO disk\n"
                     "       SupplementalMedia verify-native-install ISO disk");
    const std::string_view mode=argv[1];
    if (mode=="verify-originals") {
      VerifyOriginals(argv[2],argc-3,argv+3);
      return 0;
    }
    const auto image=FileRead(argv[2]);
    if (mode=="extract" && argc==4)
      Extract(ReadRedSea(image,CTree::SupplementalDisc),argv[3]);
    else if ((mode=="verify-programs" || mode=="verify-reference") && argc==5) {
      Require(*argv[3] && *argv[4],"Set TEMPLEOS_REFERENCE_DIR and TEMPLEOS_REFERENCE_ISO");
      const auto stock=ReadRedSea(FileRead(argv[4]),CTree::Distribution);
      const auto dvd=ReadRedSea(image,CTree::Distribution);
      VerifyPrograms(dvd,argv[3],&stock);
      if (mode=="verify-reference")
        VerifyReferenceFiles(dvd,argv[3],stock);
    }
    else if (mode=="verify-iso")
      Verify(ReadRedSea(image,CTree::InstalledSupplementals),argc-3,argv+3);
    else if (mode=="verify-fat" && argc>=5) {
      const std::string_view partition=argv[3];
      Require(partition.size()==1 && partition[0]>='0' && partition[0]<='3',
              "Invalid partition index");
      CFatMedia volume(image,partition[0]-'0',CTree::InstalledSupplementals);
      Verify(volume.Files(),argc-4,argv+4);
    } else if (mode=="verify-probes" && argc>=5)
      VerifyProbes(ReadRedSea(image,CTree::Distribution),
                   ReadRedSea(FileRead(argv[3]),CTree::Distribution),argc-4,argv+4);
    else if ((mode=="verify-suite" || mode=="verify-suite-result") && argc==5)
      VerifyWorkstationSuite(CFatMedia(image,0,CTree::Distribution).Files(),argv[3],argv[4],
                             mode=="verify-suite-result");
    else if (mode=="verify-hd" && argc==6)
      VerifyBootDisk(ReadRedSea(image,CTree::Distribution),
                     CFatMedia(FileRead(argv[3]),0,CTree::Distribution).Files(),
                     argv[4],argv[5]);
    else if ((mode=="verify-copy" || mode=="verify-install" ||
              mode=="verify-native-install") && argc==4) {
      const auto dvd=ReadRedSea(image,CTree::Distribution);
      VerifyDistribution(dvd);
      const auto disk=FileRead(argv[3]);
      const bool wizard=mode!="verify-copy";
      for (unsigned i=0;i<(wizard?2U:1U);i++) {
        std::cout<<char('C'+i)<<": "<<std::flush;
        VerifyCopy(dvd,CFatMedia(disk,i,CTree::Distribution).Files(),wizard,
                   mode=="verify-native-install" ? 'C'+i : 0);
      }
    } else
      throw std::runtime_error("Invalid SupplementalMedia operation");
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n';
    return 1;
  }
  return 0;
}
