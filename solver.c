/*
 * solver.c - Cache Lab Bonus: infer b, s, E, policy and write_allocate.
 *
 * 1. b: load block 0, probe power-of-two offsets; the first miss is the
 *    first byte of the next block.
 * 2. capacity C = 2^s * E: load n distinct blocks, then reload them.  If
 *    n <= C nothing is evicted and every reload hits; the largest such n is
 *    the capacity, which does not depend on the replacement policy.  C is
 *    then factored into (2^s, E) pairs and a hit/miss replay picks the pair
 *    when more than one factorization exists.
 * 3. policy: for E > 1, fill one set, touch the oldest block, insert one
 *    more, then see which block survived.  LRU evicts the block after the
 *    touched one, FIFO evicts the touched one; a random cache does not
 *    repeat one pattern every trial.
 * 4. write_allocate: flush, store X, load X.  A hit means the store brought
 *    the block in.
 */
#include "solver.h"

#define MAX_SET 512
#define MAX_E 16
#define MAX_SEQ 2000
#define N_SEQ 3
#define N_TRIAL 20

static int g_b, g_s, g_E;
static unsigned char v_[MAX_SET][MAX_E];
static uint32_t tg_[MAX_SET][MAX_E];
static int age_[MAX_SET][MAX_E];
static int ins_[MAX_SET][MAX_E];

static uint32_t seq[MAX_SEQ];
static unsigned char obs[MAX_SEQ];

static const int e_list[9] = {1, 2, 3, 4, 5, 6, 8, 12, 16};
static const uint32_t span[N_SEQ] = {8192u, 600u, 48u};

static uint32_t rng_state = 2463534242u;

static uint32_t rnd(void)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return rng_state;
}

static int find_b(void)
{
    int b = 0;

    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        b++;
    return b;
}

/* allfit: after touching n distinct blocks, are all n still resident? */
static int allfit(int n)
{
    int i;

    if (n <= 0)
        return 1;
    cache_flush();
    for (i = 0; i < n; i++)
        cache_load((uint32_t)i << g_b);
    for (i = 0; i < n; i++) {
        if (!cache_load((uint32_t)i << g_b))
            return 0;
    }
    return 1;
}

static int find_capacity(void)
{
    int p = 1, lo, hi, mid;

    while (p < 8192 && allfit(p))
        p <<= 1;
    if (p == 8192 && allfit(8192))
        return 8192;

    lo = p >> 1;
    hi = p;
    while (hi - lo > 1) {
        mid = (lo + hi) / 2;
        if (allfit(mid))
            lo = mid;
        else
            hi = mid;
    }
    return lo;
}

static int simulate(int s, int E, int policy)
{
    int sets = 1 << s;
    int i, j, k, clock = 0, iclock = 0, mism = 0;

    for (i = 0; i < sets; i++) {
        for (j = 0; j < E; j++) {
            v_[i][j] = 0;
            tg_[i][j] = 0;
            age_[i][j] = 0;
            ins_[i][j] = 0;
        }
    }

    for (k = 0; k < MAX_SEQ; k++) {
        uint32_t addr = seq[k];
        int set = (addr >> g_b) & (sets - 1);
        uint32_t tag = addr >> (s + g_b);
        int hit = 0, victim = -1;

        for (j = 0; j < E; j++) {
            if (v_[set][j] && tg_[set][j] == tag) {
                hit = 1;
                break;
            }
        }
        if (hit) {
            age_[set][j] = ++clock;
        } else {
            for (j = 0; j < E; j++) {
                if (!v_[set][j]) {
                    victim = j;
                    break;
                }
            }
            if (victim < 0) {
                victim = 0;
                for (j = 1; j < E; j++) {
                    if (policy == POLICY_LRU) {
                        if (age_[set][j] < age_[set][victim])
                            victim = j;
                    } else {
                        if (ins_[set][j] < ins_[set][victim])
                            victim = j;
                    }
                }
            }
            v_[set][victim] = 1;
            tg_[set][victim] = tag;
            age_[set][victim] = ++clock;
            ins_[set][victim] = ++iclock;
        }
        if (hit != (int)obs[k])
            mism++;
    }
    return mism;
}

static void build_seq(uint32_t range)
{
    int i;

    rng_state ^= (uint32_t)(g_b * 2654435761u) + range;
    for (i = 0; i < MAX_SEQ; i++)
        seq[i] = (rnd() % range) << g_b;
    cache_flush();
    for (i = 0; i < MAX_SEQ; i++)
        obs[i] = (unsigned char)cache_load(seq[i]);
}

/* Pick (s, E) among the factorizations of cap by replaying traces. */
static void choose_geometry(int cap)
{
    static int cs[32][2];
    static int sum[32][2];
    int nc = 0, c, p, q, s, e;
    int best = 0x7fffffff, best_s = 1, best_e = 1, exact = 0;

    for (s = 1; s <= 9; s++) {
        for (e = 0; e < 9; e++) {
            int E = e_list[e];

            if (cap <= 0 || (long)(1 << s) * E != (long)cap)
                continue;
            if (nc < 32) {
                cs[nc][0] = s;
                cs[nc][1] = E;
                sum[nc][0] = 0;
                sum[nc][1] = 0;
                nc++;
            }
        }
    }

    for (q = 0; q < N_SEQ; q++) {
        build_seq(span[q]);
        for (c = 0; c < nc; c++)
            for (p = 0; p < 2; p++)
                sum[c][p] += simulate(cs[c][0], cs[c][1], p);
    }

    for (c = 0; c < nc; c++) {
        for (p = 0; p < 2; p++) {
            if (sum[c][p] < best) {
                best = sum[c][p];
                best_s = cs[c][0];
                best_e = cs[c][1];
            }
            if (sum[c][p] == 0)
                exact = 1;
        }
    }
    if (exact) {
        for (c = 0; c < nc; c++) {
            for (p = 0; p < 2; p++) {
                if (sum[c][p] == 0) {
                    best_s = cs[c][0];
                    best_e = cs[c][1];
                }
            }
        }
    }

    g_s = best_s;
    g_E = best_e;
}
/* Fill a set, touch the oldest block, insert one more, see who survived. */
static int find_policy(void)
{
    int trial, i;
    int all_lru = 1, all_fifo = 1;
    uint32_t stride = (uint32_t)1 << (g_s + g_b);

    for (trial = 0; trial < N_TRIAL; trial++) {
        int h0, h1;

        cache_flush();
        for (i = 0; i < g_E; i++)
            cache_load((uint32_t)i * stride);
        cache_load(0);
        cache_load((uint32_t)g_E * stride);
        h0 = cache_load(0);
        h1 = cache_load(stride);
        if (!(h0 == 1 && h1 == 0))
            all_lru = 0;
        if (!(h0 == 0 && h1 == 0))
            all_fifo = 0;
    }
    if (all_lru)
        return POLICY_LRU;
    if (all_fifo)
        return POLICY_FIFO;
    return POLICY_RANDOM;
}

static int find_wa(void)
{
    cache_flush();
    cache_store(0);
    return cache_load(0);
}

void solve(void)
{
    int cap, policy;

    g_b = find_b();
    cap = find_capacity();
    choose_geometry(cap);

    if (g_E == 1)
        policy = POLICY_LRU;
    else
        policy = find_policy();

    report(g_b, g_s, g_E, policy, find_wa());
}
