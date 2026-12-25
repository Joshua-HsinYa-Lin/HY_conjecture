#include <complex.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define LIMIT 10000000u
#define SMALL 20000u
#define TARGETS 1500u
#define ORDER_LIMIT 600u
#define MAX_STEPS 16
#define LONGEST_CYCLE 20
#define AREA_LEVELS 7
#define TREE_DEPTH 11

enum {
    ALPHA,
    BETA,
    GAMMA,
    DELTA,
    EPSILON,
    THETA,
    IOTA,
    LAMBDA,
    SET_COUNT
};

typedef struct {
    double complex point;
    double log_scale;
} node;

static int failures = 0;

static void check(const char *criterion, int ok)
{
    printf("%s  %s\n", ok ? "PASS" : "FAIL", criterion);
    if (!ok) {
        failures++;
    }
}

static uint64_t root(uint64_t x)
{
    uint64_t a = (uint64_t)sqrtl((long double)x);
    while (a * a > x) {
        a--;
    }
    while ((a + 1) * (a + 1) <= x) {
        a++;
    }
    return a;
}

static uint64_t f(uint64_t x)
{
    uint64_t a = root(x);
    return a + (x - a * a);
}

/* Applies f until the value stops changing and returns that value. */
static uint64_t walk(uint64_t x, int *steps)
{
    uint64_t next = f(x);
    *steps = 0;
    while (next != x) {
        x = next;
        next = f(x);
        (*steps)++;
    }
    return x;
}

static int in_set(int set, uint64_t x)
{
    int power = x >= 2 && (x & (x - 1)) == 0;
    switch (set) {
    case ALPHA:
        return x == 3;
    case BETA:
        return x % 2 == 1 && x % 3 == 0 && x > 3;
    case GAMMA:
        return x % 2 == 1 && x % 3 != 0 && x > 1;
    case DELTA:
        return x % 4 == 2 && x > 2;
    case EPSILON:
        return x > 0 && x % 4 == 0 && !power;
    case THETA:
        return power;
    case IOTA:
        return x == 1;
    default:
        return x == 0;
    }
}

static int set_of(uint64_t x)
{
    int set = 0;
    while (!in_set(set, x)) {
        set++;
    }
    return set;
}

static void split(uint64_t x, int *twos, uint64_t *odd)
{
    *twos = 0;
    while (x % 2 == 0) {
        x /= 2;
        (*twos)++;
    }
    *odd = x;
}

/* Sharkovskii's order: 3, 5, 7, ..., 2*3, 2*5, ..., 4*3, 4*5, ..., 8, 4, 2, 1. */
static int precedes(uint64_t m, uint64_t n)
{
    int i;
    int j;
    uint64_t p;
    uint64_t q;
    split(m, &i, &p);
    split(n, &j, &q);
    if (p == 1 && q == 1) {
        return i > j;
    }
    if (p == 1 || q == 1) {
        return q == 1;
    }
    if (i != j) {
        return i < j;
    }
    return p < q;
}

static int follows(const uint64_t *path, int length)
{
    int i = 0;
    while (i + 1 < length) {
        if (f(path[i]) != path[i + 1]) {
            return 0;
        }
        i++;
    }
    return 1;
}

static uint64_t predicted_end(uint64_t x)
{
    if (x < 2) {
        return x;
    }
    return x % 2 == 0 ? 2 : 3;
}

static int step_bound(uint64_t x)
{
    if (x <= 18) {
        return 4;
    }
    return (int)ceil(log2(log2((double)x / 9.0))) + 4;
}

static void check_dynamics(void)
{
    const uint64_t from_10[] = {10, 4, 2, 2};
    const uint64_t from_1[] = {1, 1};
    const uint64_t from_33[] = {33, 13, 7, 5, 3, 3};
    uint64_t smallest[MAX_STEPS] = {0};
    int fixed_ok = 1;
    int descent_ok = 1;
    int end_ok = 1;
    int bound_ok = 1;
    int k = 1;
    uint64_t x = 0;

    check("the note's examples 10, 1 and 33", follows(from_10, 4) && follows(from_1, 2) && follows(from_33, 6));
    while (x <= LIMIT) {
        int steps;
        uint64_t y = f(x);
        uint64_t end = walk(x, &steps);
        if ((y == x) != (x <= 3)) {
            fixed_ok = 0;
        }
        if (x >= 4 && (y < 2 || y + 2 > x || (x - y) % 2 != 0)) {
            descent_ok = 0;
        }
        if (end != predicted_end(x)) {
            end_ok = 0;
        }
        if (steps > step_bound(x)) {
            bound_ok = 0;
        }
        if (steps > 0 && smallest[steps] == 0) {
            smallest[steps] = x;
        }
        x++;
    }
    check("f(x) = x only for 0, 1, 2, 3", fixed_ok);
    check("for x >= 4, 2 <= f(x) <= x - 2 with the same parity", descent_ok);
    check("even x >= 2 ends at 2, odd x >= 3 ends at 3", end_ok);
    check("steps <= ceil(log2 log2(x/9)) + 4, and <= 4 up to 18", bound_ok);
    printf("      smallest numbers needing 1, 2, ... steps:");
    while (smallest[k] != 0) {
        printf(" %llu", (unsigned long long)smallest[k]);
        k++;
    }
    printf("\n");
}

static void check_choices(void)
{
    int least_ok = 1;
    int choice_ok = 1;
    uint64_t x = 0;
    while (x <= SMALL) {
        uint64_t least = x;
        uint64_t u = 0;
        while (u * u <= x) {
            uint64_t y = u + (x - u * u);
            if (y < least) {
                least = y;
            }
            if (u >= 2 && (y < 2 || y + 2 > x || (x - y) % 2 != 0)) {
                choice_ok = 0;
            }
            u++;
        }
        if (least != f(x)) {
            least_ok = 0;
        }
        x++;
    }
    check("f(x) is the least a + b over all ways to write x = a*a + b", least_ok);
    check("every other choice with a >= 2 also descends and keeps parity", choice_ok);
}

static void check_preimages(void)
{
    static int count[TARGETS + 1];
    int ok = 1;
    uint64_t x = 0;
    uint64_t y = 0;
    while (x <= (uint64_t)TARGETS * TARGETS) {
        uint64_t image = f(x);
        if (image <= TARGETS) {
            count[image]++;
        }
        x++;
    }
    while (y <= TARGETS) {
        uint64_t u = (y + 2) / 3;
        if (count[y] != (int)(2 * y / 3 + 1)) {
            ok = 0;
        }
        while (u <= y) {
            if (f(u * u + y - u) != y) {
                ok = 0;
            }
            u++;
        }
        y++;
    }
    check("f(x) = y has floor(2y/3) + 1 solutions, given by the formula", ok);
}

static void check_sets(void)
{
    int once_ok = 1;
    int tree_ok = 1;
    uint64_t x = 0;
    while (x <= LIMIT) {
        int hits = 0;
        int set = 0;
        int steps;
        uint64_t end = walk(x, &steps);
        while (set < SET_COUNT) {
            if (in_set(set, x)) {
                hits++;
                if ((set <= GAMMA) != (end == 3) || (set >= DELTA && set <= THETA) != (end == 2)) {
                    tree_ok = 0;
                }
            }
            set++;
        }
        if (hits != 1) {
            once_ok = 0;
        }
        x++;
    }
    check("(2) every number lies in one and only one of the eight sets", once_ok);
    check("(2) alpha, beta, gamma form the tree of 3 and Delta, epsilon, theta that of 2", tree_ok);
}

static void check_weight_law(void)
{
    int sets_ok = 1;
    int numbers_ok = 1;
    uint64_t m = 1;
    while (m <= ORDER_LIMIT) {
        int from = set_of(m);
        int later = from + 1;
        while (later <= IOTA) {
            int found = 0;
            uint64_t n = 1;
            while (n <= ORDER_LIMIT) {
                if (in_set(later, n)) {
                    if (precedes(m, n)) {
                        found = 1;
                    } else if (from != BETA) {
                        numbers_ok = 0;
                    }
                }
                n++;
            }
            if (!found) {
                sets_ok = 0;
            }
            later++;
        }
        m++;
    }
    check("(3) a cycle length in one set forces a cycle length in every later set", sets_ok);
    check("(3) from every set but beta, all numbers in later sets are forced", numbers_ok);
    check("(3) 5 comes before 7, so 7 does not force 5", precedes(5, 7));
}

static void check_cycles(void)
{
    const double complex r = 2.0 - 1.0 * I;
    int ok = 1;
    int n = 1;
    while (n <= LONGEST_CYCLE) {
        double modulus = ldexp(1.0, n) - 1.0;
        double complex start = r + cexp(2.0 * M_PI * I / modulus);
        double complex x = start;
        int j = 1;
        while (j <= n) {
            double complex expected = r + cexp(2.0 * M_PI * I * ldexp(1.0, n - j) / modulus);
            double complex step = csqrt(x - r);
            if (fmin(cabs(r + step - expected), cabs(r - step - expected)) > 1e-9) {
                ok = 0;
            }
            if (j < n && cabs(expected - start) < 0.5 / modulus) {
                ok = 0;
            }
            x = expected;
            j++;
        }
        if (cabs(x - start) > 1e-9) {
            ok = 0;
        }
        n++;
    }
    check("(3) the complex recurrence has a cycle of every length from 1 to 20", ok);
}

static int in_region(double complex x, const double complex r[2], double slack)
{
    double distance = cabs(r[0] - r[1]);
    double outer = (distance - 1.0) * (distance - 1.0);
    double s = cabs(x - r[0]);
    double t = cabs(x - r[1]);
    return fmin(s, t) >= 1.0 - slack && fmax(s, t) <= outer + slack;
}

static void check_region(void)
{
    const double complex pairs[][2] = {
        {0.0, 2.0 + M_SQRT2},
        {0.0, 4.0},
        {0.0, 4.0 * I},
        {1.0 + 1.0 * I, -3.0 + 3.0 * I},
        {2.0, 12.0}
    };
    const int pair_count = (int)(sizeof pairs / sizeof pairs[0]);
    const int grid = 600;
    int region_ok = 1;
    int factor_ok = 1;
    int p = 0;
    while (p < pair_count) {
        const double complex *r = pairs[p];
        double distance = cabs(r[0] - r[1]);
        double outer = (distance - 1.0) * (distance - 1.0);
        double factor = distance / (2.0 * (distance - 1.0));
        int i = 0;
        while (i <= grid) {
            int j = 0;
            while (j <= grid) {
                double complex x = r[0] + outer * ((2.0 * i / grid - 1.0) + (2.0 * j / grid - 1.0) * I);
                if (in_region(x, r, 0.0)) {
                    int k = 0;
                    if (0.5 / cabs(x - r[0]) + 0.5 / cabs(x - r[1]) > factor + 1e-12) {
                        factor_ok = 0;
                    }
                    while (k < 2) {
                        double complex step = csqrt(x - r[k]);
                        if (!in_region(r[k] + step, r, 1e-9) || !in_region(r[k] - step, r, 1e-9)) {
                            region_ok = 0;
                        }
                        k++;
                    }
                }
                j++;
            }
            i++;
        }
        p++;
    }
    check("(5) for distance D >= 2 + sqrt(2), a step never leaves the region K", region_ok);
    check("(5) a step multiplies areas in K by at most D/(2(D-1)) < 1", factor_ok);
}

/* The largest n up to limit such that x can be reached in n steps inside K. */
static int depth_in_region(double complex x, const double complex r[2], int limit)
{
    int best = 0;
    int k = 0;
    if (limit == 0) {
        return 0;
    }
    while (k < 2) {
        double complex image = (x - r[k]) * (x - r[k]) + r[k];
        if (in_region(image, r, 0.0)) {
            int depth = 1 + depth_in_region(image, r, limit - 1);
            if (depth > best) {
                best = depth;
            }
        }
        k++;
    }
    return best;
}

static void check_area(void)
{
    const double complex r[2] = {0.0, 4.0};
    const double spacing = 0.01;
    long cells[AREA_LEVELS + 1] = {0};
    int ok = 1;
    int n = 0;
    int i = -500;
    while (i <= 900) {
        int j = -900;
        while (j <= 900) {
            double complex x = (i + 0.5) * spacing + (j + 0.5) * spacing * I;
            if (in_region(x, r, 0.0)) {
                int depth = depth_in_region(x, r, AREA_LEVELS);
                int level = 0;
                while (level <= depth) {
                    cells[level]++;
                    level++;
                }
            }
            j++;
        }
        i++;
    }
    printf("      area left after 0, 1, ... steps for r = 0 and 4:");
    while (n <= AREA_LEVELS) {
        printf(" %.2f", cells[n] * spacing * spacing);
        if (n > 0 && cells[n] > 1.02 * (2.0 / 3.0) * cells[n - 1]) {
            ok = 0;
        }
        n++;
    }
    printf("\n");
    check("(5) each step leaves at most 2/3 of the area, within 2 percent", ok);
}

static void check_curves(void)
{
    const double distance = 4.0;
    const int corners = 20000;
    double previous_inner = INFINITY;
    double total = 0.0;
    int ok = 1;
    int n = 0;
    while (n <= 12) {
        double power = ldexp(1.0, -n);
        double length = 0.0;
        double inner = INFINITY;
        double outer = 0.0;
        double complex last = pow(distance + 1.0, power);
        int j = 1;
        while (j <= corners) {
            double angle = 2.0 * M_PI * j / corners;
            double complex point = cexp(power * clog(distance + cexp(I * angle)));
            length += cabs(point - last);
            inner = fmin(inner, cabs(point));
            outer = fmax(outer, cabs(point));
            last = point;
            j++;
        }
        length /= power;
        if (length < 2.0 * M_PI / (distance + 1.0) || outer >= previous_inner) {
            ok = 0;
        }
        previous_inner = inner;
        total += length;
        n++;
    }
    printf("      total length of the first 13 families of curves: %.3f\n", total);
    check("(5) the curves are disjoint and each family is at least 2 pi/(D+1) long", ok);
}

/* For r = 0 and 1 the points 1 + u of the circle |x| = 1 near 1 are followed
   through five steps with r = 1. Their images should come close to any point of
   the disc |x - 1| <= 1, which shows why some distance is needed. */
static void check_close_values(void)
{
    const int steps = 5;
    const double count = 32.0;
    int ok = 1;
    int i = 1;
    while (i <= 9) {
        double radius = i / 10.0;
        double angle = 0.7 * i;
        double complex target = radius * cexp(I * angle);
        double theta = 2.0 * asin(pow(radius, count) / 2.0);
        double complex u = 2.0 * I * sin(theta / 2.0) * cexp(I * theta / 2.0);
        double complex base = cexp(clog(u) * ldexp(1.0, -steps));
        double nearest = INFINITY;
        int j = 0;
        while (j < (int)count) {
            nearest = fmin(nearest, cabs(base * cexp(2.0 * M_PI * I * j / count) - target));
            j++;
        }
        if (nearest > radius * M_PI / count + 1e-9) {
            ok = 0;
        }
        i++;
    }
    check("(5) for r = 0 and 1 the points spread over the disc |x - 1| <= 1", ok);
}

static double sum_of_powers(const node *nodes, size_t count, double t)
{
    double sum = 0.0;
    size_t i = 0;
    while (i < count) {
        sum += exp(t * nodes[i].log_scale);
        i++;
    }
    return sum;
}

static long occupied_boxes(const node *nodes, size_t count, int boxes_per_unit)
{
    const int width = 12 * boxes_per_unit;
    const int height = 10 * boxes_per_unit;
    unsigned char *used = calloc((size_t)width * (size_t)height, 1);
    long total = 0;
    size_t i = 0;
    if (used == NULL) {
        exit(2);
    }
    while (i < count) {
        int column = (int)floor((creal(nodes[i].point) + 4.0) * boxes_per_unit);
        int row = (int)floor((cimag(nodes[i].point) + 5.0) * boxes_per_unit);
        size_t cell = (size_t)row * (size_t)width + (size_t)column;
        if (!used[cell]) {
            used[cell] = 1;
            total++;
        }
        i++;
    }
    free(used);
    return total;
}

/* The tree starts at 1, which lies in the limit set, so every node does too. */
static void check_dimension(void)
{
    const double complex r[2] = {0.0, 4.0};
    node *before = NULL;
    node *now = malloc(sizeof *now);
    size_t before_count = 0;
    size_t count = 1;
    double low = 0.5;
    double high = 2.5;
    double left_end = -INFINITY;
    double right_start = INFINITY;
    double box_slope;
    int level = 0;
    int iteration = 0;
    int boxes = 8;
    size_t i = 0;
    if (now == NULL) {
        exit(2);
    }
    now[0].point = 1.0;
    now[0].log_scale = 0.0;
    while (level < TREE_DEPTH) {
        node *next = malloc(4 * count * sizeof *next);
        size_t j = 0;
        if (next == NULL) {
            exit(2);
        }
        while (j < count) {
            int k = 0;
            while (k < 2) {
                double complex step = csqrt(now[j].point - r[k]);
                double log_scale = now[j].log_scale - log(2.0 * cabs(step));
                next[4 * j + 2 * k].point = r[k] + step;
                next[4 * j + 2 * k].log_scale = log_scale;
                next[4 * j + 2 * k + 1].point = r[k] - step;
                next[4 * j + 2 * k + 1].log_scale = log_scale;
                k++;
            }
            j++;
        }
        free(before);
        before = now;
        before_count = count;
        now = next;
        count *= 4;
        level++;
    }
    while (i < count) {
        double x = creal(now[i].point);
        if (i % 4 < 2) {
            left_end = fmax(left_end, x);
        } else {
            right_start = fmin(right_start, x);
        }
        i++;
    }
    printf("      parts of the set around 0 and 4: x <= %.3f and x >= %.3f\n", left_end, right_start);
    while (iteration < 40) {
        double t = (low + high) / 2.0;
        if (sum_of_powers(now, count, t) > sum_of_powers(before, before_count, t)) {
            low = t;
        } else {
            high = t;
        }
        iteration++;
    }
    printf("      boxes of size 1/8, 1/16, ...:");
    while (boxes <= 128) {
        printf(" %ld", occupied_boxes(now, count, boxes));
        boxes *= 2;
    }
    printf("\n");
    box_slope = log2((double)occupied_boxes(now, count, 128) / occupied_boxes(now, count, 16)) / 3.0;
    printf("      dimension: %.4f from contraction rates, %.4f from box counts\n", low, box_slope);
    check("(5) the parts are separate, and both estimates lie between 1 and 2", left_end < right_start && low > 1.0 && low < 2.0 && box_slope > 1.0 && box_slope < 2.0);
    free(before);
    free(now);
}

int main(void)
{
    check_dynamics();
    check_choices();
    check_preimages();
    check_sets();
    check_weight_law();
    check_cycles();
    check_region();
    check_area();
    check_curves();
    check_close_values();
    check_dimension();
    printf("%d failed\n", failures);
    return failures == 0 ? 0 : 1;
}
