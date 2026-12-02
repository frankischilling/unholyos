#include "KernelB.hpp"

static_assert(sizeof(CHash)==24 && offsetof(CHash,next)==0 &&
              offsetof(CHash,str)==8 && offsetof(CHash,type)==16 &&
              offsetof(CHash,use_cnt)==20);
static_assert(sizeof(CHashTable)==32 && offsetof(CHashTable,next)==0 &&
              offsetof(CHashTable,mask)==8 && offsetof(CHashTable,body)==24);
static_assert(HTG_FLAGS_MASK==0xFF000000);

extern "C" CHash **HashBucketFindCpp(const char *name,CHashTable *table);
extern "C" CHash *HashSingleTableFindCpp(const char *name,CHashTable *table,
                                         uint32_t mask,uint64_t instance);
extern "C" CHash *HashFindCpp(const char *name,CHashTable *table,
                              uint32_t mask,uint64_t instance);
extern "C" void HashAddCpp(CHash *entry,CHashTable *table);

CHash *HashSingleTableFind(const char *name,CHashTable *table,uint32_t mask,
                           uint64_t instance)
{
  return HashSingleTableFindCpp(name,table,mask,instance);
}

CHash *HashFind(const char *name,CHashTable *table,uint32_t mask,uint64_t instance)
{
  return table ? HashFindCpp(name,table,mask,instance) : nullptr;
}

void HashAdd(CHash *entry,CHashTable *table)
{
  HashAddCpp(entry,table);
}

void HashRemove(CHash *entry, CHashTable *table)
{
  auto **link = HashBucketFindCpp(entry->str, table);
  uint64_t flags;
  asm volatile("pushfq; popq %0; cli" : "=r"(flags) : : "memory");
  while (*link && *link != entry)
    link = &(*link)->next;
  if (*link)
    *link = entry->next;
  asm volatile("pushq %0; popfq" : : "r"(flags) : "cc", "memory");
}
