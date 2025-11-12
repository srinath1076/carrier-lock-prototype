#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE

#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <tee_client_api.h>
#include <time.h>
#include <unistd.h>
#include "carrier_lock.h"

static volatile sig_atomic_t keep_running = 1;

static void handle_stop(int signal) {
    (void)signal;
    keep_running = 0;
}

static const char *decision_to_string(uint32_t decision) {
    switch (decision) {
        case CARRIER_DECISION_ALLOW: return "UNLOCKED";
        case CARRIER_DECISION_DENY: return "LOCKED";
        default: return "UNKNOWN";
    }
}

static int read_sim_event(carrier_query_t *query) {
    if (!query)
        return -1;
    FILE *f = fopen(CARRIER_SIM_EVENT_PATH, "r");
    if (!f)
        return -1;

    char mcc[4] = {0};
    char mnc[4] = {0};
    int count = fscanf(f, "%3s %3s", mcc, mnc);
    fclose(f);
    if (count != 2)
        return -1;

    memset(query, 0, sizeof(*query));
    strncpy(query->mcc, mcc, sizeof(query->mcc) - 1);
    strncpy(query->mnc, mnc, sizeof(query->mnc) - 1);
    return 0;
}

static void write_state_file(uint32_t decision, const carrier_query_t *query) {
    FILE *f = fopen(CARRIER_STATE_PATH, "w");
    if (!f)
        return;
    time_t now = time(NULL);
    fprintf(f, "%s for MCC=%s MNC=%s at %ld\n",
            decision_to_string(decision),
            query->mcc,
            query->mnc,
            (long)now);
    fclose(f);
}

static TEEC_Result open_session(TEEC_Context *ctx, TEEC_Session *sess, uint32_t *origin) {
    TEEC_UUID uuid = CARRIER_LOCK_UUID;
    TEEC_Result res = TEEC_InitializeContext(NULL, ctx);
    if (res != TEEC_SUCCESS)
        return res;
    res = TEEC_OpenSession(ctx, sess, &uuid, TEEC_LOGIN_PUBLIC, NULL, NULL, origin);
    if (res != TEEC_SUCCESS)
        TEEC_FinalizeContext(ctx);
    return res;
}

static TEEC_Result query_decision(TEEC_Session *sess, const carrier_query_t *query, uint32_t *decision, uint32_t *origin) {
    TEEC_Operation op = {0};
    op.paramTypes = TEEC_PARAM_TYPES(TEEC_MEMREF_TEMP_INPUT,
                                     TEEC_VALUE_OUTPUT,
                                     TEEC_NONE,
                                     TEEC_NONE);
    op.params[0].tmpref.buffer = (void *)query;
    op.params[0].tmpref.size = sizeof(*query);
    TEEC_Result res = TEEC_InvokeCommand(sess, CMD_GET_DECISION, &op, origin);
    if (res == TEEC_SUCCESS)
        *decision = (uint32_t)op.params[1].value.a;
    return res;
}

int main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    signal(SIGINT, handle_stop);
    signal(SIGTERM, handle_stop);

    TEEC_Context ctx;
    TEEC_Session sess;
    uint32_t origin = 0;
    TEEC_Result res = open_session(&ctx, &sess, &origin);
    if (res != TEEC_SUCCESS) {
        fprintf(stderr, "carrier_lockd: failed to open TEEC session: 0x%x (origin %u)\n", res, origin);
        return 1;
    }

    printf("carrier_lockd: monitoring %s for SIM changes...\n", CARRIER_SIM_EVENT_PATH);
    time_t last_mtime = 0;

    while (keep_running) {
        struct stat st = {0};
        if (stat(CARRIER_SIM_EVENT_PATH, &st) == 0 && st.st_mtime != last_mtime) {
            last_mtime = st.st_mtime;
            carrier_query_t query = {0};
            if (read_sim_event(&query) == 0) {
                uint32_t decision = CARRIER_DECISION_UNKNOWN;
                res = query_decision(&sess, &query, &decision, &origin);
                if (res == TEEC_SUCCESS) {
                    printf("carrier_lockd: MCC=%s MNC=%s => %s\n",
                           query.mcc,
                           query.mnc,
                           decision_to_string(decision));
                    write_state_file(decision, &query);
                } else if (res == TEEC_ERROR_BAD_STATE) {
                    printf("carrier_lockd: policy not loaded; please run carrier_lockctl set-policy first.\n");
                } else {
                    fprintf(stderr, "carrier_lockd: CMD_GET_DECISION failed: 0x%x (origin %u)\n", res, origin);
                }
            }
        }
        usleep(250000);
    }

    printf("carrier_lockd: shutting down.\n");
    TEEC_CloseSession(&sess);
    TEEC_FinalizeContext(&ctx);
    return 0;
}
