#include <tee_internal_api.h>
#include <trace.h>
#include "carrier_lock.h"
#include "cmd_handlers.h"
#include "whitelist_store.h"

TEE_Result cmd_handle_get_state(uint32_t param_types, TEE_Param params[4]) {
    const uint32_t exp = TEE_PARAM_TYPES(TEE_PARAM_TYPE_VALUE_OUTPUT,
                                         TEE_PARAM_TYPE_NONE,
                                         TEE_PARAM_TYPE_NONE,
                                         TEE_PARAM_TYPE_NONE);
    if (param_types != exp)
        return TEE_ERROR_BAD_PARAMETERS;

    params[0].value.a = whitelist_store_last_decision();
    params[0].value.b = whitelist_store_has_policy() ? 1 : 0;
    IMSG("CMD_GET_STATE decision=%u policy_loaded=%u",
         params[0].value.a, params[0].value.b);
    return TEE_SUCCESS;
}
