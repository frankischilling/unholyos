// Private DVD input for TestEditedAdamSources. Save the native entry points
// that the sprite editors use before Adam publishes the source definitions.
I64 EditedAdapter(U8 *name)
{
  CHashExport *e=HashFind(name,Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (e) return e->val;
  return 0;
}

I64 (*edit_color)(U8 *s,Bool transparent,Bool dft)=EditedAdapter("PopUpColor");
I64 (*edit_lighting)(U8 *s)=EditedAdapter("PopUpColorLighting");
Bool (*edit_transform)(I64 *r)=EditedAdapter("PopUpTransform");
I64 (*edit_dither)(U8 *s)=EditedAdapter("PopUpColorDither");

#help_index "Graphics/Input"
public I64 PopUpColor(U8 *header=NULL,
    Bool allow_transparent=TRUE,Bool allow_dft=TRUE)
{
  return *header+10*allow_transparent+100*allow_dft;
}

public I64 PopUpColorLighting(U8 *header=NULL)
{
  return *header+200;
}

public Bool PopUpTransform(I64 *r)
{
  r[3]=55;
  return TRUE;
}

#define PU_SPACING 11
I64 edit_spacing=PU_SPACING;
U0 DrawIt(CTask *task,CDC *dc)
{
  if (task) dc->color=PU_SPACING;
}

I64 DitherColor2(U8 *header=NULL)
{
  return *header+300;
}

public I64 PopUpColorDither(U8 *header=NULL)
{
  return DitherColor2(header);
}
