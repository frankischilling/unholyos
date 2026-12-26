// Build a self-contained comparison from the two catalog runs.
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace fs=std::filesystem;

static void Base64(std::ostream &out,const std::vector<uint8_t> &bytes)
{
  constexpr char alphabet[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  for (size_t i=0;i<bytes.size();i+=3) {
    unsigned n=bytes[i]<<16;
    if (i+1<bytes.size()) n|=bytes[i+1]<<8;
    if (i+2<bytes.size()) n|=bytes[i+2];
    out<<alphabet[n>>18]<<alphabet[(n>>12)&63]
       <<(i+1<bytes.size() ? alphabet[(n>>6)&63] : '=')
       <<(i+2<bytes.size() ? alphabet[n&63] : '=');
  }
}

// Keep the original PPMs beside the measurements. Embed quarter-size BMPs
// so the report also works without access to the QEMU output directory.
static void Thumbnail(std::ostream &out,const fs::path &path)
{
  std::ifstream image(path,std::ios::binary);
  std::string magic;
  int width,height,range;
  if (!(image>>magic>>width>>height>>range) || magic!="P6" || width!=640 ||
      height!=480 || range!=255 || image.get()!='\n')
    throw std::runtime_error("Invalid VGA frame "+path.string());
  constexpr size_t w=160,h=120;
  std::vector<uint8_t> bmp(54+w*h*3);
  auto put=[&](size_t p,uint32_t n) {
    for (int i=0;i<4;i++)
      bmp[p+i]=n>>(8*i);
  };
  bmp[0]='B';
  bmp[1]='M';
  put(2,bmp.size());
  put(10,54);
  put(14,40);
  put(18,w);
  put(22,h);
  put(26,1|(24<<16));
  std::array<uint8_t,640*4*3> lines{};
  for (size_t y=0;y<h;y++) {
    if (!image.read(reinterpret_cast<char *>(lines.data()),lines.size()))
      throw std::runtime_error("Incomplete VGA frame "+path.string());
    for (size_t x=0;x<w;x++)
      for (size_t c=0;c<3;c++) {
        unsigned sum=0;
        for (size_t j=0;j<4;j++)
          for (size_t i=0;i<4;i++)
            sum+=lines[(640*j+4*x+i)*3+2-c];
        bmp[54+((h-1-y)*w+x)*3+c]=(sum+8)/16;
      }
  }
  out<<"<img alt=\"VGA sample\" width=160 height=120 src=\"data:image/bmp;base64,";
  Base64(out,bmp);
  out<<"\">";
}

static bool Cell(std::ostream &out,fs::path dir,const std::string &source)
{
  dir/=fs::path(source).replace_extension();
  std::ifstream record(dir/"sample.tsv");
  std::string path,status;
  uint64_t changed,count;
  double elapsed;
  out<<"<td>";
  if (!(record>>path>>status>>changed>>count>>elapsed) || path!=source ||
      !(elapsed>0) || !count || status.find_first_not_of("abcdefghijklmnopqrstuvwxyz-")!=status.npos) {
    out<<"<strong>Missing sample</strong></td>";
    return false;
  }
  Thumbnail(out,dir/"first.ppm");
  Thumbnail(out,dir/"last.ppm");
  out<<"<div>"<<status<<" &middot; "<<changed<<" pixels changed</div>";
  if (status.find("returned")!=status.npos)
    out<<"Program returned";
  else if (status.find('-')!=status.npos)
    out<<"Program changed state";
  else {
    const double rate=count/elapsed;
    out<<"<b>"<<std::fixed<<std::setprecision(3)<<rate<<"</b> updates/s";
    if (rate<30)
      out<<" <span class=slow>Below 30</span>";
  }
  out<<"<div>"<<count<<" updates in "<<std::fixed<<std::setprecision(2)<<elapsed<<" s</div>";
  out<<"</td>";
  return true;
}

int main(int argc,char **argv)
try {
  const bool vmware=argc>=2 && std::string_view(argv[1])=="--vmware";
  const int folder=vmware ? 2 : 1;
  if (argc<folder+2)
    throw std::runtime_error("Usage: CatalogReport [--vmware] capture-directory source.HC ...");
  const auto host=vmware ? "VMware Workstation" : "KVM";
  const fs::path root=argv[folder];
  std::ofstream out(root/"index.html");
  out.exceptions(std::ios::badbit|std::ios::failbit);
  out<<R"(<!doctype html><html lang="en"><meta charset="utf-8">
<title>UnholyOS and TempleOS | )"<<host<<R"( catalog</title>
<style>
body{max-width:1100px;margin:auto;padding:24px;font:16px/1.5 system-ui;color:#162632}
p{max-width:80ch}table{width:100%;border-collapse:collapse}
th,td{text-align:left;padding:12px 6px;border-bottom:1px solid #aac3c6}
thead{position:sticky;top:0;background:#17394a;color:white}
img{margin-right:3px;border:1px solid #c6d1d5}b{color:#075749}strong{color:#a53618}
.slow{background:#fff1cb;color:#733c00;border-radius:4px;padding:2px 5px}
#filter:checked~table tbody tr:not(:has(.slow)){display:none}
</style><h1>UnholyOS and TempleOS on )"<<host<<R"(</h1>
<p>Each pair of images shows the start and end of a timed sample.
The rate counts window manager updates per )"<<(vmware ? "guest" : "host")<<R"( second. A program can
redraw the same frame or run its own loop between updates. Concurrent
VMs share CPU time. Use isolated runs for performance comparisons.</p>
<p><b>draw</b> means the task installed a drawing callback.
<b>settings</b> means it changed the saved task settings.
<b>screen</b> records the visible result without either signal.
Hyphenated labels show transitions. Pixel counts exclude the outer
16 pixels on each edge. The original programs are by Terry A. Davis.</p>
<p>The stock window period is 1001/30000 seconds, or about 29.97 updates/s.
The filter uses a strict 30 updates/s threshold. One extra update in a
three-second sample changes the result by about 0.33 updates/s.</p>
<input type=checkbox id=filter>
<label for=filter>Show only programs below 30 updates/s on either guest</label>
<table><thead><tr><th>Source<th>TempleOS<th>UnholyOS</tr></thead><tbody>
)";
  unsigned missing=0;
  for (int i=folder+1;i<argc;i++) {
    const std::string source=argv[i];
    if (source.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-./")!=source.npos ||
        source.starts_with('/') || source.find("..")!=source.npos)
      throw std::runtime_error("Invalid source path");
    out<<"<tr><th>"<<source<<"</th>";
    missing+=!Cell(out,root/"stock",source);
    missing+=!Cell(out,root/"unholy",source);
    out<<"</tr>\n";
  }
  out<<"</tbody></table></html>\n";
  out.close();
  std::cout<<argc-folder-1<<" programs, "<<missing<<" missing samples in "<<root/"index.html"<<'\n';
  return missing ? 1 : 0;
} catch (const std::exception &error) {
  std::cerr<<error.what()<<'\n';
  return 1;
}
