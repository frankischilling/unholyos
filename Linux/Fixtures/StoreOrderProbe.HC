U0 StoreOrderProbe()
{
  I64 words[2],*p=words,post_inc,post_dec,pre_inc,rhs_inc;
  words[0]=11;
  words[1]=22;
  *p++=*p;
  post_inc=words[0];

  words[0]=11;
  words[1]=22;
  p=&words[1];
  *p--=*p;
  post_dec=words[1];

  words[0]=11;
  words[1]=22;
  p=words;
  *++p=*p;
  pre_inc=words[1];

  words[0]=11;
  words[1]=22;
  p=words;
  *p=*p++;
  rhs_inc=words[1];
  "Store order %d %d %d %d\n",post_inc,post_dec,pre_inc,rhs_inc;
}

StoreOrderProbe;
