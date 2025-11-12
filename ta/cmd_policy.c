#include <string.h>
#include <tee_internal_api.h>
#include <trace.h>
#include "carrier_lock.h"
#include "cmd_handlers.h"
#include "whitelist_store.h"

TEE_Result cmd_handle_set_policy(uint32_t param_types, TEE_Param params[4]) {
    const uint32_t exp = TEE_PARAM_TYPES(TEE_PARAM_TYPE_MEMREF_INPUT,
                                         TEE_PARAM_TYPE_NONE,
                                         TEE_PARAM_TYPE_NONE,
                                         TEE_PARAM_TYPE_NONE);
    if (param_types != exp)
        return TEE_ERROR_BAD_PARAMETERS;

    TEE_Result res = whitelist_store_set(params[0].memref.buffer, params[0].memref.size);
    if (res == TEE_SUCCESS)
        IMSG("CMD_SET_POLICY applied");
    else
        IMSG("CMD_SET_POLICY failed: 0x%x", res);
    return res;
}

TEE_Result cmd_handle_get_decision(uint32_t param_types, TEE_Param params[4]) {
    const uint32_t exp = TEE_PARAM_TYPES(TEE_PARAM_TYPE_MEMREF_INPUT,
                                         TEE_PARAM_TYPE_VALUE_OUTPUT,
                                         TEE_PARAM_TYPE_NONE,
                                         TEE_PARAM_TYPE_NONE);
    if (param_types != exp)
        return TEE_ERROR_BAD_PARAMETERS;
    if (!whitelist_store_has_policy())
        return TEE_ERROR_BAD_STATE;
    if (params[0].memref.size != sizeof(carrier_query_t))
        return TEE_ERROR_BAD_PARAMETERS;

    carrier_query_t query = {0};
    TEE_MemMove(&query, params[0].memref.buffer, sizeof(query));
    query.mcc[3] = '\0';
    query.mnc[3] = '\0';

    uint32_t decision = CARRIER_DECISION_UNKNOWN;
    TEE_Result res = whitelist_store_decide(&query, &decision);
    if (res != TEE_SUCCESS) {
        IMSG("CMD_GET_DECISION failed: 0x%x", res);
        return res;
    }

    params[1].value.a = decision;
    params[1].value.b = whitelist_store_last_decision();
    IMSG("CMD_GET_DECISION returning %u", decision);
    return TEE_SUCCESS;
}
