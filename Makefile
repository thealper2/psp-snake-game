# ---------------------------------------------------------------------------
# PSP Snake - PSPSDK Makefile
#
# Produces EBOOT.PBP for Sony PSP / PPSSPP.
# Run "make help" for the full list of targets.
# ---------------------------------------------------------------------------

TARGET      = PSPSnake
SRC_DIR     = src
BUILD_DIR   = build
DIST_DIR    = dist
GAME_ID     = PSPSNAKE

# Every translation unit in src/ is compiled; no need to touch this list when
# adding a new module.
SRCS        = $(wildcard $(SRC_DIR)/*.c)
OBJS        = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS))

INCDIR      = $(SRC_DIR)
CFLAGS      = -O2 -G0 -Wall -Wextra -std=c99 -ffast-math -fsingle-precision-constant
CXXFLAGS    = $(CFLAGS) -fno-exceptions -fno-rtti
ASFLAGS     = $(CFLAGS)

# libpspgum_vfpu uses the VFPU for matrix math; libpspaudiolib drives the
# streaming audio callback used by src/audio.c.
LIBS        = -lpspgum_vfpu -lpspgu -lpspaudiolib -lpspaudio -lpsprtc -lpsppower -lm

EXTRA_TARGETS   = EBOOT.PBP
PSP_EBOOT_TITLE = PSP Snake
PSP_EBOOT_ICON  = assets/images/ICON0.PNG
PSP_FW_VERSION  = 660

# Real PSP layout: ms0:/PSP/GAME/<ID>/EBOOT.PBP
PKG_DIR = $(DIST_DIR)/PSP/GAME/$(GAME_ID)

# Files the build or the game leaves behind in the project root.
BUILD_JUNK = $(TARGET).elf $(TARGET).prx $(TARGET)_strip.elf PARAM.SFO EBOOT.PBP
SAVE_FILES = snake_scores.dat snake_config.dat

# Release archive naming; override on the command line:
#   make release VERSION=1.1.0
VERSION      ?= 1.0.0
RELEASE_NAME  = PSPSnake-v$(VERSION)

# ---------------------------------------------------------------------------
# Output formatting
#
# Set V=1 for full command lines, NO_COLOR=1 for plain text.
# ---------------------------------------------------------------------------
ifeq ($(V),1)
  Q :=
else
  Q := @
endif

ifeq ($(NO_COLOR),)
  CLR_RESET := \033[0m
  CLR_BOLD  := \033[1m
  CLR_DIM   := \033[2m
  CLR_CYAN  := \033[36m
  CLR_GREEN := \033[32m
  CLR_YELL  := \033[33m
  CLR_RED   := \033[31m
else
  CLR_RESET :=
  CLR_BOLD  :=
  CLR_DIM   :=
  CLR_CYAN  :=
  CLR_GREEN :=
  CLR_YELL  :=
  CLR_RED   :=
endif

# ---------------------------------------------------------------------------
# Toolchain detection
#
# When psp-config is missing we still want "help" and "clean" to work, and any
# other target to fail with an explanation instead of a confusing include error.
# ---------------------------------------------------------------------------
PSPSDK := $(shell psp-config --pspsdk-path 2>/dev/null)

.PHONY: help doctor info clean clean-extra clean-saves distclean

help:
	@printf '$(CLR_BOLD)PSP Snake$(CLR_RESET) - build targets\n\n'
	@printf '  $(CLR_CYAN)make$(CLR_RESET)               Build EBOOT.PBP (default)\n'
	@printf '  $(CLR_CYAN)make rebuild$(CLR_RESET)       Clean, then build\n'
	@printf '  $(CLR_CYAN)make package$(CLR_RESET)       Stage $(PKG_DIR)/EBOOT.PBP\n'
	@printf '  $(CLR_CYAN)make release$(CLR_RESET)       Distributable archive incl. licence notices\n'
	@printf '                     $(CLR_DIM)VERSION=x.y.z names it (default $(VERSION))$(CLR_RESET)\n'
	@printf '\n'
	@printf '  $(CLR_CYAN)make run$(CLR_RESET)           Build and launch in PPSSPP (auto-detected)\n'
	@printf '  $(CLR_CYAN)make install-emu$(CLR_RESET)   Install into PPSSPP'"'"'s memory stick\n'
	@printf '  $(CLR_CYAN)make install$(CLR_RESET)       Copy onto a real PSP memory stick\n'
	@printf '                     $(CLR_DIM)needs PSP_DRIVE=<memory stick root>$(CLR_RESET)\n'
	@printf '\n'
	@printf '  $(CLR_CYAN)make clean$(CLR_RESET)         Remove build output (keeps save files)\n'
	@printf '  $(CLR_CYAN)make clean-saves$(CLR_RESET)   Remove high scores and settings\n'
	@printf '  $(CLR_CYAN)make distclean$(CLR_RESET)     clean + clean-saves, back to a pristine tree\n'
	@printf '\n'
	@printf '  $(CLR_CYAN)make info$(CLR_RESET)          Show the resolved build configuration\n'
	@printf '  $(CLR_CYAN)make size$(CLR_RESET)          Report section sizes of the built ELF\n'
	@printf '  $(CLR_CYAN)make doctor$(CLR_RESET)        Check that the toolchain is usable\n'
	@printf '  $(CLR_CYAN)make help$(CLR_RESET)          This list\n'
	@printf '\n'
	@printf '$(CLR_DIM)Options:  V=1 show full command lines   NO_COLOR=1 plain output$(CLR_RESET)\n'
	@printf '$(CLR_DIM)Override: PPSSPP=<exe>  PPSSPP_MEMSTICK=<PSP folder>  PSP_DRIVE=<root>$(CLR_RESET)\n'

# Removes generated directories and stray build files. build.mak's own clean
# uses "rm -f", which cannot remove directories, hence this extra step.
clean-extra:
	$(Q)rm -rf $(BUILD_DIR) $(DIST_DIR)
	$(Q)rm -f $(BUILD_JUNK)
	@printf '$(CLR_GREEN)Cleaned$(CLR_RESET) build output\n'

# Save files are the player's data, so they are deliberately not part of
# "clean" - removing them is an explicit choice.
clean-saves:
	$(Q)rm -f $(SAVE_FILES)
	@printf '$(CLR_GREEN)Cleaned$(CLR_RESET) save files ($(SAVE_FILES))\n'

distclean: clean clean-saves
	@printf '$(CLR_GREEN)Tree is pristine.$(CLR_RESET)\n'

doctor:
	@printf '$(CLR_BOLD)Toolchain check$(CLR_RESET)\n'
	@if [ -n "$(PSPSDK)" ]; then \
	    printf '  $(CLR_GREEN)OK$(CLR_RESET)   psp-config  -> %s\n' "$(PSPSDK)"; \
	    printf '  $(CLR_GREEN)OK$(CLR_RESET)   psp-gcc     -> %s\n' "$$(psp-gcc --version | head -1)"; \
	    for t in psp-fixup-imports mksfoex pack-pbp psp-strip psp-size; do \
	        if command -v $$t >/dev/null 2>&1; then \
	            printf '  $(CLR_GREEN)OK$(CLR_RESET)   %s\n' "$$t"; \
	        else \
	            printf '  $(CLR_RED)MISS$(CLR_RESET) %s\n' "$$t"; \
	        fi; \
	    done; \
	    printf '\n$(CLR_GREEN)Ready to build.$(CLR_RESET) Run "make".\n'; \
	else \
	    printf '  $(CLR_RED)MISS$(CLR_RESET) psp-config is not on PATH\n\n'; \
	    printf 'Install the PSPSDK toolchain, then put it on PATH:\n'; \
	    printf '  $(CLR_DIM)export PSPDEV="$$HOME/pspdev"$(CLR_RESET)\n'; \
	    printf '  $(CLR_DIM)export PATH="$$PSPDEV/bin:$$PATH"$(CLR_RESET)\n\n'; \
	    printf 'See the Requirements section of README.md.\n'; \
	fi

ifeq ($(PSPSDK),)
# -------------------------------------------------------------------------
# No toolchain: keep help/clean usable, explain the problem for everything else.
# -------------------------------------------------------------------------
.DEFAULT_GOAL := no-toolchain

.PHONY: no-toolchain all build rebuild package run install install-emu size
no-toolchain all build rebuild package run install install-emu size:
	@printf '$(CLR_RED)PSPSDK not found.$(CLR_RESET) psp-config is not on PATH.\n\n'
	@printf 'Run "$(CLR_CYAN)make doctor$(CLR_RESET)" for setup instructions,\n'
	@printf 'or "$(CLR_CYAN)make help$(CLR_RESET)" to see what is available without it.\n'
	@exit 1

clean: clean-extra

else
# -------------------------------------------------------------------------
# Normal build
# -------------------------------------------------------------------------

# Compile out-of-tree so the source directory stays clean.
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	@printf '  $(CLR_CYAN)CC$(CLR_RESET)    %s\n' '$<'
	$(Q)$(CC) $(CFLAGS) -c $< -o $@

include $(PSPSDK)/lib/build.mak

# build.mak echoes full command lines for the link and packaging steps; keep
# them quiet unless V=1, the tools still print their own output.
ifneq ($(V),1)
.SILENT: $(TARGET).elf $(PSP_EBOOT) $(PSP_EBOOT_SFO) clean
endif

clean: clean-extra

# "all" comes from build.mak and stays plain. "build" wraps it with a banner
# and a summary, and is what a bare "make" runs.
.DEFAULT_GOAL := build

.PHONY: build banner build-summary size
build:
	@$(MAKE) --no-print-directory banner
	@$(MAKE) --no-print-directory all
	@$(MAKE) --no-print-directory build-summary

banner:
	@printf '$(CLR_BOLD)Building $(TARGET)$(CLR_RESET) $(CLR_DIM)(firmware $(PSP_FW_VERSION), $(words $(SRCS)) sources)$(CLR_RESET)\n'

build-summary:
	@printf '\n$(CLR_GREEN)Build complete.$(CLR_RESET)\n'
	@printf '  EBOOT.PBP   %s\n' "$$(du -h EBOOT.PBP 2>/dev/null | cut -f1)"
	@printf '  ELF         %s\n' "$$(du -h $(TARGET).elf 2>/dev/null | cut -f1)"
	@printf '\n$(CLR_DIM)Next: "make run" to launch it, or "make help" for all targets.$(CLR_RESET)\n'

# Section sizes are the number that matters on a memory constrained target.
size: $(TARGET).elf
	@printf '$(CLR_BOLD)Largest sections$(CLR_RESET) $(CLR_DIM)(bytes)$(CLR_RESET)\n'
	@psp-size -A -d $(TARGET).elf \
	    | awk 'NR>2 && $$2 ~ /^[0-9]+$$/ && $$1 !~ /debug|comment|attributes|Total/ { printf "  %-22s %9d\n", $$1, $$2 }' \
	    | sort -k2 -n -r | head -8
	@printf '\n$(CLR_BOLD)Totals$(CLR_RESET)\n'
	@psp-size -d $(TARGET).elf | awk 'NR==2 { printf "  code (text)   %9d\n  data          %9d\n  bss (RAM)     %9d\n  -----------------------\n  total         %9d\n", $$1, $$2, $$3, $$4 }'
	@printf '\n$(CLR_DIM)The PSP gives homebrew roughly 24 MB of user RAM.$(CLR_RESET)\n'

# ---------------------------------------------------------------------------
# Packaging, running and installing
# ---------------------------------------------------------------------------
.PHONY: package run install install-emu release

# Builds a distributable archive containing the memory-stick layout plus the
# licence notices. The PSPSDK is BSD licensed and requires its notice to
# accompany binary distributions, so THIRD-PARTY.md is not optional here.
#
#   make release VERSION=1.0.0
release: EBOOT.PBP
	@stage="$(DIST_DIR)/release/$(RELEASE_NAME)"; \
	rm -rf "$$stage"; \
	mkdir -p "$$stage/PSP/GAME/$(GAME_ID)"; \
	cp EBOOT.PBP "$$stage/PSP/GAME/$(GAME_ID)/EBOOT.PBP"; \
	cp README.md LICENSE THIRD-PARTY.md "$$stage/"; \
	printf 'PSP Snake v$(VERSION)\n\n' > "$$stage/INSTALL.txt"; \
	printf 'On a PSP with custom firmware:\n' >> "$$stage/INSTALL.txt"; \
	printf '  Copy the PSP folder in this archive to the root of your memory\n' >> "$$stage/INSTALL.txt"; \
	printf '  stick, so you end up with:\n' >> "$$stage/INSTALL.txt"; \
	printf '      ms0:/PSP/GAME/$(GAME_ID)/EBOOT.PBP\n' >> "$$stage/INSTALL.txt"; \
	printf '  The game then appears under Game > Memory Stick.\n\n' >> "$$stage/INSTALL.txt"; \
	printf 'In the PPSSPP emulator:\n' >> "$$stage/INSTALL.txt"; \
	printf '  Copy the same PSP folder into PPSSPP memory stick directory\n' >> "$$stage/INSTALL.txt"; \
	printf '  (Settings > System > Memory Stick folder), or just open\n' >> "$$stage/INSTALL.txt"; \
	printf '  PSP/GAME/$(GAME_ID)/EBOOT.PBP directly with File > Load.\n\n' >> "$$stage/INSTALL.txt"; \
	printf 'Licence: MIT (see LICENSE). Third-party notices: THIRD-PARTY.md.\n' >> "$$stage/INSTALL.txt"; \
	printf '$(CLR_GREEN)Staged$(CLR_RESET) %s\n' "$$stage"; \
	$(MAKE) --no-print-directory release-archive RELEASE_STAGE="$$stage"

# zip is not installed everywhere; fall back to Windows PowerShell (available
# under WSL) and finally to tar.
.PHONY: release-archive
release-archive:
	@out="$(DIST_DIR)/$(RELEASE_NAME)"; \
	if command -v zip >/dev/null 2>&1; then \
	    rm -f "$$out.zip"; \
	    ( cd "$(DIST_DIR)/release" && zip -qr "../$(RELEASE_NAME).zip" "$(RELEASE_NAME)" ); \
	    printf '$(CLR_GREEN)Archive$(CLR_RESET) %s.zip\n' "$$out"; \
	else \
	    ps=""; \
	    for candidate in powershell.exe \
	        /mnt/c/Windows/System32/WindowsPowerShell/v1.0/powershell.exe; do \
	        if command -v "$$candidate" >/dev/null 2>&1; then ps="$$candidate"; break; fi; \
	    done; \
	    if [ -n "$$ps" ] && command -v wslpath >/dev/null 2>&1; then \
	        rm -f "$$out.zip"; \
	        src=$$(wslpath -w "$(RELEASE_STAGE)"); \
	        dst=$$(wslpath -w "$(DIST_DIR)")\\$(RELEASE_NAME).zip; \
	        "$$ps" -NoProfile -NonInteractive -Command \
	            "Compress-Archive -Path '$$src' -DestinationPath '$$dst' -Force" >/dev/null; \
	        printf '$(CLR_GREEN)Archive$(CLR_RESET) %s.zip $(CLR_DIM)(via PowerShell)$(CLR_RESET)\n' "$$out"; \
	    else \
	        rm -f "$$out.tar.gz"; \
	        tar czf "$$out.tar.gz" -C "$(DIST_DIR)/release" "$(RELEASE_NAME)"; \
	        printf '$(CLR_YELL)No zip tool found$(CLR_RESET), wrote %s.tar.gz instead\n' "$$out"; \
	    fi; \
	fi

package: EBOOT.PBP
	@mkdir -p $(PKG_DIR)
	@cp EBOOT.PBP $(PKG_DIR)/EBOOT.PBP
	@printf '$(CLR_GREEN)Packaged$(CLR_RESET) -> %s/EBOOT.PBP\n' '$(PKG_DIR)'
	@printf '$(CLR_DIM)Copy the PSP/ folder in %s/ to your memory stick root.$(CLR_RESET)\n' '$(DIST_DIR)'

# Launches the standalone EBOOT.PBP rather than the dist/ copy: when a PBP sits
# inside a PSP/GAME tree, PPSSPP resolves ms0: to its own configured memory
# stick instead of that folder and fails to find the executable.
#
# Override the emulator with PPSSPP=<path> if auto-detection picks the wrong one.
run: EBOOT.PBP
	@exe="$(PPSSPP)"; \
	if [ -z "$$exe" ]; then \
	    for candidate in \
	        "/mnt/c/Program Files/PPSSPP/PPSSPPWindows64.exe" \
	        "/mnt/c/Program Files/PPSSPP/PPSSPPWindows.exe" \
	        "/mnt/c/Program Files (x86)/PPSSPP/PPSSPPWindows.exe" \
	        "$$(command -v PPSSPPSDL 2>/dev/null)" \
	        "$$(command -v ppsspp 2>/dev/null)"; do \
	        if [ -n "$$candidate" ] && [ -e "$$candidate" ]; then exe="$$candidate"; break; fi; \
	    done; \
	fi; \
	if [ -z "$$exe" ]; then \
	    printf '$(CLR_RED)PPSSPP not found.$(CLR_RESET) Pass its path explicitly:\n'; \
	    printf '  $(CLR_DIM)make run PPSSPP="/path/to/PPSSPPWindows64.exe"$(CLR_RESET)\n'; \
	    exit 1; \
	fi; \
	printf '$(CLR_GREEN)Launching$(CLR_RESET) %s\n' "$$exe"; \
	"$$exe" EBOOT.PBP

# Installs into PPSSPP's memory stick so the game appears in its games list.
# Override with PPSSPP_MEMSTICK=<path to the PSP folder>.
install-emu: EBOOT.PBP
	@ms="$(PPSSPP_MEMSTICK)"; \
	if [ -z "$$ms" ]; then \
	    for candidate in \
	        "$$HOME/Documents/PPSSPP/PSP" \
	        "/mnt/c/Users/$$USER/Documents/PPSSPP/PSP" \
	        /mnt/c/Users/*/Documents/PPSSPP/PSP \
	        /mnt/c/Users/*/OneDrive/*/PPSSPP/PSP; do \
	        if [ -d "$$candidate" ]; then ms="$$candidate"; break; fi; \
	    done; \
	fi; \
	if [ -z "$$ms" ]; then \
	    printf '$(CLR_RED)PPSSPP memory stick not found.$(CLR_RESET) Pass it explicitly:\n'; \
	    printf '  $(CLR_DIM)make install-emu PPSSPP_MEMSTICK="/path/to/PPSSPP/PSP"$(CLR_RESET)\n'; \
	    printf '$(CLR_DIM)The path is shown in PPSSPP under Settings > System > Memory Stick folder.$(CLR_RESET)\n'; \
	    exit 1; \
	fi; \
	mkdir -p "$$ms/GAME/$(GAME_ID)"; \
	cp EBOOT.PBP "$$ms/GAME/$(GAME_ID)/EBOOT.PBP"; \
	printf '$(CLR_GREEN)Installed$(CLR_RESET) -> %s/GAME/$(GAME_ID)/EBOOT.PBP\n' "$$ms"; \
	printf '$(CLR_DIM)It now shows up in PPSSPP under Games.$(CLR_RESET)\n'

# PSP_DRIVE is the memory stick root, e.g. make install PSP_DRIVE=/mnt/e
install: EBOOT.PBP
	@if [ -z "$(PSP_DRIVE)" ]; then \
	    printf '$(CLR_RED)PSP_DRIVE is not set.$(CLR_RESET) Point it at the memory stick root:\n'; \
	    printf '  $(CLR_DIM)make install PSP_DRIVE=/mnt/e$(CLR_RESET)\n'; \
	    exit 1; \
	fi; \
	if [ ! -d "$(PSP_DRIVE)" ]; then \
	    printf '$(CLR_RED)No such directory:$(CLR_RESET) %s\n' '$(PSP_DRIVE)'; \
	    exit 1; \
	fi; \
	mkdir -p "$(PSP_DRIVE)/PSP/GAME/$(GAME_ID)"; \
	cp EBOOT.PBP "$(PSP_DRIVE)/PSP/GAME/$(GAME_ID)/EBOOT.PBP"; \
	printf '$(CLR_GREEN)Installed$(CLR_RESET) -> %s/PSP/GAME/$(GAME_ID)/EBOOT.PBP\n' '$(PSP_DRIVE)'

endif # PSPSDK

info:
	@printf '$(CLR_BOLD)Configuration$(CLR_RESET)\n'
	@printf '  TARGET           %s\n' '$(TARGET)'
	@printf '  GAME_ID          %s\n' '$(GAME_ID)'
	@printf '  PSP_FW_VERSION   %s\n' '$(PSP_FW_VERSION)'
	@printf '  PSPSDK           %s\n' '$(if $(PSPSDK),$(PSPSDK),<not found>)'
	@printf '  Sources          %s files in %s/\n' '$(words $(SRCS))' '$(SRC_DIR)'
	@printf '  Objects          %s/\n' '$(BUILD_DIR)'
	@printf '  Package          %s/\n' '$(PKG_DIR)'
	@printf '  CFLAGS           %s\n' '$(CFLAGS)'
	@printf '  LIBS             %s\n' '$(LIBS)'
