#pragma once

#include "../Kernel/KernelB.hpp"

class CLexBuffer
{
public:
  CLexBuffer() = default;
  CLexBuffer(const CLexBuffer &) = delete;
  CLexBuffer &operator=(const CLexBuffer &) = delete;

  ~CLexBuffer()
  {
    Free(data);
  }

  bool Append(const void *bytes, size_t count)
  {
    if (!count)
      return true;
    if (count > SIZE_MAX - size)
      return false;
    if (size + count > capacity) {
      size_t next = capacity ? capacity : STR_LEN;
      while (next < size + count) {
        if (next > SIZE_MAX / 2)
          return false;
        next *= 2;
      }
      auto *larger =
          reinterpret_cast<char *>(MAlloc(next, CurrentTask()->data_heap));
      if (!larger)
        return false;
      MemCpy(larger, data, size);
      Free(data);
      data = larger;
      capacity = next;
    }
    MemCpy(data + size, bytes, count);
    size += count;
    return true;
  }

  bool Put(char ch)
  {
    return Append(&ch, 1);
  }

  char *Data() const
  {
    return data;
  }

  size_t Size() const
  {
    return size;
  }

  void Clear()
  {
    size = 0;
  }

  char *TakeString()
  {
    if (size != capacity) {
      auto *result =
          reinterpret_cast<char *>(MAlloc(size, CurrentTask()->data_heap));
      if (result)
        MemCpy(result, data, size);
      return result;
    }
    auto *result = data;
    data = nullptr;
    size = capacity = 0;
    return result;
  }

private:
  char *data = nullptr;
  size_t size = 0, capacity = 0;
};
