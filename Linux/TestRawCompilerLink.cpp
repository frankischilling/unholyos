#include "../Compiler/Native/NativeLink.UHPP"
#include "BootMedia.hpp"

#include <cstdlib>
#include <iostream>
#include <memory>

extern "C" uint8_t *NativeLinkAlloc(size_t size,void *)
{
  return static_cast<uint8_t *>(std::calloc(1,size));
}

extern "C" void NativeLinkFree(void *ptr)
{
  std::free(ptr);
}

int main(int argc,char **argv)
{
  if (argc<7) return 2;
  try {
    namespace fs=std::filesystem;
    const auto root=fs::absolute(argv[1]).lexically_normal();
    const auto bindings=FileRead(argv[2]);
    std::vector<Bytes> inputs;
    std::vector<std::string> paths;
    for (int i=5;i<argc;i++) {
      const auto path=fs::absolute(argv[i]).lexically_normal().lexically_relative(root);
      const auto name=path.generic_string();
      if (path.empty() || path.is_absolute() || name.starts_with("../") ||
          name.find_first_of("\"\\\n\r")!=std::string::npos)
        throw std::runtime_error("Invalid raw compiler object path");
      paths.push_back("T:/Raw/"+name);
      inputs.push_back(FileRead(argv[i]));
    }
    std::vector<CNativeLinkObject> objects;
    for (const auto &input:inputs) objects.push_back({input.data(),input.size()});
    size_t size=0;
    int64_t error=-1;
    std::unique_ptr<uint8_t,decltype(&NativeLinkFree)> result(
        NativeLinkObjectsCpp(objects.data(),objects.size(),
            reinterpret_cast<const char *>(bindings.data()),bindings.size(),
            &size,&error,nullptr),NativeLinkFree);
    if (!result || error!=NL_OK)
      throw std::runtime_error("Raw compiler conversion failed: "+std::to_string(error));
    std::ofstream image(argv[3],std::ios::binary);
    image.write(reinterpret_cast<const char *>(result.get()),size);
    std::ofstream list(argv[4],std::ios::binary);
    list<<"#define RAW_OBJECT_COUNT "<<paths.size()<<"\nU0 RawPaths(U8 **paths)\n{\n";
    for (size_t i=0;i<paths.size();i++)
      list<<"  paths["<<i<<"]=\""<<paths[i]<<"\";\n";
    list<<"}\n";
    if (!image || !list) throw std::runtime_error("Cannot write raw compiler reference");
    std::cout<<"Converted "<<objects.size()<<" separate compiler objects: "<<size<<" bytes\n";
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n';
    return 1;
  }
}
