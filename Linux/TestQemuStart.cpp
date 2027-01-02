#include "TestQemuStart.hpp"

using namespace std::literals;

static void StartCase(const std::filesystem::path &dir,const char *machine,
                      bool hosted,bool greeting,const char *message,int code,
                      std::string_view expected,bool recover=false,bool separate_tcg=false)
{
  // Record every launch, including one that exits without a greeting.
  const auto trace=dir/"launches";
  const auto log=dir/"stderr";
  std::ofstream(trace).close();
  auto [pid,sock]=StartMonitoredQemu(machine,log,[&](std::string_view selected) {
    std::ofstream record(trace,std::ios::app);
    if (selected=="pc,accel=kvm")
      record<<'K';
    else if (selected=="pc,accel=kvm:tcg")
      record<<'F';
    else if (selected=="pc,accel=tcg")
      record<<'T';
    else
      _exit(121);
    record.close();
    if (!record) _exit(122);
    if (recover && selected==(separate_tcg?"pc,accel=tcg":"pc,accel=kvm:tcg")) {
      if (write(STDOUT_FILENO,"QMP",3)!=3) _exit(123);
      _exit(0);
    }
    if (greeting && write(STDOUT_FILENO,"QMP",3)!=3) _exit(123);
    const auto text=std::string_view(message);
    if (write(STDERR_FILENO,text.data(),text.size())!=ssize_t(text.size())) _exit(124);
    _exit(code);
  },hosted,separate_tcg);
  int status;
  if (waitpid(pid,&status,0)!=pid || !WIFEXITED(status) || WEXITSTATUS(status)!=(recover?0:code))
    throw std::runtime_error("Wrong QEMU test child status");
  char reply[4]{};
  auto n=recv(sock,reply,sizeof(reply),MSG_WAITALL);
  close(sock);
  greeting|=recover;
  if (n!=(greeting?3:0) || (greeting && reply!="QMP"sv))
    throw std::runtime_error("Lost the QEMU greeting");
  std::string actual;
  std::ifstream(trace)>>actual;
  if (actual!=expected)
    throw std::runtime_error("Unexpected QEMU launch sequence "+actual);
}

int main() try
{
  char path[]="/tmp/unholyos-qemu-start-XXXXXX";
  if (!mkdtemp(path))
    throw std::runtime_error("Cannot reserve the launch test directory");
  const std::filesystem::path dir=path;
  constexpr auto both="pc,accel=kvm:tcg";
  constexpr auto denied="qemu-system-x86_64: failed to initialize kvm: Permission denied";
  StartCase(dir,both,true,true,"",0,"K");
  StartCase(dir,both,true,false,denied,1,"KF",true);
  StartCase(dir,both,true,false,denied,1,"KF");
  StartCase(dir,both,true,true,denied,1,"K");
  StartCase(dir,both,true,false,"qemu: invalid accelerator kvm",1,"KF");
  StartCase(dir,both,true,false,"Could not read boot media",1,"K");
  StartCase(dir,both,false,false,denied,1,"F");
  StartCase(dir,both,false,false,denied,1,"KT",true,true);
  StartCase(dir,both,true,true,"",0,"K",false,true);
  StartCase(dir,both,true,false,"Could not read boot media",1,"K",false,true);
  StartCase(dir,"pc,accel=kvm",true,false,denied,1,"K");
  StartCase(dir,"pc,accel=tcg",true,true,"",0,"T");
  std::filesystem::remove(dir/"stderr");
  std::filesystem::remove(dir/"launches");
  std::filesystem::remove(dir);
  std::cout<<"Verified QEMU startup, fallback and guest failure handling\n";
  return 0;
}
catch (const std::exception &e) {
  std::cerr<<e.what()<<'\n';
  return 1;
}
