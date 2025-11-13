// carrier_lock.h - Shared definitions between host and TA
#ifndef CARRIER_LOCK_H
#define CARRIER_LOCK_H

#include <stdint.h>

#define CARRIER_LOCK_UUID { 0x9a1bc2d3, 0x4e5f, 0x6107, \
    { 0x89, 0xab, 0xcd, 0xef, 0x01, 0x23, 0x45, 0x67 } }

enum carrier_lock_decision {
    CARRIER_DECISION_UNKNOWN = 0,
    CARRIER_DECISION_ALLOW = 1,
    CARRIER_DECISION_DENY = 2,
};

enum carrier_lock_cmd {
    CMD_SET_POLICY = 0,
    CMD_GET_DECISION = 1,
    CMD_GET_STATE = 2,
};

typedef struct {
    char mcc[4];
    char mnc[4];
} carrier_entry_t;

typedef struct {
    uint32_t count;
    carrier_entry_t entries[8];
} carrier_whitelist_t;

typedef struct {
    char mcc[4];
    char mnc[4];
} carrier_query_t;

#define CARRIER_SIM_EVENT_PATH "/tmp/sim_event.txt"
#define CARRIER_STATE_PATH "/tmp/carrier_state.txt"

#endif
