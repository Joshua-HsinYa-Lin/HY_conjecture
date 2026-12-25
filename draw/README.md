# draw_fractal: graphs of the Hsin Ya fractal

`draw_fractal` draws the limit set of the Hsin Ya step on the complex numbers,

    x  ->  r + sqrt(x - r)   or   r - sqrt(x - r),

where every step may use any of the values r that you give. For two values at least 2 + sqrt(2) apart, this set is the fractal of Section 6 of [the HY paper](../HY_conjecture.pdf). The program writes the picture as a grey PNG file.

| r = 0, 4 | r = 0, 6, 3 + 5i | r = 0, 1 |
|---|---|---|
| ![The set for r = 0 and 4](examples/fractal_0_4.png) | ![The set for r = 0, 6 and 3 + 5i](examples/fractal_0_6_3+5i.png) | ![The set for r = 0 and 1](examples/fractal_0_1.png) |

These pictures are in the folder `examples`. They were drawn with the default options by `.\draw_fractal.exe 0 4`, `.\draw_fractal.exe 0 6 3+5i` and `.\draw_fractal.exe 0 1`.

## Build

The program is one C file and uses only the C standard library. With gcc, in this folder:

```sh
gcc -std=gnu11 -O2 draw_fractal.c -o draw_fractal -lm
```

On Windows this writes `draw_fractal.exe`. If Windows reports a missing DLL when the program starts, add `-static`. The program was tested with gcc 15.2 from MSYS2 on Windows 11.

The commands below are written for PowerShell on Windows. In a shell on Linux or macOS, write `./draw_fractal` instead of `.\draw_fractal.exe`.

## Quick start

```powershell
.\draw_fractal.exe 0 4
```

This writes `fractal_graph.png` and prints a short summary:

```
values: 0 4
separated: yes, every pair of values is far enough apart for the line method
method: lines, depth 18
view: centre 1.44265, width 8.33761, image 1600 x 1200
wrote fractal_graph.png
```

## The values of r

Give one or more values, up to 16, separated by spaces. Write each value as a complex number without spaces:

| You type | Value |
|---|---|
| `4` | 4 |
| `-2.5` | -2.5 |
| `3+5i` | 3 + 5i |
| `1-2i` | 1 - 2i |
| `-i` | -i |
| `1e-3+2i` | 0.001 + 2i |

The values can be in any order and mixed with the options. For example, `.\draw_fractal.exe 0 6 3+5i -o three.png` uses three values.

## The 8 options

| Option | What it sets | Default | Allowed |
|---|---|---|---|
| `-o FILE` | name of the output PNG | `fractal_graph.png` | any file name |
| `-s WxH` | image size in pixels | `1600x1200` | 1 to 20000 per side |
| `-c CENTRE` | centre of the view | fitted to the set | a complex number |
| `-w WIDTH` | width of the view | fitted to the set | a positive number |
| `-m METHOD` | drawing method | chosen from the values | `lines` or `points` |
| `-d DEPTH` | how many steps the line method follows | `18` | 1 to 60 |
| `-n POINTS` | how many points the point method plots | `100000000` | a whole number from 1 to 2147483647 on Windows, higher on 64-bit Linux and macOS |
| `-h`, `--help` | show the list of options and stop | | |

The sections below explain when to change each one. The times were measured on one Windows PC for r = 0, 4; other computers will take different times.

### `-o FILE`: output file

The PNG is 8-bit grey and uncompressed, so a 1600 x 1200 image takes about 1.9 MB. An existing file with the same name is replaced. In this repository, `.gitignore` keeps PNG files out of git, except the pictures in `examples` and the figures of the paper.

### `-s WxH`: image size

More pixels show finer detail and take longer:

| Size | Time with lines |
|---|---|
| `800x600` | 0.6 s |
| `1600x1200` | 1.3 s |
| `3200x2400` | 4.1 s |

The shape of the image also sets the shape of the view. The view is `WIDTH` wide and `WIDTH x H / W` high, so a tall image such as `-s 700x1250` shows a tall strip.

### `-c CENTRE` and `-w WIDTH`: where to look

Without these options, the view is fitted so that the whole set fits in the image. The summary line `view: centre ..., width ...` shows the fitted values, so you can copy them and change them. To zoom in, keep the centre near a part of the set and make the width smaller. For example, this shows the part between the two large circles, enlarged about 12 times:

```powershell
.\draw_fractal.exe 0 4 -c 1.98 -w 0.72 -s 700x1250 -o zoom.png
```

The zoom factor is the fitted width divided by your width; for r = 0, 4 the fitted width is about 8.3. You can give `-c` without `-w`, or the other way round; the missing one stays fitted.

### `-d DEPTH`: detail when zooming in

This option affects only the line method. Each step of the method shows the set at half the scale or less, so the depth decides how small a piece of the set can still be drawn.

- For the whole set, the depth makes no difference: depths 8, 18 and 30 give the same picture.
- When you zoom in, each doubling of the zoom needs about one more step. Use a depth of at least log2(zoom) + 5.
- The default 18 is enough up to a zoom of about 4,000. At a zoom of 400,000, depth 18 misses part of the set, and depth 22 already gives the same picture as depth 40.

```powershell
.\draw_fractal.exe 0 4 -c -2.059898+0.345150i -w 0.00002 -s 800x600 -d 24 -o deep.png
```

A higher depth costs little time where the set has no deep detail, so a generous value is safe.

### `-n POINTS`: smoothness of the point method

This option affects only the point method. More points give a smoother picture with less grain:

| Points | Time for r = 0, 1 at 1600 x 1200 |
|---|---|
| `20000000` | 1.9 s |
| `100000000` (default) | 8.8 s |

The default gives about 52 points per pixel at the default size. If you make the image larger, raise `-n` in proportion to keep the same smoothness. Write the number in full, for example `-n 200000000`; the program rejects forms such as `2e8`.

### `-m METHOD`: lines or points

- `lines` draws sharp outlines. In a test for r = 0, 4 with 200 million points of the set, every pixel that they touched was drawn, and 99.97% of those pixels were darker than mid-grey. The method is exact only when the values are separated (next section).
- `points` plots points reached by random steps backwards from a point of the set. It works for any values, also when the set fills whole regions. The shade shows how often a pixel was visited, so rarely visited parts, such as long circles, come out pale.

By default the program uses `lines` when the values are separated and `points` otherwise. Forcing `-m lines` on values that are not separated draws only outlines and misses the filled regions; the program prints a warning when you do this. Forcing `-m points` on separated values works, but the lines come out thinner and paler.

### `-h`, `--help`

Prints the list of options and stops without drawing.

## When are values separated?

Let c be the average of the values, rho the largest distance from c to a value, and R = (2 rho + 1 + sqrt(8 rho + 1)) / 2. Every point farther than R from c moves outwards with each step, so the set lies within distance R of c. The values are separated when every pair r_j, r_k satisfies

    |r_j - r_k|  >=  1 + sqrt(|r_k - c| + R).

Then the set contains the circles of radius 1 around the values and stays outside the discs inside them, which the line method relies on. For two values the condition is exactly the paper's D >= 2 + sqrt(2), about 3.414. For example, 0 and 4 are separated, 0 and 3 are not, and 0, 6, 3+5i are separated.

## Reading the summary

| Line | Meaning |
|---|---|
| `values:` | the values of r as the program read them |
| `separated:` | whether the condition above holds |
| `method:` | the method used, with its depth or number of points |
| `warning: the line method is exact only for separated values` | you forced `-m lines` on values that are not separated |
| `warning: the line method stopped early at N pixels` | the search hit its work limit at N pixels; use `-m points` |
| `view:` | the centre and width that were drawn, and the image size |
| `wrote` | the output file |

## Recipes

| Goal | Command |
|---|---|
| quick preview | `.\draw_fractal.exe 0 4 -s 800x600` |
| large picture | `.\draw_fractal.exe 0 4 -s 3200x2400 -o large.png` |
| zoom on one part | `.\draw_fractal.exe 0 4 -c 1.98 -w 0.72 -s 700x1250 -o zoom.png` |
| deep zoom | add `-d 24` or more; see the `-d` section |
| complex values | `.\draw_fractal.exe 0 6 3+5i -o three.png` |
| values close together | `.\draw_fractal.exe 0 1 -n 200000000 -o close.png` |
| one value (a circle) | `.\draw_fractal.exe 0 -o circle.png` |

## The figures of the paper

The two figures in `../paper` show these views:

```powershell
.\draw_fractal.exe 0 4 -c 1.45 -w 7.8 -s 1840x1250 -o fractal.png
```

```powershell
.\draw_fractal.exe 0 4 -c 1.98 -w 0.72 -s 703x1250 -o fractal_zoom.png
```

The figures were drawn by an earlier version of the program, whose lines are thicker. Of the pixels that these commands draw darker than mid-grey, 99% are darker than mid-grey in the figures too, and the figures have about 29% more such pixels.

## How it works

- **Lines.** Forward steps z -> (z - r)^2 + r take a point x to a point y. The distance from y to the nearest circle of radius 1 around a value, divided by the derivative of those steps, estimates the distance from x to the set. A pixel near the set is checked at 3 x 3 points inside it, and it is black when one of them is within a quarter pixel of the set.
- **Points.** Starting from r1 + 1, which lies on a circle of the set, the program takes random backward steps and counts how often each pixel is visited. The 99th percentile of the counts sets the darkest shade.
- **Fitted view.** The program takes 400,000 random backward steps and fits the view to the points reached, with a margin of 6%. When all values are real, the set is symmetric about the real axis, and so is the view.

## Test

The test bench `test_draw_fractal.c` includes `draw_fractal.c` and checks the number parser, the escape radius, the separation condition, the region K, the distance estimate, the fitted view, the drawing of the set, the PNG writer and complete runs. It writes its pictures into a folder `test_output`, which must exist. In PowerShell:

```powershell
New-Item -ItemType Directory -Force test_output
```

```powershell
gcc -std=gnu11 -O2 test_draw_fractal.c -o test_draw_fractal.exe -lm
```

```powershell
.\test_draw_fractal.exe
```

In a shell on Linux or macOS:

```sh
mkdir -p test_output
gcc -std=gnu11 -O2 test_draw_fractal.c -o test_draw_fractal -lm
./test_draw_fractal
```

It prints 11 lines that start with PASS or FAIL, and the last line should read `0 failed`. The runs that test bad input also print the list of options; this is expected. The PNG criterion checks only that the files were written. The files `test_output/pattern_small.png` and `test_output/pattern_big.png` hold the grey levels (7x + 11y) mod 256 and (3x + 5y) mod 256 at column x and row y, so another PNG decoder can check them.

## Limits

- At most 16 values, and at most 20000 pixels per side.
- Memory: about 3 bytes per pixel for the line method and up to 9 bytes per pixel for the point method. A 20000 x 20000 image needs about 1.2 GB or 3.6 GB.
- Zooms down to a width of 0.00002 have been tested. Much deeper zooms eventually reach the precision limit of the numbers the program computes with.
