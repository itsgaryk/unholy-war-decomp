# make setup      install the toolchain into .tools/
# make extract DISC="path to .bin/.cue/.iso"
# make            rebuild both executables and compare them with the originals
# make progress   rebuild, then update progress/ and the README
#
# Everything generated is in build/. Delete that folder to start again.

TARGETS := boot cerberus
ORIG_boot := disc/SLUS_006.76
ORIG_cerberus := disc/CERBERUS.EXE

PY := .tools/venv/bin/python
AS := mipsel-linux-gnu-as -EL -march=r3000 -mtune=r3000 -no-pad-sections -O1 -G0
LD := mipsel-linux-gnu-ld -EL -nostdlib --no-check-sections
OBJCOPY := mipsel-linux-gnu-objcopy
HEADERS := $(wildcard include/*.h include/*/*.h)

all: check

setup:
	tools/setup.sh

extract:
	$(PY) -I tools/extract.py "$(DISC)" disc

split: $(TARGETS:%=build/%/.split)

check: $(TARGETS:%=build/%/.ok)

progress: check
	$(PY) tools/progress.py --update

rules:
	$(PY) tools/decomp.py rules

build/%/.split: config/%/splat.yaml config/%/symbols.sdk.txt config/%/symbols.game.txt tools/split.sh
	tools/split.sh $*

define target_rules
# The object list comes from the split. Setting up must work before there is anything to split.
ifeq ($(filter setup extract rules,$(MAKECMDGOALS)),)
-include build/$(1)/files.mk
endif

build/$(1)/files.mk: build/$(1)/.split ;

build/$(1)/obj/build/$(1)/asm/%.s.o: build/$(1)/asm/%.s
	@mkdir -p $$(@D)
	@$$(AS) -Ibuild/$(1)/include -I. -o $$@ $$<

build/$(1)/obj/src/$(1)/%.c.o: src/$(1)/%.c $$(HEADERS) tools/cc.sh build/$(1)/.split
	@tools/cc.sh $(1) $$< $$@

build/$(1)/$(1).elf: $$(OBJS_$(1)) build/$(1)/.split
	@$$(LD) -T build/$(1)/$(1).ld -T build/$(1)/undefined_syms_auto.txt \
		-T build/$(1)/undefined_funcs_auto.txt -Map build/$(1)/$(1).map -o $$@

build/$(1)/$(1).exe: build/$(1)/$(1).elf
	@$$(OBJCOPY) -O binary $$< $$@

build/$(1)/.ok: build/$(1)/$(1).exe
	@cmp $$< $$(ORIG_$(1))
	@touch $$@
	@echo "$(1): byte-exact"
endef
$(foreach t,$(TARGETS),$(eval $(call target_rules,$(t))))

.PHONY: all setup extract split check progress rules
.SECONDARY:
