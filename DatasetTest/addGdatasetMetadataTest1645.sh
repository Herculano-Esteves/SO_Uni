#!/bin/bash
# Script to add document metadata from the Gcatalog file using dclient.
# Usage: ./addGdatasetMetadata.sh <Gcatalog_file>

# Check if exactly one argument (the input file) is provided
if [ "$#" -ne 1 ]; then
    echo "Usage: $0 <Gcatalog_file>"
    exit 1
fi

INPUT_FILE="$1"

# Check if input file exists before proceeding
if [ ! -f "$INPUT_FILE" ]; then
    echo "Error: File '$INPUT_FILE' not found."
    exit 1
fi

# Start timer (milliseconds since epoch)
START_TIME=$(date +%s%3N)

# Initialize a counter
COUNT=0
LIMIT=1645

# Read the input file line by line, skipping header
while IFS=$'\t' read -r filename title year authors; do
    # Stop after 1645 runs
    if [ "$COUNT" -ge "$LIMIT" ]; then
        break
    fi

    COUNT=$((COUNT + 1))

    # Run in background
    ./bin/dclient -a "$title" "$authors" "$year" "$filename" &

done < <(tail -n +2 "$INPUT_FILE")

# Do not wait for any background processes

# End timer
END_TIME=$(date +%s%3N)

# Calculate elapsed time in milliseconds
ELAPSED=$((END_TIME - START_TIME))

echo -e "\nLaunched $COUNT dclient processes (non-blocking)."
echo "Total launch time: ${ELAPSED} ms"
