#include <string.h>
#include <tee_internal_api.h>
#include <trace.h>
#include "carrier_lock.h"
#include "whitelist_store.h"

static carrier_whitelist_t g_policy;
static bool g_policy_loaded;
static uint32_t g_last_decision = CARRIER_DECISION_UNKNOWN;
static const uint8_t WHITELIST_OBJ_ID[] = "carrier_lock_whitelist";

static bool entry_has_valid_digits(const char field[4]) {
    if (!field[0] || !field[1] || !field[2])
        return false;
    for (size_t i = 0; i < 3; i++) {
        if (field[i] < '0' || field[i] > '9')
            return false;
    }
    return field[3] == '\0';
}

static TEE_Result persist_policy(const carrier_whitelist_t *policy) {
    TEE_ObjectHandle handle = TEE_HANDLE_NULL;
    uint32_t flags = TEE_DATA_FLAG_ACCESS_READ |
                     TEE_DATA_FLAG_ACCESS_WRITE |
                     TEE_DATA_FLAG_OVERWRITE;

    TEE_Result res = TEE_CreatePersistentObject(TEE_STORAGE_PRIVATE,
                                                WHITELIST_OBJ_ID,
                                                sizeof(WHITELIST_OBJ_ID),
                                                flags,
                                                TEE_HANDLE_NULL,
                                                policy,
                                                sizeof(*policy),
                                                &handle);
    if (res != TEE_SUCCESS) {
        EMSG("Failed to persist whitelist: 0x%x", res);
        return res;
    }

    TEE_CloseObject(handle);
    return TEE_SUCCESS;
}

TEE_Result whitelist_store_init(void) {
    TEE_ObjectHandle handle = TEE_HANDLE_NULL;
    size_t bytes_read = 0;

    TEE_Result res = TEE_OpenPersistentObject(TEE_STORAGE_PRIVATE,
                                              WHITELIST_OBJ_ID,
                                              sizeof(WHITELIST_OBJ_ID),
                                              TEE_DATA_FLAG_ACCESS_READ,
                                              &handle);
    if (res == TEE_ERROR_ITEM_NOT_FOUND) {
        IMSG("No persisted whitelist found (cold boot).");
        return TEE_SUCCESS;
    } else if (res != TEE_SUCCESS) {
        EMSG("Failed to open whitelist object: 0x%x", res);
        return res;
    }

    res = TEE_ReadObjectData(handle, &g_policy, sizeof(g_policy), &bytes_read);
    TEE_CloseObject(handle);
    if (res != TEE_SUCCESS || bytes_read != sizeof(g_policy)) {
        EMSG("Failed to read whitelist object: 0x%x (bytes=%zu)", res, bytes_read);
        return res != TEE_SUCCESS ? res : TEE_ERROR_GENERIC;
    }

    if (g_policy.count > 8) {
        EMSG("Persisted whitelist corrupt (count=%u)", g_policy.count);
        TEE_MemFill(&g_policy, 0, sizeof(g_policy));
        return TEE_ERROR_CORRUPT_OBJECT;
    }

    g_policy_loaded = true;
    IMSG("whitelist restored with %u entries", g_policy.count);
    return TEE_SUCCESS;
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

    TEE_Result res = persist_policy(&tmp);
    if (res != TEE_SUCCESS)
        return res;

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
