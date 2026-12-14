#include "../Kernel/KernelB.hpp"
#include "CompilerA.hpp"
#include "Lex.hpp"

void LexBackupLastChar(CCmpCtrl &cc)
{
  auto *tmpf=cc.lex_include_stk;
  tmpf->buf_ptr=cc.cur_buf_ptr;
  tmpf->last_U16=(cc.flags&CCF_USE_LAST_U16) ? cc.last_U16 : 0;
  cc.flags&=~CCF_USE_LAST_U16;
}

void LexSavePosition(CCmpCtrl &cc,CLexFile &saved)
{
  saved=*cc.lex_include_stk;
  saved.buf_ptr=cc.cur_buf_ptr;
  saved.last_U16=cc.flags&CCF_USE_LAST_U16?cc.last_U16:0;
  saved.next=cc.lex_include_stk;
}

extern "C" void LexPushCpp(CCmpCtrl &cc)
{
  LexBackupLastChar(cc);
  if (cc.lex_include_stk->last_U16)
    cc.flags|=CCF_USE_LAST_U16;
  auto *tmpf=reinterpret_cast<CLexFile *>(
      MAlloc(sizeof(CLexFile),CurrentTask()->data_heap));
  if (!tmpf)
    RaiseHolyC(0x6D654D74754FULL); // OutMem
  MemCpy(tmpf,cc.lex_include_stk,sizeof(CLexFile));
  tmpf->next=cc.lex_prs_stk;
  cc.lex_prs_stk=tmpf;
}

void LexRestorePosition(CCmpCtrl &cc,const CLexFile &saved)
{
  auto *tmpf=&saved;
  cc.cur_buf_ptr=tmpf->buf_ptr;
  if ((cc.last_U16=tmpf->last_U16))
    cc.flags|=CCF_USE_LAST_U16;
  else
    cc.flags&=~CCF_USE_LAST_U16;
  // Keep the parent link and skip writes to words that already match.
  constexpr auto offset=offsetof(CLexFile,buf);
  static_assert((sizeof(CLexFile)-offset)%sizeof(uint64_t)==0);
  auto *dst=reinterpret_cast<uint8_t *>(cc.lex_include_stk);
  const auto *src=reinterpret_cast<const uint8_t *>(tmpf);
  for (size_t i=offset;i<sizeof(CLexFile);i+=sizeof(uint64_t)) {
    uint64_t old_word,word;
    __builtin_memcpy(&old_word,dst+i,sizeof(old_word));
    __builtin_memcpy(&word,src+i,sizeof(word));
    if (old_word!=word)
      __builtin_memcpy(dst+i,&word,sizeof(word));
  }
}

extern "C" void LexPopRestoreCpp(CCmpCtrl &cc)
{
  auto *tmpf=cc.lex_prs_stk;
  LexRestorePosition(cc,*tmpf);
  cc.lex_prs_stk=tmpf->next;
  Free(tmpf);
}

extern "C" void LexPopNoRestoreCpp(CCmpCtrl &cc)
{
  auto *tmpf=cc.lex_prs_stk;
  cc.lex_prs_stk=tmpf->next;
  Free(tmpf);
}

static int64_t LexExtStrNext(CCmpCtrl &cc, bool lex_next)
{
  if (lex_next || LexGetChar(cc)=='\\')
    return Lex(cc);
  cc.flags|=CCF_USE_LAST_U16;
  return TK_EOF;
}

char *LexExtStr(CCmpCtrl &cc, size_t &size, bool lex_next)
{
  auto *first = const_cast<char *>(cc.cur_str);
  size = cc.cur_str_len;
  cc.cur_str = nullptr;
  if (cc.token != TK_STR)
    return first;
  auto token=LexExtStrNext(cc,lex_next);
  if (token == TK_ERROR) {
    Free(first);
    return nullptr;
  }
  if (token != TK_STR)
    return first;

  CLexBuffer text;
  bool copied = text.Append(first, size - 1);
  Free(first);
  if (!copied)
    return nullptr;
  while (token == TK_STR) {
    if (!text.Append(cc.cur_str, cc.cur_str_len - 1))
      return nullptr;
    Free(const_cast<char *>(cc.cur_str));
    cc.cur_str = nullptr;
    if ((token=LexExtStrNext(cc,lex_next)) == TK_ERROR)
      return nullptr;
  }
  if (!text.Put(0))
    return nullptr;
  size = text.Size();
  return text.TakeString();
}

extern "C" char *LexExtStrCpp(CCmpCtrl &cc, int64_t *len, uint8_t lex_next)
{
  size_t size;
  auto *text=LexExtStr(cc,size,lex_next);
  if (len)
    *len=size;
  return text;
}

extern "C" uint64_t MemberMetaDataCpp(const char *name, CMemberLst *member)
{
  auto *meta = MemberMetaFindCpp(name, member);
  return meta ? meta->user_data : 0;
}

extern "C" CMemberLstMeta *MemberMetaFindCpp(const char *name, CMemberLst *member)
{
  if (member && name)
    for (auto *meta = member->meta; meta; meta = meta->next)
      if (!StrCmpCpp(reinterpret_cast<const uint8_t *>(meta->str),
                     reinterpret_cast<const uint8_t *>(name)))
        return meta;
  return nullptr;
}

CMemberLst *MemberFind(const char *name, CHashClass *cls)
{
  for (; cls; cls = cls->base_class)
    for (auto *member = cls->member_lst_and_root; member;) {
      auto cmp = StrCmpCpp(reinterpret_cast<const uint8_t *>(member->str),
                           reinterpret_cast<const uint8_t *>(name));
      if (!cmp) {
        ++member->use_cnt;
        return member;
      }
      member = cmp < 0 ? member->left : member->right;
    }
  return nullptr;
}

extern "C" CMemberLst *MemberFindCpp(const char *name, CHashClass *cls)
{
  return name ? MemberFind(name, cls) : nullptr;
}

bool MemberLstCmp(const CMemberLst *left, const CMemberLst *right, int64_t count)
{
  constexpr uint16_t defaults = MLF_DFT_AVAILABLE | MLF_STR_DFT_AVAILABLE;
  while (left && right && count--) {
    if (StrCmpCpp(reinterpret_cast<const uint8_t *>(left->str),
                 reinterpret_cast<const uint8_t *>(right->str)) ||
        left->member_class != right->member_class ||
        left->member_class_base != right->member_class_base)
      return false;
    if ((left->flags & defaults) != (right->flags & defaults))
      return false;
    if (left->flags & MLF_STR_DFT_AVAILABLE) {
      if (StrCmpCpp(reinterpret_cast<const uint8_t *>(left->dft_val),
                   reinterpret_cast<const uint8_t *>(right->dft_val)))
        return false;
    } else if ((left->flags & MLF_DFT_AVAILABLE) && left->dft_val != right->dft_val) {
      return false;
    }
    left = left->next;
    right = right->next;
  }
  return count < 0 || (!left && !right);
}

static void MemberLstDel(CMemberLst *member)
{
  while (member) {
    auto *next = member->next;
    Free(const_cast<char *>(member->str));
    LinkedLstDelCpp(member->dim.next);
    if (member->flags & MLF_STR_DFT_AVAILABLE)
      Free(reinterpret_cast<void *>(member->dft_val));
    if (member->flags & MLF_FUN) {
      auto *fun = member->fun_ptr - member->fun_ptr->cls.ptr_stars_cnt;
      HashDel(&fun->cls.sym.hash);
    }
    for (auto *meta = member->meta; meta;) {
      auto *following = meta->next;
      Free(const_cast<char *>(meta->str));
      if (meta->flags & MLMF_IS_STR)
        Free(reinterpret_cast<void *>(meta->user_data));
      Free(meta);
      meta = following;
    }
    Free(member);
    member = next;
  }
}

int64_t MemberLstSize(const CHashClass &cls)
{
  int64_t res=0;
  for (auto *member=cls.member_lst_and_root;member;member=member->next) {
    res+=MSize2(member->str)+LinkedLstSizeCpp(member->dim.next);
    if (member->flags&MLF_STR_DFT_AVAILABLE)
      res+=MSize2(reinterpret_cast<const void *>(member->dft_val));
    if (member->flags&MLF_FUN) {
      const auto *fun=member->fun_ptr-member->fun_ptr->cls.ptr_stars_cnt;
      res+=HashEntrySize2(fun->cls.sym.hash);
    }
    for (auto *meta=member->meta;meta;meta=meta->next) {
      res+=MSize2(meta->str);
      if (meta->flags&MLMF_IS_STR)
        res+=MSize2(reinterpret_cast<const void *>(meta->user_data));
      res+=MSize2(meta);
    }
    res+=MSize2(member);
  }
  return res;
}

void ClassMemberLstDel(CHashClass *cls)
{
  MemberLstDel(cls->member_lst_and_root);
  cls->size = 0;
  cls->last_in_member_lst =
      reinterpret_cast<CMemberLst *>(&cls->member_lst_and_root);
  cls->member_lst_and_root = nullptr;
  cls->member_class_base_root = nullptr;
  cls->member_cnt = 0;
  if (cls->sym.hash.type & HTT_FUN)
    reinterpret_cast<CHashFun *>(cls)->arg_cnt = 0;
}
