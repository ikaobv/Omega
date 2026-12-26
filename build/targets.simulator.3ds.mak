
# Shown in the Homebrew Launcher. Increase it for each build given for testing.
N3DS_TEST_VERSION ?= 0.13

%.smdh: ion/src/simulator/3ds/assets/logo.png
	$(Q) echo "SMDH    $(notdir $@)"
	$(Q) smdhtool --create "Epsilon" "pruebas versión: $(N3DS_TEST_VERSION)" "Numworks" $< $@

$(BUILD_DIR)/%.3dsx: $(BUILD_DIR)/%.elf $(BUILD_DIR)/%.smdh
	$(Q) echo "3DSX    $(notdir $@)"
	$(Q) 3dsxtool $< $@ --smdh=$(word 2,$^)

# Installable version, see docs/build/3ds-cia.md

N3DS_ASSETS = ion/src/simulator/3ds/assets

# A CIA version has 6 bits of major, 6 of minor and 4 of micro. makerom 0.19
# loses the minor one, so pack N3DS_TEST_VERSION in the major: 0.13 is 13.0.0
# and 1.2 is 34.0.0.
cia_version_tuple := $(subst ., ,$(N3DS_TEST_VERSION))
cia_version := $(shell echo $$(( ($(word 1,$(cia_version_tuple)) * 32 + $(word 2,$(cia_version_tuple))) * 1024 )))

# The HOME menu shows the second string. smdhtool can't choose the flags, at
# offset 0x2028: set them to visible, 3D allowed and usage recorded.
$(BUILD_DIR)/%.icn: $(N3DS_ASSETS)/logo.png build/targets.simulator.3ds.mak
	$(Q) echo "ICN     $(notdir $@)"
	$(Q) smdhtool --create "Omega" "Omega, pruebas versión: $(N3DS_TEST_VERSION)" "Omega" $< $@
	$(Q) printf '\005\001\000\000' | dd of=$@ bs=1 seek=8232 conv=notrunc status=none

# Don't use -desc: it replaces the permissions, the memory and the New 3DS
# settings of the RSF file with those of a preset.
$(BUILD_DIR)/%.cxi: $(BUILD_DIR)/%.elf $(BUILD_DIR)/%.icn $(N3DS_ASSETS)/app.rsf $(N3DS_ASSETS)/banner.bnr
	$(Q) echo "CXI     $(notdir $@)"
	$(Q) makerom -o $@ -rsf $(N3DS_ASSETS)/app.rsf -target t -elf $< -icon $(word 2,$^) -banner $(N3DS_ASSETS)/banner.bnr

$(BUILD_DIR)/%.cia: $(BUILD_DIR)/%.cxi
	$(Q) echo "CIA     $(notdir $@)"
	$(Q) makerom -f cia -o $@ -target t -content $<:0:0 -ver $(cia_version)
