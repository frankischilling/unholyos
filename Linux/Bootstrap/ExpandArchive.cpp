#include "../../Kernel/Compress.UHPP"
#include "../BootMedia.hpp"

#include <iostream>
#include <limits>

int main(int argc,char **argv)
{
  if (argc!=3) {
    std::cerr<<"Usage: ExpandArchive input.Z output\n";
    return 2;
  }
  try {
    const auto packed=FileRead(argv[1]);
    CArcCompress arc{};
    if (!ArcReadHeader(packed.data(),packed.size(),arc) ||
        arc.expanded_size>std::numeric_limits<std::streamsize>::max() ||
        arc.expanded_size>Bytes{}.max_size())
      throw std::runtime_error("Invalid archive header");
    Bytes expanded(static_cast<size_t>(arc.expanded_size));
    CArcDecodeCtrl ctrl{};
    if (!ArcExpandBuf(packed.data(),packed.size(),expanded.data(),expanded.size(),&ctrl))
      throw std::runtime_error("Invalid archive payload");
    std::ofstream out(argv[2],std::ios::binary|std::ios::trunc);
    out.write(reinterpret_cast<const char *>(expanded.data()),
              static_cast<std::streamsize>(expanded.size()));
    out.close();
    if (!out)
      throw std::runtime_error("Cannot write expanded archive");
  } catch (const std::exception &error) {
    std::cerr<<argv[1]<<": "<<error.what()<<'\n';
    return 1;
  }
}
