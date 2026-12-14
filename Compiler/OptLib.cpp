#include "CompilerA.hpp"

extern "C" CHashClass *OptClassFwd(CHashClass *type)
{
  while (type->fwd_class)
    type = type->fwd_class;
  return type;
}

bool OptBranch(CCodeCtrl &coc, uint32_t value, CICode branch, uint32_t target,
               unsigned depth,uint32_t line)
{
  if (depth == 512 || coc.failed)
    return false;
  // Adding a label or branch can move the node array.
  const auto node = coc.code[value];
  auto opposite = branch == IC_BR_ZERO ? IC_BR_NOT_ZERO : IC_BR_ZERO;
  if (node.code == IC_NOT)
    return OptBranch(coc, node.left, opposite, target, depth + 1,line);
  if (node.code == IC_AND_AND || node.code == IC_OR_OR) {
    // OptBrZero and OptBrNotZero turn the two IC_NOP1 slots from
    // PrsExpression2 into branches. Each keeps its original token line.
    const auto left_line=uint32_t(node.data);
    auto right_line=uint32_t(node.data>>32);
    if (!right_line)
      right_line=node.line_num;
    if ((node.code == IC_AND_AND) == (branch == IC_BR_ZERO))
      return OptBranch(coc, node.left, branch, target, depth + 1,left_line) &&
             OptBranch(coc, node.right, branch, target, depth + 1,right_line);
    auto done = coc.LabelNew();
    if (!OptBranch(coc, node.left, opposite, done, depth + 1,left_line) ||
        !OptBranch(coc, node.right, branch, target, depth + 1,right_line))
      return false;
    coc.Append(done);
    if (line)
      coc.code[done].line_num=line;
    return true;
  }
  coc.Append(branch, value, target);
  if (line && !coc.failed)
    coc.code[coc.last].line_num=line;
  return !coc.failed;
}

int64_t OptMVCompare(const void *a,const void *b)
{
  auto *mv1=static_cast<const COptMemberVar *>(a);
  auto *mv2=static_cast<const COptMemberVar *>(b);
  return mv2->score-mv1->score;
}
