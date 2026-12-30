#pragma once

#include <sys/un.h>

class CCommTestPeer
{
public:
  explicit CCommTestPeer(const std::string &path)
  {
    sockaddr_un address{};
    Check(path.size()<sizeof(address.sun_path),"Serial socket path is too long");
    address.sun_family=AF_UNIX;
    std::memcpy(address.sun_path,path.c_str(),path.size()+1);
    fd=socket(AF_UNIX,SOCK_STREAM|SOCK_CLOEXEC,0);
    Check(fd>=0,"Could not open the serial socket");
    if (connect(fd,reinterpret_cast<const sockaddr *>(&address),sizeof(address))) {
      close(fd);
      throw std::runtime_error("Could not connect to the QEMU serial port");
    }
  }

  ~CCommTestPeer() { close(fd); }
  CCommTestPeer(const CCommTestPeer &)=delete;
  CCommTestPeer &operator=(const CCommTestPeer &)=delete;

  void Expect(std::span<const uint8_t> bytes)
  {
    const auto deadline=Clock::now()+5s;
    while (!bytes.empty()) {
      const auto remaining=std::chrono::duration_cast<std::chrono::milliseconds>(
          deadline-Clock::now()).count();
      Check(remaining>0,"Timed out reading UART transmit bytes");
      pollfd ready{fd,POLLIN,0};
      const auto status=poll(&ready,1,remaining);
      if (status<0 && errno==EINTR)
        continue;
      Check(status>0 && (ready.revents&POLLIN),"UART transmit bytes did not arrive");
      std::array<uint8_t,32> buffer;
      const auto size=recv(fd,buffer.data(),std::min(bytes.size(),buffer.size()),0);
      if (size<0 && errno==EINTR)
        continue;
      Check(size>0,"Could not read the UART transmit stream");
      Check(std::equal(buffer.begin(),buffer.begin()+size,bytes.begin()),
            "UART transmitted different bytes");
      bytes=bytes.subspan(size);
    }
  }

  void Send(uint8_t byte)
  {
    Send({&byte,1});
  }

  void Send(std::span<const uint8_t> bytes)
  {
    while (!bytes.empty()) {
      const auto size=send(fd,bytes.data(),bytes.size(),MSG_NOSIGNAL|MSG_DONTWAIT);
      if (size<0 && errno==EINTR)
        continue;
      Check(size>0,"Could not send UART receive bytes");
      bytes=bytes.subspan(size);
    }
  }

private:
  int fd;
};

static bool CommMode(std::string_view mode)
{
  return mode=="--comm" || mode=="--comm-reference" ||
         mode=="--comm-example" || mode=="--comm-example-reference";
}

static void VerifyComm(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(90s);
  CCommTestPeer peer(test.vm.SerialSocketPath());
  test.cmd("WinMax;AutoComplete(0);");
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/CommProbe.HC"),true);
  else
    test.cmd(R"hc(ExeFile("T:/CommProbe.HC");)hc");
  test.wait_text("Comm init 7");
  test.cmd("CommProbeTransmit;");
  test.wait_text("Comm sent 1");
  constexpr uint8_t sent[]{0xA5,0,0xFF,0x80,'A','5','=','2','5','6'};
  peer.Expect(sent);

  for (auto byte : {0x00,0xC3,0xFF,0x31}) {
    peer.Send(byte);
    test.cmd("CommProbeReceive;");
    constexpr char hex[]="0123456789ABCDEF";
    const char value[]{hex[byte>>4],hex[byte&15],0};
    test.wait_text(std::string("Comm received ")+value);
  }
  test.cmd("CommProbeDone;");
  std::ofstream(test.dir/"comm-terminal.txt") <<
      test.visible(test.wait_text("Comm restored 1"));
  std::cout << "Original Comm.HC matched UART transmit, receive, and reinitialization\n";
}

// CommTest includes Doc/Comm itself. Use a fresh task and interrupt table.
static void VerifyCommExample(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(90s);
  CCommTestPeer peer(test.vm.SerialSocketPath());
  test.cmd("WinMax;AutoComplete(0);");
  if (test.reference)
    test.upload("Home/Supplemental/Sup1CodeScraps/Comm/CommTest.HC",true);
  else {
    constexpr std::string_view line=R"hc(ExeFile2("::/Home/Supplemental/Sup1CodeScraps/Comm/CommTest.HC.Z");)hc";
    test.type_command(line);
    test.wait_text(line);
    // Start reading as soon as Enter goes down. The example sends a
    // character every 10 ms and the normal key delay spans six bytes.
    test.key("ret",35ms,0ms);
  }
  // CommHndlr reads one interrupt cause per IRQ. After the last
  // transmit byte it writes 1 to the interrupt enable register.
  constexpr std::string_view echo="TestingTesting";
  size_t echoed=0;
  try {
    for (uint8_t byte:echo) {
      peer.Expect({&byte,1});
      std::this_thread::sleep_for(1042us); // One 8N1 frame at 9600 baud.
      const auto deadline=Clock::now()+5s;
      for (;;) {
        const auto ier=test.vm.Hmp("i /b 0x3f9");
        // A late host read can leave the previous echo pending even
        // though CommHndlr has disabled the transmit interrupt.
        const auto lsr=test.vm.Hmp("i /b 0x3fd");
        if (ier.find(" = 0x01")!=ier.npos && lsr.find(" = 0x60")!=lsr.npos)
          break;
        if ((ier.find(" = 0x01")==ier.npos && ier.find(" = 0x03")==ier.npos) ||
            Clock::now()>=deadline)
          throw std::runtime_error("COM1 did not return to idle: "+ier+lsr);
        std::this_thread::sleep_for(250us);
      }
      peer.Send(byte);
      echoed++;
    }
  } catch (const std::exception &error) {
    throw std::runtime_error(std::string(error.what())+" after "+std::to_string(echoed)+
                             " echoes\n"+test.visible(test.capture()));
  }
  test.wait_text(echo);
  test.key("q");
  test.cmd(R"("Comm returned %d\n",6*7;)");
  std::ofstream(test.dir/"comm-example.txt")<<test.visible(test.wait_text("Comm returned 42"));
  std::cout<<"CommTest.HC echoed two messages and returned on key release\n";
}
