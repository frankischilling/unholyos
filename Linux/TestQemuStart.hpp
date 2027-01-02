#pragma once

#include <cerrno>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <fcntl.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

// The runner can lose its KVM ACL between the launcher's access check
// and QEMU opening the device. A KVM initialization failure happens
// before QEMU sends its monitor greeting or runs any guest instructions.
inline bool KvmInitFailed(int sock,const std::filesystem::path &log)
{
  pollfd fd{sock,POLLIN,0};
  char first;
  if (poll(&fd,1,5000)<=0 || recv(sock,&first,1,MSG_PEEK|MSG_DONTWAIT)!=0)
    return false;
  std::ifstream errors(log);
  std::string line;
  while (std::getline(errors,line))
    if (line.find("failed to initialize kvm:")!=line.npos ||
        line.find("invalid accelerator kvm")!=line.npos) {
      std::cout<<"KVM initialization failed before QMP. Retrying with fallback.\n"
               <<line<<'\n'<<std::flush;
      return true;
    }
  return false;
}

inline bool HostedKvm()
{
  const char *acl=std::getenv("CI_KVM_ACL");
  struct stat device{};
  return acl && std::string_view(acl)=="1" && !stat("/dev/kvm",&device) &&
         S_ISCHR(device.st_mode);
}

inline std::pair<pid_t,int> StartMonitoredQemu(const char *machine,
    const std::filesystem::path &log,auto launch,bool hosted=HostedKvm(),
    bool separate_tcg=false)
{
  bool try_kvm=(hosted || separate_tcg) && std::string_view(machine)=="pc,accel=kvm:tcg";
  for (;;) {
    int fd[2];
    // A second guest must not inherit the first guest's QMP connection.
    if (socketpair(AF_UNIX,SOCK_STREAM|SOCK_CLOEXEC,0,fd)<0)
      throw std::runtime_error("Cannot open QEMU monitor socket");
    const pid_t pid=fork();
    if (!pid) {
      close(fd[0]);
      int err=open(log.c_str(),O_CREAT|O_WRONLY|O_TRUNC,0600);
      if (err<0 || dup2(fd[1],STDIN_FILENO)<0 ||
          dup2(fd[1],STDOUT_FILENO)<0 || dup2(err,STDERR_FILENO)<0)
        _exit(126);
      close(fd[1]);
      close(err);
      launch(try_kvm?"pc,accel=kvm":machine);
      _exit(127);
    }
    close(fd[1]);
    if (pid<0) {
      close(fd[0]);
      throw std::runtime_error("Cannot start QEMU");
    }
    if (!try_kvm || !KvmInitFailed(fd[0],log))
      return {pid,fd[0]};

    close(fd[0]);
    int status;
    pid_t done;
    do {
      done=waitpid(pid,&status,0);
    } while (done<0 && errno==EINTR);
    if (done!=pid || !WIFEXITED(status) || WEXITSTATUS(status)!=1)
      throw std::runtime_error("Unexpected QEMU exit before monitor greeting");
    // QEMU rejects -icount on KVM. Select TCG explicitly when the two
    // accelerators need different arguments. Otherwise RunQemu checks
    // the ACL again and QEMU can still use KVM if access has returned.
    if (separate_tcg)
      machine="pc,accel=tcg";
    try_kvm=false;
  }
}
