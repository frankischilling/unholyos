#pragma once

#include <windows.h>
#include <stdexcept>
#include <string_view>

// COM1 for Doc/Comm.HC and COM2 for host paste both use Workstation's
// local named-pipe server. Only one operation is outstanding at a time.
class CVMwarePipe
{
  HANDLE pipe=INVALID_HANDLE_VALUE;
  HANDLE ready=nullptr;

public:
  CVMwarePipe()=default;
  CVMwarePipe(const CVMwarePipe &)=delete;
  CVMwarePipe &operator=(const CVMwarePipe &)=delete;

  ~CVMwarePipe()
  {
    if (pipe!=INVALID_HANDLE_VALUE)
      CloseHandle(pipe);
    if (ready)
      CloseHandle(ready);
  }

  explicit operator bool() const { return pipe!=INVALID_HANDLE_VALUE; }

  void Open(const char *path)
  {
    if (!std::string_view(path).starts_with(R"(\\.\pipe\)"))
      throw std::runtime_error("Specify a local VMware named pipe");
    if (pipe!=INVALID_HANDLE_VALUE || ready)
      throw std::runtime_error("VMware pipe already opened");
    pipe=CreateFileA(path,GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_EXISTING,
                     FILE_FLAG_OVERLAPPED,nullptr);
    if (pipe==INVALID_HANDLE_VALUE)
      throw std::runtime_error("Could not open the VMware serial pipe");
    ready=CreateEventW(nullptr,TRUE,FALSE,nullptr);
    if (!ready)
      throw std::runtime_error("Could not create the VMware pipe event");
  }

  int Transfer(bool writing,void *data,int size,unsigned timeout)
  {
    OVERLAPPED op{};
    op.hEvent=ready;
    ResetEvent(ready);
    DWORD count=0;
    if (writing ? WriteFile(pipe,data,size,&count,&op)
                : ReadFile(pipe,data,size,&count,&op))
      return static_cast<int>(count);
    if (GetLastError()!=ERROR_IO_PENDING)
      throw std::runtime_error("VMware serial pipe disconnected");
    const auto wait=WaitForSingleObject(ready,timeout ? timeout : INFINITE);
    if (wait!=WAIT_OBJECT_0)
      CancelIoEx(pipe,&op);
    // Completion can win the race with cancellation. Return those bytes
    // and wait for the system to release the stack-based OVERLAPPED.
    if (!GetOverlappedResult(pipe,&op,&count,TRUE)) {
      if (wait==WAIT_TIMEOUT && GetLastError()==ERROR_OPERATION_ABORTED)
        return 0;
      throw std::runtime_error("VMware serial pipe disconnected");
    }
    return static_cast<int>(count);
  }
};
