#include "NativeLink.hpp"

extern "C" uint8_t *NativeLinkRead(const char *name,size_t *size,uint64_t *attr);
extern "C" uint64_t NativeLinkWrite(const char *name,const uint8_t *body,
                                   uint64_t size,uint64_t date,uint64_t attr);
extern "C" void NativeLinkFree(void *ptr);

extern "C" int64_t NativeLinkFileCpp(const char *object,const char *bindings,
                                    const char *output,void *heap)
{
  size_t object_size=0,bindings_size=0,length=0;
  auto *obj=NativeLinkRead(object,&object_size,nullptr);
  auto *manifest=NativeLinkRead(bindings,&bindings_size,nullptr);
  int64_t status=NL_READ;
  uint8_t *image=nullptr;
  if (obj && manifest)
    image=NativeLinkCpp(obj,object_size,reinterpret_cast<char *>(manifest),
                       bindings_size,&length,&status,heap);
  if (image && !NativeLinkWrite(output,image,length,0,0))
    status=NL_WRITE;
  NativeLinkFree(image);
  NativeLinkFree(manifest);
  NativeLinkFree(obj);
  return status;
}
