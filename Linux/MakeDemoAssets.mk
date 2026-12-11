# Original applications and demo payloads used by the distro and boot tests.
DISK_DEMOS := Demo/Dsk/SerializeTree.HC Demo/DolDoc/DemoDoc.DD
DISK_DEMOS += Demo/Dsk/BlkDevRep.HC Demo/Dsk/UnusedSpaceRep.HC
DISK_DEMOS += Demo/Dsk/DskRaw.HC Demo/Dsk/FPrintF.HC
GAME_DEMOS := Demo/Games/Digits.HC Demo/Games/Maze.HC Demo/Games/CharDemo.HC Demo/Games/TicTacToe.HC Demo/Games/RainDrops.HC Demo/Games/MassSpring.HC
GAME_DEMOS += Demo/Games/Collision.HC Demo/Games/Whap.HC
GAME_DEMOS += Demo/Games/CircleTrace.HC Demo/Templates/Game1.HC
GAME_DEMOS += Demo/Games/Halogen.HC Demo/Games/TheDead.HC
GAME_DEMOS += Demo/Games/BigGuns.HC Demo/Games/TreeCheckers.HC Demo/Games/FlapBat.HC
GAME_DEMOS += Demo/Games/DunGen.HC Demo/Games/CastleFrankenstein.HC Demo/Games/BlackDiamond.HC
GAME_DEMOS += Demo/Games/Talons.HC Demo/Games/FlatTops.HC Demo/Games/ZoneOut.HC
GAME_DEMOS += $(addprefix Demo/Games/,Varoom.HC Rocket.HC RocketScience.HC BattleLines.HC BomberGolf.HC RawHide.HC Squirt.HC Wenceslas.HC)
GAME_DEMOS += $(addprefix Demo/Games/Stadium/,Stadium.HC StadiumBG.GR StadiumGen.HC)
APP_FILES := $(addprefix Apps/Logic/,Load.HC Logic.HC Run.HC) $(addprefix Apps/TimeClock/,Load.HC Install.HC TimeClk.HC) \
	$(addprefix Apps/GrModels/,Run.HC Load.HC ManGen.HC BallGen.HC Models.HC)
APP_FILES += $(addprefix Apps/ToTheFront/,Load.HC Run.HC Install.HC TTFGlbls.HC TTFLib.HC TTFInit.HC TTFVis.HC TTFFire.HC TTFMove.HC TTFDraw.HC ToTheFront.HC AIs/Human.HC AIs/SimpleAI.HC)
APP_FILES += $(addprefix Apps/Span/,Install.HC Load.HC Run.HC Span.HH SpanDerive.HC SpanBridge.HC SpanNew.HC SpanMain.HC)
APP_FILES += $(addprefix Apps/KeepAway/,Load.HC Run.HC KeepAway.HC)
APP_FILES += $(addprefix Apps/Titanium/,Load.HC Run.HC Titanium.HC)
APP_FILES += $(addprefix Apps/X-Caliber/,Load.HC Run.HC XCCtrls.HC X-Caliber.HC)
CLASS_META_DEMO := Demo/ClassMeta.HC Demo/LastClass.HC
FORM_DEMOS := Demo/Dsk/DataBase.HC Demo/DolDoc/Form.HC $(POPUP_DEMO) Demo/DolDoc/ClickCallBack.HC
FORM_DEMOS += Demo/DolDoc/CursorMove.HC Demo/DolDoc/CallBack.HC
SOUND_DEMOS := Demo/Snd/OhGreat.HC Demo/Snd/ASCIIOrgan.HC Demo/Snd/MorseCode.HC Demo/Snd/WaterFowl.HC
DOC_BIN_DEMOS := Demo/Graphics/SpritePut.HC Demo/Graphics/SpritePutExt.HC
