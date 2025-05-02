#!/bin/bash
# Script to add document metadata from the Gcatalog file using dclient.
# Usage: ./addGdatasetMetadata.sh <Gcatalog_file>

# Check for input argument
if [ "$#" -ne 1 ]; then
    echo "Usage: $0 <Gcatalog_file>"
    exit 1
fi

INPUT_FILE="$1"

# Check input file exists
if [ ! -f "$INPUT_FILE" ]; then
    echo "Error: File '$INPUT_FILE' not found."
    exit 1
fi

# Total start time
START_TIME=$(date +%s%3N)

TOTAL_COUNT=0
REPEAT_TIMES=10
LIMIT_PER_RUN=1645

for run in $(seq 1 "$REPEAT_TIMES"); do
    echo "====== Run #$run ======"
    COUNT=0

    while IFS=$'\t' read -r filename title year authors; do
        if [ "$COUNT" -ge "$LIMIT_PER_RUN" ]; then
            break
        fi

        COUNT=$((COUNT + 1))
        TOTAL_COUNT=$((TOTAL_COUNT + 1))

        # Launch in background
        ./bin/dclient -a "$title" "$authors" "$year" "$filename" &
        
    done < <(tail -n +2 "$INPUT_FILE")
done

# End timer
END_TIME=$(date +%s%3N)
ELAPSED=$((END_TIME - START_TIME))

echo -e "\nLaunched $TOTAL_COUNT dclient processes (non-blocking)."
echo "Total execution time for 10 runs: ${ELAPSED} ms"
