#!/bin/bash
# Generate a simple whitelist policy JSON for testing
OUTFILE=${1:-allow_404_10.json}
cat > "${OUTFILE}" <<JSON
{
  "allowed": [
    {"mcc": "404", "mnc": "10"}
  ]
}
JSON
echo "Created ${OUTFILE}"
