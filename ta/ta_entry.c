#include <tee_internal_api.h>
#include <tee_internal_api_extensions.h>
#include <trace.h>
#include "carrier_lock.h"
#include "cmd_handlers.h"
#include "whitelist_store.h"

TEE_Result TA_CreateEntryPoint(void) {
    IMSG("carrier_lock TA create");
    TEE_Result res = whitelist_store_init();
    if (res != TEE_SUCCESS) {
        EMSG("Failed to init whitelist store: 0x%x", res);
        return res;
    }
    return TEE_SUCCESS;
}

void TA_DestroyEntryPoint(void) {
    IMSG("carrier_lock TA destroy");
}

TEE_Result TA_OpenSessionEntryPoint(uint32_t p, TEE_Param params[4], void **sess) {
    (void)p; (void)params; (void)sess;
    IMSG("carrier_lock TA session open");
    return TEE_SUCCESS;
}

void TA_CloseSessionEntryPoint(void *sess) {
    (void)sess;
    IMSG("carrier_lock TA session close");
}

TEE_Result TA_InvokeCommandEntryPoint(void *sess, uint32_t cmd_id, uint32_t ptypes, TEE_Param params[4]) {
    (void)sess;
    IMSG("carrier_lock TA invoke cmd=%u", cmd_id);
    switch (cmd_id) {
        case CMD_SET_POLICY:
            return cmd_handle_set_policy(ptypes, params);
        case CMD_GET_DECISION:
            return cmd_handle_get_decision(ptypes, params);
        case CMD_GET_STATE:
            return cmd_handle_get_state(ptypes, params);
        default: return TEE_ERROR_BAD_PARAMETERS;
    }
}
