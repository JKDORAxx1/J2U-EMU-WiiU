#-------------------------------------------------------------------------------
.SUFFIXES:
#-------------------------------------------------------------------------------
ifeq ($(strip $(DEVKITPRO)),)
$(error "Define DEVKITPRO en tu entorno (el build.bat lo hace por ti)")
endif

TOPDIR ?= $(CURDIR)
include $(DEVKITPRO)/wut/share/wut_rules

#-------------------------------------------------------------------------------
TARGET      :=  J2MEWiiU
BUILD       :=  build
SOURCES     :=  source source/vm
DATA        :=  data
INCLUDES    :=  source source/vm

# Metadatos del .wuhb (Aroma / Wii U Menu)
APP_NAME        := J2U Emulator
APP_SHORTNAME   := J2U Emulator
APP_AUTHOR      := JK DORA/Luis Rojas
# Si existen assets/icon.png (128x128), assets/tv.png (1280x720) y assets/drc.png (854x480) se usan:
ifneq ($(wildcard assets/icon.png),)
APP_ICON        := assets/icon.png
endif
ifneq ($(wildcard assets/tv.png),)
APP_TV_SPLASH   := assets/tv.png
endif
ifneq ($(wildcard assets/drc.png),)
APP_DRC_SPLASH  := assets/drc.png
endif

#-------------------------------------------------------------------------------
CFLAGS      :=  -g -Wall -O3 -fno-strict-aliasing -fomit-frame-pointer -ffunction-sections $(MACHDEP)
CFLAGS      +=  $(INCLUDE) -D__WIIU__ -D__WUT__ $(foreach dir,$(PORTLIBS),-I$(dir)/include/SDL2)
CXXFLAGS    :=  $(CFLAGS) -std=gnu++17
ASFLAGS     :=  -g $(ARCH)
LDFLAGS     =   -g $(ARCH) $(RPXSPECS) -Wl,-Map,$(notdir $*.map)

# Orden importante: SDL2_ttf/SDL2_image antes que SDL2 y sus dependencias
# SDL2_ttf necesita harfbuzz; SDL2_image necesita webp; freetype necesita brotli.
# libsharpyuv solo existe en versiones nuevas de libwebp: se añade si esta presente.
SHARPYUV    :=  $(if $(foreach dir,$(PORTLIBS),$(wildcard $(dir)/lib/libsharpyuv.a)),-lsharpyuv)
LIBS        :=  -lSDL2_ttf -lSDL2_image -lSDL2 -lharfbuzz -lfreetype -lbrotlidec -lbrotlicommon \
                -lwebp $(SHARPYUV) -lpng -ljpeg -lz -lbz2 -lwut

LIBDIRS     :=  $(PORTLIBS) $(WUT_ROOT) $(WUT_ROOT)/usr

#-------------------------------------------------------------------------------
ifneq ($(BUILD),$(notdir $(CURDIR)))
#-------------------------------------------------------------------------------
export OUTPUT   :=  $(CURDIR)/$(TARGET)
export TOPDIR   :=  $(CURDIR)
export VPATH    :=  $(foreach dir,$(SOURCES),$(CURDIR)/$(dir)) $(foreach dir,$(DATA),$(CURDIR)/$(dir))
export DEPSDIR  :=  $(CURDIR)/$(BUILD)

CFILES      :=  $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES    :=  $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
SFILES      :=  $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.s)))
BINFILES    :=  $(foreach dir,$(DATA),$(notdir $(wildcard $(dir)/*.*)))

ifeq ($(strip $(CPPFILES)),)
    export LD   :=  $(CC)
else
    export LD   :=  $(CXX)
endif

export OFILES_BIN   :=  $(addsuffix .o,$(BINFILES))
export OFILES_SRC   :=  $(CPPFILES:.cpp=.o) $(CFILES:.c=.o) $(SFILES:.s=.o)
export OFILES       :=  $(OFILES_BIN) $(OFILES_SRC)
export HFILES_BIN   :=  $(addsuffix .h,$(subst .,_,$(BINFILES)))

export INCLUDE  :=  $(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) \
                    $(foreach dir,$(LIBDIRS),-I$(dir)/include) \
                    -I$(CURDIR)/$(BUILD)
export LIBPATHS :=  $(foreach dir,$(LIBDIRS),-L$(dir)/lib)

export WUHBFLAGS := --name="$(APP_NAME)" --short-name="$(APP_SHORTNAME)" --author="$(APP_AUTHOR)"
ifneq ($(strip $(APP_ICON)),)
export WUHBFLAGS += --icon=$(TOPDIR)/$(APP_ICON)
endif
ifneq ($(strip $(APP_TV_SPLASH)),)
export WUHBFLAGS += --tv-image=$(TOPDIR)/$(APP_TV_SPLASH)
endif
ifneq ($(strip $(APP_DRC_SPLASH)),)
export WUHBFLAGS += --drc-image=$(TOPDIR)/$(APP_DRC_SPLASH)
endif
# Archivos que, si cambian, obligan a regenerar el .wuhb (nombre, icono y pantallas)
export WUHBDEPS := $(TOPDIR)/Makefile $(addprefix $(TOPDIR)/,$(APP_ICON) $(APP_TV_SPLASH) $(APP_DRC_SPLASH))

.PHONY: $(BUILD) clean all

all: $(BUILD)

$(BUILD):
	@[ -d "$@" ] || mkdir -p "$@"
	@$(MAKE) --no-print-directory -C "$(BUILD)" -f "$(CURDIR)/Makefile"

clean:
	@echo clean ...
	@rm -fr $(BUILD) $(TARGET).wuhb $(TARGET).rpx $(TARGET).elf

#-------------------------------------------------------------------------------
else
.PHONY: all

DEPENDS :=  $(OFILES:.o=.d)

all : $(OUTPUT).wuhb

# Regla propia (en vez de la de wut_rules) para que el nombre y el icono se apliquen siempre
$(OUTPUT).wuhb : $(OUTPUT).rpx $(WUHBDEPS)
	@echo making wuhb ... $(notdir $@)
	@wuhbtool $< $@ $(WUHBFLAGS)
$(OUTPUT).rpx  : $(OUTPUT).elf
$(OUTPUT).elf  : $(OFILES)

$(OFILES_SRC) : $(HFILES_BIN)

%.bin.o %_bin.h : %.bin
	@echo $(notdir $<)
	@$(bin2o)

-include $(DEPENDS)

#-------------------------------------------------------------------------------
endif
#-------------------------------------------------------------------------------
