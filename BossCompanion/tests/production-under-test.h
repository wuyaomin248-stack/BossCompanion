/* run.py copies current production bytes once per run and checks SHA-256 before/after.
 * Baseline is never sourced from 017/mutant.c. Only negative controls override it. */
#ifndef BOSS_SOURCE
#define BOSS_SOURCE "production-baseline.c"
#endif
#include BOSS_SOURCE
