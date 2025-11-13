#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <tee_client_api.h>
#include "carrier_lock.h"

static const char *decision_to_string(uint32_t decision) {
    switch (decision) {
        case CARRIER_DECISION_ALLOW: return "UNLOCKED";
        case CARRIER_DECISION_DENY: return "LOCKED";
        default: return "UNKNOWN";
    }
}

static void print_usage(const char *prog) {
    fprintf(stderr,
            "Usage:\n"
            "  %s set-policy <policy.json>\n"
            "  %s status\n",
            prog, prog);
}

static int read_file(const char *path, char **out_buf, size_t *out_len) {
    FILE *f = fopen(path, "rb");
    if (!f)
        return -1;
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return -1;
    }
    long sz = ftell(f);
    if (sz < 0) {
        fclose(f);
        return -1;
    }
    rewind(f);
    char *buf = calloc(1, (size_t)sz + 1);
    if (!buf) {
        fclose(f);
        return -1;
    }
    size_t read = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    if (read != (size_t)sz) {
        free(buf);
        return -1;
    }
    *out_buf = buf;
    if (out_len)
        *out_len = (size_t)sz;
    return 0;
}

static const char *extract_value(const char *key_start, char out[4]) {
    const char *colon = strchr(key_start, ':');
    if (!colon)
        return NULL;
    const char *quote_open = strchr(colon, '"');
    if (!quote_open)
        return NULL;
    quote_open++;
    const char *quote_close = strchr(quote_open, '"');
    if (!quote_close)
        return NULL;
    size_t len = (size_t)(quote_close - quote_open);
    if (len == 0 || len > 3)
        return NULL;

    char digits[3] = {0};
    for (size_t i = 0; i < len; i++) {
        if (!isdigit((unsigned char)quote_open[i]))
            return NULL;
        digits[i] = quote_open[i];
    }

    memset(out, '0', 3);
    if (len == 3) {
        memcpy(out, digits, 3);
    } else {
        memcpy(out + (3 - len), digits, len);
    }
    out[3] = '\0';
    return quote_close + 1;
}

static bool parse_policy_json(const char *json, carrier_whitelist_t *policy) {
    memset(policy, 0, sizeof(*policy));
    const char *cursor = strstr(json, "\"allowed\"");
    if (!cursor)
        return false;

    while (policy->count < 8) {
        const char *mcc_key = strstr(cursor, "\"mcc\"");
        if (!mcc_key)
            break;
        const char *mnc_key = strstr(mcc_key, "\"mnc\"");
        if (!mnc_key)
            break;

        char mcc[4] = {0};
        char mnc[4] = {0};
        const char *after_mcc = extract_value(mcc_key, mcc);
        if (!after_mcc)
            break;
        const char *after_mnc = extract_value(mnc_key, mnc);
        if (!after_mnc)
            break;

        memcpy(policy->entries[policy->count].mcc, mcc, sizeof(mcc));
        memcpy(policy->entries[policy->count].mnc, mnc, sizeof(mnc));
        policy->count++;
        cursor = after_mnc;
    }

    return policy->count > 0;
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

static int send_policy(const carrier_whitelist_t *policy) {
    TEEC_Context ctx;
    TEEC_Session sess;
    TEEC_Result res;
    uint32_t origin = 0;

    res = open_session(&ctx, &sess, &origin);
    if (res != TEEC_SUCCESS) {
        fprintf(stderr, "Failed to open TEEC session: 0x%x (origin %u)\n", res, origin);
        return 1;
    }

    TEEC_Operation op = {0};
    op.paramTypes = TEEC_PARAM_TYPES(TEEC_MEMREF_TEMP_INPUT,
                                     TEEC_NONE,
                                     TEEC_NONE,
                                     TEEC_NONE);
    op.params[0].tmpref.buffer = (void *)policy;
    op.params[0].tmpref.size = sizeof(*policy);

    res = TEEC_InvokeCommand(&sess, CMD_SET_POLICY, &op, &origin);
    if (res != TEEC_SUCCESS)
        fprintf(stderr, "CMD_SET_POLICY failed: 0x%x (origin %u)\n", res, origin);
    else
        printf("Policy loaded with %u allowed carriers.\n", policy->count);

    TEEC_CloseSession(&sess);
    TEEC_FinalizeContext(&ctx);
    return (res == TEEC_SUCCESS) ? 0 : 1;
}

static int query_state(void) {
    TEEC_Context ctx;
    TEEC_Session sess;
    TEEC_Result res;
    uint32_t origin = 0;

    res = open_session(&ctx, &sess, &origin);
    if (res != TEEC_SUCCESS) {
        fprintf(stderr, "Failed to open TEEC session: 0x%x (origin %u)\n", res, origin);
        return 1;
    }

    TEEC_Operation op = {0};
    op.paramTypes = TEEC_PARAM_TYPES(TEEC_VALUE_OUTPUT,
                                     TEEC_NONE,
                                     TEEC_NONE,
                                     TEEC_NONE);
    res = TEEC_InvokeCommand(&sess, CMD_GET_STATE, &op, &origin);
    if (res != TEEC_SUCCESS) {
        fprintf(stderr, "CMD_GET_STATE failed: 0x%x (origin %u)\n", res, origin);
        TEEC_CloseSession(&sess);
        TEEC_FinalizeContext(&ctx);
        return 1;
    }

    const char *state_str = decision_to_string(op.params[0].value.a);
    bool policy_loaded = op.params[0].value.b != 0;
    printf("TA reported state: %s (policy %s)\n",
           state_str,
           policy_loaded ? "loaded" : "missing");

    FILE *f = fopen(CARRIER_STATE_PATH, "r");
    if (f) {
        char line[64] = {0};
        if (fgets(line, sizeof(line), f))
            printf("Host cached state: %s", line);
        fclose(f);
    }

    TEEC_CloseSession(&sess);
    TEEC_FinalizeContext(&ctx);
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    if (strcmp(argv[1], "set-policy") == 0) {
        if (argc < 3) {
            print_usage(argv[0]);
            return 1;
        }
        char *json = NULL;
        if (read_file(argv[2], &json, NULL) != 0) {
            fprintf(stderr, "Failed to read policy file: %s\n", argv[2]);
            return 1;
        }
        carrier_whitelist_t policy = {0};
        bool ok = parse_policy_json(json, &policy);
        free(json);
        if (!ok) {
            fprintf(stderr, "Invalid policy JSON (expecting allowed list of MCC/MNC pairs).\n");
            return 1;
        }
        return send_policy(&policy);
    } else if (strcmp(argv[1], "status") == 0) {
        return query_state();
    }

    print_usage(argv[0]);
    return 1;
}
