# HY Math Conjecture

![Illustration of the HY conjecture](HY_Conjecture_Illustration.png)

This repository recreates the HY conjecture from June 2019. The Hsin Ya conjecture, or HY conjecture for short, comes from a handwritten note that Joshua Lin wrote in June 2019. The note makes five statements about a step that turns a number x = a² + b into a + b. The paper [HY_conjecture.pdf](HY_conjecture.pdf) gives each statement a precise form and proves it. Two C programs go with it: one checks the claims of the paper numerically, and the other draws the fractal of the fifth statement.

## The original note

The photo shows the note, written in Chinese in June 2019. It defines the step, works through the examples 10, 1 and 33, and states (1) to (5) without proofs.

<img src="note/HY_note_2019.jpg" alt="The handwritten note of June 2019" width="600">

The statements and the examples in this repository come from the note. The corrections, proofs, figures and programs were added in December 2026. The photo is cropped to the page and not otherwise edited.

## The step

Write a natural number x as x = a² + b, where a² is the largest square that does not exceed x, and replace x by f(x) = a + b. Two of the note's examples are:

    10 = 3² + 1  →  4 = 2² + 0  →  2 = 1² + 1  →  2
    33 = 5² + 8  →  13 = 3² + 4  →  7 = 2² + 3  →  5 = 2² + 1  →  3 = 1² + 2  →  3

## The five statements

The table restates the five statements of the note in English, with the corrections that are listed further below.

| | Statement of the note | Form in which the paper proves it | Section |
|---|---|---|---|
| (1) | The step is the recurrence x → √(x − r) + r, where √(x − r) and r are integers. | It holds for every natural number, with r ≥ 0. | 2 |
| (2) | The natural numbers are divided into eight sets α, β, γ, Δ, ε, θ, ι, λ, which form a totally ordered set. | Every natural number lies in one and only one of the sets, and the order is total. | 5 |
| (3) | The sets carry weights that decrease from α to λ. If one of the sets exists, every set of smaller weight exists. | It holds for the lengths of cycles in three cases: f itself, continuous maps of an interval (by Sharkovskii's theorem), and the step on the complex numbers. | 7 |
| (4) | The recurrence can be drawn as a tree. | The steps form two infinite trees, with roots 2 and 3. | 4 |
| (5) | If the recurrence is applied to the complex numbers, a fractal appears. | It holds when r may take two values at distance at least 2 + √2. | 6 |

The main results:

- The step preserves parity, because x − f(x) = a(a − 1) is a product of two consecutive integers. Every even number x ≥ 2 ends at 2, and every odd number x ≥ 3 ends at 3.
- For x > 18 this takes at most ⌈log₂ log₂(x/9)⌉ + 4 steps, so every number below 10¹⁰⁰ needs at most 13 steps. A computer search up to 10⁷ finds that the smallest numbers that need 1, 2, …, 8 steps are 4, 6, 8, 14, 34, 166, 3246 and 1172888.
- The equation f(x) = y has ⌊2y/3⌋ + 1 solutions.
- On the complex numbers, every number has two square roots, so a step leads from x to r + √(x − r) or r − √(x − r). With one value of r, the points reached from any start other than r approach the circle of radius 1 around r. With two values at distance at least 2 + √2, the points reached from any start in the region K of the paper approach a set that is made up of smaller images of itself, has infinite length and has area 0.

## Corrections to the note

The paper changes the note in five places, which Section 1 of the paper lists:

1. In (1) the note asks for r ≠ 0, although its own examples 4 = 2² + 0 and 1 = 1² + 0 use r = 0. The paper allows r = 0.
2. In (2) the note defines ε as four times the odd numbers. Then 24, 40, 48, 56, 72 and infinitely many other numbers lie in none of the sets. The paper defines ε as the positive multiples of 4 that are not powers of 2.
3. The note counts 3 in both α and β, and 1 in both γ and ι. The paper puts each number in one set.
4. In (3) the note says that all members of a set exist as soon as one of them does. The paper says that the set exists as soon as one member does.
5. In (5) the note speaks of positive and negative rational numbers. The paper uses the complex numbers, where every number has a square root.

## Contents

| Path | Contents |
|---|---|
| [`note/HY_note_2019.jpg`](note/HY_note_2019.jpg) | the photo of the handwritten note of June 2019 |
| [`HY_conjecture.pdf`](HY_conjecture.pdf) | the paper, 10 pages |
| [`paper/`](paper) | the LaTeX source of the paper and its two figures |
| [`src/check_HY_conjecture.c`](src/check_HY_conjecture.c) | a program that checks the claims of the paper numerically |
| [`draw/`](draw) | a program that draws the fractal for any values of r, with its test bench and example pictures |
| `HY_Conjecture_Illustration.png` | the picture at the top of this page |

## Build the paper

The paper needs a LaTeX distribution such as TeX Live or MiKTeX, with the packages amsmath, amssymb, amsthm, booktabs, geometry, graphicx, hyperref, lmodern and tikz. Run pdflatex twice in `paper/`, so that the cross-references are resolved:

```sh
cd paper
pdflatex HY_conjecture.tex
pdflatex HY_conjecture.tex
```

This writes `paper/HY_conjecture.pdf`. To update the copy in the root, copy this file there.

## Check the claims

[`src/check_HY_conjecture.c`](src/check_HY_conjecture.c) tests the claims of the paper on finite ranges: the map f for every number up to 10⁷, the eight sets and the weight law, cycles of the complex step, the region K of Section 6, the loss of area, the lengths of the curves, and two estimates of the dimension. With gcc, from the root of the repository:

```sh
gcc -std=gnu11 -O2 src/check_HY_conjecture.c -o check_HY_conjecture -lm
./check_HY_conjecture
```

In PowerShell on Windows, run `.\check_HY_conjecture.exe` instead. On one Windows PC the program takes about 6 seconds and prints:

```
PASS  the note's examples 10, 1 and 33
PASS  f(x) = x only for 0, 1, 2, 3
PASS  for x >= 4, 2 <= f(x) <= x - 2 with the same parity
PASS  even x >= 2 ends at 2, odd x >= 3 ends at 3
PASS  steps <= ceil(log2 log2(x/9)) + 4, and <= 4 up to 18
      smallest numbers needing 1, 2, ... steps: 4 6 8 14 34 166 3246 1172888
PASS  f(x) is the least a + b over all ways to write x = a*a + b
PASS  every other choice with a >= 2 also descends and keeps parity
PASS  f(x) = y has floor(2y/3) + 1 solutions, given by the formula
PASS  (2) every number lies in one and only one of the eight sets
PASS  (2) alpha, beta, gamma form the tree of 3 and Delta, epsilon, theta that of 2
PASS  (3) a cycle length in one set forces a cycle length in every later set
PASS  (3) from every set but beta, all numbers in later sets are forced
PASS  (3) 5 comes before 7, so 7 does not force 5
PASS  (3) the complex recurrence has a cycle of every length from 1 to 20
PASS  (5) for distance D >= 2 + sqrt(2), a step never leaves the region K
PASS  (5) a step multiplies areas in K by at most D/(2(D-1)) < 1
      area left after 0, 1, ... steps for r = 0 and 4: 176.78 36.28 14.29 6.78 3.45 1.82 0.98 0.53
PASS  (5) each step leaves at most 2/3 of the area, within 2 percent
      total length of the first 13 families of curves: 28.214
PASS  (5) the curves are disjoint and each family is at least 2 pi/(D+1) long
PASS  (5) for r = 0 and 1 the points spread over the disc |x - 1| <= 1
      parts of the set around 0 and 4: x <= 2.280 and x >= 2.835
      boxes of size 1/8, 1/16, ...: 468 1108 2780 6940 17092
      dimension: 1.3159 from contraction rates, 1.3158 from box counts
PASS  (5) the parts are separate, and both estimates lie between 1 and 2
0 failed
```

The checks test the proofs on examples. They do not replace the proofs.

## Draw the fractal

[`draw/draw_fractal.c`](draw/draw_fractal.c) draws the limit set of the complex step for 1 to 16 values of r and writes a grey PNG file. [`draw/README.md`](draw/README.md) explains how to build it and how to set its eight options.

## Open questions

- How close can the two values of r be if the limit set is to have area 0? The paper proves area 0 for distance at least 2 + √2. For the values 0 and 1, it shows that the limit set contains a disc.
- For r = 0 and 4, two numerical estimates give a dimension of about 1.32. The paper does not prove this value.

## References

- A. N. Sharkovskii, Coexistence of cycles of a continuous map of the line into itself, *Ukrainskii Matematicheskii Zhurnal* 16 (1964), 61–71 (in Russian). English translation in *International Journal of Bifurcation and Chaos* 5 (1995), 1263–1273.
- K. Burns and B. Hasselblatt, The Sharkovsky theorem: a natural direct proof, *American Mathematical Monthly* 118 (2011), no. 3, 229–244.
- A. Hinkkanen and G. J. Martin, The dynamics of semigroups of rational functions I, *Proceedings of the London Mathematical Society* (3) 73 (1996), no. 2, 358–384.
- K. Falconer, *Fractal Geometry: Mathematical Foundations and Applications*, 3rd ed., Wiley, Chichester, 2014.
- The On-Line Encyclopedia of Integer Sequences, sequence [A216209](https://oeis.org/A216209), which lists the values of f.

## Author

Joshua Lin
