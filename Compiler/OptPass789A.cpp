#include "CompilerB.hpp"

// The reference's OptPass789A repeats code layout until sizes stop
// shrinking. The emitter records offsets and this pass selects smaller
// encodings for the next layout.
bool OptPass789A(CIntermediateCode *code,uint32_t count)
{
  bool opaque_locations=false;
  for (uint32_t i=0;i<count && !opaque_locations;i++)
    switch (code[i].code) {
      case IC_ASM:
      case IC_ASM_ADDR:
      case IC_GET_LABEL:
        // Assembly can contain alignment and location-dependent fixups.
        opaque_locations=true;
        break;
      default:
        break;
    }

  bool changed=false;
  for (uint32_t i=0;i<count;i++) {
    auto &node=code[i];
    uint32_t near_size;
    auto label_index=node.right;
    switch (node.code) {
      case IC_JMP: case IC_RETURN_VAL:
        near_size=5;
        break;
      case IC_SWITCH:
        label_index=reinterpret_cast<const CSwitchTable *>(node.data)->dft;
        near_size=6;
        break;
      case IC_BR_ZERO: case IC_BR_NOT_ZERO:
        near_size=6;
        break;
      default:
        continue;
    }
    const uint32_t width=node.short_branch?2:near_size;
    if (node.elide_branch || node.branch_end<width ||
        node.branch_end>INT32_MAX || label_index>=count)
      continue;
    const auto &label=code[label_index];
    if (label.code!=IC_LABEL || label.data>INT32_MAX)
      continue;

    const auto end=static_cast<int64_t>(node.branch_end);
    const auto target=static_cast<int64_t>(label.data);
    // IC_JMP in OptPass789A.HC becomes a NOP when its target follows it.
    // A terminal return leaves all preceding assembly offsets in place.
    const bool tail_return=node.code==IC_RETURN_VAL && node.next==node.right &&
                           label.next==NO_IC;
    if (near_size==5 && target==end && (!opaque_locations || tail_return)) {
      node.elide_branch=true;
      changed=true;
      continue;
    }
    if (opaque_locations || node.short_branch)
      continue;
    auto disp=target-end;
    if (target<end) {
      if (target>end-near_size)
        continue; // A label cannot be inside the branch instruction.
      // A backward target does not move when this branch shrinks.
      disp+=near_size-2;
    }
    // A forward target and the branch end both move by the same amount.
    // Shortening other branches between the two can only reduce distance.
    if (disp>=INT8_MIN && disp<=INT8_MAX) {
      node.short_branch=true;
      changed=true;
    }
  }
  return changed;
}

static uint32_t SwitchFlags(const CSwitchTable &sw,const CIntermediateCode *code)
{
  const auto begin=code[sw.begin].data;
  int64_t lo=INT64_MAX,hi=INT64_MIN;
  for (uint32_t i=0;i<sw.range;i++) {
    auto delta=int64_t(code[sw.Targets()[i]].data)-int64_t(begin);
    if (delta<lo) lo=delta;
    if (delta>hi) hi=delta;
  }
  if (lo>=INT8_MIN && hi<=INT8_MAX) return CMF_I8_JMP_TABLE;
  if (lo>=0 && hi<=UINT8_MAX) return CMF_U8_JMP_TABLE;
  if (lo>=INT16_MIN && hi<=INT16_MAX) return CMF_I16_JMP_TABLE;
  if (lo>=0 && hi<=UINT16_MAX) return CMF_U16_JMP_TABLE;
  return 0;
}

bool COCMiscLayout(CCodeCtrl &coc,size_t &end,bool reserve_wide)
{
  if (!coc.has_misc_data)
    return true;
  for (uint32_t i=0;i<coc.Count();i++) {
    auto &node=coc.code[i];
    size_t bytes;
    if (node.code==IC_STR_CONST) {
      node.right=end;
      bytes=node.left;
    } else if (node.code==IC_SWITCH || node.code==IC_NOBOUND_SWITCH) {
      auto &sw=*reinterpret_cast<CSwitchTable *>(node.data);
      sw.addr=end;
      // A second JIT layout can change padding inside aligned assembly.
      sw.flags=reserve_wide ? 0 : SwitchFlags(sw,coc.code);
      bytes=sw.range*sw.Width();
    } else
      continue;
    if (bytes>INT32_MAX-end)
      return false;
    end+=bytes;
  }
  return true;
}

bool COCMiscEmit(const CCodeCtrl &coc,uint8_t *buf,CAOT *aot)
{
  if (!coc.has_misc_data)
    return true;
  for (uint32_t i=0;i<coc.Count();i++) {
    const auto &node=coc.code[i];
    if (node.code==IC_STR_CONST)
      MemCpy(buf+node.right,reinterpret_cast<const void *>(node.data),node.left);
    else if (node.code==IC_SWITCH || node.code==IC_NOBOUND_SWITCH) {
      const auto &sw=*reinterpret_cast<const CSwitchTable *>(node.data);
      auto *ptr=buf+sw.addr;
      const auto width=sw.Width();
      const auto base=sw.flags ? 0-coc.code[sw.begin].data :
                               (aot?aot->size:reinterpret_cast<uintptr_t>(buf));
      for (uint32_t j=0;j<sw.range;j++) {
        if (aot && !sw.flags &&
            !AOTRelAdd(*aot,aot->size+(ptr-buf),nullptr,nullptr,IET_ABS_ADDR))
          return false;
        auto value=base+coc.code[sw.Targets()[j]].data;
        for (unsigned k=0;k<width;k++)
          *ptr++=value>>(8*k);
      }
    }
  }
  return true;
}
