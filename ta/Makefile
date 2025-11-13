TA_DEV_KIT_DIR ?= $(HOME)/optee/optee_os/out/export-ta_arm64
TA_UUID := 9a1bc2d3-4e5f-6107-89ab-cdef01234567
TA_OUT ?= $(CURDIR)/out
TA_ELF := $(TA_OUT)/$(TA_UUID).elf
TA_TA := $(TA_OUT)/$(TA_UUID).ta
TA_SIG := $(TA_OUT)/$(TA_UUID).sig
TA_SIGN_KEY ?= $(TA_DEV_KIT_DIR)/keys/default_ta.pem
SIGN_SCRIPT ?= $(TA_DEV_KIT_DIR)/scripts/sign_encrypt.py
PYTHON ?= python3
CROSS_COMPILE ?= aarch64-linux-gnu-
TA_SRCS := $(wildcard *.c)

.PHONY: all clean

all: $(TA_TA)
	@echo "Signed TA ready at $(TA_TA)"

$(TA_OUT):
	@mkdir -p $@

$(TA_ELF): $(TA_SRCS) | $(TA_OUT)
	$(MAKE) -f $(TA_DEV_KIT_DIR)/mk/ta_dev_kit.mk \
		O=$(TA_OUT) \
		TA_DEV_KIT_DIR=$(TA_DEV_KIT_DIR) \
		TA_SRC_DIR=$(CURDIR) \
		BINARY=$(TA_UUID) \
		CROSS_COMPILE=$(CROSS_COMPILE)

$(TA_TA): $(TA_ELF)
	$(PYTHON) $(SIGN_SCRIPT) sign-enc \
		--uuid $(TA_UUID) \
		--key $(TA_SIGN_KEY) \
		--in $(TA_ELF) \
		--out $(TA_TA)

clean:
	rm -rf $(TA_OUT)
