#include "NativeKernelImage.hpp"

extern "C" uint8_t *KernelImageRead(const char *name,size_t *size,uint64_t *attr);
extern "C" uint64_t KernelImageWrite(const char *name,const uint8_t *body,
                                    uint64_t size,uint64_t date,uint64_t attr);
extern "C" void KernelImageFree(void *ptr);

extern "C" int64_t NativeKernelImageFileCpp(const char *elf,const char *output,
                                           void *heap)
{
  size_t input_size=0,size=0;
  auto *input=KernelImageRead(elf,&input_size,nullptr);
  int64_t status=NL_READ;
  uint8_t *image=nullptr;
  if (input)
    image=NativeKernelImageCpp(input,input_size,&size,&status,heap);
  if (image && !KernelImageWrite(output,image,size,0,0))
    status=NL_WRITE;
  KernelImageFree(image);
  KernelImageFree(input);
  return status;
}
