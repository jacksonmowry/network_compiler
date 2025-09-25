#!/usr/bin/env bash

runs=${1}

for network in {004..304..4}; do
    bash scripts/benchmark.bash networks/0${network}_row_1_7.json ${runs}
done
