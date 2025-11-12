#!/bin/bash
# Launch OP-TEE QEMU (assumes optee-qemu environment available)
set -euo pipefail

if [[ -z "${OPTEE_QEMU_LAUNCH:-}" ]]; then
  cat <<'MSG'
OPTEE_QEMU_LAUNCH is unset.
Run your OP-TEE build manually (e.g. `cd $OPTEE && make -j run`) or export
OPTEE_QEMU_LAUNCH with the command needed to boot QEMU, then re-run this script.

Before booting:
  1. Build the TA (make -C ta) and host tools (make -C host).
  2. Copy `ta/*.ta` and host binaries into the OP-TEE rootfs overlay.
  3. Inside QEMU, run `carrier_lockctl`, `carrier_lockd`, and `simctl` as described in docs/README.md.
MSG
  exit 1
fi

echo "Launching OP-TEE QEMU via: ${OPTEE_QEMU_LAUNCH}"
eval "${OPTEE_QEMU_LAUNCH}"
