#!/usr/bin/env python3

import numpy as np

arr = np.loadtxt("desktop_surface.csv", delimiter=",")

size = 0
for network in arr:
    size = size + 4

    activity = -1
    for time in network:
        activity = activity + 1

        print(f"{size},{activity},{time}")
