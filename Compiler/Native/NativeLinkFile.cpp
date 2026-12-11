#include "NativeLink.hpp"

extern "C" uint8_t *NativeLinkRead(const char *name,size_t *size,uint64_t *attr);
extern "C" uint64_t NativeLinkWrite(const char *name,const uint8_t *body,
                                   uint64_t size,uint64_t date,uint64_t attr);
extern "C" void NativeLinkFree(void *ptr);
extern "C" uint8_t *NativeLinkAlloc(size_t size,void *heap);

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

static int64_t LinkFiles(const char *const *paths,size_t count,
                         const char *bindings,uint64_t stamp,const char *output,
                         void *heap,bool kernel)
{
  if (!paths || !count || count>NATIVE_LINK_MAX_OBJECTS ||
      (!kernel && !bindings) || !output || (kernel && count<2))
    return NL_HEADER;
  if (count==1)
    return paths[0]?NativeLinkFileCpp(paths[0],bindings,output,heap):NL_READ;
  auto *objects=reinterpret_cast<CNativeLinkObject *>(
      NativeLinkAlloc(count*sizeof(CNativeLinkObject),heap));
  if (!objects)
    return NL_MEMORY;
  size_t loaded=0,total=0;
  int64_t status=NL_READ;
  for (;loaded<count;loaded++) {
    auto &obj=objects[loaded];
    if (!paths[loaded])
      break;
    obj.body=NativeLinkRead(paths[loaded],&obj.size,nullptr);
    if (!obj.body)
      break;
    if (obj.size>=(uint64_t{1}<<31)-total) {
      status=NL_OVERFLOW;
      ++loaded;
      break;
    }
    total+=obj.size;
  }
  size_t bindings_size=0,length=0;
  uint8_t *manifest=nullptr,*image=nullptr;
  if (loaded==count && status!=NL_OVERFLOW) {
    if (kernel)
      image=NativeKernelLinkCpp(objects,count,stamp,&length,&status,heap);
    else {
      manifest=NativeLinkRead(bindings,&bindings_size,nullptr);
      if (manifest)
        image=NativeLinkObjectsCpp(objects,count,reinterpret_cast<char *>(manifest),
                                   bindings_size,&length,&status,heap);
    }
  }
  if (image && !NativeLinkWrite(output,image,length,0,0))
    status=NL_WRITE;
  NativeLinkFree(image);
  NativeLinkFree(manifest);
  while (loaded)
    NativeLinkFree(const_cast<uint8_t *>(objects[--loaded].body));
  NativeLinkFree(objects);
  return status;
}

extern "C" int64_t NativeLinkFilesCpp(const char *const *paths,size_t count,
                                     const char *bindings,const char *output,void *heap)
{
  return LinkFiles(paths,count,bindings,0,output,heap,false);
}

extern "C" int64_t NativeKernelLinkFilesCpp(const char *const *paths,size_t count,
                                           uint64_t stamp,const char *output,void *heap)
{
  return LinkFiles(paths,count,nullptr,stamp,output,heap,true);
}
