#!/usr/bin/env bash

set -euo pipefail
export LC_ALL=C

MPIEXEC="/c/Program Files/Microsoft MPI/Bin/mpiexec.exe"
EXE="./build-ucrt64/mpi.exe"
IMAGE="images/input_4k.jpg"

DIR="outputs/mpi_benchmark"
CSV="$DIR/mpi_results.csv"
SUMMARY="$DIR/mpi_summary.csv"

mkdir -p "$DIR"

if [[ ! -f "$IMAGE" ]]; then
    echo "ERROR: Input image not found!"
    exit 1
fi

if [[ ! -f "$EXE" ]]; then
    echo "ERROR: MPI executable not found!"
    exit 1
fi

echo "Processes,Run,Preprocess_ms,Sobel_ms,Postprocess_ms,Halo_ms,Communication_ms,Total_ms,EdgePixels" > "$CSV"

echo "========================================"
echo "       MPI 4K PERFORMANCE TEST"
echo "========================================"

for p in 1 2 4 8
do
    echo ""
    echo "Testing $p processes..."

    for run in 1 2 3 4 5
    do
        echo "Process: $p | Run: $run/5"

        LOG="$DIR/p${p}_run${run}.txt"
        OUTPUT="$DIR/p${p}_run${run}.png"

        "$MPIEXEC" -n "$p" "$EXE" "$IMAGE" "$OUTPUT" > "$LOG" 2>&1

        awk -F ':' -v p="$p" -v run="$run" '
        /^Preprocess /       {pre=$2+0; a=1}
        /^Process \(Sobel\)/ {sobel=$2+0; b=1}
        /^Postprocess /      {post=$2+0; c=1}
        /^Halo Exchange /    {halo=$2+0; d=1}
        /^Communication +:/  {comm=$2+0; e=1}
        /^Total pipeline /   {total=$2+0; f=1}
        /^Edge pixels /      {edges=$2+0; g=1}
        /^Status /           {ok=($2 ~ /SUCCESS/)}
        END {
            if (!ok || !a || !b || !c || !d || !e || !f || !g || total <= 0)
                exit 1

            printf "%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%d\n",
            p,run,pre,sobel,post,halo,comm,total,edges
        }' "$LOG" >> "$CSV"

    done
done

echo ""
echo "========================================"
echo "          PERFORMANCE RESULTS"
echo "========================================"

echo "Processes,Average_ms,Speedup,Efficiency_percent" > "$SUMMARY"

awk -F ',' -v summary="$SUMMARY" '
NR > 1 {
    sum[$1]+=$8
    count[$1]++
}
END {
    baseline=sum[1]/count[1]

    printf "%-12s %-14s %-12s %-12s\n",
    "Processes","Average(ms)","Speedup","Efficiency"

    for(p=1;p<=8;p*=2) {
        avg=sum[p]/count[p]
        speedup=baseline/avg
        efficiency=100*speedup/p

        printf "%-12d %-14.3f %-12.3f %.2f%%\n",
        p,avg,speedup,efficiency

        printf "%d,%.3f,%.3f,%.2f\n",
        p,avg,speedup,efficiency >> summary
    }
}' "$CSV"

echo ""
echo "========================================"
echo "           OUTPUT VALIDATION"
echo "========================================"

REFERENCE="$DIR/p1_run1.png"
ERRORS=0

for p in 1 2 4 8
do
    for run in 1 2 3 4 5
    do
        OUTPUT="$DIR/p${p}_run${run}.png"

        if cmp -s "$REFERENCE" "$OUTPUT"; then
            echo "Process $p - Run $run: PASS"
        else
            echo "Process $p - Run $run: DIFFERENT"
            ERRORS=$((ERRORS+1))
        fi
    done
done

echo ""

if [[ "$ERRORS" -eq 0 ]]; then
    echo "VALIDATION: ALL 20 OUTPUTS IDENTICAL"
else
    echo "VALIDATION: $ERRORS DIFFERENT OUTPUTS"
fi

echo ""
echo "Raw results: $CSV"
echo "Summary: $SUMMARY"
echo "BENCHMARK COMPLETED"
