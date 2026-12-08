#include "CompilerA.hpp"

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
    switch (node.code) {
      case IC_JMP: case IC_RETURN_VAL:
        near_size=5;
        break;
      case IC_BR_ZERO: case IC_BR_NOT_ZERO:
        near_size=6;
        break;
      default:
        continue;
    }
    const uint32_t width=node.short_branch?2:near_size;
    if (node.elide_branch || node.branch_end<width ||
        node.branch_end>INT32_MAX || node.right>=count)
      continue;
    const auto &label=code[node.right];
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
