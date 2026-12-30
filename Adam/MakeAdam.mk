ADAM_STARTUP_SOURCES := Adam/AExts.HC Adam/AMath.HC Adam/Training.HC Adam/AMem.HC Adam/TaskRep.HC Adam/AMathODE.HC Adam/Gr/GrInitA.HC Adam/Gr/Gr.HH Adam/Gr/GrExt.HC Adam/Gr/GrGlbls.HC
ADAM_STARTUP_SOURCES += Adam/Gr/GrTextBase.HC Adam/Gr/GrAsm.HC Adam/Gr/GrPalette.HC Adam/Gr/GrDC.HC Adam/Gr/GrInitB.HC Adam/Gr/GrMath.HC Adam/Gr/GrScrn.HC Adam/Gr/GrBitMap.HC
ADAM_STARTUP_SOURCES += Adam/Gr/GrPrimatives.HC Adam/Gr/GrComposites.HC Adam/Gr/SpriteNew.HC
ADAM_STARTUP_SOURCES += Adam/Gr/GrSpritePlot.HC Adam/Gr/SpriteMesh.HC Adam/Gr/SpriteBitMap.HC Adam/Gr/SpriteCode.HC
ADAM_STARTUP_SOURCES += Adam/Gr/SpriteSideBar.HC
ADAM_STARTUP_SOURCES += Adam/Gr/SpriteEd.HC
ADAM_STARTUP_SOURCES += Adam/Gr/SpriteMain.HC
ADAM_STARTUP_SOURCES += Adam/DolDoc/DocGr.HC
# Keep the original sources for help links and the original startup image.
ADAM_STARTUP_SOURCES += Adam/Gr/ScrnCast.HC Adam/Gr/GrEnd.HC Adam/ASnd.HC
AdamSourceArg = $(if $(filter $(ADAM_COMPRESSED),$(1)),--compress-at $(1).Z,--file-at $(1)) "$(ADAM_STARTUP_ROOT)$(1)"
ADAM_STARTUP_DOCS := Doc/TextBase.DD Doc/GRFiles.DD Doc/Transform.DD Doc/Sprite.DD Doc/Profiler.DD Doc/DolDoc.DD Doc/Ctrls.DD Doc/God.DD
