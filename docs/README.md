Carrier Lock Prototype - OP-TEE QEMU version
============================================

This repository mirrors the functional spec in `docs/spec.md` / `docs/carrier-lock-prototype-functional-spec.pdf`.

Quick start
-----------

1. Generate a sample whitelist policy JSON:
   ```bash
   ./scripts/gen_policy.sh
   ```
2. Build TA and host utilities (toolchains must be available). Before building the host utilities, build/export `optee_client` on your Linux box (`cd $HOME/optee/optee_client && make && make install` or `make export`) so the headers land under `$HOME/optee/optee_client/out/export`:
   ```bash
   make -C ta
   make -C host
   ```
   On Linux install the OP-TEE client dev package (e.g. `sudo apt install optee-client optee-client-dev`) so the Makefile can find `tee_client_api.h` via `pkg-config tee_client`.
3. Launch OP-TEE QEMU via `./scripts/run_qemu.sh`, copy the host binaries into the rootfs, and inside QEMU run:
   ```bash
   carrier_lockctl set-policy allow_404_10.json
   carrier_lockd &
   simctl 404 010  # expect UNLOCKED
   simctl 310 260  # expect LOCKED
   carrier_lockctl status
   ```
   MCC/MNC values must always be 3-digit strings; pad with a leading zero when needed (`010`).

Artifacts
---------

- Host daemon (`carrier_lockd`) monitors `/tmp/sim_event.txt` and writes results to `/tmp/carrier_state.txt`.
- `carrier_lockctl` parses JSON whitelist policies and queries TA state.
- `simctl` is the SIM/eSIM change generator feeding the daemon.
- The Trusted Application stores the whitelist securely (persisted across reboots) and answers allow/deny commands.
