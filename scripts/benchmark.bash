#!/usr/bin/env bash

network=${1}
runs=${2}

bin/network_compiler "${network}" >/tmp/out.h
gcc -O3 -march=native 10_row.c -I/tmp -o /tmp/a.out

output=($(
    for activity in {00..99}; do
        ./10_row 0.${activity} ${runs} | tail -1 | awk '{printf("%.6f\n", 1/$1)}'
    done &&
        ./10_row 1 1000 | tail -1 | awk '{printf("%.6f\n", 1/$1)}'
)) #| awk '{total+=$1;count++} END {printf("%.6f\n", total/count)}'

printf '%s,' "${output[@]}"
printf '\n'
