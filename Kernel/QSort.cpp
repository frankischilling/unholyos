#include "KernelB.hpp"

struct CSortPartition
{
  int64_t left, right;
};

template <typename Compare, typename Swap>
static CSortPartition QSortSplit(int64_t first, int64_t count,
                                 const Compare &compare, const Swap &swap)
{
  int64_t left = first, right = first + count - 1;
  do {
    while (compare(left) < 0)
      left++;
    while (compare(right) > 0)
      right--;
    if (left <= right)
      swap(left++, right--);
  } while (left <= right);
  return {left, right};
}

template <typename Partition>
static void QSortPartitions(int64_t first, int64_t count,
                            const Partition &partition)
{
  auto [left, right] = partition(first, count);
  int64_t lower = right + 1 - first, upper = first + count - left;
  if (1 < lower && lower < count)
    QSortPartitions(first, lower, partition);
  if (1 < upper && upper < count)
    QSortPartitions(left, upper, partition);
}

template <typename Compare>
static void QSortI64(int64_t *base, int64_t count, const Compare &compare)
{
  if (count <= 1)
    return;
  QSortPartitions(0, count, [&](int64_t first, int64_t length) {
    int64_t pivot = base[first + length / 2];
    return QSortSplit(
        first, length,
        [&](int64_t index) { return compare(base[index], pivot); },
        [&](int64_t left, int64_t right) {
          auto value = base[left];
          base[left] = base[right];
          base[right] = value;
        });
  });
}

extern "C" void QSortI64Cpp(int64_t *base, int64_t count, uintptr_t compare)
{
  QSortI64(base, count,
           [&](int64_t a, int64_t b) { return CallHolyC2(compare, a, b); });
}

void QSortI64Native(int64_t *base, int64_t count,
                    int64_t (*compare)(int64_t, int64_t))
{
  QSortI64(base, count, compare);
}

struct CSortCompare
{
  int64_t (*native)(const void *,const void *);
  uintptr_t holyc;

  int64_t operator()(const void *a,const void *b) const
  {
    if (native)
      return native(a,b);
    return CallHolyC2(holyc,reinterpret_cast<uintptr_t>(a),
                            reinterpret_cast<uintptr_t>(b));
  }
};

static void QSort2a(uint8_t *base,int64_t num,const CSortCompare &compare)
{
  constexpr size_t width=sizeof(uint64_t);
  uint64_t pivot;
  __builtin_memcpy(&pivot,base+num/2*width,width);
  auto [left,right]=QSortSplit(0,num,
      [&](int64_t i) { return compare(base+i*width,&pivot); },
      [&](int64_t l,int64_t r) {
        uint64_t a,b;
        __builtin_memcpy(&a,base+l*width,width);
        __builtin_memcpy(&b,base+r*width,width);
        __builtin_memcpy(base+l*width,&b,width);
        __builtin_memcpy(base+r*width,&a,width);
      });
  int64_t i=right+1;
  if (1<i && i<num)
    QSort2a(base,i,compare);
  i=num-left;
  if (1<i && i<num)
    QSort2a(base+left*width,i,compare);
}

template <size_t FixedWidth = 0>
static void QSort2b(uint8_t *base,int64_t num,size_t record_width,
                    const CSortCompare &compare,uint8_t *tmp)
{
  const size_t width=FixedWidth ? FixedWidth : record_width;
  const auto step=static_cast<int64_t>(width);
  int64_t left=0,right=(num-1)*step;
  auto *pivot=tmp+width;
  auto copy=[&](uint8_t *dst,const uint8_t *src) {
    if constexpr (FixedWidth)
      __builtin_memcpy(dst,src,FixedWidth);
    else
      MemCpy(dst,src,width);
  };
  copy(pivot,base+num/2*width);
  do {
    while (compare(base+left,pivot)<0)
      left+=step;
    while (compare(base+right,pivot)>0)
      right-=step;
    if (left<=right) {
      if (left!=right) {
        copy(tmp,base+right);
        copy(base+right,base+left);
        copy(base+left,tmp);
      }
      left+=step;
      right-=step;
    }
  } while (left<=right);
  int64_t i=1+right/step;
  if (1<i && i<num)
    QSort2b<FixedWidth>(base,i,width,compare,tmp);
  i=num-left/step;
  if (1<i && i<num)
    QSort2b<FixedWidth>(base+left,i,width,compare,tmp);
}

static void QSort(uint8_t *base,int64_t num,size_t width,
                  const CSortCompare &compare)
{
  if (num<=1 || !width || width>SIZE_MAX/2)
    return;
  if (width==sizeof(uint64_t))
    QSort2a(base,num,compare);
  else if (auto *tmp=MAlloc(2*width,MemTaskHeap(nullptr))) {
    if (width==sizeof(uint32_t))
      QSort2b<sizeof(uint32_t)>(base,num,width,compare,tmp);
    else
      QSort2b(base,num,width,compare,tmp);
    Free(tmp);
  }
}

void QSortNative(void *base, int64_t count, size_t width,
                 int64_t (*compare)(const void *, const void *))
{
  QSort(static_cast<uint8_t *>(base),count,width,{compare,0});
}

extern "C" void QSortCpp(uint8_t *base, int64_t count, size_t width,
                         uintptr_t compare)
{
  QSort(base,count,width,{nullptr,compare});
}
