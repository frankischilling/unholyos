#include "../../Adam/DolDoc/DocSource.UHPP"
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {

constexpr uint32_t attr=0x12ABF700;
constexpr size_t capacity=256;
unsigned count;

void Check(bool ok,const char *msg)
{
  if (!ok)
    throw std::runtime_error(msg);
}

// Link the guest object. A cursor search must leave the same settings in
// each entry as drawing it, even when a token crosses an entry boundary.
void Entry(DocSource mode,CDocSettings &draw,CDocSettings &layout,std::string_view text,
           int color=-1)
{
  uint32_t out[capacity+2];
  auto n=text.size();
  Check(n<=capacity,"test string too long");
  out[n]=out[n+1]=0xDEADBEEF;
  DocSourceHighlight(mode,draw,text.data(),n,attr,out);
  DocSourceHighlight(mode,layout,text.data(),n,attr,nullptr);
  Check(!std::memcmp(&draw,&layout,sizeof(draw)),"layout changed the next entry's settings");
  Check(!out[n] && out[n+1]==0xDEADBEEF,"wrong output size");
  for (size_t i=0;i<n;i++) {
    Check(uint8_t(out[i])==uint8_t(text[i]),"source byte changed");
    Check((out[i]&0xFFFFF000)==(attr&0xFFFFF000),"lost background or offsets");
    if (color>=0)
      Check(int((out[i]>>8)&15)==color,"wrong token color");
  }
  count++;
}

void Samples(DocSource mode)
{
  CDocSettings draw{attr,-1,71,2,64,3,5,-7,3,0,0,4,11,7,9},layout=draw;
  if (mode==DocSource::Nasm) {
    Entry(mode,draw,layout,"mOv",BLUE);
    Entry(mode,draw,layout,"RAX",LTRED);
    Entry(mode,draw,layout,".loop",LTGRAY);
    Entry(mode,draw,layout,"%define",CYAN);
    Entry(mode,draw,layout,"\x60;\\\x60",BROWN);
    Entry(mode,draw,layout,"more\x60",BROWN);
    Entry(mode,draw,layout,"; '",GREEN);
  } else {
    Entry(mode,draw,layout,"#  define",CYAN);
    Entry(mode,draw,layout,"for",BLUE);
    Entry(mode,draw,layout,"U8",mode==DocSource::Cpp ? int(LTGRAY) : int(BLUE));
    Entry(mode,draw,layout,"1'000",LTPURPLE);
    Entry(mode,draw,layout,"u8'a'");
    Entry(mode,draw,layout,"/* '",GREEN);
    Entry(mode,draw,layout,"end */",GREEN);
    Entry(mode,draw,layout,"\"\\\"//",BROWN);
    Entry(mode,draw,layout,"\"",BROWN);
    Entry(mode,draw,layout,"// /*",GREEN);
  }
  Entry(mode,draw,layout,"\"'*/",GREEN);
  Check(draw.state==DOCSS_CPP_Z_COMMENT,"line comment ended too early");
}

void Fragments(DocSource mode,std::string_view text)
{
  for (auto state:{DOCSS_NORMAL,DOCSS_SINGLE_QUOTE,DOCSS_DBL_QUOTE,
                   DOCSS_COMMENT,DOCSS_CPP_Z_COMMENT}) {
    for (size_t i=0;i<=text.size();i++) {
      CDocSettings s{};
      s.state=state;
      if (state==DOCSS_SINGLE_QUOTE)
        s.comment_depth='\'';
      if (state==DOCSS_DBL_QUOTE)
        s.comment_depth=mode==DocSource::Nasm && (i&1) ? 96 : '"';
      auto layout=s;
      Entry(mode,s,layout,text.substr(0,i));
      Entry(mode,s,layout,text.substr(i));
    }
  }
}

} // namespace

int main()
{
  char bytes[capacity];
  constexpr std::string_view alphabet=".;_% 9#x/p3+4a'\"\\*\x60-$\t";
  for (auto mode:{DocSource::Cpp,DocSource::UnholyCPP,DocSource::Nasm}) {
    Samples(mode);
    for (unsigned i=0;i<capacity;i++) bytes[i]=char(i);
    Fragments(mode,{bytes,capacity});
    Fragments(mode,"1'000 u8'x' .0e+2'4 _0'foo' /* w */ #include \"p/\" // 3'4");
    Fragments(mode,"%macro 'v' $12.3\\\x60; %%v\x60 .label: ; \" '");
    unsigned seed=1;
    for (unsigned k=0;k<512;k++) {
      for (auto &b:bytes) {
        seed=seed*1664525+1013904223;
        b=alphabet[(seed>>16)%alphabet.size()];
      }
      Fragments(mode,{bytes,k%65});
    }
  }
  std::cout<<"Compared layout and display for "<<count<<" source entries.\n";
}
