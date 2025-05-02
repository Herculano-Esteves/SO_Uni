#!/bin/bash
# Script to run dclient -s ola multiple times in background and wait for all to finish.

# Start timer
START_TIME=$(date +%s%3N)

TOTAL_COUNT=0
REPEAT_TIMES=1
LIMIT_PER_RUN=3

for run in $(seq 1 "$REPEAT_TIMES"); do
    echo "====== Run #$run ======"
    
    for ((i = 1; i <= LIMIT_PER_RUN; i++)); do
        TOTAL_COUNT=$((TOTAL_COUNT + 1))
        echo "Running ./bin/dclient -s ola (request #$TOTAL_COUNT)"
        ./bin/dclient -s ola 10 &
    done
done

# Wait for all background processes to complete
wait

# End timer
END_TIME=$(date +%s%3N)
ELAPSED=$((END_TIME - START_TIME))

echo -e "\nCompleted $TOTAL_COUNT dclient -s ola processes."
echo "Total execution time: ${ELAPSED} ms"
