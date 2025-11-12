#ifndef CMD_HANDLERS_H
#define CMD_HANDLERS_H

#include <tee_internal_api.h>

TEE_Result cmd_handle_set_policy(uint32_t param_types, TEE_Param params[4]);
TEE_Result cmd_handle_get_decision(uint32_t param_types, TEE_Param params[4]);
TEE_Result cmd_handle_get_state(uint32_t param_types, TEE_Param params[4]);

#endif
