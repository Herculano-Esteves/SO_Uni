#!/bin/bash
# Script to add document metadata from the Gcatalog file using dclient asynchronously.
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

# Maximum number of concurrent dclient processes
MAX_CONCURRENT=50

# Initialize a counter for processing documents
COUNT=0

# Array to store PIDs of background processes
declare -a PIDS

# Function to wait for available slots
wait_for_slot() {
    while [ ${#PIDS[@]} -ge $MAX_CONCURRENT ]; do
        # Check each PID to see if it has completed
        for i in "${!PIDS[@]}"; do
            if ! ps -p "${PIDS[i]}" > /dev/null; then
                # Process has completed, remove its PID
                unset PIDS[i]
            fi
        done
        # If still at max capacity, sleep briefly
        [ ${#PIDS[@]} -ge $MAX_CONCURRENT ] && sleep 0.1
    done
}

# Read the input file line by line, using tab ('\t') as a delimiter
# The first line (header) is skipped
while IFS=$'\t' read -r filename title year authors; do
    COUNT=$((COUNT + 1))

    # Print document metadata being processed
    echo "------------------------"
    echo "Filename: $filename"
    echo "Title: $title"
    echo "Year: $year"
    echo "Authors: $authors"

    # Wait for an available slot
    wait_for_slot

    # Call dclient in the background and capture its PID
    ./bin/dclient -a "$title" "$authors" "$year" "$filename" &
    PIDS+=($!)

    sleep 0.01

done < <(tail -n +2 "$INPUT_FILE")

# Wait for all background processes to complete
for pid in "${PIDS[@]}"; do
    wait $pid
    if [ $? -ne 0 ]; then
        echo "Warning: dclient process (PID $pid) failed."
    fi
done

echo -e "\nAdded metadata for $COUNT files."