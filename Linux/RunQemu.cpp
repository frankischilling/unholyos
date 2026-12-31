#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

// Hosted runners can lose the per-user ACL when the first VM exits.
// Give only the runner UID access and keep QEMU itself unprivileged.
static void AllowKVM()
{
  struct stat device{};
  if (access("/dev/kvm",R_OK|W_OK)==0 || stat("/dev/kvm",&device) ||
      !S_ISCHR(device.st_mode))
    return;
  const auto acl="u:"+std::to_string(getuid())+":rw";
  const auto pid=fork();
  if (!pid) {
    execl("/usr/bin/sudo","sudo","-n","/usr/bin/setfacl","-m",acl.c_str(),
          "/dev/kvm",nullptr);
    _exit(127);
  }
  if (pid>0) {
    int status;
    pid_t done;
    do {
      done=waitpid(pid,&status,0);
    } while (done<0 && errno==EINTR);
    if (done==pid && WIFEXITED(status) && !WEXITSTATUS(status)) return;
  }
  std::fputs("KVM access unavailable. Keeping the requested QEMU fallback.\n",stderr);
}

// Ubuntu's QEMU searches absolute system paths even when its executable
// and firmware were unpacked together under a different prefix.
int main(int argc,char **argv)
{
  const char *root=std::getenv("QEMU_PREFIX");
  if (!root || !*root) {
    std::fputs("Missing QEMU_PREFIX\n",stderr);
    return 1;
  }
  const char *allow=std::getenv("CI_KVM_ACL");
  if (allow && std::string_view(allow)=="1")
    for (int i=1;i<argc;i++)
      if (std::string_view(argv[i])=="pc,accel=kvm" ||
          std::string_view(argv[i])=="pc,accel=kvm:tcg") {
        AllowKVM();
        break;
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
