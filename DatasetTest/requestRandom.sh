#!/bin/bash
# Script to run 1000 randomized dclient commands in background and wait for all to finish.

# Start timer
START_TIME=$(date +%s%3N)

TOTAL_COUNT=0
TOTAL_REQUESTS=100
MAX_INDEX=1645

for ((i = 1; i <= TOTAL_REQUESTS; i++)); do
    TOTAL_COUNT=$((TOTAL_COUNT + 1))
    
    # Generate a random number between 0 and 99
    RAND=$((RANDOM % 100))
    # Generate a random N between 1 and MAX_INDEX
    N=$((1 + RANDOM % MAX_INDEX))

    if [ "$RAND" -lt 10 ]; then
        echo "[$TOTAL_COUNT] ./bin/dclient -s \"ola\" 10"
        ./bin/dclient -s "ola" 10 &
    elif [ "$RAND" -lt 65 ]; then
        echo "[$TOTAL_COUNT] ./bin/dclient -l $N \"ola\""
        ./bin/dclient -l "$N" "ola" &
    else
        echo "[$TOTAL_COUNT] ./bin/dclient -c $N"
        ./bin/dclient -c "$N" &
    fi
done

# Wait for all background processes to complete
wait

# End timer
END_TIME=$(date +%s%3N)
ELAPSED=$((END_TIME - START_TIME))

echo -e "\nCompleted $TOTAL_COUNT randomized dclient processes."
echo "Total execution time: ${ELAPSED} ms"
