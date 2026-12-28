#include "VMwareOnce.hpp"

static std::string Gallery(bool stock)
{
  std::string script;
  if (stock)
    for (const char *name:{"Paintings1.HC","Paintings2.HC"})
      script+=StockFile((std::string("Home/Supplemental/Sup1Blog/")+name).c_str(),
                        (std::string("B:/")+name).c_str());
  return script+Source("PaintingsMacro.HC");
}

static constexpr std::string_view gallery[]{
    "Gallery start",
    "Gallery keys 23027 2001 BDC148E9AEE06966",
    "Gallery edit 1 0 79894",
    "Gallery sort 2000 22000 94001",
    "Gallery done 1"};

static void ReadGallery(std::istream &in)
{
  std::string line;
  size_t pos=0;
  while (std::getline(in,line)) {
    if (!line.empty() && line.back()=='\r')
      line.pop_back();
    if (!line.starts_with("Gallery "))
      continue;
    if (pos==std::size(gallery) || line!=gallery[pos])
      throw std::runtime_error("Unexpected Paintings result "+line);
    pos++;
  }
  Check(in.eof() && pos==std::size(gallery),"Incomplete Paintings run");
}

static void TestGallery()
{
  auto read=[](int change,std::string_view value) {
    std::ostringstream data;
    data<<"Boot\n";
    for (int i=0;i<int(std::size(gallery));i++)
      data<<(i==change?value:gallery[i])<<"\r\n";
    if (change==int(std::size(gallery)))
      data<<value<<'\n';
    std::istringstream in(data.str());
    ReadGallery(in);
  };
  read(-1,"");
  int pos=0;
  for (auto value:{"","Gallery keys 23027 2001 BDC148E9AEE06965",
                   "Gallery edit 1 1 79894","Gallery sort 2000 22000 -1",
                   "Gallery done 0","Gallery start"}) {
    try {
      read(pos++,value);
    } catch (const std::runtime_error &) {
      continue;
    }
    throw std::runtime_error("Accepted invalid Paintings results");
  }
  std::cout<<"Checked Paintings input, cursor, output and completion records\n";
}

int main(int argc,char **argv)
try {
  const std::string_view mode=argc>1 ? argv[1] : "";
  if (mode=="prepare" && argc==5) {
    const fs::path dir=argv[4];
    Check(fs::create_directories(dir),"Choose a new directory for the Paintings test");
    WriteDVD(dir/"stock.iso",OnceDVD(argv[2],Gallery(true),true));
    WriteDVD(dir/"rewrite.iso",OnceDVD(argv[3],Gallery(false),false));
  } else if (mode=="compare" && argc==4) {
    for (int i=2;i<=3;i++) {
      std::ifstream in(argv[i]);
      Check(bool(in),"Cannot open the Paintings log");
      ReadGallery(in);
    }
    std::cout<<"Both guests matched 23027 key messages and 195895 saved bytes\n";
  } else if (mode=="test" && argc==2)
    TestGallery();
  else
    throw std::runtime_error("Expected prepare, compare or test");
  return 0;
} catch (const std::exception &e) {
  std::cerr<<e.what()<<'\n';
  return 1;
}
