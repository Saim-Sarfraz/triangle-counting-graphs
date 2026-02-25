#!/bin/bash

# Saim_23i-0840_Assignment2 Reproducibility Script

DATASET="email-Eu-core.txt"
if [ ! -f "$DATASET" ]; then
    echo "Dataset $DATASET not found. Please provide path to dataset as first argument."
    if [ ! -z "$1" ]; then
        DATASET=$1
    else
        exit 1
    fi
fi

echo "--- Compiling all versions ---"
make clean
make

echo ""
echo "--- Running Experiments on $DATASET ---"
echo "Format: Version | Triangle Count | Time (s)"
echo "----------------------------------------"

for v in {1..5}
do
    OUT=$(./task1_v$v $DATASET)
    COUNT=$(echo "$OUT" | grep "Total triangle count" | cut -d':' -f2 | xargs)
    TIME=$(echo "$OUT" | grep "Execution time" | cut -d':' -f2 | xargs)
    echo "Version $v | $COUNT | $TIME"
done

echo "----------------------------------------"
echo "Reproducibility completed."
