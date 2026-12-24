# MiniRefaceDX Circle bare-metal Raspberry Pi 4 application target for Raspberry Pi 4.
# Uses the same Circle/Newlib layout as circle-stdlib's stdio samples.

include ../../circle-stdlib/Config.mk

CIRCLEHOME = ../../circle-stdlib/libs/circle
NEWLIBDIR = ../../circle-stdlib/install/$(NEWLIB_ARCH)

OBJS = main.o kernel.o

# The Reface DX engine uses C++17 inline variables and constexpr std::array.
# Circle defaults to C++14, so explicitly select the engine's required standard.
STANDARD = -std=c++17 -Wno-aligned-new

include $(CIRCLEHOME)/Rules.mk

DIN_UART_DEVICE ?= 0
PANEL_PREV_PIN ?= 0
PANEL_NEXT_PIN ?= 0
PANEL_BACK_PIN ?= 0
PANEL_SELECT_PIN ?= 0
PANEL_HOME_PIN ?= 0
PANEL_PROGRAM_PREV_PIN ?= 0
PANEL_PROGRAM_NEXT_PIN ?= 0
PANEL_ENCODER_CLK_PIN ?= 0
PANEL_ENCODER_DT_PIN ?= 0
PANEL_ENCODER_SW_PIN ?= 0
LCD_I2C_ADDRESS ?= 0x27
LCD_COLUMNS ?= 16
LCD_ROWS ?= 2
LCD_I2C_CONFIG ?= 0
LCD_I2C_FAST_MODE ?= FALSE
CFLAGS += -DMINIREFACEDX_DIN_UART_DEVICE=$(DIN_UART_DEVICE)
CFLAGS += -DMINIREFACEDX_PANEL_PREV_PIN=$(PANEL_PREV_PIN)
CFLAGS += -DMINIREFACEDX_PANEL_NEXT_PIN=$(PANEL_NEXT_PIN)
CFLAGS += -DMINIREFACEDX_PANEL_BACK_PIN=$(PANEL_BACK_PIN)
CFLAGS += -DMINIREFACEDX_PANEL_SELECT_PIN=$(PANEL_SELECT_PIN)
CFLAGS += -DMINIREFACEDX_PANEL_HOME_PIN=$(PANEL_HOME_PIN)
CFLAGS += -DMINIREFACEDX_PANEL_PROGRAM_PREV_PIN=$(PANEL_PROGRAM_PREV_PIN)
CFLAGS += -DMINIREFACEDX_PANEL_PROGRAM_NEXT_PIN=$(PANEL_PROGRAM_NEXT_PIN)
CFLAGS += -DMINIREFACEDX_PANEL_ENCODER_CLK_PIN=$(PANEL_ENCODER_CLK_PIN)
CFLAGS += -DMINIREFACEDX_PANEL_ENCODER_DT_PIN=$(PANEL_ENCODER_DT_PIN)
CFLAGS += -DMINIREFACEDX_PANEL_ENCODER_SW_PIN=$(PANEL_ENCODER_SW_PIN)
CFLAGS += -DMINIREFACEDX_LCD_I2C_ADDRESS=$(LCD_I2C_ADDRESS)
CFLAGS += -DMINIREFACEDX_LCD_COLUMNS=$(LCD_COLUMNS)
CFLAGS += -DMINIREFACEDX_LCD_ROWS=$(LCD_ROWS)
CFLAGS += -DMINIREFACEDX_LCD_I2C_CONFIG=$(LCD_I2C_CONFIG)
CFLAGS += -DMINIREFACEDX_LCD_I2C_FAST_MODE=$(LCD_I2C_FAST_MODE)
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
