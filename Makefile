# SPDX-License-Identifier: CC0-1.0
#
# SPDX-FileContributor: Antonio Niño Díaz, 2023-2024

BLOCKSDS	?= /opt/blocksds/core

# User config

NAME		:= hid_controller
GAME_TITLE	:= HID controller
GAME_SUBTITLE	:= For DSPico
GAME_AUTHOR	:= Jasper224
# GAME_ICON	?= $(BLOCKSDS)/sys/icon.gif

# A compile_commands.json file is created if this is set to 1
COMPDB		:= 1

SOURCEDIRS		:= source \
				portable \
				libs/tinyusb/src/class/hid \
				libs/tinyusb/src/device \
				libs/tinyusb/src/common

# Tinyusb main source is added separately because BlocksDS makefiles iterate SOURCEDIRS recursive, which results in that every dcd driver gets compiled.
SOURCES_C       := libs/tinyusb/src/tusb.c

INCLUDEDIRS 	:= source \
				portable \
				libs/tinyusb/src \

LIBS := -lnds9
		
LIBDIRS := $(BLOCKSDS)/libs/libnds

#---------------------------------------------------------------------------------
# Uses the default BlocksDS makefile for simplicity.
#---------------------------------------------------------------------------------
include $(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile

