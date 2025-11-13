# Carrier Lock Prototype — Functional Specification

Source reference: `docs/carrier-lock-prototype-functional-spec.pdf`

## 1. Purpose

A minimal proof-of-concept to demonstrate a headless carrier-lock enforcement flow inside the OP-TEE emulator (ARM v8 QEMU). The Trusted Application (TA) securely holds a whitelist of permitted mobile carriers (MCC/MNC pairs). The host daemon simulates SIM changes and queries the TA to determine whether the device should be considered `LOCKED` or `UNLOCKED`.

## 2. Architecture

| Component | Role | Runs in |
|-----------|------|---------|
| `carrier_lockd` | Main host daemon; connects to TA, keeps current state | Normal World |
| `simctl` | CLI to simulate SIM/eSIM change | Normal World |
| `carrier_lockctl` | CLI to view lock status or set policy | Normal World |
| `carrier_lock.ta` | OP-TEE Trusted Application holding whitelist & logic | Secure World |

## 3. Functional Flow

- **Policy Initialization:** JSON whitelist sent from host → stored securely in TA.
- **Carrier Change Event:** SIM change simulated → daemon queries TA → TA checks whitelist → returns ALLOW/DENY.
- **Status Query:** Host queries TA or local state.

## 4. TA Specification

**UUID**

```c
#define CARRIER_LOCK_UUID \
    {0x9a1bc2d3, 0x4e5f, 0x6107, {0x89, 0xab, 0xcd, 0xef, 0x01, 0x23, 0x45, 0x67}}
```

> Note: Both MCC and MNC must be encoded as 3-digit strings. If your carrier
> uses a 2-digit MNC, left-pad it with a `0` (e.g., `"010"`).

**Commands**

| ID | Name | Purpose |
|----|------|---------|
| 0 | `CMD_SET_POLICY` | Store whitelist |
| 1 | `CMD_GET_DECISION` | Check if MCC/MNC allowed |
| 2 | `CMD_GET_STATE` | Return last decision |

**Data Structure**

```c
typedef struct {
    uint32_t count;
    struct {
        char mcc[4];
        char mnc[4];
    } entries[8];
} carrier_whitelist_t;
```

**Logic**

- On `CMD_SET_POLICY` → save whitelist.
- On `CMD_GET_DECISION` → compare MCC/MNC; return ALLOW or DENY.
- On `CMD_GET_STATE` → return last decision.
- Whitelist persists across TA restarts via secure storage.

## 5. Host Components

- **`carrier_lockd`:** opens TEEC session, polls `/tmp/sim_event.txt`, invokes TA.
- **`simctl`:** writes simulated MCC/MNC to `/tmp/sim_event.txt`.
- **`carrier_lockctl`:** CLI to set policy and query status.

## 6. Policy Example

```json
{
  "allowed": [
    {"mcc": "404", "mnc": "010"},
    {"mcc": "310", "mnc": "260"}
  ]
}
```

## 7. Execution Steps

1. `./scripts/gen_policy.sh`
2. `make -C ta`
3. `make -C host`
4. `./scripts/run_qemu.sh`
5. Inside QEMU:
- `carrier_lockctl set-policy allow_404_10.json`
- `carrier_lockd &` (daemon must run to observe SIM changes)
- `simctl 404 010` → `UNLOCKED`
- `simctl 310 260` → `LOCKED`

## 8. Logging & Outputs

- TA logs via `IMSG()`.
- Host logs to stdout and `/tmp/carrier_state.txt`.

## 9. Future Extensions

HMAC-signed policy, unlock token, port to Trustonic/Android, modem-level enforcement.

## 10. Directory Summary

| Path | Description |
|------|-------------|
| `host/` | Daemon + CLI utilities |
| `ta/` | Trusted Application |
| `include/` | Shared headers |
| `scripts/` | Build/run helpers |
| `docs/` | Specs & notes |
