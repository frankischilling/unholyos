# Single-character marker searches

The reference `Kernel/StrA.HC` implements marker membership through
`StrOcc`. A search with one marker byte can compare that byte directly.
`StrFirstRem` uses the search when there is no destination buffer. With
a destination buffer, it still reads the marker on each iteration because
overlapping writes can change the marker during the scan.

`Linux/Fixtures/MarkerMembershipProbe.HC` checks five workloads and ten
aliasing cases against pinned TempleOS. Each timed sample runs 4,096
iterations containing a copy, first and last searches, and a removal.
The median of five samples is shown below, in milliseconds.

| Marker workload | GCC baseline | GCC candidate | Clang candidate | TempleOS |
| --- | ---: | ---: | ---: | ---: |
| Single byte | 70.083 | 44.136 | 34.520 | 145.986 |
| Four markers | 95.021 | 93.991 | 79.205 | 166.520 |
| Repeated markers | 193.822 | 187.390 | 169.712 | 233.796 |
| High bytes | 90.929 | 89.882 | 81.400 | 176.898 |
| No match | 132.388 | 132.198 | 113.362 | 228.870 |

All four runs returned identical result checksums and aliasing hash
`bbfb6c434404da81`. The GCC single-marker median decreased by 37%.
The other GCC medians changed by less than 4%, which is not sufficient
to establish a speedup on this shared host. No Clang baseline was measured.
These timings measure string operations, not desktop frame rates.

The measurements used QEMU 8.2.2, one vCPU, 512 MiB, host CPU 8,
GCC 13.3.0 and Clang 20.1.2. Other builds were active on the host.
Baseline revision: `cfa75546bf50f2e85ab7aad80a55cbf73a462fa7`.
The optimization was measured at `e684a3a2`; the expanded regression
fixture also passed against pinned TempleOS and in both native builds.
Reference DVD SHA-256:
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.

## Reproduction

```sh
make -j6 BUILD=build/gcc build/gcc/unholyos.iso build/gcc/Linux/TestBoot
taskset -c 8 build/gcc/Linux/TestBoot --marker-membership \
  qemu-system-x86_64 build/gcc/unholyos.iso build/gcc-marker
taskset -c 8 build/gcc/Linux/TestBoot --marker-membership-reference \
  qemu-system-x86_64 /path/to/TempleOS.iso build/stock-marker
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 \
  build/clang/unholyos.iso build/clang/Linux/TestBoot
taskset -c 8 build/clang/Linux/TestBoot --marker-membership \
  qemu-system-x86_64 build/clang/unholyos.iso build/clang-marker
```

`make test-strings` checks the deterministic regression cases in source and
compiled modules, including a destination that overlaps the marker buffer.
