#pragma once

#include "TestQemuStart.hpp"

#include <bit>
#include <charconv>
#include <cstdlib>
#include <cstring>
#include <tuple>
#include <unordered_map>

inline void WriteQemuDiskFault(const fs::path &path, const char *event,
                               uint64_t sector,bool once,const char *iotype=nullptr,
                               unsigned errors=1)
{
  std::ofstream config(path);
  for (unsigned i=0;i<errors;i++) {
    config << "[inject-error]\n"
           << "event = \"" << event << "\"\n"
           << "errno = \"" << EIO << "\"\n"
           << "sector = \"" << sector << "\"\n"
           << "once = \"" << (once ? "on" : "off") << "\"\n";
    if (iotype)
      config << "iotype = \"" << iotype << "\"\n";
  }
  config.close();
  Check(bool(config), "Could not write ATA fault configuration");
}

struct CMonitorMachine
{
  const char *name;
  bool incoming,instruction_clock;
  bool install_io_uring=false;
  CMonitorMachine(const char *machine,bool restore=false,bool count=false)
    : name(machine),incoming(restore),instruction_clock(count) {}

  void SelectInstallIO()
  {
    const auto *enabled=std::getenv("CI_INSTALL_IO_URING");
    install_io_uring=enabled && std::string_view(enabled)=="1";
  }
};

struct CMonitorCPU
{
  const char *count,*model;

  CMonitorCPU(const char *n,const char *name="qemu64")
    : count(n),model(name) {}
};

class CMonitor
{
  class CQemuSockets
  {
  public:
    explicit CQemuSockets(bool enabled)
    {
      if (!enabled)
        return;
      char name[]="/tmp/unholyos-qemu-XXXXXX";
      if (!mkdtemp(name))
        throw std::runtime_error("Cannot reserve the QEMU socket directory");
      directory=name;
      gdb=directory+"/gdb";
      uart=directory+"/uart";
      paste=directory+"/paste";
    }

    ~CQemuSockets()
    {
      if (!directory.empty()) {
        unlink(gdb.c_str());
        unlink(uart.c_str());
        unlink(paste.c_str());
        rmdir(directory.c_str());
      }
    }

    std::string gdb;
    std::string uart;
    std::string paste;
  private:
    std::string directory;
  };

public:
  const bool optical_errors;

  static CMonitor EmptyPrimaryDVD(const char *qemu,const fs::path &iso,const fs::path &dir)
  {
    return CMonitor(qemu,iso,dir,"pc","512",false,{},false,true,false,{},"1",{},
                    false,false,true);
  }

  static CMonitor ATAUnits(const char *qemu,const fs::path &iso,const fs::path &dir,
                           const fs::path &master,const fs::path &slave,bool reference)
  {
    return CMonitor(qemu,iso,dir,"pc","512",false,master,true,reference,false,{},"1",{},
                    false,false,false,{},slave);
  }

  static CMonitor BootHD(const char *qemu,const fs::path &disk,const fs::path &dir,
                         const fs::path &floppy,const char *machine)
  {
    return CMonitor(qemu,{},dir,machine,"512",false,disk,false,false,false,{},"1",{},
                    false,false,false,floppy);
  }

  CMonitor(const char *qemu, const fs::path &iso, const fs::path &dir,
           CMonitorMachine requested, const char *memory, bool secondary_slave,
           const fs::path &disk={}, bool persistent_disk=false, bool debugcon=false,
           bool allow_reboot=false, const fs::path &disk_fault={},
           CMonitorCPU cpu="1", const fs::path &optical_fault={},
           bool serial_socket=false, bool paste_socket=false,bool empty_primary=false,
           const fs::path &floppy={},const fs::path &primary_slave={})
      : optical_errors(!optical_fault.empty()),sockets(debugcon || serial_socket || paste_socket),
        log(dir/"qemu.log"),deadline(Clock::now()+30s)
  {
    std::string image = iso.empty() ? std::string{} : fs::absolute(iso).string();
    std::string optical = optical_fault.empty()
                              ? image
                              : "blkdebug:" + fs::absolute(optical_fault).string() + ':' + image;
    std::string drive = "file=";
    for (char ch : optical) {
      drive += ch;
      if (ch == ',')
        drive += ch;
    }
    drive += secondary_slave ? ",if=ide,index=3,media=cdrom"
                             : ",if=ide,index=2,media=cdrom";
    if (!optical_fault.empty())
      drive += ",format=raw,rerror=report";
    const auto *optical_option = optical_fault.empty() ? "-cdrom" : "-drive";
    const auto *optical_value = optical_fault.empty() ? image.c_str() : drive.c_str();
    std::string menu;
    if (!floppy.empty()) {
      Check(iso.empty() && !disk.empty() && !debugcon,"Menu boot needs an IDE disk");
      menu="file=";
      for (char ch:fs::absolute(floppy).string()) {
        menu+=ch;
        if (ch==',') menu+=ch;
      }
      menu+=",if=floppy,index=0,format=raw,readonly=on";
    }
    std::string ata="file=";
    if (empty_primary) {
      Check(disk.empty() && !iso.empty() && debugcon,"Conflicting primary IDE test media");
      ata="if=ide,index=0,media=cdrom";
    } else if (!disk.empty()) {
      auto image_path = fs::absolute(disk).string();
      if (!disk_fault.empty())
        image_path = "blkdebug:" + fs::absolute(disk_fault).string() + ':' + image_path;
      for (char ch:image_path) {
        ata+=ch;
        if (ch==',') ata+=ch;
      }
      ata+=",if=ide,index=0,format=raw,snapshot=";
      ata+=persistent_disk?"off":"on";
      if (requested.install_io_uring) {
        Check(persistent_disk && disk_fault.empty(),"Expected a writable install disk");
        ata+=",aio=io_uring";
        std::cout<<"Installer disk uses io_uring\n";
      }
      if (!disk_fault.empty())
        ata += ",rerror=report,werror=report";
    }
    std::string slave;
    if (!primary_slave.empty()) {
      Check(!disk.empty() && !iso.empty() && persistent_disk && !allow_reboot,
            "The IDE pair needs two scratch disks and a boot DVD");
      slave="file=";
      for (char ch:fs::absolute(primary_slave).string()) {
        slave+=ch;
        if (ch==',') slave+=ch;
      }
      slave+=",if=ide,index=1,format=raw,snapshot=off";
    }
    const char *slave_option=slave.empty()?nullptr:"-drive";
    const auto serial_log = (dir / "serial.log").string();
    std::string serial = "file:" + serial_log;
    if (serial_socket) {
      serial = "unix:" + sockets.uart + ",server=on,wait=off,logfile=";
      for (char ch : serial_log) {
        serial += ch;
        if (ch == ',')
          serial += ch;
      }
    }
    std::string debug = "file:" + (dir / "debugcon.bin").string();
    std::string gdb_server = "unix:" + sockets.gdb + ",server=on,wait=off";
    std::string paste_server = "unix:" + sockets.paste + ",server=on,wait=off";
    if (requested.instruction_clock)
      Check(!requested.incoming && !iso.empty() && disk.empty() && !paste_socket &&
            !empty_primary && !allow_reboot && std::string_view(cpu.count)=="1",
            "Instruction clock requires a cold single-CPU DVD boot");
    const char *no_reboot = allow_reboot ? nullptr : "-no-reboot";

    auto launch=[&](const char *machine) {
      // Keep the guest RTC running through host wall-clock corrections.
      constexpr auto rtc = "clock=rt";
      const bool count=requested.instruction_clock && std::string_view(machine)!="pc,accel=kvm";
      const char *option=requested.incoming?"-incoming":count?"-icount":nullptr;
      const char *value=requested.incoming?"defer":"shift=2,sleep=off";
      if (iso.empty() && !disk.empty()) {
        if (!menu.empty()) {
          execlp(qemu,qemu,"-machine",machine,"-cpu",cpu.model,"-smp",cpu.count,"-m",memory,
                 "-rtc",rtc,"-boot","a","-drive",menu.c_str(),"-drive",ata.c_str(),
                 "-display","none","-monitor","none","-serial",serial.c_str(),
                 "-qmp","stdio",no_reboot,static_cast<char *>(nullptr));
          _exit(127);
        }
        if (debugcon) {
          execlp(qemu, qemu, "-machine", machine, "-cpu", cpu.model, "-smp",
                 cpu.count, "-m", memory, "-rtc", rtc, "-boot", "c", "-drive",
                 ata.c_str(), "-display", "none", "-monitor", "none", "-serial",
                 serial.c_str(), "-qmp", "stdio", "-debugcon", debug.c_str(),
                 "-gdb", gdb_server.c_str(), no_reboot,
                 static_cast<char *>(nullptr));
          _exit(127);
        }
        execlp(qemu,qemu,"-machine",machine,"-cpu",cpu.model,"-smp",cpu.count,"-m",memory,
               "-rtc",rtc,"-boot","c","-drive",ata.c_str(),"-display","none","-monitor",
               "none","-serial",serial.c_str(),"-qmp","stdio",no_reboot,
               static_cast<char *>(nullptr));
        _exit(127);
      }
      if (debugcon && (!disk.empty() || empty_primary)) {
        execlp(qemu, qemu, "-machine", machine, "-cpu", cpu.model, "-smp", cpu.count, "-m", memory,
               "-rtc", rtc, "-boot", "d", optical_option, optical_value, "-drive", ata.c_str(),
               "-display", "none", "-monitor", "none", "-serial", serial.c_str(),
               "-qmp", "stdio", "-debugcon", debug.c_str(), "-gdb",
               gdb_server.c_str(), no_reboot,slave_option,slave.c_str(),
               static_cast<char *>(nullptr));
        _exit(127);
      }
      if (debugcon)
        execlp(qemu, qemu, "-machine", machine, "-cpu", cpu.model, "-smp", cpu.count, "-m", memory,
               "-rtc", rtc, "-boot", "d", optical_option, optical_value, "-display", "none",
               "-monitor", "none", "-serial", serial.c_str(), "-qmp",
               "stdio", "-debugcon", debug.c_str(), "-gdb",
               gdb_server.c_str(), no_reboot, option, value,
               static_cast<char *>(nullptr));
      if (!disk.empty()) {
        execlp(qemu,qemu,"-machine",machine,"-cpu",cpu.model,"-smp",cpu.count,"-m",memory,
               "-rtc",rtc,"-boot","d",optical_option,optical_value,"-drive",ata.c_str(),
               "-display","none","-monitor","none","-serial",serial.c_str(),
               "-qmp","stdio",no_reboot,slave_option,slave.c_str(),static_cast<char *>(nullptr));
        _exit(127);
      }
      if (paste_socket) {
        execlp(qemu,qemu,"-machine",machine,"-cpu",cpu.model,"-smp",cpu.count,"-m",memory,
               "-rtc",rtc,"-boot","d",optical_option,optical_value,"-display","none",
               "-monitor","none","-serial",serial.c_str(),"-serial",paste_server.c_str(),
               "-qmp","stdio",no_reboot,static_cast<char *>(nullptr));
        _exit(127);
      }
      execlp(qemu, qemu, "-machine", machine, "-cpu", cpu.model, "-smp", cpu.count, "-m", memory,
             "-rtc", rtc, "-boot", "d", secondary_slave ? "-drive" : optical_option,
             secondary_slave ? drive.c_str() : optical_value, "-display",
             "none", "-monitor", "none", "-serial", serial.c_str(), "-qmp",
             "stdio", no_reboot, option, value, static_cast<char *>(nullptr));
      _exit(127);
    };
    std::tie(pid,sock)=StartMonitoredQemu(requested.name,log,launch,HostedKvm(),
                                         requested.instruction_clock);
  }

  CMonitor(const CMonitor &) = delete;
  CMonitor &operator=(const CMonitor &) = delete;

  const std::string &GdbSocketPath() const { return sockets.gdb; }
  const std::string &SerialSocketPath() const { return sockets.uart; }
  const std::string &PasteSocketPath() const { return sockets.paste; }

  ~CMonitor()
  {
    close(sock);
    if (pid > 0) {
      kill(pid, SIGKILL);
      while (waitpid(pid, nullptr, 0) < 0 && errno == EINTR) {
      }
    }
  }

  void CheckRunning(const char *message)
  {
    if (pid>0 && waitpid(pid,nullptr,WNOHANG)!=pid)
      return;
    pid=-1;
    throw std::runtime_error(message);
  }

  bool KvmEnabled()
  {
    const auto reply=Command(R"({"execute":"query-kvm"})");
    if (reply.find(R"("enabled": true)")!=std::string::npos)
      return true;
    Check(reply.find(R"("enabled": false)")!=std::string::npos,
          "QEMU did not report the active accelerator");
    return false;
  }

  // Return true only when the monitor confirms KVM.
  bool Connect(const char *accel=nullptr)
  {
    Check(Receive().find("\"QMP\"") != std::string::npos,
          "Missing QEMU monitor greeting");
    Command(R"({"execute":"qmp_capabilities"})");
    if (!accel) return false;
    const bool kvm=KvmEnabled();
    const auto *active=kvm?"kvm":"tcg";
    const std::string_view choice=accel;
    Check(choice=="kvm:tcg" || choice==active,
          "QEMU did not confirm the requested frame accelerator");
    std::cout<<"Frame accelerator "<<active<<" confirmed by QEMU\n";
    if (!kvm && choice=="kvm:tcg") {
      const bool available=access("/dev/kvm",R_OK|W_OK)==0;
      std::cout<<"KVM fallback, /dev/kvm accessible="<<available<<"\n"
               <<ReadText(log).substr(0,384)<<'\n';
    }
    return kvm;
  }

  std::string WaitSerial(const fs::path &serial, std::string_view marker,
                         size_t offset = 0,Clock::duration module_timeout = 0s,
                         std::string_view alternate = {},bool source_checks=false)
  {
    std::string output;
    auto until=module_timeout==0s?deadline:std::min(deadline,Clock::now()+module_timeout);
    const std::string_view success=source_checks?".HC, checks 0x0000000000000001\r\n":
                                                  ".BIN.Z, checks 0x0000000000000001\r\n";
    size_t last_module=0;
    while (Clock::now() < until) {
      output = ReadText(serial);
      const auto bytes=output.size();
      output.erase(0, offset);
      if (output.find(marker) != std::string::npos ||
          (!alternate.empty() && output.find(alternate)!=std::string::npos))
        return output;
      // Some discs run several source programs or modules before kernel entry.
      // Only a new success can renew the wait, up to the overall limit.
      if (module_timeout!=0s) {
        auto pos=output.rfind(success);
        if (pos!=output.npos && pos>last_module) {
          last_module=pos;
          until=std::min(deadline,Clock::now()+module_timeout);
        }
      }
      if (marker == BOOT_MARKER &&
          output.find("UnholyOS: Original StartOS.HC failed") !=
              std::string::npos)
        throw std::runtime_error(output);
      if (output.find(BOOT_MARKER) != std::string::npos)
        throw std::runtime_error("Guest finished before " + std::string(marker));
      CheckRunning("QEMU stopped before kernel entry");
      // The UART appends to a regular file. Notice a reply promptly without
      // copying the log on each poll. Recheck the process and log every 50 ms
      // even if the file disappears or gets replaced at the same size.
      const auto retry=std::min(until,Clock::now()+50ms);
      for (auto delay=2ms;Clock::now()<retry;delay=std::min(12ms,delay*2)) {
        std::this_thread::sleep_until(std::min(retry,Clock::now()+delay));
        std::error_code ec;
        if (fs::file_size(serial,ec)!=bytes || ec)
          break;
      }
    }
    std::string error = "Timed out waiting for " + std::string(marker);
    constexpr auto prefix = "UnholyOS: executing "sv;
    const auto pos = output.rfind(prefix);
    if (pos != output.npos) {
      auto path = output.substr(pos + prefix.size(), 128);
      path.erase(std::find_if(path.begin(), path.end(), [](unsigned char ch) {
        return ch < ' ' || ch > '~';
      }), path.end());
      if (!path.empty())
        error += " (last program started: " + path + ")";
    } else if (const auto last=output.rfind("UnholyOS: ");last!=output.npos) {
      auto line=output.substr(last,128);
      line.erase(std::find_if(line.begin(),line.end(),[](unsigned char ch) {
        return ch<' ' || ch>'~';
      }),line.end());
      error+=" (last serial message: "+line+")";
    }
    throw std::runtime_error(error);
  }

  std::string Boot(const fs::path &serial, size_t offset = 0)
  {
    return WaitSerial(serial, BOOT_MARKER, offset);
  }

  std::string WaitGuestReset()
  {
    while (guest_reset.empty())
      Receive();
    return std::exchange(guest_reset, {});
  }

  uint64_t TerminalKeyboard();

  void ResetDeadline(Clock::duration timeout)
  {
    deadline = Clock::now() + timeout;
  }

  // Only the stopped boot checks use this cache. Limit bulk reads to whole
  // blocks of E820 RAM so a pointer near a device never triggers extra I/O.
  void CacheStoppedRAM(const fs::path &dir,uint64_t base,uint64_t size)
  {
    if (size>=block_size && base<=UINT64_MAX-size) {
      dump=dir/"stopped-ram.bin";
      ram.emplace_back(base,base+size-block_size);
    }
  }

  void DropStoppedRAM()
  {
    ram.clear();
    blocks.clear();
  }

  bool ReadStoppedRAM(uint64_t addr,std::span<uint64_t> values)
  {
    if (ram.empty() || values.size_bytes()>UINT64_MAX-addr)
      return false;
    auto bytes=std::as_writable_bytes(values);
    while (!bytes.empty()) {
      const auto base=addr&~(block_size-1);
      const auto *block=StoppedBlock(base);
      if (!block)
        return false;
      const auto count=std::min<uint64_t>(bytes.size(),block_size-(addr-base));
      std::memcpy(bytes.data(),block->data()+(addr-base),count);
      bytes=bytes.subspan(count);
      addr+=count;
    }
    if constexpr (std::endian::native!=std::endian::little)
      for (auto &value:values)
        value=ReadLE(std::bit_cast<std::array<uint8_t,8>>(value),0,8);
    return true;
  }

  void Quit()
  {
    Command(R"({"execute":"quit"})");
    for (unsigned attempt=0;attempt<200;attempt++) {
      int status=0;
      if (waitpid(pid,&status,WNOHANG)==pid) {
        pid=-1;
        Check(WIFEXITED(status) && WEXITSTATUS(status)==0,"QEMU quit failed");
        return;
      }
      std::this_thread::sleep_for(10ms);
    }
    throw std::runtime_error("QEMU did not exit after quit");
  }

  std::string Hmp(const std::string &command)
  {
    return Command(
        R"({"execute":"human-monitor-command","arguments":{"command-line":")" +
        command + R"("}})");
  }

  std::string Command(std::string request)
  {
    request += '\n';
    size_t sent = 0;
    while (sent < request.size()) {
      ssize_t count = send(sock, request.data() + sent, request.size() - sent,
                           MSG_NOSIGNAL);
      if (count < 0 && errno == EINTR)
        continue;
      Check(count > 0, "Cannot send QEMU monitor command");
      sent += static_cast<size_t>(count);
    }

    for (;;) {
      std::string response = Receive();
      if (response.find("\"error\"") != std::string::npos)
        throw std::runtime_error(response);
      if (response.find("\"return\"") != std::string::npos)
        return response;
    }
  }

private:
  std::string Receive()
  {
    for (;;) {
      size_t end = buffer.find('\n');
      if (end != std::string::npos) {
        std::string line = buffer.substr(0, end);
        buffer.erase(0, end + 1);
        if (line.find("\"event\": \"RESET\"") != std::string::npos) {
          terminal_kbd=0;
          if (line.find("\"guest-reset\"") != std::string::npos)
            guest_reset = line;
        }
        return line;
      }

      auto left =
          std::chrono::ceil<std::chrono::milliseconds>(deadline - Clock::now());
      Check(left > 0ms, "QEMU monitor timed out");
      pollfd input{sock, POLLIN, 0};
      int status = poll(&input, 1, static_cast<int>(left.count()));
      if (status < 0 && errno == EINTR)
        continue;
      Check(status > 0, "QEMU monitor timed out");
      char data[4096];
      ssize_t count = recv(sock, data, sizeof(data), 0);
      if (count < 0 && errno == EINTR)
        continue;
      Check(count > 0, "QEMU closed the monitor connection");
      buffer.append(data, count);
    }
  }

  const Bytes *StoppedBlock(uint64_t base)
  {
    auto block=blocks.find(base);
    if (block==blocks.end()) {
      if (blocks.size()>=1024 ||
          std::none_of(ram.begin(),ram.end(),[base](auto range) {
            return range.first<=base && base<=range.second;
          }))
        return nullptr;
      Command(R"({"execute":"pmemsave","arguments":{"val":)"+
              std::to_string(base)+R"(,"size":)"+std::to_string(block_size)+
              R"(,"filename":")"+dump.string()+R"("}})");
      auto bytes=FileRead(dump);
      Check(bytes.size()==block_size,"Incomplete stopped guest RAM block");
      block=blocks.emplace(base,std::move(bytes)).first;
    }
    return &block->second;
  }

  CQemuSockets sockets;
  static constexpr uint64_t block_size=64*1024;
  fs::path dump;
  std::vector<std::pair<uint64_t,uint64_t>> ram;
  std::unordered_map<uint64_t,Bytes> blocks;
  const fs::path log;
  Clock::time_point deadline;
  uint64_t terminal_kbd=0;
  std::string buffer, guest_reset;
  pid_t pid;
  int sock;
};

// Only tests that opt in select a PC accelerator. Keep a missing variable
// distinct from an explicit request for software emulation.
inline const char *FrameMachine(const char *accel)
{
  if (!accel) return "pc";
  const std::string_view choice=accel;
  if (choice=="kvm:tcg") return "pc,accel=kvm:tcg";
  Check(choice=="tcg" || choice=="kvm","FRAME_ACCEL must be tcg, kvm or kvm:tcg");
  return choice=="kvm" ? "pc,accel=kvm" : "pc,accel=tcg";
}

template <size_t Count>
inline std::array<uint64_t, Count> ReadPhysical(CMonitor &vm, uint64_t addr,
                                                char width = 'g')
{
  std::array<uint64_t, Count> values;
  if (width=='g' && vm.ReadStoppedRAM(addr,values))
    return values;
  std::ostringstream command;
  command << "xp /" << Count << width << "x 0x" << std::hex << addr;
  const std::string reply = vm.Hmp(command.str());
  size_t pos = 0, count = 0;
  while ((pos = reply.find("0x", pos)) != std::string::npos) {
    pos += 2;
    const auto end = std::min(reply.find_first_not_of("0123456789abcdef", pos),
                              reply.size());
    if (pos == end)
      continue;
    Check(count < Count, "QEMU physical memory read overflow");
    const auto token = std::from_chars(reply.data() + pos, reply.data() + end,
                                       values[count], 16);
    Check(token.ec == std::errc{}, "Invalid QEMU physical memory value");
    pos = end;
    count++;
  }
  Check(count == Count, "QEMU physical memory read failed");
  return values;
}
