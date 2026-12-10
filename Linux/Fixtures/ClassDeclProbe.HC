extern class CDeclForward;
#ifjit
CHashClass *decl_forward_first=HashFind("CDeclForward",Fs->hash_table,HTT_CLASS);
Bool decl_forward_link=decl_forward_first && decl_forward_first->src_link &&
      StrMatch("ClassDeclProbe.HC,1",decl_forward_first->src_link);
#endif
extern class CDeclForward;
#ifjit
CHashClass *decl_forward_last=HashFind("CDeclForward",Fs->hash_table,HTT_CLASS);
Bool decl_forward_distinct=decl_forward_last && decl_forward_first &&
      decl_forward_first!=decl_forward_last &&
      HashFind("CDeclForward",Fs->hash_table,HTT_CLASS,2)==decl_forward_first;
#endif
class CDeclForward
{
  U16i word
};
class CDeclParen (
  U8i prefix;
  union (U16i value,alias)
  U8i suffix
);

class CDeclFirst {I64i value;}
class CDeclSecond {U8i value;} decl_second,*decl_second_ptr;

U32i class CDeclScalar {U16i half[2];};

class CDeclLone {U16i word;}
#ifjit
"Class declaration widths %d %d %d\n",sizeof(CDeclFirst),
      sizeof(CDeclSecond),sizeof(CDeclLone);
#else
;
#endif

public I64i ClassDeclValues()
{
  class CDeclInner {U16i word;};
  CDeclInner inner;
  CDeclScalar scalar;
  CDeclParen paren;
  CDeclForward forward;
  inner.word=1234;
  scalar=0x002A0000;
  decl_second.value=17;
  decl_second_ptr=&decl_second;
  paren.alias=1234;
  forward.word=42;
  if (sizeof(CDeclParen)!=4 || offset(CDeclParen.value)!=1 ||
        offset(CDeclParen.suffix)!=3 || paren.value!=1234 ||
        sizeof(CDeclForward)!=2 || forward.word!=42)
    return -1;
#ifjit
  CHashClass *decl_forward_completed=HashFind("CDeclForward",Fs->hash_table,HTT_CLASS);
  "Class declaration records %d\n",decl_forward_link && decl_forward_distinct &&
      decl_forward_completed==decl_forward_last && decl_forward_completed->src_link &&
      StrMatch("ClassDeclProbe.HC,14",decl_forward_completed->src_link);
  "Class declaration values %d %d %d\n",decl_second_ptr->value,
        inner.word,scalar.half[1];
#endif
  if (sizeof(CDeclFirst)!=8 || sizeof(CDeclSecond)!=1 || sizeof(CDeclLone)!=2)
    return -1;
  return decl_second_ptr->value*1000000+inner.word*100+scalar.half[1];
}

#ifjit
ClassDeclValues;
#endif
