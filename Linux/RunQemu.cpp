#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <unistd.h>

// Ubuntu's QEMU searches absolute system paths even when its executable
// and firmware were unpacked together under a different prefix.
int main(int argc,char **argv)
{
  const char *root=std::getenv("QEMU_PREFIX");
  if (!root || !*root) {
    std::fputs("Missing QEMU_PREFIX\n",stderr);
    return 1;
  }
  const std::string prefix=root;
  auto qemu=prefix+"/bin/qemu-system-x86_64";
  auto data=prefix+"/share/qemu";
  auto bios=prefix+"/share/seabios";
  auto ipxe=prefix+"/lib/ipxe/qemu";
  char search[]="-L";
  std::vector<char *> args={qemu.data(),search,data.data(),search,bios.data(),
                            search,ipxe.data()};
  args.insert(args.end(),argv+1,argv+argc);
  args.push_back(nullptr);
  execv(qemu.c_str(),args.data());
  std::perror(qemu.c_str());
  return 1;
}
