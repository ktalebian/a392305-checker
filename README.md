# OEIS A392305: Fill Your Basket

Exact threshold checker for the three-basket game in [OEIS A392305](https://oeis.org/A392305). This verifies **a(21) = a(22) = 9**: the placer can guarantee a gap of at least 9, but cannot guarantee 10.

## Reproduce

Requires a C++20 compiler and about 2 GiB of available RAM. Run the commands sequentially.

```sh
c++ -O3 -std=c++20 a392305-check-through-22.cpp -o basket
./basket 21 9   # can_force=true
./basket 21 10  # can_force=false
./basket 22 9   # can_force=true
./basket 22 10  # can_force=false
```

The memo table takes about 620 MiB for 21 coins and 1,476 MiB for 22 coins. Runtime varies by machine. The checker does not produce a standalone strategy certificate.

## Why the check is exact

The presenter names a basket, then the placer chooses one unused coin to put in it. At the end, the gap is the largest basket total minus the second-largest. The recurrence checks that **every** basket choice has **some** coin choice from which the placer can still force the target. It memoizes equivalent positions after sorting the basket totals. The source documents the safe early exits.

## Attribution and scope

The original OEIS entry is by Ruediger Jehn. The values at 17–20 were previously reported in [PR #803](https://github.com/elder-plinius/V3R1T4S/pull/803); the related archive certifies 17–18. This repository documents the computation for 21–22, with AI-assisted implementation and verification. It does not claim priority over unpublished work or an exact result for 23.
