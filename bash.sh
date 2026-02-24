#!/bin/bash
# Create file to store results
output_file="results.txt"

# Loop from 1 to 100 threads testing the program.
for threads in {1..100}; do
    real_time=$( (time ./mdu /pkg -j$threads) 2>&1 | grep real | awk '{print $2}')
    # Write results to file
    echo "$threads $real_time" >> "$output_file"
done