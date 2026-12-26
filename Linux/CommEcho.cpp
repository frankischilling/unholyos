// Windows counterpart of Terry A. Davis's supplemental Comm/TOSSocket.c.
// Workstation provides the server end of the local COM1 pipe.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "VMwarePipe.hpp"
#include <chrono>
#include <iostream>
#include <string>

static void Echo(CVMwarePipe &pipe,char &byte)
{
  // Allow one 8N1 frame at 9600 baud before raising the receive IRQ.
  Sleep(2);
  if (pipe.Transfer(true,&byte,1,2000)!=1)
    throw std::runtime_error("Timed out returning a byte to COM1");
}

static void CheckExample(CVMwarePipe &pipe)
{
  using namespace std::chrono;
  constexpr std::string_view sent="TestingTesting",done="\nComm echo DONE\n";
  const auto deadline=steady_clock::now()+seconds(90);
  std::string window;
  size_t returned=0;
  bool started=false;
  while (steady_clock::now()<deadline) {
    char byte;
    if (!pipe.Transfer(false,&byte,1,1000))
      continue;
    // Skip the native boot log and any partial message at connection time.
    if (!started) {
      window+=byte;
      if (window.ends_with(sent)) {
        window.clear();
        started=true;
      } else if (window.size()>=sent.size())
        window.erase(0,1);
    } else if (returned<sent.size()) {
      if (byte!=sent[returned])
        throw std::runtime_error("Unexpected byte after "+std::to_string(returned)+
                                 " characters of CommTest output");
      Echo(pipe,byte);
      ++returned;
    } else {
      window+=byte;
      if (window.ends_with(done)) {
        std::cout<<"CommTest sent four messages, printed both echoes and returned on key release\n";
        return;
      }
      if (window.size()>=done.size())
        window.erase(0,1);
    }
  }
  throw std::runtime_error("Timed out waiting for CommTest after echoing "+
                           std::to_string(returned)+" bytes");
}

int main(int argc,char **argv)
try {
  if (argc!=2 && !(argc==3 && std::string_view(argv[2])=="--test"))
    throw std::runtime_error(R"(Usage: CommEcho \\.\pipe\name [--test])");
  CVMwarePipe pipe;
  pipe.Open(argv[1]);
  if (argc==3)
    CheckExample(pipe);
  else {
    char byte;
    while (pipe.Transfer(false,&byte,1,0)==1) {
      Echo(pipe,byte);
      std::cout.put(byte).flush();
    }
  }
  return 0;
} catch (const std::exception &error) {
  std::cerr<<error.what()<<'\n';
  return 1;
}
