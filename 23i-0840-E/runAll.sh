#!/bin/bash
# Experiment runner for report

DATASETS=("email-Eu-core.txt" "facebook_combined.txt" "cit-Patents.txt")
VERSIONS=("task1_v0" "task1_v1" "task1_v2" "task1_v3" "task1_v4" "task1_v5")

echo "| Dataset | Version | Vertices | Edges | Triangle Count | Time (s) |"
echo "|---|---|---|---|---|---|"

for ds in "${DATASETS[@]}"; do
    if [ -f "$ds" ]; then
        for v in "${VERSIONS[@]}"; do
            # Run and capture output
            OUT=$(./$v "$ds")
            VERTICES=$(echo "$OUT" | grep "Number of vertices" | cut -d':' -f2 | xargs)
            EDGES=$(echo "$OUT" | grep "Number of edges" | cut -d':' -f2 | xargs)
            COUNT=$(echo "$OUT" | grep "Total triangle count" | cut -d':' -f2 | xargs)
            TIME=$(echo "$OUT" | grep "Execution time" | cut -d':' -f2 | xargs | sed 's/ s//')
            
            echo "| $ds | $v | $VERTICES | $EDGES | $COUNT | $TIME |"
        done
    else
        echo "Missing $ds"
    fi
done
