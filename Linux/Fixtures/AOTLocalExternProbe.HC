extern U8 DrvTextAttrGet(U8 drv_let=0);

public U8 LocalExternAnswer()
{
  return DrvTextAttrGet(':');
}

U8 DrvTextAttrGet(U8 drv_let=0)
{
  return drv_let+1;
}
