CROSS_COMPILE ?= aarch64-linux-gnu-
CC ?= $(CROSS_COMPILE)gcc
CFLAGS += -Wall -Wextra -std=c11 -I../include
PKG_CONFIG ?= pkg-config
TEEC_PKG ?= tee_client
OPTEE_CLIENT_EXPORT ?= $(HOME)/optee/optee_client/out/export/usr
TA_DEV_KIT_DIR ?= $(HOME)/optee/optee_os/out/export-ta_arm64
TEEC_INC_DIR ?= $(OPTEE_CLIENT_EXPORT)/include
TEEC_LIB_DIR ?= $(OPTEE_CLIENT_EXPORT)/lib
PKG_CONFIG_PATH_TEE ?= $(TEEC_LIB_DIR)/pkgconfig

ifneq ($(wildcard $(PKG_CONFIG_PATH_TEE)/$(TEEC_PKG).pc),)
export PKG_CONFIG_PATH := $(PKG_CONFIG_PATH_TEE):$(PKG_CONFIG_PATH)
endif

TEEC_CFLAGS ?= $(shell $(PKG_CONFIG) --cflags $(TEEC_PKG) 2>/dev/null)
TEEC_LIBS ?= $(shell $(PKG_CONFIG) --libs $(TEEC_PKG) 2>/dev/null)

ifneq ($(strip $(TEEC_CFLAGS)),)
CFLAGS += $(TEEC_CFLAGS)
else
CFLAGS += -I$(TEEC_INC_DIR)
ifeq ($(wildcard $(TEEC_INC_DIR)/tee_client_api.h),)
ifneq ($(wildcard $(TA_DEV_KIT_DIR)/include/tee_client_api.h),)
CFLAGS += -I$(TA_DEV_KIT_DIR)/include
else
$(warning tee_client_api.h not found; set TEEC_INC_DIR or install optee_client)
endif
endif
endif

ifneq ($(strip $(TEEC_LIBS)),)
TEEC_LDFLAGS ?= $(TEEC_LIBS)
else
TEEC_LDFLAGS ?= -L$(TEEC_LIB_DIR) -lteec
ifeq ($(wildcard $(TEEC_LIB_DIR)/libteec.*),)
ifneq ($(wildcard $(TA_DEV_KIT_DIR)/lib/libteec.*),)
TEEC_LDFLAGS := -L$(TA_DEV_KIT_DIR)/lib -lteec
else
$(warning libteec not found; set TEEC_LIB_DIR or install optee_client)
endif
endif
endif

BINARIES = carrier_lockd carrier_lockctl simctl

.PHONY: all clean

all: $(BINARIES)

carrier_lockd: carrier_lockd.o
	$(CC) $(CFLAGS) -o $@ $^ $(TEEC_LDFLAGS)

carrier_lockctl: carrier_lockctl.o
	$(CC) $(CFLAGS) -o $@ $^ $(TEEC_LDFLAGS)

simctl: simctl.o
	$(CC) $(CFLAGS) -o $@ $^

clean:
	rm -f *.o $(BINARIES)
