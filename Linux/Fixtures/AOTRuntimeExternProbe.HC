extern U8 DrvTextAttrGet(U8 drv_let=0);
extern U8 DrvTextAttrGet(U8 drv_let=0);

public U8 RuntimeExternAnswer()
{
  return DrvTextAttrGet(':');
}
