#include "../../Adam/Gr/Gr.UHPP"
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <sys/mman.h>
#include <unistd.h>

namespace {

void Check(bool ok,const char *msg)
{
  if (!ok)
    throw std::runtime_error(msg);
}

// SpriteNew.HC reads through the NUL. A DolDoc attachment can end earlier.
// Put the first unavailable byte on an inaccessible page in both cases.
size_t TextRecords(uint8_t *end,size_t page)
{
  constexpr size_t base=sizeof(CSpritePtStr);
  int64_t sizes[SPT_TYPES_NUM];
  std::copy_n(sprite_elem_base_sizes,SPT_TYPES_NUM,sizes);
  sprite_source_sizes=sizes;
  size_t records=0;
  for (unsigned type:{SPT_TEXT,SPT_TEXT_BOX,SPT_TEXT_DIAMOND}) {
    for (unsigned selected:{0U,unsigned(SPF_SEL)}) {
      for (size_t bytes=0;bytes<=page;bytes++) {
        auto *elem=end-bytes;
        if (bytes)
          *elem=type|selected;
        Check(!SpriteElemSize(elem,bytes),"Accepted text without its terminating byte");
        if (bytes>base) {
          end[-1]=0;
          Check(SpriteElemSize(elem,bytes)==bytes,"Lost the last byte of a text attachment");
          Check(SpriteRecordStep(elem)==int64_t(bytes),"Wrong step in a packed sprite");
          sizes[type]+=3;
          Check(SpriteRecordStep(elem)==int64_t(bytes+3),"Ignored Adam's live size table");
          sizes[type]-=3;
          end[-1]=0xFE;
          elem[base]=0;
          Check(SpriteElemSize(elem,bytes)==base+1 && SpriteRecordStep(elem)==int64_t(base+1),
                "An empty label consumed the following record");
          elem[base]=0xFF;
        }
        records++;
      }
    }
  }
  sprite_source_sizes=nullptr;
  return records;
}

}

int main()
try {
  const auto bytes=sysconf(_SC_PAGESIZE);
  Check(bytes>0,"No system page size");
  const auto page=size_t(bytes);
  auto *area=static_cast<uint8_t *>(mmap(nullptr,page*2,PROT_READ|PROT_WRITE,
                                        MAP_PRIVATE|MAP_ANONYMOUS,-1,0));
  Check(area!=MAP_FAILED && !mprotect(area+page,page,PROT_NONE),"Could not guard the sprite");
  std::fill_n(area,page,0xC0);
  auto records=TextRecords(area+page,page);
  Check(!munmap(area,page*2),"Could not release the sprite pages");
  std::cout<<"Verified "<<records<<" sprite text boundaries\n";
  return 0;
} catch (const std::exception &e) {
  std::cerr<<e.what()<<'\n';
  return 1;
}
