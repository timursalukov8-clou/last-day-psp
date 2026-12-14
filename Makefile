TARGET = lastday
OBJS = main.o

CFLAGS = -O2 -G0 -Wall
CXXFLAGS = $(CFLAGS)
ASFLAGS = $(CFLAGS)

BUILD_PRX = 0
PSP_FW_VERSION = 660

LIBS = -lpspgum -lpspgu -lpspdisplay -lpspge -lpspctrl -lm

EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = LAST DAY - PSP Survival 3D

include $(PSPSDK)/lib/build.mak
