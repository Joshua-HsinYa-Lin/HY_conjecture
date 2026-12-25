#define main draw_fractal_main
#include "draw_fractal.c"
#undef main

#define TRIALS 100000
#define SET_POINTS 1000000L

static int failures = 0;

static void check(const char *criterion, int ok)
{
    printf("%s  %s\n", ok ? "PASS" : "FAIL", criterion);
    if (!ok) {
        failures++;
    }
}

static void set_values(maps *m, const double complex *values, int count)
{
    int k = 0;
    m->count = count;
    while (k < count) {
        m->value[k] = values[k];
        k++;
    }
    prepare_maps(m);
}

static double uniform(uint64_t *state)
{
    return (double)(next_random(state) >> 11) / 9007199254740992.0;
}

static int test_parser(void)
{
    struct {
        const char *text;
        double real;
        double imaginary;
        int valid;
    } cases[] = {
        {"4", 4.0, 0.0, 1}, {"-3.5", -3.5, 0.0, 1}, {"2i", 0.0, 2.0, 1}, {"-i", 0.0, -1.0, 1},
        {"i", 0.0, 1.0, 1}, {"+i", 0.0, 1.0, 1}, {"1+2i", 1.0, 2.0, 1}, {"1-2i", 1.0, -2.0, 1},
        {"3-i", 3.0, -1.0, 1}, {"1e-3+2i", 0.001, 2.0, 1}, {"-0.5-0.25i", -0.5, -0.25, 1},
        {"2e+1-1e+1i", 20.0, -10.0, 1}, {"1e-3i", 0.0, 0.001, 1}, {"abc", 0.0, 0.0, 0},
        {"1+", 0.0, 0.0, 0}, {"2ii", 0.0, 0.0, 0}, {"", 0.0, 0.0, 0}, {"1+2", 0.0, 0.0, 0},
        {"nan", 0.0, 0.0, 0}, {"1+infi", 0.0, 0.0, 0}
    };
    int count = (int)(sizeof cases / sizeof cases[0]);
    int ok = 1;
    int k = 0;
    while (k < count) {
        double complex value = 0.0;
        int valid = parse_complex(cases[k].text, &value);
        if (valid != cases[k].valid) {
            printf("      wrong verdict for \"%s\"\n", cases[k].text);
            ok = 0;
        } else if (valid && (creal(value) != cases[k].real || cimag(value) != cases[k].imaginary)) {
            printf("      wrong value for \"%s\"\n", cases[k].text);
            ok = 0;
        }
        k++;
    }
    return ok;
}

static int test_escape(const maps *m, uint64_t *state)
{
    int ok = 1;
    int trial = 0;
    while (trial < TRIALS) {
        double radius = m->escape * (1.001 + 2.0 * uniform(state));
        double complex z = m->centre + radius * cexp(2.0 * M_PI * I * uniform(state));
        int k = 0;
        while (k < m->count) {
            double complex u = z - m->value[k];
            ok &= cabs(u * u + m->value[k] - m->centre) > cabs(z - m->centre);
            k++;
        }
        trial++;
    }
    return ok;
}

int main(void)
{
    const double complex far_apart[2] = {0.0, 4.0};
    const double complex close[2] = {0.0, 1.0};
    const double complex three[3] = {0.0, 6.0, 3.0 + 5.0 * I};
    const double complex one[1] = {2.0 - 1.0 * I};
    uint64_t state = 7;
    maps m;
    int ok;

    check("parser accepts a, bi, a+bi, a-bi and rejects malformed input", test_parser());

    ok = 1;
    set_values(&m, far_apart, 2);
    ok &= test_escape(&m, &state);
    set_values(&m, close, 2);
    ok &= test_escape(&m, &state);
    set_values(&m, three, 3);
    ok &= test_escape(&m, &state);
    set_values(&m, one, 1);
    ok &= test_escape(&m, &state);
    check("outside the escape radius every step moves points away from the centre", ok);

    ok = 1;
    {
        double complex pair[2] = {0.0, 2.0 + M_SQRT2 + 1e-9};
        set_values(&m, pair, 2);
        ok &= is_separated(&m);
        pair[1] = 2.0 + M_SQRT2 - 1e-6;
        set_values(&m, pair, 2);
        ok &= !is_separated(&m);
        pair[0] = 1.0 + 1.0 * I;
        pair[1] = pair[0] + (2.0 + M_SQRT2 + 1e-9) * cexp(0.7 * I);
        set_values(&m, pair, 2);
        ok &= is_separated(&m);
    }
    set_values(&m, far_apart, 2);
    ok &= is_separated(&m);
    set_values(&m, close, 2);
    ok &= !is_separated(&m);
    set_values(&m, one, 1);
    ok &= is_separated(&m);
    check("two values count as separated exactly when they are at least 2 + sqrt(2) apart", ok);

    ok = 1;
    {
        const double distances[] = {0.0, 0.25, 0.5, 0.99, 1.0, 1.01, 2.0, 5.0};
        int k = 0;
        set_values(&m, one, 1);
        while (k < (int)(sizeof distances / sizeof distances[0])) {
            double angle = 0.3 + k;
            double complex x = one[0] + distances[k] * cexp(I * angle);
            ok &= fabs(distance_estimate(&m, x, 1.0, DEFAULT_DEPTH) - fabs(distances[k] - 1.0)) < 1e-12;
            k++;
        }
    }
    check("one value: the estimate is the exact distance to the circle", ok);

    ok = 1;
    {
        double complex x = far_apart[0] + 1.0;
        double largest = 0.0;
        long i = 0;
        set_values(&m, far_apart, 2);
        while (i < SET_POINTS) {
            double a = cabs(x - far_apart[0]);
            double b = cabs(x - far_apart[1]);
            x = backward_step(&m, x, &state);
            ok &= a >= 1.0 - 1e-9 && a <= 9.0 + 1e-9 && b >= 1.0 - 1e-9 && b <= 9.0 + 1e-9;
            ok &= cabs(x - m.centre) <= m.escape + 1e-9;
            if (i % 10 == 0) {
                largest = fmax(largest, distance_estimate(&m, x, 1.0, DEFAULT_DEPTH));
            }
            i++;
        }
        check("backward steps for r = 0, 4 stay in the region K of the paper", ok);
        printf("      largest estimated distance of a point of the set: %.2e\n", largest);
        check("points of the limit set have estimated distance below 0.001", largest < 1e-3);
    }

    ok = 1;
    {
        int trial = 0;
        set_values(&m, far_apart, 2);
        while (trial < TRIALS) {
            double complex x = (-3.0 + 10.0 * uniform(&state)) + (-5.0 + 10.0 * uniform(&state)) * I;
            ok &= fabs(distance_estimate(&m, x, 1.0, 12) - distance_estimate(&m, conj(x), 1.0, 12)) <= 1e-12;
            trial++;
        }
    }
    check("real values: the estimate is symmetric under complex conjugation", ok);

    ok = 1;
    {
        const double complex *sets[3] = {far_apart, close, three};
        const int counts[3] = {2, 2, 3};
        int s = 0;
        while (s < 3) {
            double complex centre;
            double width;
            double height;
            double complex x;
            long i = 0;
            set_values(&m, sets[s], counts[s]);
            frame_set(&m, 1600, 1200, &centre, &width);
            height = width * 1200 / 1600;
            x = m.value[0] + 1.0;
            while (i < SET_POINTS) {
                x = backward_step(&m, x, &state);
                ok &= fabs(creal(x - centre)) <= width / 2.0 && fabs(cimag(x - centre)) <= height / 2.0;
                i++;
            }
            ok &= width <= 3.5 * m.escape;
            s++;
        }
    }
    check("the automatic view contains every sampled point of the set", ok);

    ok = 1;
    {
        static uint8_t image[400 * 300];
        double complex centre;
        double complex x;
        double width;
        double pixel;
        double left;
        double top;
        long dark = 0;
        long total = 0;
        long i = 0;
        set_values(&m, far_apart, 2);
        frame_set(&m, 400, 300, &centre, &width);
        render_lines(&m, centre, width, DEFAULT_DEPTH, image, 400, 300);
        pixel = width / 400;
        left = creal(centre) - width / 2.0;
        top = cimag(centre) + 300 * pixel / 2.0;
        x = m.value[0] + 1.0;
        while (i < SET_POINTS) {
            int column;
            int row;
            x = backward_step(&m, x, &state);
            column = (int)floor((creal(x) - left) / pixel);
            row = (int)floor((top - cimag(x)) / pixel);
            if (column >= 0 && column < 400 && row >= 0 && row < 300) {
                uint8_t shade = image[row * 400 + column];
                ok &= shade < 255;
                dark += shade < 128;
                total++;
            }
            i++;
        }
        check("every pixel that a point of the set falls in is drawn, 99% of them darker than mid-grey", ok && dark >= 0.99 * total);
    }

    ok = 1;
    {
        static uint8_t small[37 * 23];
        static uint8_t big[400 * 300];
        int i = 0;
        while (i < 37 * 23) {
            small[i] = (uint8_t)(((i % 37) * 7 + (i / 37) * 11) % 256);
            i++;
        }
        i = 0;
        while (i < 400 * 300) {
            big[i] = (uint8_t)(((i % 400) * 3 + (i / 400) * 5) % 256);
            i++;
        }
        ok &= write_png("test_output/pattern_small.png", small, 37, 23);
        ok &= write_png("test_output/pattern_big.png", big, 400, 300);
    }
    check("PNG test patterns written (checked afterwards by an independent decoder)", ok);

    ok = 1;
    {
        char *separated_run[] = {"draw_fractal", "0", "4", "-c", "2", "-w", "9", "-s", "320x240", "-o", "test_output/run_0_4.png"};
        char *close_run[] = {"draw_fractal", "0", "1", "-s", "320x240", "-n", "2000000", "-o", "test_output/run_0_1.png"};
        char *three_run[] = {"draw_fractal", "0", "6", "3+5i", "-s", "320x240", "-o", "test_output/run_three.png"};
        char *bad_run[] = {"draw_fractal", "abc"};
        char *empty_run[] = {"draw_fractal"};
        ok &= draw_fractal_main(11, separated_run) == 0;
        ok &= draw_fractal_main(9, close_run) == 0;
        ok &= draw_fractal_main(8, three_run) == 0;
        ok &= draw_fractal_main(2, bad_run) != 0;
        ok &= draw_fractal_main(1, empty_run) != 0;
    }
    check("the program runs for separated values, close values and three values, and rejects bad input", ok);

    printf("%d failed\n", failures);
    return failures == 0 ? 0 : 1;
}
