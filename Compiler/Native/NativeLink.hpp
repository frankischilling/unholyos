#pragma once

#include <cstddef>
#include <cstdint>

enum CNativeLinkError : int64_t
{
  NL_OK, NL_HEADER, NL_SECTION, NL_SYMBOL, NL_BINDING, NL_RELOCATION,
  NL_OVERFLOW, NL_MEMORY, NL_READ, NL_WRITE
};

struct CNativeLinkObject
{
  const uint8_t *body;
  size_t size;
};

static_assert(sizeof(CNativeLinkObject)==16 && offsetof(CNativeLinkObject,size)==8);

constexpr size_t NATIVE_LINK_MAX_OBJECTS=512;

// The returned TOSB image belongs to the supplied data heap.
extern "C" uint8_t *NativeLinkCpp(const uint8_t *object,size_t object_size,
                                 const char *bindings,size_t bindings_size,
                                 size_t *size,int64_t *error,void *heap);
extern "C" uint8_t *NativeLinkObjectsCpp(const CNativeLinkObject *objects,size_t count,
                                        const char *bindings,size_t bindings_size,
                                        size_t *size,int64_t *error,void *heap);

// Link the raw production kernel objects according to Kernel/Kernel.ld.
extern "C" uint8_t *NativeKernelLinkCpp(const CNativeLinkObject *objects,size_t count,
                                       uint64_t stamp,size_t *size,int64_t *error,
                                       void *heap);
