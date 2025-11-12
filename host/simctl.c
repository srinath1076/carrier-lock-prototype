#include <stdio.h>
#include <string.h>
#include "carrier_lock.h"

static int is_valid_code(const char *code) {
    if (strlen(code) != 3)
        return 0;
    for (size_t i = 0; i < 3; i++) {
        if (code[i] < '0' || code[i] > '9')
            return 0;
    }
    return 1;
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        printf("Usage: simctl <mcc> <mnc>\n");
        return 1;
    }
    if (!is_valid_code(argv[1]) || !is_valid_code(argv[2])) {
        fprintf(stderr, "Codes must be three-digit MCC/MNC values.\n");
        return 1;
    }

    printf("Simulating SIM change: MCC=%s MNC=%s\n", argv[1], argv[2]);
    FILE *f = fopen(CARRIER_SIM_EVENT_PATH, "w");
    if (!f) {
        perror("Failed to write sim event");
        return 1;
    }
    fprintf(f, "%s %s\n", argv[1], argv[2]);
    fclose(f);
    return 0;
}
