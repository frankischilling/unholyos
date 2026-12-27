#include "VMwareProbe.hpp"
#include "TestATADisk.hpp"

static void Prepare(const fs::path &stock,const fs::path &primary,
                    const fs::path &native,const fs::path &dir)
{
  auto disk=dir/"ata.img",disc=dir/"ata-reference.iso",copy=dir/"ata-native.iso";
  Check(!fs::exists(disk) && !fs::exists(copy) && !fs::exists(disc),
        "Choose a fresh VM directory");
  auto image=ATATest::Initial(FileRead(primary));
  auto start=StockStartup();
  start+="\nDocClear(,1);\n";
  for (const char *file:{"AtaPartitionsProbe.HC","DeviceSetupProbe.HC",
                          "AtaPartitionLimits.HC"})
    start+="\n"+Source(file)+"\n";
  start+="\nProbeSerial(DocSave(DocPut));\nwhile (TRUE) Sleep(100);\n";
  PrepareStockDVD(stock,disc,start);
  // Keep the DVD next to the VM when the build tree lives in WSL.
  fs::copy_file(native,copy);
  std::ofstream out(disk,std::ios::binary);
  out.write(reinterpret_cast<const char *>(image.data()),image.size());
  out.close();
  Check(bool(out),"Could not write the ATA test layout");
}

static std::string Verify(const Bytes &initial,const fs::path &dir)
{
  auto bytes=FileRead(dir/"serial.log");
  std::string text(bytes.begin(),bytes.end());
  for (const char *expected:{"Logical ATA layout 3F","Device setup FFF DONE",
                             "ATA limits FF DONE"}) {
    auto pos=text.find(expected);
    if (pos==text.npos)
      throw std::runtime_error(dir.string()+" did not report "+expected);
    const size_t end=pos+std::string_view(expected).size();
    Check(end<text.size() && (text[end]=='\r' || text[end]=='\n'),
          "Truncated or unexpected ATA result");
  }
  ATATest::VerifyFormat(initial,FileRead(dir/"UnholyOS-flat.vmdk"));
  auto caller=ATATest::TypeCaller(text);
  std::cout<<dir.filename()<<" passed the partition, device and limit checks\n";
  return std::string(caller);
}

int main(int argc,char **argv)
try {
  if (argc==6 && std::string_view(argv[1])=="prepare")
    Prepare(argv[2],argv[3],argv[4],argv[5]);
  else if (argc==6 && std::string_view(argv[1])=="compare") {
    auto initial=ATATest::Initial(FileRead(argv[2]));
    Check(FileRead(argv[3])==initial,"The scratch disk template changed");
    auto offset=Verify(initial,argv[4]);
    Check(Verify(initial,argv[5])==offset,"DeviceSetupProbe return offsets differ");
    std::cout<<"DrvTypeSet returned to DeviceSetupProbe+0x"<<offset<<'\n';
  } else
    throw std::runtime_error("TestVMwareATA prepare stock.iso primary.img native.iso directory "
                             "| compare primary.img disk.img stock-dir native-dir");
  return 0;
} catch (const std::exception &error) {
  std::cerr<<error.what()<<'\n';
  return 1;
}
