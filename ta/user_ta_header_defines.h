#ifndef USER_TA_HEADER_DEFINES_H
#define USER_TA_HEADER_DEFINES_H

#include <tee_api_defines.h>
#include "carrier_lock_local.h"

#define TA_UUID            CARRIER_LOCK_UUID
#define TA_FLAGS           (TA_FLAG_MULTI_SESSION | \
                             TA_FLAG_INSTANCE_KEEP_ALIVE | \
                             TA_FLAG_EXEC_DDR)
#define TA_STACK_SIZE      (64 * 1024)
#define TA_DATA_SIZE       (1024 * 1024)

#endif /* USER_TA_HEADER_DEFINES_H */
