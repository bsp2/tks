#
# Common makefile include for tks-source and plugins on macOS
#


# n=32bit build ("x86", jit)
# y=64bit build ("amd64", no jit)
ifeq ($(BUILD_64),)
  BUILD_64=y
endif

ifeq ($(BUILD_ARM),)
  BUILD_ARM=y
endif


#
# Enable optimizations
#
ifeq ($(RELEASE),)
  RELEASE=y
endif


#
# Enable debug symbols.
#  Strip executable if NOT set to 'y'
#
ifeq ($(DEBUG),)
  DEBUG=
endif


#
# for 'deploy' target (remote cross-compile)
#
SCP_USER=root
SCP_HOST=${BOARD_IP}
SCP_FLAGS=
SCP_PLUGIN_PATH=/usr/lib/tks/plugins/
SCP_TKS_PREFIX=/usr/
RSYNC_CMD=rsync -a -v -e ssh -u -r -l -z --exclude=\*.ini



#
# Cross compiler setup
#
#  (note) CROSS_COMPILE and CROSS_ROOT vars should be set in the shell
#          so that this file does not need to be modified for different
#          targets
#
#  (note) CROSS_TARGET is supposed to be used for specific boards (like 'OMAP3' (Open Pandora) or 'DNX_POKY' in Linux builds)
#

# Host compiler (default)
#CROSS_COMPILE=

# Code Sourcery ARMv7
#CROSS_COMPILE=arm-none-linux-gnueabi-

# Montavista ARMv5
#CROSS_COMPILE=arm_v5t_le-


# Location of target root FS (on dev. host)
#CROSS_ROOT=

#CROSS_ROOT=/bsp/pandora-dev/arm-2011.09



#
# Where to install tks
#   (creates
#         $(TKS_SITE_PREFIX)/plugins
#         $(TKS_SITE_PREFIX)/libraries
#         $(TKS_SITE_PREFIX)/applications
#         $(TKS_SITE_PREFIX)/modules
#         directories,
#    copies tks.sh to $(TKS_PREFIX)/tks and
#    tks.bin to $(TKS_PREFIX)/tks.bin
#    )
#

# Target installation paths for executable and libraries/plugins/modules
#  (also used to build "tks.sh" startup script, see tks-source/install.tks)
#  (note: the TARGET vars are for paths used on the target)
ifeq ($(TKS_TARGET_PREFIX),)
  #TKS_TARGET_PREFIX=/usr/bin/
  #TKS_TARGET_SITE_PREFIX=/usr/lib/tks/
  #TKS_TARGET_PREFIX=$(TKS_ROOT)/../arm-linux-gnueabihf/
endif

ifeq ($(TKS_TARGET_SITE_PREFIX),)
  TKS_TARGET_SITE_PREFIX=$(TKS_TARGET_PREFIX)
endif


# Installation paths used by development host
ifeq ($(TKS_PREFIX),)
  TKS_PREFIX=$(CROSS_ROOT)$(TKS_TARGET_PREFIX)/bin/
  #TKS_PREFIX=$(TKS_ROOT)/../arm-linux-gnueabihf/
endif

ifeq ($(TKS_SITE_PREFIX),)
  TKS_SITE_PREFIX=$(CROSS_ROOT)$(TKS_TARGET_SITE_PREFIX)
  #TKS_SITE_PREFIX=$(TKS_ROOT)/../arm-linux-gnueabihf/
endif


#
# Tool setup
#
AR        = $(CROSS_COMPILE)ar
CXX       = $(CROSS_COMPILE)clang++
CC        = $(CROSS_COMPILE)clang
AS        = $(CROSS_COMPILE)as
STRIP     = $(CROSS_COMPILE)strip -x
CP        = cp -f
FIND      = find
INSTALL   = ginstall
MAKE      = make
RM        = rm -f
SED       = sed
TKS       = $(TKS_PREFIX)/tks
ZIP       = zip
7Z        = 7zz
UPX       = upx
MD5SUM    = md5sum
m         = $(MAKE) -f makefile.macos


#
# Number of parallel targets to make
#
ifeq ($(NUM_JOBS),)
NUM_JOBS=`sysctl -n hw.ncpu`
#NUM_JOBS=4
endif


#
# Target architecture
#
ifeq ($(BUILD_ARM),y)
  ifeq ($(BUILD_64),y)
    ARCH=ARM64
  else
    ARCH=ARM32
  endif
else
  ifeq ($(BUILD_64),y)
    ARCH=X64
  else
    ARCH=X86
  endif
endif # BUILD_ARM


#
# C compiler flags
#
CFLAGS= -Wall


#
# C++ compiler flags
#
CXXFLAGS= -Wall -fno-exceptions -fno-unwind-tables


#
# Objective-C compiler flags (macOS)
#
OBJCFLAGS=
# -lobjc


#
# Target architecture flags
#
ARCHFLAGS=

ifeq ($(BUILD_ARM),y)
  ifeq ($(BUILD_64),y)
    ARCHFLAGS+= -DARCH_ARM64
  else
    ARCHLAGS+= -DARCH_ARM32
  endif
else
  ifeq ($(BUILD_64),y)
    ARCHFLAGS+= -DARCH_X64
  else
    ARCHFLAGS+= -DARCH_X86
  endif
endif # BUILD_ARM



#
# Target machine flags
#
MFLAGS=

# (note) -ffast-math enables flush-to-zero / disables denormals
# (note) !!! but breaks Chipmunk physics engine
#  => now done in tksampler:StSamplePlayer::renderInt() (-DTKSAMPLER_FLUSH_DENORMALIZED_TO_ZERO) (in x86_64 builds)
#MFLAGS+= -ffast-math

#ifeq ($(CROSS_TARGET),OMAP3)
#MFLAGS += -mlittle-endian -march=armv7-a -mcpu=cortex-a8 -mfpu=neon
#endif

#ifeq ($(CROSS_TARGET),DNX_POKY)
#ifeq ($(BUILD_64),y)
#MFLAGS+= -march=armv8-a+crc
#else
##-mthumb
#MFLAGS += -march=armv7-a -mfpu=neon -mfloat-abi=hard
#endif
#endif



#
# Assembly flags
#
AFLAGS=



#
# Linker flags
#
LDFLAGS=


#
# Extra includes
#
#EXTRA_INCLUDES=
EXTRA_INCLUDES=
# -I$(CROSS_ROOT)/usr/include



#
# Extra library paths
#
#EXTRA_LIBS=
EXTRA_LIBS=
# -L$(CROSS_ROOT)/usr/lib
EXTRA_LIBS+= -L"${TKS_LIB_PREFIX}"


#
# Optimization flags
#
OPTFLAGS=

ifeq ($(RELEASE),y)
  ifeq ($(OPT_SIZE),y)
    #OPTFLAGS += -Os
    OPTFLAGS+= -Oz
    LDFLAGS+= -Wl,-no_compact_unwind
  else
    OPTFLAGS += -O3
  endif # OPT_SIZE
  ifeq ($(OPT_LTO),y)
    OPTFLAGS+= -flto
    LDFLAGS += -flto
  endif # OPT_LTO
  #OPTFLAGS += -O2
  #OPTFLAGS += -O2 -fsanitize=undefined
  #OPTFLAGS +=
endif # RELEASE



#
# arm64 / x86_64 macOS cross-compilation
#
MACTARGET=
ifeq ($(BUILD_ARM),y)
  # arm64 (m1/m2)
  MACTARGET+= -target arm64-apple-macos13
else
  # legacy x86_64
  MACTARGET+= -target x86_64-apple-macos10.12
  #MACTARGET+= -target x86_64-apple-macos13
endif # BUILD_ARM



#
# Debug flags
#
DBGFLAGS=

ifeq ($(DEBUG),y)
  DBGFLAGS += -g
  #DBGFLAGS= -g -pg
  #DBGFLAGS= -ggdb3
endif


#
# Target dependent flags
#
#ifeq ($(CROSS_TARGET),xyz)
#LDFLAGS+= -Wl,-R./
#CFLAGS   += -DXYZ
#CXXFLAGS += -DXYZ
#endif


#
# Nothing to change after this line-----------------------------
#
CFLAGS   += $(ARCHFLAGS) $(MFLAGS) $(MACTARGET) $(EXTRA_INCLUDES) $(DBGFLAGS)
CXXFLAGS += $(ARCHFLAGS) $(MFLAGS) $(MACTARGET) $(EXTRA_INCLUDES) $(DBGFLAGS)
OBJCFLAGS+= $(MACTARGET)
LDFLAGS  += $(MACTARGET) $(EXTRA_LIBS)
