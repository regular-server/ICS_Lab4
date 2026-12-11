/*
 * solver.c - Infer cache geometry and policies from hits and misses.
 */
#include "solver.h"

/* Any absent block must produce a miss before it can be loaded again. */
static int all_resident(uint32_t stride, int first, int count)
{
    for (int i = first; i < first + count; i++)
        if (!cache_load(stride * (uint32_t)i))
            return 0;
    return 1;
}

static int fits(uint32_t stride, int count)
{
    cache_flush();
    for (int i = 0; i < count; i++)
        cache_load(stride * (uint32_t)i);
    return all_resident(stride, 0, count);
}

static int find_policy(uint32_t stride, int E)
{
    enum { TRIALS = 16 };
    int policy = -1;

    for (int extra = 1; extra <= TRIALS; extra++) {
        cache_flush();
        for (int i = 0; i < E + extra; i++)
            cache_load(stride * (uint32_t)i);

        /* FIFO and LRU both retain the last E distinct blocks here. */
        if (!all_resident(stride, extra, E))
            return POLICY_RANDOM;

        uint32_t oldest = stride * (uint32_t)extra;
        cache_load(oldest);
        cache_load(stride * (uint32_t)(E + extra));
        int observed = cache_load(oldest) ? POLICY_LRU : POLICY_FIFO;

        if (policy != -1 && policy != observed)
            return POLICY_RANDOM;
        policy = observed;
    }
    return policy;
}

void solve(void)
{
    enum { MAX_SET_BITS = 9, MAX_WAYS = 16 };
    int b = 0;

    /* The first power-of-two offset outside block zero is its size. */
    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        b++;

    uint32_t max_stride = 1u << (b + MAX_SET_BITS);
    int E = 1;
    while (E < MAX_WAYS && fits(max_stride, E + 1))
        E++;

    int s = 1;
    while (s < MAX_SET_BITS && fits(1u << (b + s), E + 1))
        s++;

    int policy = E == 1 ? POLICY_LRU : find_policy(1u << (b + s), E);

    cache_flush();
    cache_store(0);
    int write_allocate = cache_load(0);
    report(b, s, E, policy, write_allocate);
}
