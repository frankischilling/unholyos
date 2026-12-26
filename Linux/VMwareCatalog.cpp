#include "VMwareProbe.hpp"
#include "CatalogFrames.hpp"

static std::string Startup(const std::string &file,bool stock)
{
  const auto seconds=CatalogSeconds();
  Check(seconds<=3600,"Catalog samples must be at most one hour");
  std::ostringstream hc;
  hc<<Source("VMwareCatalog.HC")<<R"(
U0 VMControl(CTask *owner)
{
  Sleep(650);
)";
  auto key=[&](std::string_view name) {
    if (name=="spc")
      hc<<"  VMKey(CH_SPACE,0x39);\n";
    else if (name=="ret")
      hc<<"  VMKey('\\n',SC_ENTER);\n";
    else if (name=="esc")
      hc<<"  VMKey(CH_ESC,SC_ESC);\n";
    else
      throw std::runtime_error("Unknown catalog key");
  };
  auto click=[&](const char *name){hc<<"  VMClick("<<std::quoted(name)<<");\n";};
  auto wait=[&](const std::string &s){hc<<"  VMLabel("<<std::quoted(s)<<");\n";};
  auto type=[&](const char *s) {
    while (*s)
      hc<<"  VMKey('"<<*s++<<"');\n";
  };
  CatalogInput(file,key,click,wait,type);
  hc<<"  Sleep(350);\n";
  if (CatalogWaitForDraw(file))
    hc<<"  VMDraw(owner);\n";
  hc<<"  VMFrame(owner,0);\n  Sleep("<<seconds*1000<<");\n"
       "  VMFrame(owner,1);\n  while (TRUE) Sleep(1000);\n}\n";
  const bool fish=file=="Demo/Graphics/WallPaperFish";
  if (fish || file=="Demo/Graphics/WallPaperCtrl") {
    // These two programs register desktop callbacks in Adam's namespace.
    if (fish)
      hc<<"ms.show=FALSE;\nvm_watch=&gr.fp_wall_paper;\n";
    else
      hc<<"Fs->win_inhibit|=WIF_SELF_MS_L;\nvm_watch=&sys_winmgr_task->last_ctrl;\n";
    hc<<"vm_before=*vm_watch;\n"
         "Adam(\"ExeFile(\\\"::/"<<file<<(stock ? ".HC.Z" : ".HC")<<"\\\");\");\n";
    if (fish)
      hc<<"vm_motion=wall_crits;\nWinHorz(1,34);WinVert(6,48);\n";
    else
      hc<<"VMSlider;\n";
    hc<<"Spawn(&VMControl,Fs,\"Observer\");\n";
  } else
    hc<<"Spawn(&VMControl,Fs,\"Observer\");\n"
         "#include \"::/"<<file<<".HC\"\nvm_returned=TRUE;\n";
  return hc.str();
}

// Keep the original boot path through MakeHome and HomeSys. The reference
// DVD has a compressed Once at the root. The rewrite normally uses its
// built-in Once, which yields to a file with the same name.
static Bytes CatalogDVD(const fs::path &input,const std::string &script,bool stock)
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
      Check(stock && !entry && disc.size()==17350656 && root_blk==98 &&
            ReadLE(disc,i,2)==0xC00 && ReadLE(disc,i+40,8)==33881 &&
            ReadLE(disc,i+48,8)==760,"Unexpected Once on the input DVD");
      entry=i;
    } else if (!disc[i+2] && !stock && !entry && i+64<root+size)
      entry=i;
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
  Check(bool(out),"Could not write the catalog DVD");
}

static void Prepare(const fs::path &dir,const std::string &file,
                    const fs::path &input,bool stock)
{
  const auto script=Startup(file,stock);
  const auto disc=CatalogDVD(input,script,stock);
  Check(fs::create_directories(dir),"Choose a fresh VMWARE_DIR for this case");
  std::ofstream once(dir/"Once.HC",std::ios::binary);
  once<<script;
  once.close();
  Check(bool(once),"Could not write the startup probe");
  WriteDVD(dir/"case.iso",disc);
}

static fs::path Memory(const fs::path &dir)
{
  fs::path memory;
  for (const auto &entry:fs::directory_iterator(dir))
    if (entry.path().extension()==".vmem" && entry.is_regular_file()) {
      Check(memory.empty(),"More than one active guest memory image");
      memory=entry.path();
    }
  Check(!memory.empty(),"No active guest memory image");
  return memory;
}

static void Collect(const fs::path &dir,const std::string &file)
{
  const auto guest=dir/"Guest";
  CatalogSample(dir,guest,file,[&](uint64_t address,size_t bytes) {
    const auto memory=Memory(guest);
    auto size=fs::file_size(memory);
    Check(address && address<size && bytes<=size-address,"Catalog frame outside guest memory");
    Bytes data(bytes);
    std::ifstream in(memory,std::ios::binary);
    in.seekg(address);
    Check(bool(in.read(reinterpret_cast<char *>(data.data()),data.size())),
          "Could not read the guest frame");
    return data;
  });
}

int main(int argc,char **argv)
try {
  Check(argc==4 || argc==5,"Usage: VMwareCatalog dvd|stock|collect|media source.HC output [input.iso]");
  const std::string mode=argv[1],source=argv[2];
  CatalogSource(source);
  const auto file=source.substr(0,source.size()-3);
  if (mode=="collect" && argc==4)
    Collect(argv[3],file);
  else if (mode=="media" && argc==5) {
    Check(!fs::exists(argv[3]) || !fs::equivalent(argv[3],argv[4]),"Refusing to replace the boot DVD");
    WriteDVD(argv[3],CatalogDVD(argv[4],Startup(file,false),false));
  } else {
    Check((mode=="dvd" || mode=="stock") && argc==5,"Expected DVD type and input ISO");
    Prepare(argv[3],file,argv[4],mode=="stock");
  }
  return 0;
} catch (const std::exception &e) {
  std::cerr<<"VMware catalog "<<(argc>=3 ? argv[2] : "")<<" failed: "<<e.what()<<'\n';
  return 1;
}
