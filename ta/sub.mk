# Carrier-Lock TA build description (included by ta_dev_kit.mk)

$(info ===== carrier_lock TA build started =====)
$(info TA_SRC_DIR=$(TA_SRC_DIR))
$(info TA_DEV_KIT_DIR=$(TA_DEV_KIT_DIR))
$(info O=$(O))
$(info BINARY=$(BINARY))
$(info ========================================)

# Shared include directories so TA sources can see ../include/carrier_lock.h
global-incdirs += include $(TA_SRC_DIR)/../include

# Source files compiled into the TA
srcs-y += ta_entry.c \
          cmd_policy.c \
          cmd_state.c \
          whitelist_store.c

# Extra include paths / flags
cflags-y += -I$(TA_DEV_KIT_DIR)/include \
            -I$(TA_SRC_DIR)/../include

# Enable heap debugging to help during bring-up
cflags-y += -DCFG_TA_MALLOC_DEBUG=1

# Keep symbols for easier debugging in QEMU
cflags-y += -g
