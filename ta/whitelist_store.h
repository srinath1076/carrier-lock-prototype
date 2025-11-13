#ifndef WHITELIST_STORE_H
#define WHITELIST_STORE_H

#include <tee_internal_api.h>
#include <stdbool.h>
#include "carrier_lock.h"

TEE_Result whitelist_store_init(void);
TEE_Result whitelist_store_set(const void *buf, size_t len);
TEE_Result whitelist_store_decide(const carrier_query_t *query, uint32_t *decision);
uint32_t whitelist_store_last_decision(void);
bool whitelist_store_has_policy(void);

#endif
