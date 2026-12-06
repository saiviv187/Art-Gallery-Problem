# Art Gallery Problem: Triangulation & Guard Placement

CS 218 (Design and Analysis of Algorithms), Assignment 2
**Sushanth Paramaradhyula (24b0950) · Sai Vivek Donthula (24b0976)**

Given a gallery floor plan, meaning a polygon with holes, this program:

1. **Triangulates** the walkable area into triangles whose corners are exactly the input vertices.
2. **Places point guards** on vertices using a 3-colouring of the triangulation, so every triangle (and therefore the whole gallery) is watched.
3. Reports a guard set whose size is at most the classic bound **⌊(n + 2h) / 3⌋**, where `n` is the total number of vertices (outer + holes) and `h` is the number of holes.

Everything is written from scratch in C++17. A small Python script draws the results.

---

## Theory: Chvátal's Art Gallery Theorem

According to **Chvátal's Theorem**, a simple polygon with `n` vertices can always be guarded with at most:

```
⌊ n / 3 ⌋
```

For polygons containing holes, the bound becomes:

```
⌊ (n + 2h) / 3 ⌋
```

where `h` is the number of holes.

Our implementation computes guard positions by decomposing the polygon, triangulating it, and applying 3-colouring on the triangulation graph. Every triangle has one vertex of each colour, so placing guards on the vertices of the least-used colour guards the whole gallery. By pigeonhole, that colour class has at most the bound above.

---

## How it works

```
 input ─► rotate slightly ─► sweep line ─► DCEL + diagonals ─► monotone pieces
                              (monotone      (bridges first,      │
                               decomposition) then splits)         ▼
                guards ◄─ 3-colour (DSU + BFS) ◄─ triangles ◄─ triangulate each piece
```

| Stage | What happens |
|---|---|
| **Rotation** | All points are rotated by a tiny fixed angle (0.0012345 rad). This breaks ties between vertices at the same height, which would otherwise upset the sweep line. Original coordinates are restored for output. |
| **Sweep line** | A top-to-bottom sweep classifies each vertex as start / end / split / merge / regular. Split and merge vertices get diagonals that cut the region into **y-monotone** pieces. Diagonals from hole vertices act as **bridges** that connect holes to the outer boundary. |
| **DCEL** | A doubly-connected edge list stores the polygon. Bridges are inserted first, then the remaining diagonals, and the faces are then extracted as monotone sub-polygons. |
| **Triangulation** | Each monotone piece is triangulated in linear time. An ear-clipping routine is also included. |
| **Guards** | Vertices duplicated across a bridge are treated as one node via a DSU. The triangulation is 3-coloured by BFS, and the **least-used colour class** is the guard set. Every triangle has all three colours, so every triangle is covered. |

Complexity is **O(n log n)** time and **O(n)** space overall, dominated by the sweep-line sort.

---

## Repository layout

```
DAA/
├── main.cpp            # I/O and the pipeline
├── geometry.h/.cpp     # Point, cross product, signed area, vertex classification
├── sweep.h/.cpp        # Sweep line: monotone decomposition, bridges
├── dcel.h/.cpp         # Half-edge structure, diagonal insertion, face extraction
├── triangulation.h/.cpp# Monotone triangulation (+ ear clipping)
├── guards.h/.cpp       # DSU, BFS 3-colouring, guard selection
├── vis.py              # Matplotlib visualiser (reads output/data.json)
├── Makefile            # `make` builds ./app
├── run.sh              # Build + run + plot in one go
├── tc1/                # Sample inputs (in1.txt … in12.txt)
├── output/             # Results: output.txt, data.json, tc*_plot.png
└── A2.pdf              # Full written report
```

---

## Build and run

**Requirements:** `g++` with C++17, and Python 3 with `matplotlib` and `numpy` (only for plots).

**One command (build, run, plot):**

```bash
cd DAA
./run.sh tc1/in3.txt                # input file, optional 2nd arg: output path
```

**Or step by step:**

```bash
make                                # builds ./app
./app output/output.txt < tc1/in3.txt
python3 vis.py                      # draws plots from output/data.json
```

> `run.sh` defaults to `input.txt` and writes to `output/output.txt`.
> If you get a `\r` error on Linux/macOS, the files have Windows line endings, so run `dos2unix run.sh`.

---

## Input format

The first line is the number of test cases `T`. Each test case is:

```
v0  x1 y1  x2 y2 ... xv0 yv0        # outer boundary: vertex count, then coordinates
h                                   # number of holes
vi  x1 y1 ... xvi yvi               # one line per hole
```

Vertex order can be clockwise or counter-clockwise, because the program normalises it.

**Example**: a 6×6 square with a 2×2 hole:

```
1
4 0 0 6 0 6 6 0 6
1
4 2 2 4 2 4 4 2 4
```

## Output format

For each test case the program writes:

- One line per triangle: `x1,y1 x2,y2 x3,y3`
- The number of guards
- One line per guard: `x,y`
- A blank line

Plots are saved as `output/tc*_plot.png`, and `output/data.json` holds the raw data that `vis.py` reads.

---

## Testing notes

Besides the 12 sample files in `tc1/`, we cross-checked the output with an independent validator. It checks that the triangle areas sum to the polygon area minus the holes, that the triangle count is `n + 2h − 2`, that every triangle lies inside the gallery with no crossing edges, that every triangle has a guard, and that the guard count is at most `⌊(n+2h)/3⌋`. All samples and roughly 1000 random polygons (with and without holes) passed, apart from the limitations below.

## Known limitations

- **Degenerate input is unsupported.** The problem assumes simple, non-touching polygons. A vertex lying on another polygon's edge, or two polygons sharing a vertex, can give wrong triangulations.
- **Collinear vertices:** zero-area triangles are dropped from the output. The area is still covered correctly, but the triangle count can be a little below `n + 2h − 2`.
- **Rare guard-bound overshoot:** on some inputs with holes and many collinear integer coordinates, the code can flag more diagonals as bridges than there are holes. That inflates the vertex count in the colouring step and the guard count can exceed `⌊(n+2h)/3⌋` by 1. Coverage is still valid. Tracking hole connectivity with a DSU in the sweep would fix it.

## Report

The full write-up (data structures, event handling, correctness arguments, complexity table) is in [`A2.pdf`](DAA/A2.pdf).
