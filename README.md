# Raycaster Engine

### Creating 3D perpective map from a 2D map

<img src="Image/ingame_16x9.png" alt="Raycaster engine gameplay — Wolfenstein 3D, the canonical example of the technique" width="640"/>

This project is a minimal **raycaster** written in C with
OpenGL (using GLUT for the windowing layer). It implements, in a few
lines of code, the rendering technique that defined an entire era of 3D games
in the early 1990s.

The motivation for studying this, is because I always liked the style of gameplay of this type of game, specially DOOM. But I cannot explain DOOMs rendering without starting with its previous version and predecessor, the Wolfenstein 3D's Raycaster engine! In the simplest possible terms, the same algorithm that John Carmack used in **Wolfenstein 3D** (1992). The scope of this project is **the raycaster engine and
nothing else** — the Wolfenstein-style rendering model, with all of its constraints.

This idea is to explains everything from zero. No prior OpenGL, no prior
graphics-programming knowledge, no prior game-engine experience, explaining:

- How a 2D array can be rendered as a 3D-looking corridor.
- Why this technique was so revolutionary in 1992 and so important for
  the history of games.
- What OpenGL is *actually doing* in this program (almost nothing, and
  that's the point).
- What the natural extensions of a raycaster are — textures, sprites,
  floor casting — that stay inside the same model.


## What is a raycaster?

A **raycaster** is a rendering technique that simulates 3D perspective by
shooting one ray from the player's view for every vertical column of pixels on
the screen. Each ray asks one and only one question:

> *"How far away is the nearest wall in this direction?"*

Once it knows that distance, it knows how tall to draw that piece of wall:
closer walls take up more vertical space on the screen, farther walls take up
less. So, *projected height is inversely proportional to
distance*, that is the corw of the technique.

The classic textbook diagram of the idea is below. On the left you see a
top-down 2D world with a viewer at the bottom shooting a fan of rays outward;
each ray hits a wall somewhere in the world. On the right you see how those
distances are translated into vertical strips of varying heights — the famous
"3D look":

<div align="center">
<img src="Image/figure1.gif" alt="The raycasting idea — 2D world on the left, 3D projection on the right"/>
<br/>
<p></p>
</div>


Is essential to understand from the very start that **no real 3D geometry
exists in a raycaster**. There are no triangles, no meshes, no transformation
matrices, no perspective-divide, no Z-buffer. The world is a 2D grid; the
output is a column of pixels each ray. The illusion of three dimensions is
entirely produced by the formula `height = constant / distance`.

This is why the Wolfenstein-style technique is a **"pseudo-3D"** or **"2.5D"**. The world *behaves* 2D — you can only walk on a flat plane, you cannot look up or down, you cannot jump — but it *looks* 3D because of the perspective trick.

The next picture shows the same trick on a real, more elaborate map. On the
left is the top-down view of the level (gridlines in blue, walls forming
square rooms, the red arrow is the player and the white wedge is the field of
view); on the right is the textured 3D-looking output that the raycaster
produces from that map. Notice how every wall in the right image is
ultimately just a strip whose height was computed from a ray cast in the
top-down view on the left.

<div align="center">
<img src="Image/HiV8T.png" alt="Top-down 2D map (left) versus the 3D-looking projection (right)"/>
<br/>
<p><p>
</div>

Why is this algorithm important? Because in 1992 it changed everything in games.

### Wolfenstein 3D (1992)

Released by **id Software** in May 1992, Wolfenstein 3D was the title that
proved a personal computer of that era — even a humble 286 — could render a
believable, fast-moving, first-person 3D environment in real time. The
revolution was not the *idea* of 3D graphics (those existed only in flight
simulators and in CAD tools) but the **speed**. Wolfenstein 3D ran at
something like 70 frames each second on hardware that had no 3D accelerator,
no GPU, no floating-point unit worth mentioning, and a CPU clocked in single-
digit megahertz.

It achieved that speed by *not* doing real 3D rendering. John Carmack chose a
set of restrictions that allowed an enormous shortcut:

1. **All walls are the same height.**
2. **All walls are axis-aligned** — they only run north–south or east–west.
3. **All walls live on a fixed grid.** No off-grid corners, no diagonals.
4. **The player cannot look up or down.** The horizon is always at exactly
   the middle of the screen.
5. **There are no stairs, ramps, or floor-height changes.**

Those constraints turned the rendering problem from "project arbitrary 3D
triangles" into the much smaller algorithm of "for each screen column, walk
along a 2D ray and find the first wall cell". That's the algorithm
implemented in this — and it produced exactly the look you saw
in gameplay: every wall the same height, every corner a right angle, the horizon exactly at mid-screen. None of those are artistic choices — they are the constraints that make the raycasting algorithm fast.

### Why this matters for this building

The Wolfenstein-3D raycaster is the foundation of an entire family of
techniques and games that came after it. Its direct successor — id
Software's **Doom** (1993) — pushed the look and feel of first-person games
much further, but its rendering technique is a different beast and is *not*
covered in this project. Doom and engines like Ken Silverman's **Build**
engine (Duke Nukem 3D, Blood) belong in their own study, since they improve on this technique.

What it focuses on here is the conceptual base they all share:

-- the world as a 2D plane,
-- rays cast from the camera each screen column,
- the camera-plane idea (your screen is a window into the world),
- and the projection formula `h = k / d` that turns distance into pixel
  height.

## The world: a 2D grid of integers

Open `raycaster.h`. The world is this:

```c
#define MAP_W 16
#define MAP_H 16

static int map[MAP_H][MAP_W] = {
    {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 1},
    /* ... */
};
```

A `1` means *"this cell contains a wall"*; a `0` means *"this cell is empty
space"*. The grid is `16 × 16`. Conceptually each cell is a 1-unit by 1-unit
square in the world.

Three observations make this representation extremely powerful:

1. **Constant-time lookups.** Asking *"is there a wall here?"* is just
   `map[y][x]`. No spatial search, no list traversal. This is the single
   biggest reason raycasters were so fast on slow CPUs.
2. **Floating-point positions.** The player is *not* constrained to a grid
   cell. `posX = 2.5, posY = 2.5` means the player stands in the middle of
   cell (2, 2). Positions are continuous; only the *world* is discrete. This
   is what makes movement feel smooth.
3. **Walls are implicit.** It never stores edges, corners, vertices or
   normals. A "wall surface" is just *the boundary between a `1` cell and a
   `0` cell* — and the algorithm is precisely about crossing those boundaries one at a time.

 the map is a top-down floor plan of a maze. The player walks around inside the `0` cells and the renderer's only job, every frame, is to figure out which `1` cells the player can see, and how far away they are.


## The player: position, direction, and the camera plane

Three 2D vectors fully describe the camera:

```c
static double posX = 2.5,  posY = 2.5;     /* where the player stands */
static double dirX = 1.0,  dirY = 0.0;     /* unit vector forward */
static double planeX = 0.0, planeY = 0.5;  /* "camera plane" */
```

- **`pos`** — the player's position in the world (floating-point).
- **`dir`** — a *unit vector* indicating the direction the player faces.
- **`plane`** — a vector *perpendicular* to `direction`. Its length controls the
  field of view (FOV).

### What is the camera plane?

This is the single most confusing concept.

Imagine standing in a room and holding a small picture frame at arm's length
in front of you. Your line of sight (`dir`) goes through the centre of that
frame. The *frame itself* is a flat, narrow window onto the world — its left
edge is to your left, its right edge is to your right. The width of that
frame controls how much of the world you see at once: a wide frame gives you
a wide-angle view; a narrow frame gives you a zoomed-in telephoto view.

The "camera plane" vector is mathematically that frame. It is perpendicular
to your direction  and its length is *half* the width of the
frame. With `|dir| = 1` and `|plane| = 0.5`, the on-screen FOV ends up at
about **66°** — wide enough to look natural, not so wide it distorts.

So:

```
left edge of screen   ↔   ray direction = dir - plane
right edge of screen  ↔   ray direction = dir + plane
center of screen      ↔   ray direction = dir
```

### One ray each pixel column

This is the each-column ray code from `cast_rays()`:

```c
for (x = 0; x < SCREEN_W; x++) {
    double cameraX = 2.0 * x / SCREEN_W - 1.0;  /* -1 (left) … +1 (right) */
    double rayDirX = dirX + planeX * cameraX;
    double rayDirY = dirY + planeY * cameraX;
    /* ... */
}
```

`cameraX` linearly maps the screen column index `x` from `[0, SCREEN_W)` to
`[-1, +1)`. Substituting `cameraX = -1` gives `dir - plane`, and
`cameraX = +1` gives `dir + plane`, exactly as wanted. Every column in
between gets a ray that points somewhere between the left edge and the right
edge of the picture frame.

Visually, here is what's happening from a top-down perspective. The player
is in the lower-left of the image; the yellow lines are the each-column rays
fanning out into the world; the red squares are wall cells. **Each yellow
ray will become exactly one vertical line of pixels on the final screen.**

<div align="center">
<img src="Image/rays.PNG" alt="Top-down view: one ray each pixel column shooting from the player into the 2D world" width="540"/>
<br/>
</div>

### Rotation

When the player presses `A` or `D` it rotates the entire camera by a small
angle. The 2D rotation matrix is:

```
    | cos θ   -sin θ |
R = |                |
    | sin θ    cos θ |
```

In code (`update_player()`):

```c
double oldDirX = dirX;
dirX = dirX * cos(ROT_SPEED) - dirY * sin(ROT_SPEED);
dirY = oldDirX * sin(ROT_SPEED) + dirY * cos(ROT_SPEED);
double oldPlaneX = planeX;
planeX = planeX * cos(ROT_SPEED) - planeY * sin(ROT_SPEED);
planeY = oldPlaneX * sin(ROT_SPEED) + planeY * cos(ROT_SPEED);
```

Two things to note. First, the temporary `oldDirX` / `oldPlaneX` are needed
because it would overwrite `dirX` on the first line and would otherwise feed the
new value into the `dirY` calculation. Second — and this is *crucial* —
**rotate `dir` and `plane` by the same angle**. If forgot to rotate
`plane`, the camera plane would no longer be perpendicular to the viewing
direction, and the picture would shear and warp grotesquely.


## The core algorithm: DDA grid traversal

Now, for each column of the screen, a ray starting at `(posX, posY)`
and pointing in direction `(rayDirX, rayDirY)`. The job of the raycasting
core is to answer:

> *"Which is the first wall cell this ray hits, and how far away is it?"*

The naive approach would be to step the ray forward in tiny constant
increments — `x += dx*0.01; y += dy*0.01;` — and check `map[][]` at every
step. This works but is **slow** (you take hundreds of steps each ray) and
**inaccurate** (you can step *over* thin walls or hit a cell that's slightly
off from the real intersection point).

The classical clever solution is the **DDA algorithm** (*Digital Differential
Analyser*), originally a line-rasterisation technique. The idea is profound
in its simplicity: **don't step by a fixed distance — jump straight from one
gridline crossing to the next**. Since the world is a regular grid and walls
only exist at integer cell boundaries, every "interesting event" along the
ray is a gridline crossing. Skip the rest.

Here is what DDA looks like step-by-step. The green dot is the ray origin;
the red dots are the gridline crossings the algorithm visits one by one,
each one corresponding to *exactly one cell test* in `map[][]`. The very
first cell whose value is non-zero is the wall the ray hit:

<div align="center">
<img src="Image/raycasthit.gif" alt="DDA grid traversal animation: each red dot is a gridline crossing"/>
<br/>
<sub><i>DDA grid traversal: instead of marching the ray by a fixed small distance, the algorithm always jumps to the next gridline crossing — one cell test each crossing.</i></sub>
</div>

### The geometry behind the constant step

The trick relies on a beautiful geometric fact: along a fixed ray, the
distance you have to travel to cross *one full unit in X* is **constant**
(call it `deltaDistX`), and likewise for Y. The classic textbook diagram
shows this clearly — the segments labelled `Xa` between successive vertical
gridlines all have the same length, regardless of which gridline pair it
looks at:

<div align="center">
<img src="Image/figure15.gif" alt="Geometry of horizontal grid intersections — the step distance Xa is the same between every pair of vertical gridlines" width="500"/>
<br/>
<sub><i>Why DDA works: along any fixed ray, the distance Xa between successive vertical gridline crossings is constant. The same is true for horizontal crossings.</i></sub>
</div>

In code those constants are:

```c
double deltaDistX = (rayDirX == 0.0) ? 1e30 : fabs(1.0 / rayDirX);
double deltaDistY = (rayDirY == 0.0) ? 1e30 : fabs(1.0 / rayDirY);
```

The formula `1 / |rayDirX|` is the ray length corresponding to a one-unit
change in X. The `1e30` ("practically infinity") is a safety guard for
perfectly axis-aligned rays where `rayDirX` or `rayDirY` is zero — without
it would divide by zero and crash.

### Setting up the first step

Before the loop starts its needed two more pieces of state:

- **`stepX`, `stepY`** — `+1` or `-1`, depending on whether the ray points
  toward larger or smaller X (resp. Y) values.
- **`sideDistX`, `sideDistY`** — the distance the ray must travel from its
  origin to hit the *very first* gridline in X (resp. Y).

```c
if (rayDirX < 0) {
    stepX = -1;
    sideDistX = (posX - mapX) * deltaDistX;
} else {
    stepX = 1;
    sideDistX = (mapX + 1.0 - posX) * deltaDistX;
}
/* same idea for Y */
```

`mapX = (int)posX` is the cell the player is currently inside. If the ray
points in the negative X direction, the next vertical gridline is to the
left, at `posX - mapX` units away (in X); converting that to ray-length
units means multiplying by `deltaDistX`. The positive case is symmetric, but
it measures the distance to the gridline to the *right*, which is `mapX + 1 -
posX` away in X.

### The loop

Once everything is set up, the loop itself is almost embarrassingly simple:

```c
while (!hit) {
    if (sideDistX < sideDistY) {
        sideDistX += deltaDistX;  /* advance along X */
        mapX      += stepX;
        side = 0;                 /* Crossed an X-side of a cell */
    } else {
        sideDistY += deltaDistY;  /* advance along Y */
        mapY      += stepY;
        side = 1;                 /* Crossed a Y-side of a cell */
    }
    if (map[mapY][mapX] > 0) hit = 1;
}
```

At every iteration ask: *"which gridline is closer along the ray, the
next vertical one or the next horizontal one?"* — and step over that one.
Update the integer cell coordinates, and remember *which side* of the
cell just crossed. The loop ends as soon as it land in a non-empty cell.

The variable `side` is more important than it looks. It tells whether the
wall surface about to draw is one of the **north/south** sides of a
cell (`side = 1`) or one of the **east/west** sides (`side = 0`). It will
use this both to apply lighting and (in a textured raycaster) to pick the
correct texture coordinate.

**Why is it always finite?** Because the outer ring of the map is guaranteed to be all `1`s (look at `raycaster.h`). No matter which direction a ray points, it will eventually cross into the boundary wall. If maps maps don't have this property, the loop would happily run forever, so always frame your levels.

## From distance to a wall slice on screen

It knows which cell the ray hit and how far the ray has travelled. Now it
needs the height of the corresponding vertical strip of pixels.

### The fisheye trap

Here is a subtlety that catches everyone the first time. If naively use
the **Euclidean distance** from the player to the hit point, walls in the
middle of the screen come out *too tall* compared to walls at the edges of
the screen — even when, in the world, they are at the same actual depth.

This is the famous **fisheye distortion**. Walls bow outward. The horizon
appears to curve. When rotate the camera, geometry seems to swim. It
looks like this exaggerated example, where the texture clearly bulges
outward from the centre:

<div align="center">
<img src="Image/cscY5.jpg" alt="Fisheye distortion: walls bow outward when raw Euclidean distance is used" width="540"/>
<br/>
<sub><i>What happens if you use raw Euclidean distance instead of perpendicular distance: walls bow toward the camera in the middle and shrink at the edges. This is exactly the artefact to avoid.</i></sub>
</div>

The fix is to measure the distance **perpendicular to the camera plane**
rather than along the ray itself. Geometrically, this projects the hit point
onto the line that is `dir`-aligned through the camera, instead of measuring
how far the ray travelled. The classic *lodev* tutorial shows the effect
side-by-side: using the perpendicular distance makes the walls perfectly
flat, just like in a real perspective projection:

<div align="center">
<img src="Image/raycasting_fisheye.gif" alt="Side-by-side: top-down map with rays (right) and the resulting flat-walled 3D view (left)"/>
<br/>
<sub><i>Right: top-down view of the player and the rays. Left: the 3D-looking output produced from those rays using <b>perpendicular</b> distance — flat walls, no fisheye.</i></sub>
<p>
</div>

In code, the perpendicular distance is recovered for free from the DDA state
— it's just the value of `sideDistX` (or `sideDistY`) *one step before* the
step that caused the hit:

```c
if (side == 0)
    perpWallDist = sideDistX - deltaDistX;
else
    perpWallDist = sideDistY - deltaDistY;
```

It subtracts one `deltaDist` because the loop *advanced past* the hit point
on the final iteration; rolling it back gives the exact perpendicular
distance. (For the curious: this works because of the way `sideDistX/Y` are
derived — they are inherently "ray length to the next X/Y gridline measured
perpendicular to the camera plane", once you trace through the algebra.)

### The projection formula

Now the magic line:

```c
int lineHeight = (int)(SCREEN_H / perpWallDist);
int drawStart  = SCREEN_H / 2 - lineHeight / 2;
int drawEnd    = SCREEN_H / 2 + lineHeight / 2;
```

`SCREEN_H / perpWallDist` is the pseudo-3D projection in its purest form. A
wall at distance `1.0` fills the full screen height. A wall at distance
`2.0` is half as tall. A wall at distance `10.0` is one-tenth as tall.

The strip is centred vertically on `SCREEN_H / 2`. This is *why the horizon
in a Wolfenstein-style game is always exactly the middle row of the screen*, it's not an artistic choice, it's a consequence of dividing the strip
height equally above and below the centre. To allow looking up/down you
would have to bias this centre point, which is sometimes called "y-shearing"
and is exactly what later raycasters (and Doom, with its mouselook hack)
implemented.

The `drawStart` and `drawEnd` values are then clamped against the screen
bounds:

```c
if (drawStart < 0)         drawStart = 0;
if (drawEnd >= SCREEN_H)   drawEnd   = SCREEN_H - 1;
```

This handles walls so close to the player that the computed strip would
extend off the top or bottom of the screen.

### Free shading

Without textures, the world would look flat and you wouldn't perceive corners.
A trivial trick gives us most of the depth cue for free: **walls hit on a
Y-side are drawn slightly darker than walls hit on an X-side.**

```c
float brightness = (side == 1) ? 0.6f : 1.0f;
glColor3f(0.4f * brightness, 0.4f * brightness, 0.8f * brightness);
```

Because every cell in the grid is axis-aligned, two perpendicular wall faces
of the same cell will hit different `side` values, so they will be shaded
differently — and the eye will read this as a corner. This is the same
"trick" Wolfenstein 3D used decades ago to give its blocky world a sense of
solidity.


## The OpenGL side of the story

So far everything discussed is pure CPU math. Where does OpenGL come
in?

In this project, OpenGL is used in the **simplest possible way**: as a 2D
canvas. It does not use shaders. It does not use textures. It does not use vertex
buffer objects. It does not use depth testing. It does not use a 3D projection
matrix. **OpenGL never knows that there is supposed to be a 3D world.** It
just draws coloured rectangles and coloured vertical lines at pixel
coordinates the CPU specifies.

If that surprises you, then good, it's an important lesson. *"3D look"* and
*"3D rendering"* are not the same thing. A pseudo-3D engine produces the
former without doing the latter.

### Opening a window with GLUT

```c
glutInit(&argc, argv);
glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
glutInitWindowSize(SCREEN_W, SCREEN_H);
glutCreateWindow("Raycaster");
```

**GLUT** (OpenGL Utility Toolkit) is a small, ancient library whose only job
is to create a window with an OpenGL context attached, and to dispatch
keyboard / mouse / timer events. It's not the most modern choice — SDL2 or
GLFW would be more typical normal, but it's perfect for teaching because it
hides almost all the platform-specific noise and it was the first one I've ever worked, so I am more experienced in it.

- **`GLUT_DOUBLE`** asks for **double buffering**. The graphics system keeps
  two image buffers in memory: a *front buffer* (the image currently
  visible) and a *back buffer* (a hidden buffer the program draws into). When it is
  done drawing a frame it calls `glutSwapBuffers()` and the system atomically
  swaps the two. Without this, the user would see the image being drawn
  one column at a time — the dreaded screen tear / flicker.

- **`GLUT_RGB`** says it wants a normal red/green/blue colour buffer (no
  alpha channel, no indexed-colour palette).

### The 2D coordinate system: `gluOrtho2D`

```c
glMatrixMode(GL_PROJECTION);
glLoadIdentity();
gluOrtho2D(0, SCREEN_W, SCREEN_H, 0); /* y=0 at top */
glMatrixMode(GL_MODELVIEW);
glLoadIdentity();
```

By default OpenGL works in a normalised coordinate space ranging from
`-1` to `+1` on every axis. That is unhelpful when trying to talk in
pixels.

`gluOrtho2D` sets up an **orthographic projection** that maps the screen
rectangle directly to pixel coordinates: X from `0` to `SCREEN_W`, Y from
`0` (top) to `SCREEN_H` (bottom). After this call, `glVertex2i(400, 300)`
really draws a point at pixel (400, 300).

**the order of the Y arguments.** The code passes `(SCREEN_H, 0)` instead of
`(0, SCREEN_H)`, which **flips the Y axis** so that `y = 0` is the top of
the screen. This matches the convention used by virtually every 2D image
library (and the convention the algorithm in `cast_rays()` already assumes).

`GL_PROJECTION` is the matrix that defines *how the world becomes pixels*;
`GL_MODELVIEW` is the matrix that defines *where the camera is*. Since this
is a 2D-canvas use of OpenGL, the code just leaves `GL_MODELVIEW` as the identity.

### The drawing primitives it uses

Just two primitives are enough for the entire program.

**`GL_QUADS`** draws a filled quadrilateral. The program uses it twice each frame, for
the ceiling and the floor:

```c
/* ceiling — top half, dark grey */
glColor3f(0.15f, 0.15f, 0.18f);
glBegin(GL_QUADS);
  glVertex2i(0, 0);
  glVertex2i(SCREEN_W, 0);
  glVertex2i(SCREEN_W, SCREEN_H / 2);
  glVertex2i(0, SCREEN_H / 2);
glEnd();
```

This paints the upper half of the screen in dark grey and the lower half in
a brownish floor colour. That's our entire background — sky and ground —
done in two quads.

**`GL_LINES`** draws a 1-pixel-wide line between two vertices. The program calls it
once each ray, drawing a vertical line from `drawStart` to `drawEnd` at
column `x`:

```c
glBegin(GL_LINES);
  glVertex2i(x, drawStart);
  glVertex2i(x, drawEnd);
glEnd();
```

Doing this `SCREEN_W` times each frame gives the wall slices. Each line
*overdraws* the part of the ceiling/floor that should be hidden behind a
wall, which gives the wall its illusion of solidity. (No depth-buffer
needed: the order of drawing — background first, walls on top — handles
visibility for free.)

## Natural extensions of the raycaster

The projects implements the *core* of the
Wolfenstein-style raycaster: untextured walls, flat ceiling and floor,
single-cell hit detection. Within that same model — still 2D grid, still
one ray each column, still axis-aligned walls — there are a few classic
extensions that don't change the algorithm fundamentally, only enrich what
the raycaster can show. They are all worth implementing as exercises if ever want to push this codebase further.

### Textured walls

The first natural extension. Instead of picking a flat colour with
`glColor3f(...)`, sample a column of pixels from a wall texture. The
texture column to sample is determined by the **exact hit point along the
wall** that is, the fractional part of the world coordinate at which the
ray crossed the cell boundary. This single change is what turns the
flat-coloured corridors of this demo into the stone-and-brick rooms of
Wolfenstein 3D.

### Floor and ceiling casting

This raycaster, like the original Wolfenstein 3D, draws floor and ceiling
as two flat-coloured rectangles. To texture them, you cast one ray *each
row of pixels below the horizon* and project the hit point on the floor
plane back onto the screen. The same trick mirrors symmetrically for the
ceiling. This is usually called **floor casting** and it operates each 
pixel rather than each column, so it is the first place the raycaster
becomes CPU-heavy.

### Sprites (billboards)

Enemies, decorations and pickups in Wolfenstein 3D are 2D sprites drawn
at world positions, oriented to always face the camera. To render them
it should compute their distance with the same camera-plane formula used for
walls, sort them back-to-front, and use the each-column `perpWallDist`
array as a 1D **Z-buffer** to clip sprite columns against walls.

### Doors, secret pushwalls, and animated walls

Variations of "the cell is still there but it slides / opens / changes
appearance over time". They fit cleanly inside the existing `map[][]`
abstraction, just need a parallel array of each cell state and a
small bit of logic in the DDA hit test.


Beyond these, more ambitious engines — id Software's **Doom** (1993) and
Ken Silverman's **Build** engine (Duke Nukem 3D, Blood) — take a
fundamentally different approach to rendering and step out of the
raycaster model entirely: walls at any angle, sectors with independent
floor and ceiling heights, textured floors and ceilings, vastly larger
levels.

<div align="center">
<img src="Image/doom_ingame.png" alt="DOOM (1993) — what comes after the raycaster" width="540"/>
<br/>
<sub><i>DOOM (1993)</i></sub>
</div>


## Building, running and controls

### Dependencies

You need OpenGL, GLU, and FreeGLUT development headers. On Debian/Ubuntu:

```sh
sudo apt install freeglut3-dev libglu1-mesa-dev
```

### Build

```sh
make
./raycaster
```

### Controls

| Key  | Action          |
|------|-----------------|
| W    | Move forward    |
| S    | Move backward   |
| A    | Rotate left     |
| D    | Rotate right    |
| ESC  | Quit            |

The map is `raycaster.h:11` — change the `1`s and `0`s to redesign the
maze. Player start position is `posX, posY` on the next lines.