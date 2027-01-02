#pragma once

#include <memory>
#include <sys/stat.h>

// Read-only DVDs, one QEMU binary and a fresh directory per CI shard.
// Each test still has its own QEMU process, devices, logs and guest RAM.
struct CDesktopBoot
{
  fs::path state;
  bool resume=false,kvm=false;

  CDesktopBoot(const fs::path &media,std::string_view mode,std::string_view machine,
               bool debugcon,bool plain_dvd,bool terminal=false)
  {
    auto root=std::getenv("CI_DESKTOP_DIR");
    const auto *batch=std::getenv("CI_TERMINAL_DVD");
    kvm=machine=="pc,accel=kvm" || machine=="pc,accel=kvm:tcg";
    if (!root || !*root || !plain_dvd ||
        (terminal ? media.filename()!="unholyos-test.iso" && media.filename()!="unholyos.iso" &&
                    (!batch || media!=batch) :
         media.filename()!="unholyos.iso" && media.filename()!="unholyos-probes.iso") ||
        (!kvm && machine!="pc" && machine!="pc,accel=tcg"))
      return;
    // Bling skips a frame when the first 20 rows take more than 100 ms.
    for (auto prefix:{"--atapi-","--bling","--boot-","--distro-","--dvd-","--original-",
                      "--ostest-","--invalid-","--window-startup","--supplemental-boot"})
      if (mode.starts_with(prefix))
        return;

    struct stat info{};
    Check(stat(media.c_str(),&info)==0 && S_ISREG(info.st_mode),"Missing distribution DVD");
    std::ostringstream key;
    key<<(debugcon?"debug-":"plain-")<<(kvm?"kvm-":machine=="pc"?"default-":"tcg-")
       <<info.st_dev<<'-'<<info.st_ino<<'-'<<info.st_size<<'-'<<info.st_ctim.tv_sec
       <<'-'<<info.st_ctim.tv_nsec<<'-'<<info.st_mtim.tv_sec<<'-'<<info.st_mtim.tv_nsec;
    state=fs::path(root)/key.str();
    Check(state.is_absolute() && state.string().find_first_not_of(
            "/abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-")==std::string::npos,
          "Invalid desktop snapshot path");
    // Only the first process saves. Concurrent boots need not wait for it.
    if (!fs::create_directory(state)) {
      resume=fs::exists(state/"boot.log");
      if (!resume)
        state.clear();
    }
  }

  std::unique_ptr<CMonitor> Connect(auto launch,const char *accel,Clock::duration timeout)
  {
    for (;;) {
      auto vm=launch(resume);
      vm->ResetDeadline(timeout);
      const bool active_kvm=vm->Connect(accel);
      if (state.empty() || !kvm || active_kvm)
        return vm;
      // A kvm:tcg launch may fall back to TCG. Never read or publish
      // a KVM stream in that process. A deferred receiver needs a new
      // process to boot directly from the DVD.
      state.clear();
      if (!resume)
        return vm;
      resume=false;
    }
  }

  static void WaitStatus(CMonitor &vm,bool restore)
  {
    const auto until=Clock::now()+15s;
    while (Clock::now()<until) {
      if (!restore) {
        auto reply=vm.Command(R"({"execute":"query-migrate"})");
        Check(reply.find(R"("status": "failed")")==reply.npos &&
              reply.find(R"("status": "cancelled")")==reply.npos,reply.c_str());
        if (reply.find(R"("status": "completed")")==reply.npos) {
          std::this_thread::sleep_for(10ms);
          continue;
        }
      }
      auto status=vm.Command(R"({"execute":"query-status"})");
      // QEMU can report a completed stream before it switches the sender
      // from finish-migrate to postmigrate.
      const auto pending=restore?R"("status": "inmigrate")":R"("status": "finish-migrate")";
      if (status.find(pending)!=status.npos) {
        std::this_thread::sleep_for(10ms);
        continue;
      }
      auto expected=restore?R"("status": "paused")":R"("status": "postmigrate")";
      Check(status.find(expected)!=status.npos,
            ("Unexpected desktop snapshot state "+status).c_str());
      vm.Command(R"({"execute":"cont"})");
      return;
    }
    throw std::runtime_error("Desktop snapshot timed out");
  }

  std::string Boot(CMonitor &vm,const fs::path &serial,bool modules=false)
  {
    auto cold=[&] {
      return modules ? vm.WaitSerial(serial,BOOT_MARKER,0,30s,{},true) : vm.Boot(serial);
    };
    if (state.empty())
      return cold();

    const auto stream=(state/"memory.bin").string();
    const auto log=state/"boot.log";
    if (resume) {
      auto text=ReadText(log);
      Check(text.find(BOOT_MARKER)!=text.npos,"Missing desktop boot marker");
      vm.Command(R"({"execute":"migrate-incoming","arguments":{"uri":"file:)"+stream+"\"}}");
      WaitStatus(vm,true);
      std::cout<<"Restored desktop from "<<state<<'\n';
      return text;
    }

    auto text=cold();
    vm.Command(R"({"execute":"stop"})");
    vm.Command(R"({"execute":"migrate-set-parameters","arguments":{"max-bandwidth":2147483648}})");
    vm.Command(R"({"execute":"migrate","arguments":{"uri":"file:)"+stream+"\"}}");
    WaitStatus(vm,false);
    // Publish the original serial output only after the whole stream is ready.
    auto tmp=state/"boot.tmp";
    std::ofstream out(tmp);
    out<<text;
    out.close();
    Check(bool(out),"Could not save desktop boot log");
    fs::rename(tmp,log);
    std::cout<<"Saved desktop in "<<state<<'\n';
    return text;
  }
};

// Only terminal tests with the same drive, CPU and console can share a boot.
// Keep the startup probes and the first keyboard input on opposite sides
// of the save. The resumed VM runs its own desktop checks.
struct CTerminalBoot
{
  CDesktopBoot start;
  std::unique_ptr<CMonitor> monitor;
  fs::path serial;
  bool reference;

  CTerminalBoot(const char *qemu,const fs::path &media,const fs::path &dir,
                const char *accel,bool stock,CMonitorCPU cpu="1",
                const char *memory="512",bool interactive=true)
    :start(media,{},FrameMachine(accel),stock,
           interactive && !stock && std::string_view(memory)=="512" &&
           std::string_view(cpu.count)=="1" && std::string_view(cpu.model)=="qemu64",true),
     serial(dir/"serial.log"),reference(stock)
  {
    auto launch=[&](bool resume) {
      return std::make_unique<CMonitor>(qemu,media,dir,CMonitorMachine{FrameMachine(accel),resume},
                                        memory,false,fs::path{},false,stock,false,fs::path{},cpu);
    };
    monitor=start.Connect(launch,accel,30s);
  }

  std::string Boot(bool modules=false)
  {
    return reference ? std::string{} : start.Boot(*monitor,serial,modules);
  }
};
