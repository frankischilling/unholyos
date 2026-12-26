#include "VMwareProbe.hpp"

int main(int argc,char **argv)
try {
  if (argc!=3)
    throw std::runtime_error("Usage: TestVMwareComm stock.iso probe.iso");
  auto probe=Source("CommEcho.HC");
  constexpr std::string_view include=
      R"(#include "::/Home/Supplemental/Sup1CodeScraps/Comm/CommTest.HC.Z")";
  const auto pos=probe.find(include);
  Check(pos!=probe.npos,"Missing supplemental CommTest include");
  // StartOS parses DolDoc markup. Load the original bytes as a separate
  // file, including the link inside the opening comment.
  auto start=StockStartup();
  start+=R"(
CBlkDev *comm_bd=BlkDevNextFreeSlot('B',BDT_RAM);
comm_bd->max_blk=511;
comm_bd->RAM_dsk=CAlloc(512*BLK_SIZE);
BlkDevAdd(comm_bd,,FALSE,TRUE);
)";
  start+=StockFile("Home/Supplemental/Sup1CodeScraps/Comm/CommTest.HC","B:/CommTest.HC.Z");
  probe.replace(pos,include.size(),R"(#include "B:/CommTest.HC.Z")");
  PrepareStockDVD(argv[1],argv[2],start+"\n"+probe+"\n");
  return 0;
} catch (const std::exception &error) {
  std::cerr<<error.what()<<'\n';
  return 1;
}
