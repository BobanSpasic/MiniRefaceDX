# MiniRefaceDX Circle bare-metal Raspberry Pi 4 application target for Raspberry Pi 4.
# Uses the same Circle/Newlib layout as circle-stdlib's stdio samples.

include ../../circle-stdlib/Config.mk

CIRCLEHOME = ../../circle-stdlib/libs/circle
NEWLIBDIR = ../../circle-stdlib/install/$(NEWLIB_ARCH)

OBJS = main.o kernel.o reface_dx_circle_config.o

# The Reface DX engine uses C++17 inline variables and constexpr std::array.
# Circle defaults to C++14, so explicitly select the engine's required standard.
STANDARD = -std=c++17 -Wno-aligned-new

include $(CIRCLEHOME)/Rules.mk

DIN_UART_DEVICE ?= 0
CFLAGS += -DMINIREFACEDX_DIN_UART_DEVICE=$(DIN_UART_DEVICE)
CFLAGS += -I "$(NEWLIBDIR)/include" -I $(STDDEF_INCPATH) -I ../../circle-stdlib/include -I ../../circle-stdlib/libs/circle/addon -I ../../src

LIBS := $(CIRCLEHOME)/addon/display/libdisplay.a \
    "$(NEWLIBDIR)/lib/libm.a" "$(NEWLIBDIR)/lib/libc.a" "$(NEWLIBDIR)/lib/libcirclenewlib.a" \
    $(CIRCLEHOME)/addon/SDCard/libsdcard.a \
    $(CIRCLEHOME)/lib/usb/libusb.a \
    $(CIRCLEHOME)/lib/input/libinput.a \
    $(CIRCLEHOME)/lib/sound/libsound.a \
    $(CIRCLEHOME)/addon/fatfs/libfatfs.a \
    $(CIRCLEHOME)/lib/fs/libfs.a \
    $(CIRCLEHOME)/lib/net/libnet.a \
    $(CIRCLEHOME)/lib/sched/libsched.a \
    $(CIRCLEHOME)/lib/libcircle.a

-include $(DEPS)
