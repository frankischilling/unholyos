#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <windows.h>
#include <fcntl.h>
#include <io.h>
#else
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include "../Kernel/SerialDev/HostPasteProtocol.UHPP"

#include <algorithm>
#include <charconv>
#include <cstdio>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {
using namespace HostPaste;

#ifdef _WIN32
using Socket=SOCKET;
constexpr Socket no_socket=INVALID_SOCKET;
void CloseSocket(Socket fd) { closesocket(fd); }
#else
using Socket=int;
constexpr Socket no_socket=-1;
void CloseSocket(Socket fd) { close(fd); }
#endif

class CChannel
{
  Socket fd=no_socket;
#ifdef _WIN32
  HANDLE pipe=INVALID_HANDLE_VALUE;
  HANDLE ready=nullptr;
  bool winsock=false;

  int PipeIO(bool writing,void *data,int size,unsigned timeout)
  {
    OVERLAPPED op{};
    op.hEvent=ready;
    ResetEvent(ready);
    DWORD count=0;
    if (writing ? WriteFile(pipe,data,size,&count,&op)
                : ReadFile(pipe,data,size,&count,&op))
      return count;
    if (GetLastError()!=ERROR_IO_PENDING)
      throw std::runtime_error("VMware paste pipe disconnected");
    if (WaitForSingleObject(ready,timeout ? timeout : INFINITE)!=WAIT_OBJECT_0) {
      CancelIoEx(pipe,&op);
      GetOverlappedResult(pipe,&op,&count,TRUE);
      return 0;
    }
    if (!GetOverlappedResult(pipe,&op,&count,FALSE))
      throw std::runtime_error("VMware paste pipe disconnected");
    return count;
  }
#endif

public:
  CChannel()=default;
  CChannel(const CChannel &)=delete;
  CChannel &operator=(const CChannel &)=delete;

  ~CChannel()
  {
    if (fd!=no_socket)
      CloseSocket(fd);
#ifdef _WIN32
    if (pipe!=INVALID_HANDLE_VALUE)
      CloseHandle(pipe);
    if (ready)
      CloseHandle(ready);
    if (winsock)
      WSACleanup();
#endif
  }

  void OpenTcp(std::string_view port)
  {
    unsigned number;
    auto [end,error]=std::from_chars(port.data(),port.data()+port.size(),number);
    if (error!=std::errc{} || end!=port.data()+port.size() || !number || number>65535)
      throw std::runtime_error("Specify a TCP port between 1 and 65535");
#ifdef _WIN32
    WSADATA info{};
    winsock=WSAStartup(MAKEWORD(2,2),&info)==0;
    if (!winsock)
      throw std::runtime_error("Could not start Winsock");
#endif
    fd=socket(AF_INET,SOCK_STREAM,0);
    sockaddr_in address{};
    address.sin_family=AF_INET;
    address.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    address.sin_port=htons(static_cast<uint16_t>(number));
    if (fd==no_socket ||
        connect(fd,reinterpret_cast<sockaddr *>(&address),sizeof(address))!=0)
      throw std::runtime_error("Could not connect to the QEMU paste port");
  }

#ifdef _WIN32
  void OpenPipe(const char *path)
  {
    if (!std::string_view(path).starts_with(R"(\\.\pipe\)"))
      throw std::runtime_error("Specify a local VMware named pipe");
    pipe=CreateFileA(path,GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_EXISTING,
                    FILE_FLAG_OVERLAPPED,nullptr);
    ready=CreateEventW(nullptr,TRUE,FALSE,nullptr);
    if (pipe==INVALID_HANDLE_VALUE || !ready)
      throw std::runtime_error("Could not open the VMware paste pipe");
  }
#endif

  int Read(unsigned timeout=0)
  {
    uint8_t ch;
#ifdef _WIN32
    if (pipe!=INVALID_HANDLE_VALUE)
      return PipeIO(false,&ch,1,timeout)==1 ? ch : -1;
#endif
    if (timeout) {
      fd_set fds;
      FD_ZERO(&fds);
      FD_SET(fd,&fds);
      timeval delay{long(timeout/1000),long(timeout%1000)*1000};
#ifdef _WIN32
      const auto result=select(0,&fds,nullptr,nullptr,&delay);
#else
      const auto result=select(fd+1,&fds,nullptr,nullptr,&delay);
#endif
      if (result==0)
        return -1;
      if (result<0)
        throw std::runtime_error("Could not read the QEMU paste port");
    }
    if (recv(fd,reinterpret_cast<char *>(&ch),1,0)!=1)
      throw std::runtime_error("QEMU paste port disconnected");
    return ch;
  }

  void Write(const char *bytes,size_t size)
  {
    while (size) {
#ifdef _WIN32
      const int count=pipe!=INVALID_HANDLE_VALUE
          ? PipeIO(true,const_cast<char *>(bytes),static_cast<int>(size),2000)
          : send(fd,bytes,static_cast<int>(size),0);
#else
      const auto count=send(fd,bytes,size,MSG_NOSIGNAL);
#endif
      if (count<=0)
        throw std::runtime_error("Could not write to the paste channel");
      bytes+=count;
      size-=count;
    }
  }
};

template<class Char>
std::string PasteText(std::basic_string_view<Char> input)
{
  std::string out;
  bool last_cr=false;
  for (unsigned ch:input) {
    const bool after_cr=last_cr;
    last_cr=ch=='\r';
    if (after_cr && ch=='\n')
      continue;
    if (last_cr)
      ch='\n';
    if (!TextByte(ch))
      throw std::runtime_error("Paste requires plain ASCII text");
    if (out.size()==max_size)
      throw std::runtime_error("Paste exceeds 1 MiB");
    out+=static_cast<char>(ch);
  }
  return out;
}

#ifdef _WIN32
std::string Clipboard()
{
  if (!OpenClipboard(nullptr))
    throw std::runtime_error("Windows clipboard is busy");
  struct CClose { ~CClose() { CloseClipboard(); } } close;
  const auto data=GetClipboardData(CF_UNICODETEXT);
  if (!data)
    throw std::runtime_error("The clipboard has no text");
  const auto *text=static_cast<const wchar_t *>(GlobalLock(data));
  if (!text)
    throw std::runtime_error("Could not read clipboard text");
  struct CUnlock {
    HGLOBAL handle;
    ~CUnlock() { GlobalUnlock(handle); }
  } unlock{data};
  const auto *end=text+GlobalSize(data)/sizeof(*text);
  const auto *last=std::find(text,end,L'\0');
  if (last==end)
    throw std::runtime_error("Clipboard text is not terminated");
  return PasteText(std::wstring_view(text,last));
}
#endif

std::string StdinText()
{
#ifdef _WIN32
  if (_setmode(_fileno(stdin),_O_BINARY)==-1)
    throw std::runtime_error("Could not open standard input in binary mode");
#endif
  std::string input;
  char ch;
  while (std::cin.get(ch)) {
    if (input.size()==max_size*2)
      throw std::runtime_error("Paste exceeds 1 MiB");
    input+=ch;
  }
  if (!std::cin.eof())
    throw std::runtime_error("Could not read standard input");
  return PasteText(std::string_view(input));
}

void WaitRequest(CChannel &channel,bool once)
{
  size_t matched=0;
  while (matched!=sizeof(request)) {
    auto ch=channel.Read(once ? 60000 : 0);
    if (ch<0)
      throw std::runtime_error("Timed out waiting for Ctrl+Shift+V in the guest");
    matched=ch==request[matched] ? matched+1 : size_t(ch==request[0]);
  }
}

bool Transfer(CChannel &channel,const std::string &text)
{
  const auto size=text.size();
  const bool extended=size>legacy_max_size;
  const auto prefix=extended ? extended_header : size;
  const char header[]{static_cast<char>(prefix),static_cast<char>(prefix>>8)};
  channel.Write(header,sizeof(header));
  if (extended) {
    if (channel.Read(2000)!=acknowledge)
      return false;
    const char length[]{static_cast<char>(size),static_cast<char>(size>>8),
                        static_cast<char>(size>>16),static_cast<char>(size>>24)};
    channel.Write(length,sizeof(length));
  }
  if (text.empty())
    return false;
  for (size_t offset=0;offset<text.size();offset+=block_size) {
    if (channel.Read(2000)!=acknowledge)
      return false;
    channel.Write(text.data()+offset,std::min(block_size,text.size()-offset));
  }
  return channel.Read(extended ? 30000 : 2000)==acknowledge;
}
}

int main(int argc,char **argv)
try {
  const bool once=argc==4 && std::string_view(argv[3])=="--stdin";
  if (argc!=3 && !once)
    throw std::runtime_error("Usage: HostPaste --tcp port or --pipe path [--stdin]");
  CChannel channel;
  const std::string_view endpoint=argv[1];
  if (endpoint=="--tcp")
    channel.OpenTcp(argv[2]);
#ifdef _WIN32
  else if (endpoint=="--pipe")
    channel.OpenPipe(argv[2]);
#endif
  else
    throw std::runtime_error("Unknown paste endpoint");
#ifndef _WIN32
  if (!once)
    throw std::runtime_error("On Linux, pipe clipboard text to HostPaste with --stdin");
#endif
  auto text=once ? StdinText() : std::string{};
  std::cout<<"Press Ctrl+Shift+V in the guest to paste.\n"<<std::flush;
  do {
    WaitRequest(channel,once);
#ifdef _WIN32
    if (!once) {
      try {
        text=Clipboard();
      } catch (const std::exception &error) {
        text.clear();
        std::cerr<<error.what()<<'\n';
      }
    }
#endif
    if (Transfer(channel,text))
      std::cout<<"Pasted "<<text.size()<<" bytes.\n"<<std::flush;
    else {
      std::cerr<<(text.empty() ? "No text to paste.\n" : "Guest did not accept the paste.\n");
      if (once)
        return 1;
    }
  } while (!once);
  return 0;
} catch (const std::exception &error) {
  std::cerr<<error.what()<<'\n';
  return 1;
}
