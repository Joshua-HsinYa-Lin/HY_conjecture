#include <complex.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_VALUES 16
#define DEFAULT_COLUMNS 1600
#define DEFAULT_ROWS 1200
#define DEFAULT_DEPTH 18
#define DEFAULT_POINTS 100000000L
#define FRAME_POINTS 400000L
#define WORK_LIMIT 4096L
#define SUBSAMPLES 3
#define SUBSAMPLE_RANGE 4.0
#define LINE_CORE 0.25
#define MAX_SIDE 20000
#define STORED_BLOCK 65535u

typedef struct {
    double complex value[MAX_VALUES];
    int count;
    double complex centre;
    double escape;
} maps;

static uint32_t crc_table[256];
static long exhausted_pixels = 0;

static void usage(void)
{
    fprintf(stderr,
            "usage: draw_fractal [options] r1 [r2 ...]\n"
            "\n"
            "Draws the limit set of the Hsin Ya step x -> r + sqrt(x - r) or r - sqrt(x - r),\n"
            "where every step may use any of the given values r. Write each value as a complex\n"
            "number a, bi, a+bi or a-bi without spaces, for example 0  4  1.5-2i  -i.\n"
            "\n"
            "options:\n"
            "  -o FILE          output PNG file (default fractal_graph.png)\n"
            "  -s WxH           image size in pixels (default 1600x1200)\n"
            "  -c CENTRE        centre of the view, a complex number (default: fitted to the set)\n"
            "  -w WIDTH         width of the view (default: fitted to the set)\n"
            "  -m lines|points  drawing method (default: lines if the values are far enough\n"
            "                   apart, otherwise points)\n"
            "  -d DEPTH         number of steps the line method follows (default 18)\n"
            "  -n POINTS        number of points the point method plots (default 100000000)\n"
            "  -h, --help       show this help\n"
            "\n"
            "See README.md for how to tune these options.\n");
}

static uint64_t next_random(uint64_t *state)
{
    uint64_t z;
    *state += 0x9e3779b97f4a7c15ULL;
    z = *state;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

static int parse_real(const char *text, size_t length, double *out)
{
    char buffer[64];
    char *end;
    if (length == 0 || length >= sizeof buffer) {
        return 0;
    }
    memcpy(buffer, text, length);
    buffer[length] = '\0';
    *out = strtod(buffer, &end);
    return *end == '\0' && isfinite(*out);
}

static int parse_coefficient(const char *text, size_t length, double *out)
{
    if (length == 0 || (length == 1 && text[0] == '+')) {
        *out = 1.0;
        return 1;
    }
    if (length == 1 && text[0] == '-') {
        *out = -1.0;
        return 1;
    }
    return parse_real(text, length, out);
}

/* The imaginary part starts at the last sign that is not part of an exponent. */
static int parse_complex(const char *text, double complex *out)
{
    size_t length = strlen(text);
    size_t split = 0;
    size_t i = 1;
    double real = 0.0;
    double imaginary = 0.0;
    if (length == 0) {
        return 0;
    }
    if (text[length - 1] != 'i') {
        if (!parse_real(text, length, &real)) {
            return 0;
        }
        *out = real;
        return 1;
    }
    while (i + 1 < length) {
        if ((text[i] == '+' || text[i] == '-') && text[i - 1] != 'e' && text[i - 1] != 'E') {
            split = i;
        }
        i++;
    }
    if (split > 0 && !parse_real(text, split, &real)) {
        return 0;
    }
    if (!parse_coefficient(text + split, length - 1 - split, &imaginary)) {
        return 0;
    }
    *out = real + imaginary * I;
    return 1;
}

/* Every point farther than the escape radius from the centre of the values moves
   farther away with each step, so the set lies within that radius. */
static void prepare_maps(maps *m)
{
    double complex sum = 0.0;
    double spread = 0.0;
    int k = 0;
    while (k < m->count) {
        sum += m->value[k];
        k++;
    }
    m->centre = sum / m->count;
    k = 0;
    while (k < m->count) {
        spread = fmax(spread, cabs(m->value[k] - m->centre));
        k++;
    }
    m->escape = (2.0 * spread + 1.0 + sqrt(8.0 * spread + 1.0)) / 2.0;
}

/* When each pair of values is at least 1 + sqrt(|r_k - centre| + escape) apart,
   every backward step maps the points that are at least 1 from every value and
   within the escape radius into themselves. The set then contains the circles
   |x - r_k| = 1 and avoids the open discs inside them. For two values this is the
   condition D >= 2 + sqrt(2) of the paper. */
static int is_separated(const maps *m)
{
    int j = 0;
    while (j < m->count) {
        int k = 0;
        while (k < m->count) {
            double needed = 1.0 + sqrt(cabs(m->value[k] - m->centre) + m->escape);
            if (j != k && cabs(m->value[j] - m->value[k]) < needed) {
                return 0;
            }
            k++;
        }
        j++;
    }
    return 1;
}

/* A sequence of forward steps z -> (z - r)^2 + r takes x to y. The distance from y
   to the nearest circle |y - r_k| = 1, divided by the derivative of the sequence,
   estimates the distance from x to a piece of the set. A branch stops inside a
   unit disc, which contains no point of the set when the values are separated, and
   outside the escape radius. */
static double estimate_from(const maps *m, double complex x, double scale, int depth, long *budget)
{
    double best = INFINITY;
    int inside = 0;
    int k = 0;
    (*budget)--;
    while (k < m->count) {
        double length = cabs(x - m->value[k]);
        best = fmin(best, fabs(length - 1.0) / scale);
        inside |= length < 1.0;
        k++;
    }
    if (depth == 0 || inside || cabs(x - m->centre) > m->escape || scale > 1e15 || *budget <= 0) {
        return best;
    }
    k = 0;
    while (k < m->count) {
        double complex u = x - m->value[k];
        best = fmin(best, estimate_from(m, u * u + m->value[k], scale * 2.0 * cabs(u), depth - 1, budget));
        k++;
    }
    return best;
}

static double distance_estimate(const maps *m, double complex x, double scale, int depth)
{
    long budget = WORK_LIMIT;
    double result = estimate_from(m, x, scale, depth, &budget);
    if (budget <= 0) {
        exhausted_pixels++;
    }
    return result;
}

static double complex backward_step(const maps *m, double complex x, uint64_t *state)
{
    uint64_t r = next_random(state);
    int k = (int)((r >> 1) % (uint64_t)m->count);
    double complex root = csqrt(x - m->value[k]);
    return (r & 1) ? m->value[k] + root : m->value[k] - root;
}

/* The view is fitted to points reached by random backward steps from the point
   r_1 + 1, which lies on a circle of the set. */
static void frame_set(const maps *m, int columns, int rows, double complex *centre, double *width)
{
    uint64_t state = 12345;
    double complex x = m->value[0] + 1.0;
    double left = creal(x);
    double right = creal(x);
    double bottom = cimag(x);
    double top = cimag(x);
    double margin;
    double height;
    int all_real = 1;
    long i = 0;
    int k = 0;
    while (i < FRAME_POINTS) {
        x = backward_step(m, x, &state);
        left = fmin(left, creal(x));
        right = fmax(right, creal(x));
        bottom = fmin(bottom, cimag(x));
        top = fmax(top, cimag(x));
        i++;
    }
    while (k < m->count) {
        all_real &= cimag(m->value[k]) == 0.0;
        k++;
    }
    if (all_real) {
        top = fmax(top, -bottom);
        bottom = -top;
    }
    margin = 0.06 * fmax(right - left, top - bottom) + 1e-9;
    height = top - bottom + 2.0 * margin;
    *width = fmax(right - left + 2.0 * margin, height * columns / rows);
    *centre = (left + right) / 2.0 + (bottom + top) / 2.0 * I;
}

/* The estimate is of first order, and near pieces of the set smaller than a pixel
   it can exceed the true distance several times. A pixel whose centre estimate is
   below SUBSAMPLE_RANGE pixels is therefore probed on a SUBSAMPLES x SUBSAMPLES grid,
   and the smallest estimate decides the shade. The pixel is black when a probe lies
   within LINE_CORE pixels of the set, which covers that probe's part of the pixel,
   and the shade fades to white one pixel further out. */
static void render_lines(const maps *m, double complex centre, double width, int depth, uint8_t *pixels, int columns, int rows)
{
    double pixel = width / columns;
    int row = 0;
    while (row < rows) {
        double y = cimag(centre) + (rows / 2.0 - row - 0.5) * pixel;
        int column = 0;
        while (column < columns) {
            double x = creal(centre) + (column + 0.5 - columns / 2.0) * pixel;
            double distance = distance_estimate(m, x + y * I, 1.0, depth) / pixel;
            double shade;
            if (distance < SUBSAMPLE_RANGE) {
                int probe = 0;
                while (probe < SUBSAMPLES * SUBSAMPLES) {
                    double dx = ((probe % SUBSAMPLES) + 0.5) / SUBSAMPLES - 0.5;
                    double dy = ((probe / SUBSAMPLES) + 0.5) / SUBSAMPLES - 0.5;
                    double complex point = (x + dx * pixel) + (y + dy * pixel) * I;
                    distance = fmin(distance, distance_estimate(m, point, 1.0, depth) / pixel);
                    probe++;
                }
            }
            shade = fmin(fmax(distance - LINE_CORE, 0.0), 1.0);
            pixels[(size_t)row * columns + column] = (uint8_t)lround(255.0 * shade);
            column++;
        }
        row++;
    }
}

static int compare_counts(const void *a, const void *b)
{
    uint32_t p = *(const uint32_t *)a;
    uint32_t q = *(const uint32_t *)b;
    return (p > q) - (p < q);
}

/* The 99th percentile of the hit counts sets the darkest shade, so that a few
   heavily visited pixels do not wash out the rest. */
static uint32_t high_count(const uint32_t *hits, size_t size)
{
    uint32_t *nonzero = malloc((size + 1) * sizeof *nonzero);
    uint32_t result = 1;
    size_t used = 0;
    size_t p = 0;
    if (nonzero == NULL) {
        fprintf(stderr, "out of memory\n");
        exit(2);
    }
    while (p < size) {
        if (hits[p] > 0) {
            nonzero[used] = hits[p];
            used++;
        }
        p++;
    }
    if (used > 0) {
        qsort(nonzero, used, sizeof *nonzero, compare_counts);
        result = nonzero[(size_t)(0.99 * (double)(used - 1))];
    }
    free(nonzero);
    return result > 1 ? result : 1;
}

static void render_points(const maps *m, double complex centre, double width, long count, uint8_t *pixels, int columns, int rows)
{
    size_t size = (size_t)columns * rows;
    uint32_t *hits = calloc(size, sizeof *hits);
    double pixel = width / columns;
    double left = creal(centre) - width / 2.0;
    double top = cimag(centre) + rows * pixel / 2.0;
    uint64_t state = 2026;
    double complex x = m->value[0] + 1.0;
    uint32_t reference;
    long i = 0;
    size_t p = 0;
    if (hits == NULL) {
        fprintf(stderr, "out of memory\n");
        exit(2);
    }
    while (i < count) {
        double column;
        double row;
        x = backward_step(m, x, &state);
        column = floor((creal(x) - left) / pixel);
        row = floor((top - cimag(x)) / pixel);
        if (column >= 0.0 && column < columns && row >= 0.0 && row < rows) {
            size_t index = (size_t)row * columns + (size_t)column;
            if (hits[index] < UINT32_MAX) {
                hits[index]++;
            }
        }
        i++;
    }
    reference = high_count(hits, size);
    while (p < size) {
        double level = hits[p] == 0 ? 0.0 : fmin(1.0, log1p((double)hits[p]) / log1p((double)reference));
        pixels[p] = (uint8_t)lround(255.0 * (1.0 - level));
        p++;
    }
    free(hits);
}

static void make_crc_table(void)
{
    uint32_t n = 0;
    while (n < 256) {
        uint32_t c = n;
        int k = 0;
        while (k < 8) {
            c = (c & 1) ? 0xedb88320u ^ (c >> 1) : c >> 1;
            k++;
        }
        crc_table[n] = c;
        n++;
    }
}

static uint32_t crc_update(uint32_t crc, const uint8_t *data, size_t length)
{
    size_t i = 0;
    while (i < length) {
        crc = crc_table[(crc ^ data[i]) & 0xffu] ^ (crc >> 8);
        i++;
    }
    return crc;
}

static void put_be32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

static int write_chunk(FILE *file, const char *type, const uint8_t *data, size_t length)
{
    uint8_t header[8];
    uint8_t trailer[4];
    uint32_t crc;
    put_be32(header, (uint32_t)length);
    memcpy(header + 4, type, 4);
    crc = crc_update(0xffffffffu, header + 4, 4);
    crc = crc_update(crc, data, length);
    put_be32(trailer, crc ^ 0xffffffffu);
    if (fwrite(header, 1, 8, file) != 8) {
        return 0;
    }
    if (length > 0 && fwrite(data, 1, length, file) != length) {
        return 0;
    }
    return fwrite(trailer, 1, 4, file) == 4;
}

/* An 8-bit grey PNG. The image data is stored in uncompressed deflate blocks, so
   no compression library is needed. */
static int write_png(const char *path, const uint8_t *pixels, int width, int height)
{
    static const uint8_t signature[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    size_t row_bytes = (size_t)width + 1;
    size_t raw_size = row_bytes * (size_t)height;
    size_t blocks = (raw_size + STORED_BLOCK - 1) / STORED_BLOCK;
    size_t zlib_size = 2 + raw_size + 5 * blocks + 4;
    uint8_t *raw = malloc(raw_size);
    uint8_t *zlib = malloc(zlib_size);
    uint8_t ihdr[13];
    uint32_t a = 1;
    uint32_t b = 0;
    size_t offset = 0;
    size_t position = 2;
    int row = 0;
    int ok;
    FILE *file;
    if (raw == NULL || zlib == NULL) {
        fprintf(stderr, "out of memory\n");
        exit(2);
    }
    while (row < height) {
        raw[(size_t)row * row_bytes] = 0;
        memcpy(raw + (size_t)row * row_bytes + 1, pixels + (size_t)row * width, (size_t)width);
        row++;
    }
    zlib[0] = 0x78;
    zlib[1] = 0x01;
    while (offset < raw_size) {
        size_t n = raw_size - offset < STORED_BLOCK ? raw_size - offset : STORED_BLOCK;
        zlib[position] = offset + n == raw_size ? 1 : 0;
        zlib[position + 1] = (uint8_t)(n & 0xff);
        zlib[position + 2] = (uint8_t)(n >> 8);
        zlib[position + 3] = (uint8_t)(~n & 0xff);
        zlib[position + 4] = (uint8_t)((~n >> 8) & 0xff);
        memcpy(zlib + position + 5, raw + offset, n);
        position += 5 + n;
        offset += n;
    }
    offset = 0;
    while (offset < raw_size) {
        a = (a + raw[offset]) % 65521u;
        b = (b + a) % 65521u;
        offset++;
    }
    put_be32(zlib + position, (b << 16) | a);
    put_be32(ihdr, (uint32_t)width);
    put_be32(ihdr + 4, (uint32_t)height);
    ihdr[8] = 8;
    ihdr[9] = 0;
    ihdr[10] = 0;
    ihdr[11] = 0;
    ihdr[12] = 0;
    make_crc_table();
    file = fopen(path, "wb");
    if (file == NULL) {
        free(raw);
        free(zlib);
        return 0;
    }
    ok = fwrite(signature, 1, 8, file) == 8;
    ok = ok && write_chunk(file, "IHDR", ihdr, sizeof ihdr);
    ok = ok && write_chunk(file, "IDAT", zlib, zlib_size);
    ok = ok && write_chunk(file, "IEND", NULL, 0);
    ok = (fclose(file) == 0) && ok;
    free(raw);
    free(zlib);
    return ok;
}

static void print_complex(double complex z)
{
    double re = creal(z);
    double im = cimag(z);
    if (im == 0.0) {
        printf("%g", re);
    } else if (re == 0.0) {
        printf("%gi", im);
    } else {
        printf("%g%+gi", re, im);
    }
}

int main(int argc, char **argv)
{
    maps m;
    const char *output = "fractal_graph.png";
    int columns = DEFAULT_COLUMNS;
    int rows = DEFAULT_ROWS;
    int depth = DEFAULT_DEPTH;
    long points = DEFAULT_POINTS;
    int method = -1;
    int have_centre = 0;
    int have_width = 0;
    double complex centre = 0.0;
    double width = 0.0;
    double complex fitted_centre;
    double fitted_width;
    int separated;
    uint8_t *pixels;
    int i = 1;
    int k = 0;
    m.count = 0;
    exhausted_pixels = 0;
    while (i < argc) {
        const char *arg = argv[i];
        int has_next = i + 1 < argc;
        if (strcmp(arg, "-h") == 0 || strcmp(arg, "--help") == 0) {
            usage();
            return 0;
        } else if (strcmp(arg, "-o") == 0 && has_next) {
            i++;
            output = argv[i];
        } else if (strcmp(arg, "-s") == 0 && has_next) {
            i++;
            if (sscanf(argv[i], "%dx%d", &columns, &rows) != 2 || columns < 1 || rows < 1 || columns > MAX_SIDE || rows > MAX_SIDE) {
                fprintf(stderr, "bad image size: %s\n", argv[i]);
                return 1;
            }
        } else if (strcmp(arg, "-c") == 0 && has_next) {
            i++;
            if (!parse_complex(argv[i], &centre)) {
                fprintf(stderr, "bad centre: %s\n", argv[i]);
                return 1;
            }
            have_centre = 1;
        } else if (strcmp(arg, "-w") == 0 && has_next) {
            i++;
            if (!parse_real(argv[i], strlen(argv[i]), &width) || width <= 0.0) {
                fprintf(stderr, "bad width: %s\n", argv[i]);
                return 1;
            }
            have_width = 1;
        } else if (strcmp(arg, "-m") == 0 && has_next) {
            i++;
            if (strcmp(argv[i], "lines") == 0) {
                method = 0;
            } else if (strcmp(argv[i], "points") == 0) {
                method = 1;
            } else {
                fprintf(stderr, "bad method: %s (use lines or points)\n", argv[i]);
                return 1;
            }
        } else if (strcmp(arg, "-d") == 0 && has_next) {
            char *end;
            long value;
            i++;
            errno = 0;
            value = strtol(argv[i], &end, 10);
            if (errno != 0 || end == argv[i] || *end != '\0' || value < 1 || value > 60) {
                fprintf(stderr, "bad depth: %s (use a whole number from 1 to 60)\n", argv[i]);
                return 1;
            }
            depth = (int)value;
        } else if (strcmp(arg, "-n") == 0 && has_next) {
            char *end;
            i++;
            errno = 0;
            points = strtol(argv[i], &end, 10);
            if (errno != 0 || end == argv[i] || *end != '\0' || points < 1) {
                fprintf(stderr, "bad number of points: %s (use a whole number from 1 to %ld)\n", argv[i], LONG_MAX);
                return 1;
            }
        } else if (m.count < MAX_VALUES && parse_complex(arg, &m.value[m.count])) {
            m.count++;
        } else {
            fprintf(stderr, "cannot read argument: %s\n", arg);
            usage();
            return 1;
        }
        i++;
    }
    if (m.count == 0) {
        usage();
        return 1;
    }
    prepare_maps(&m);
    separated = is_separated(&m);
    if (method < 0) {
        method = separated ? 0 : 1;
    }
    frame_set(&m, columns, rows, &fitted_centre, &fitted_width);
    if (!have_centre) {
        centre = fitted_centre;
    }
    if (!have_width) {
        width = fitted_width;
    }
    pixels = malloc((size_t)columns * rows);
    if (pixels == NULL) {
        fprintf(stderr, "out of memory\n");
        return 2;
    }
    if (method == 0) {
        render_lines(&m, centre, width, depth, pixels, columns, rows);
    } else {
        render_points(&m, centre, width, points, pixels, columns, rows);
    }
    if (!write_png(output, pixels, columns, rows)) {
        fprintf(stderr, "cannot write %s\n", output);
        free(pixels);
        return 2;
    }
    free(pixels);
    printf("values:");
    while (k < m.count) {
        printf(" ");
        print_complex(m.value[k]);
        k++;
    }
    printf("\nseparated: %s\n", separated ? "yes, every pair of values is far enough apart for the line method"
                                           : "no, some values are close, and the set may contain whole regions");
    if (method == 0) {
        printf("method: lines, depth %d\n", depth);
    } else {
        printf("method: points, %ld points\n", points);
    }
    if (method == 0 && !separated) {
        printf("warning: the line method is exact only for separated values; try -m points\n");
    }
    if (exhausted_pixels > 0) {
        printf("warning: the line method stopped early at %ld pixels\n", exhausted_pixels);
    }
    printf("view: centre ");
    print_complex(centre);
    printf(", width %g, image %d x %d\n", width, columns, rows);
    printf("wrote %s\n", output);
    return 0;
}
