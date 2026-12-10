# Makefile for SpeedTest: N501 vs Nuance speed tests
#
# gmake              - speedtest.cof, cd_app.cof, NUON.CD
# Test builds (gmake clean first): gmake TEST="-DTEST_LOG -DTEST_AUTOPLAY -DTEST_DEMO=0 -DTEST_DUMP"
#   (see testhooks.c)

########################
include $(VMLABS)/util/nuon_build_tools.mk
########################

TEST =
DEFINES = $(TEST)
CFLAGS = -O3 -mreopt $(DEFINES) -Wall -fomit-frame-pointer
LDFLAGS =

OBJ = main.o common.o stars.o balls.o quad.o cpu.o drawcopy.o testhooks.o sprite.o quad_mpe.o

LIBS = -lmml2d -lmutil

NUON.CD: cd_app.cof
	CreateNuonCD

cd_app.cof: speedtest.cof
	coffpack -o cd_app.cof speedtest.cof

$(OBJ): common.h

# The copies in drawcopy.c must stay in source order, each after its .align: at -O3 gcc
# 2.95 defers every function to the end of the file, after all the top-level asm
drawcopy.o: drawcopy.c common.h
	$(CC) $(CFLAGS) -fno-inline-functions -c -o drawcopy.o drawcopy.c

sprite.o: sprite.s sprites.ycrcb bg_picture.ycrcb testcard.ycrcb
	$(AS) -o sprite.o sprite.s

# The .raw files are made by tools/mksprites.py, mkbg.py and mktestcard.py (checked in)
%.ycrcb: %.raw
	rgb2ycrcb -f_e888Alpha -a2 -o $@ $<

speedtest.cof: $(OBJ)
	$(CC) $(LDFLAGS) -o speedtest.cof $(OBJ) $(LIBS)

clean:
	-$(RM) *.cof
	-$(RM) *.o
	-$(RM) NUON.CD
	-$(RM) *.ycrcb
