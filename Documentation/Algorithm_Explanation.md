# Algorithm Explanation

This document explains the algorithms implemented by the two mandatory assignment applications. The descriptions follow the current source code: the shared grid and coordinate helpers, Problem 1's rasterizer and canvas callbacks, and Problem 2's selection and circle-fitting modules.

## Shared 20 × 20 grid

### Grid generation and layout

**Purpose.** Create one reusable set of 400 grid points for both applications, with row, column, screen coordinates, and a selection flag.

**Mathematics.** Let the canvas width and height be \(W\) and \(H\), and let the number of rows and columns both be 20. The common integer spacing is:

\[
s=\min\left(\left\lfloor\frac{W}{20}\right\rfloor,
             \left\lfloor\frac{H}{20}\right\rfloor\right)
\]

There are 19 intervals between the 20 points in either direction, so the grid spans \(19s\) pixels. The offsets are:

\[
x_0=\left\lfloor\frac{W-19s}{2}\right\rfloor,\qquad
y_0=\left\lfloor\frac{H-19s}{2}\right\rfloor
\]

For row \(r\) and column \(c\), the stored screen coordinate is:

\[
x=x_0+cs,\qquad y=y_0+rs
\]

**Implementation.** `GridModel` creates its points in row-major order. Each point starts unselected. `resize()` recalculates spacing and coordinates only when the canvas dimensions change. The applications render unselected points gray and selected points blue.

**Time and space complexity.** Generation and a coordinate update visit all \(R\times C\) points: \(O(RC)\) time and \(O(RC)\) storage. Here \(R=C=20\), so there are exactly 400 model points.

**Example.** For a 400 × 300 canvas, \(s=\min(20,15)=15\). The grid spans 285 pixels in each direction and is centered using integer offsets.

**Edge cases.** If either canvas dimension is below 20 pixels, integer division can make \(s=0\). The model then has 400 points, but they collapse to the same coordinate and point mapping rejects selection while spacing is zero. Normal assignment window sizes are substantially larger.

### Coordinate mapping and distance

**Purpose.** Compare GLUT mouse positions with grid points and draw the same points in OpenGL's coordinate system.

**Mathematics.** Application and mouse coordinates use a top-left origin; OpenGL drawing uses a bottom-left origin. The shared conversion is:

\[
x_{\mathrm{GL}}=x,\qquad y_{\mathrm{GL}}=H-y
\]

For two points \(P_1=(x_1,y_1)\) and \(P_2=(x_2,y_2)\), their Euclidean distance is:

\[
d(P_1,P_2)=\sqrt{(x_2-x_1)^2+(y_2-y_1)^2}
\]

The vertical flip is a reflection plus translation, so it does not change Euclidean distances when both points use the same canvas height.

**Implementation.** `GeometryUtils::toOpenGL()` performs the vertical conversion. `squaredDistance()` computes the sum of squared coordinate differences; `distance()` takes its square root. Point selection compares squared distances first and calculates the square root only for the returned nearest-point distance.

**Time and space complexity.** Coordinate conversion and distance calculation each take \(O(1)\) time and \(O(1)\) extra space.

**Example.** With canvas height 400, screen coordinate \((30,25)\) maps to \((30,375)\) in OpenGL coordinates.

**Edge cases.** `GridModel::findNearestPoint()` rejects clicks outside the canvas, an uninitialized or zero-spacing grid, and mouse positions outside the grid's bounding rectangle before accepting a candidate.

## Problem 1: Circle Rasterization

### Mouse events and circle radius

**Purpose.** Let the user define an arbitrary circle center and radius by pressing, dragging, and releasing the left mouse button.

**Mathematics.** If the mouse-down position is \(C=(c_x,c_y)\) and the current position is \(P=(p_x,p_y)\), the radius is their Euclidean distance:

\[
r=\sqrt{(p_x-c_x)^2+(p_y-c_y)^2}
\]

**Implementation.** `Canvas::create()` registers GLUT mouse-button and drag-motion callbacks. The button callback forwards events to `MyCanvas::onMouseButton()`, and `glutMotionFunc()` forwards held-button motion to `MyCanvas::onMouseMotion()`.

1. On left-button down, the canvas clears prior circle and selection state, stores the exact mouse coordinates as the center, and sets `_isDragging`.
2. During motion, if dragging is active, `updatePreviewCircle()` calculates the floating-point radius and requests a redraw.
3. On left-button up, the final radius is updated, the dragging state is cleared, valid preview parameters are preserved as the finalized circle, and rasterization is called.

The mouse-down point is not snapped to the grid. The grid lookup performed at mouse-down is diagnostic only and does not change the circle center.

**Time and space complexity.** Radius calculation and state updates are \(O(1)\). A redraw visits the 400 grid points, so rendering is \(O(N)\) for \(N\) grid points. Mouse-down also clears selections and checks the nearest grid point, which are \(O(N)\) operations.

**Example.** Dragging from \((100,100)\) to \((103,104)\) gives \(r=\sqrt{3^2+4^2}=5\) pixels.

**Edge cases.** A zero-radius preview is marked invalid, so releasing without moving does not rasterize a circle. Starting another circle clears previous selections and inner/outer-circle data. Window resizing updates the grid; a finalized circle is rasterized again against the resized grid.

### Circumference rasterization and grid-point selection

**Purpose.** Choose grid points close to the circle circumference while distributing selections around its angles rather than filling the circle interior.

**Mathematics.** For each grid point \(Q_i=(x_i,y_i)\), calculate its distance from the circle center and radial error:

\[
d_i=\sqrt{(x_i-c_x)^2+(y_i-c_y)^2},\qquad
e_i=|d_i-r|
\]

The code uses a grid-spacing-based tolerance:

\[
\tau=\frac{s}{\sqrt{2}}
\]

This corresponds to half the diagonal of a square grid cell. Only points with \(e_i\leq\tau\) are candidates. For a non-center candidate, its angle is:

\[
\theta_i=\operatorname{atan2}(y_i-c_y,x_i-c_x)
\]

The angle is normalized to \([0,2\pi)\) and assigned to one of \(S\) angular sectors. The estimated sector count is:

\[
S=\min\left(N,\max\left(8,\left\lceil\frac{2\pi r}{s}\right\rceil\right)\right)
\]

where \(N\) is the number of grid points. Each sector keeps the candidate with the smallest radial error. Equal errors are resolved by the lower row-major point index.

**Implementation.** `CircleRasterizer::rasterize()` scans the grid once, applies the radial-error tolerance, and records the best point for each sector. A selection bitmap prevents duplicate indices. If no non-center candidate occupies any sector, an eligible point exactly at the circle center can be used as a fallback for a very small circle. `GridModel::setSelectedIndices()` then marks those indices selected.

**Time and space complexity.** For \(N\) grid points and \(S\) sectors, the scan and result collection take \(O(N+S)\) time and use \(O(N+S)\) auxiliary space. Since \(S\leq N\), this is \(O(N)\) time and space for the implemented grid.

**Example.** If spacing is 20 pixels, the radial tolerance is approximately 14.14 pixels. A candidate whose distance differs from the requested radius by 8 pixels is eligible; one whose difference is 16 pixels is not. Among eligible points in the same angular sector, the 8-pixel-error point is preferred.

**Edge cases.** Empty input, zero spacing, and non-positive radius return no selected indices. A circle partly outside the grid can only select available points; sectors with no eligible grid point remain empty. For a sub-grid circle, a center point may be selected only if there are no eligible non-center candidates.

### Inner and outer circles

**Purpose.** Show the radial extent of the selected rasterized points relative to the original mouse-defined center.

**Mathematics.** For every selected point \(Q_i\), compute its center distance \(d_i\). Then:

\[
r_{\mathrm{inner}}=\min_i d_i,\qquad
r_{\mathrm{outer}}=\max_i d_i
\]

Both boundaries use the original center \((c_x,c_y)\).

**Implementation.** `calculateInnerOuterCircles()` traverses the grid, considers only selected points, and tracks the minimum and maximum distances. If it finds at least one selected point, it creates both boundary circles; rendering uses thin red lines. If the radii are equal, the display avoids drawing the same circle twice.

**Time and space complexity.** The traversal takes \(O(N)\) time and \(O(1)\) auxiliary space.

**Example.** If selected points are 39, 42, and 45 pixels from the center, the inner radius is 39 and the outer radius is 45 pixels.

**Edge cases.** An empty selected set leaves both boundary circles invalid and nothing is drawn. A single selected point gives equal inner and outer radii.

## Problem 2: Best-Fit Circle

### Grid-point selection

**Purpose.** Toggle individual grid points on or off while rejecting clicks too far from the grid.

**Mathematics.** The nearest candidate minimizes squared Euclidean distance. The acceptance threshold is based on grid spacing:

\[
d^2 \leq \frac{s^2}{2}
\quad\Longleftrightarrow\quad
d \leq \frac{s}{\sqrt{2}}
\]

**Implementation.** On a left-button press, `GridModel::findNearestPoint()` converts the mouse and candidate coordinates to OpenGL coordinates, checks the canvas and grid bounds, and scans the points for the nearest candidate. `BestFitCircleCanvas` toggles the selected flag for the returned row and column. The flag is stored on the grid point itself, so a point cannot appear multiple times in a separate selection list. A valid selection change also clears the previous fit and error, preventing a circle fitted to old input from remaining visible.

**Time and space complexity.** A nearest-point search is \(O(N)\); toggling the selected flag is \(O(1)\). Selection state requires no separate per-point list.

**Example.** With spacing \(s=20\), the maximum accepted distance is about 14.14 pixels. An offset of \((6,8)\) is 10 pixels and passes the distance test; an offset of \((12,12)\) is about 16.97 pixels and is rejected.

**Edge cases.** Clicks outside the canvas or grid bounds, clicks beyond the threshold, and clicks when spacing is zero do not change selection. If two points are equally close, the strict distance comparison retains the first point in row-major order.

### Circle equation and algebraic expansion

**Purpose.** Express the circle as a linear model in three unknown coefficients so that least-squares fitting can be solved as a linear system.

**Mathematics.** A circle with center \((a,b)\) and radius \(r\) satisfies:

\[
(x-a)^2+(y-b)^2=r^2
\]

Expanding and collecting terms gives:

\[
x^2+y^2+Ax+By+C=0
\]

where \(A=-2a\), \(B=-2b\), and \(C=a^2+b^2-r^2\).

**Implementation.** `CircleFitter` fits the coefficient form using selected grid-point coordinates. It uses double precision and first centers and scales the coordinates: a bounding-box midpoint and maximum span provide an initial scale, and the mean of the scaled coordinates establishes the fitting origin. The resulting normalized coordinates are denoted \(u_i,v_i\). This reduces the magnitudes entering the normal equations; the recovered parameters are later transformed back.

**Time and space complexity.** Preparing normalized coordinates takes \(O(M)\) time for \(M\) selected points and uses constant extra space inside the fitter.

**Example.** Four points at \((120,100),(100,120),(80,100),(100,80)\) lie on a circle centered at \((100,100)\) with radius 20. In the unnormalized expanded equation, their coefficients are \(A=-200\), \(B=-200\), and \(C=19600\).

**Edge cases.** If all points coincide, the scale is zero and fitting is rejected. Integer grid coordinates are passed to the fitter, but intermediate values and calculations use `double`.

### Least-squares normal equations

**Purpose.** Find coefficients \(A,B,C\) that minimize the sum of squared algebraic residuals for the selected points.

**Mathematics.** For normalized coordinates, define \(z_i=u_i^2+v_i^2\). The equation for each point is:

\[
Au_i+Bv_i+C=-z_i
\]

The normal equations are:

\[
\begin{bmatrix}
\sum u_i^2 & \sum u_iv_i & \sum u_i\\
\sum u_iv_i & \sum v_i^2 & \sum v_i\\
\sum u_i & \sum v_i & M
\end{bmatrix}
\begin{bmatrix}A\\B\\C\end{bmatrix}
=
\begin{bmatrix}
-\sum u_i z_i\\
-\sum v_i z_i\\
-\sum z_i
\end{bmatrix}
\]

**Implementation.** The fitter accumulates the sums in the matrix and right-hand side, then passes the 3 × 4 augmented system to the solver. This is algebraic least squares: it minimizes residuals in the expanded equation, not the distances from points to the fitted circumference.

**Time and space complexity.** Accumulating the sums takes \(O(M)\) time. The matrix and its summations use \(O(1)\) additional space. Before calling the fitter, the canvas scans all \(N\) grid points to collect the \(M\) selected points, so the complete G-key operation takes \(O(N+M)=O(N)\) time because \(M\leq N\).

**Example.** For the four cardinal points in the previous example, solving the coefficient model yields \(A=-200\), \(B=-200\), \(C=19600\) in the original coordinate system, and therefore center \((100,100)\), radius 20.

**Edge cases.** Collinear and nearly collinear points do not constrain a stable circle. The solver rejects systems whose pivots are too small relative to the normal-matrix scale.

### Gaussian elimination with partial pivoting

**Purpose.** Solve the 3 × 3 normal-equation system while reducing numerical errors and detecting singular or poorly conditioned input.

**Mathematics and implementation.** For each column, the solver selects the remaining row with the largest absolute value in that column and swaps it into the pivot position. It eliminates entries below the pivot, then solves the resulting upper-triangular system by back-substitution. A pivot is rejected when it is non-finite or no larger than:

\[
\sqrt{\epsilon_{\mathrm{machine}}}\times
\max_{i,j}|M_{ij}|
\]

where \(M\) is the normal matrix. The implementation also checks elimination factors, updated entries, and back-substitution values for finiteness.

**Time and space complexity.** For a general \(n\times n\) system, Gaussian elimination takes \(O(n^3)\) time and \(O(n^2)\) storage. Here \(n=3\), so the solver's work and storage are constant with respect to the number of selected points.

**Example.** If two candidate pivot rows have magnitudes 0.02 and 0.8 in the current column, partial pivoting uses the 0.8 entry as the pivot row before eliminating.

**Edge cases.** A zero or too-small pivot reports failure rather than returning a fabricated circle. Forming normal equations squares the design matrix's condition number; coordinate normalization helps, but near-collinear inputs may still be rejected as poorly conditioned.

### Recovering the circle center and radius

**Purpose.** Convert the fitted coefficients into the center and positive radius needed by the renderer.

**Mathematics.** In normalized coordinates:

\[
u_c=-\frac{A}{2},\qquad v_c=-\frac{B}{2}
\]

\[
r_n^2=\frac{A^2+B^2}{4}-C,\qquad r_n=\sqrt{r_n^2}
\]

Given the fitting origin \((o_x,o_y)\) and scale \(q\), the original-coordinate parameters are:

\[
a=o_x+q u_c,\qquad b=o_y+q v_c,\qquad r=q r_n
\]

**Implementation.** `CircleFitter::fit()` validates all coefficients and recovered values before returning a successful `CircleFitResult`. Problem 2 stores a successful result and draws it as a red circle while preserving selected points.

**Time and space complexity.** Parameter recovery takes \(O(1)\) time and \(O(1)\) extra space.

**Edge cases and invalid input handling.** The fitter rejects fewer than three points, zero coordinate span, singular or poorly conditioned systems, non-finite sums or parameters, and radius-squared values that are not strictly positive. Failure returns `success == false` and an explanatory error string. The canvas measures GLUT bitmap widths and wraps long messages onto additional lines, stopping if there is not enough vertical space.
