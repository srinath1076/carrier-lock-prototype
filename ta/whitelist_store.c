#include <string.h>
#include <tee_internal_api.h>
#include <trace.h>
#include "carrier_lock.h"
#include "whitelist_store.h"

static carrier_whitelist_t g_policy;
static bool g_policy_loaded;
static uint32_t g_last_decision = CARRIER_DECISION_UNKNOWN;

static bool entry_has_valid_digits(const char field[4]) {
    if (!field[0] || !field[1] || !field[2])
        return false;
    for (size_t i = 0; i < 3; i++) {
        if (field[i] < '0' || field[i] > '9')
            return false;
    }
    return field[3] == '\0';
}

TEE_Result whitelist_store_set(const void *buf, size_t len) {
    if (!buf || len != sizeof(carrier_whitelist_t))
        return TEE_ERROR_BAD_PARAMETERS;

    const carrier_whitelist_t *incoming = (const carrier_whitelist_t *)buf;
    if (incoming->count > 8)
        return TEE_ERROR_BAD_PARAMETERS;

    carrier_whitelist_t tmp = {0};
    TEE_MemMove(&tmp, incoming, sizeof(tmp));

    for (uint32_t i = 0; i < tmp.count; i++) {
        tmp.entries[i].mcc[3] = '\0';
        tmp.entries[i].mnc[3] = '\0';
        if (!entry_has_valid_digits(tmp.entries[i].mcc) ||
            !entry_has_valid_digits(tmp.entries[i].mnc)) {
            IMSG("whitelist invalid entry index=%u", i);
            return TEE_ERROR_BAD_PARAMETERS;
        }
    }

    TEE_MemMove(&g_policy, &tmp, sizeof(g_policy));
    g_policy_loaded = true;
    g_last_decision = CARRIER_DECISION_UNKNOWN;
    IMSG("whitelist loaded with %u entries", g_policy.count);
    return TEE_SUCCESS;
}

TEE_Result whitelist_store_decide(const carrier_query_t *query, uint32_t *decision) {
    if (!query || !decision)
        return TEE_ERROR_BAD_PARAMETERS;
    if (!g_policy_loaded)
        return TEE_ERROR_BAD_STATE;

    uint32_t result = CARRIER_DECISION_DENY;
    for (uint32_t i = 0; i < g_policy.count; i++) {
        if (!TEE_MemCompare(g_policy.entries[i].mcc, query->mcc, sizeof(query->mcc)) &&
            !TEE_MemCompare(g_policy.entries[i].mnc, query->mnc, sizeof(query->mnc))) {
            result = CARRIER_DECISION_ALLOW;
            break;
        }
    }
    g_last_decision = result;
    *decision = result;
    IMSG("decision for MCC=%s MNC=%s => %u", query->mcc, query->mnc, result);
    return TEE_SUCCESS;
}

uint32_t whitelist_store_last_decision(void) {
    return g_last_decision;
}

bool whitelist_store_has_policy(void) {
    return g_policy_loaded;
}
