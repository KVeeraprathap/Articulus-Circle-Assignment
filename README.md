# Articulus C++ Software Engineer Assignment

This solution contains two independent Windows desktop applications built on the supplied Canvas, OpenGL, and GLUT framework:

1. **Circle Rasterization** — draws a mouse-defined circle and highlights grid points that approximate its circumference.
2. **Best-Fit Circle** — lets users select grid points and calculate an algebraic least-squares circle.

Both applications use a centered 20 × 20 grid. The ellipse extra-credit feature is not implemented.

For detailed derivations, implementation notes, examples, complexity, and edge cases, see [Algorithm Explanation](./Documentation/Algorithm_Explanation.md).
For the execution status of functional and project checks, see [Testing Report](./Documentation/Testing_Report.md).

## Assignment objectives

- Render and interact with a 400-point grid.
- Rasterize a user-drawn circle onto the grid and show inner and outer radii based on the selected points.
- Select grid points and calculate a best-fit circle from their coordinates.
- Keep the fitting mathematics separate from OpenGL rendering.

## Technologies and development environment

- C++ with the Visual Studio 2013 project format and **v120** platform toolset.
- Win32 (32-bit) Debug and Release configurations.
- Legacy immediate-mode OpenGL for drawing, with GLUT for window creation and input events.
- The projects request Level 4 compiler warnings.

The project files target the Visual Studio 2013-era v120 toolset and Win32. The audit environment had Visual Studio 18 Community, MSVC 14.52 (v145), and Windows SDK 10.0.26100.0, but did not have v120. Both projects were clean-built and run using command-line overrides to v145 and that SDK; the project files themselves were not upgraded.

## Dependencies

The solution uses the supplied GLUT files; no additional third-party geometry or numerical libraries are used:

- `glut.h`
- `glut32.lib`
- `glut32.dll`
- Windows OpenGL/GLU headers and libraries provided by the Windows SDK

The Problem 1 project resolves the GLUT library from its project directory and copies `glut32.dll` to its output directory after a successful build. Problem 2 references the bundled files under the sibling `Assignment/` directory and also copies the DLL beside its executable.

## Project architecture

```text
Assignment.sln
├── Assignment/                  Circle Rasterization and shared code
│   ├── Assignment.vcxproj
│   ├── main.cpp
│   ├── Canvas.cpp / Canvas.h
│   ├── GridModel.cpp / GridModel.h
│   ├── GeometryUtils.h
│   ├── CircleRasterizer.cpp / .h
│   └── GLUT dependencies
├── Problem2/                    Best-Fit Circle application
│   ├── BestFitCircle.vcxproj
│   ├── main.cpp
│   ├── BestFitCircleCanvas.cpp / .h
│   └── CircleFitter.cpp / .h
├── Documentation/
├── Tests/
└── Screenshots/
```

`Canvas` provides the shared OpenGL drawing helpers and forwards GLUT display, resize, mouse, motion, and keyboard events to the active canvas. `GridModel` owns the grid points and their selection flags. `GeometryUtils` contains the shared coordinate conversion and distance helpers. The two applications have separate entry points and project targets; Problem 2 reuses the shared Canvas and grid source files from `Assignment/` through relative project references rather than maintaining copies.

The canvas uses screen-style coordinates with the origin at the upper-left for application logic. Drawing converts positions to the OpenGL coordinate system, whose origin is at the lower-left.

## Problem 1: Circle Rasterization

The application starts with 400 gray points. Press and drag the left mouse button to define a circle: the press position is retained as the exact center, and the drag distance determines the radius. Releasing the button finalizes the circle, highlights selected grid points blue, draws the original circle thick blue, and draws thin red inner and outer circles. Starting another circle clears the previous result. A zero-radius circle is not rasterized.

### Rasterization algorithm

For each grid point \(p\), the rasterizer calculates its distance \(d\) from the user-defined center and its radial error:

\[
\text{error} = |d-r|
\]

Points are eligible when their radial error is no greater than `gridSpacing / sqrt(2)`, a tolerance based on the half-diagonal of a grid cell. The eligible circumference is divided into angular sectors. The sector count is estimated from circumference divided by grid spacing, has a minimum of eight, and is capped by the number of grid points. Each sector retains the eligible point with the smallest radial error; ties are resolved by grid-point order. A selected-index check prevents duplicates. If there are no eligible non-center candidates, a center point may be used for a very small circle.

For \(N\) grid points and \(S\) sectors, the scan and sector collection take \(O(N+S)\) time and \(O(N+S)\) auxiliary space. Here, \(S\) is capped at \(N\), so the work is linear in the grid-point count.

### Inner and outer circles

For all selected points, the application measures distance from the original mouse-down center. The minimum measured distance is used as the inner radius, and the maximum is used as the outer radius. Both circles remain centered on the original center. If no points were selected, neither boundary circle is drawn.

## Problem 2: Best-Fit Circle

Left-click a grid point to toggle it between gray and blue. A click is accepted only when the nearest grid point is within the spacing-derived selection threshold; clicking away from the grid does nothing. Press **G** to fit a circle to the selected points. The selected points remain visible, and the fitted circle is drawn red. Fit failures are reported in the canvas when possible. Press **C** to clear selections, the fitted circle, and any error message.

### Least-squares model

The fitter uses the algebraic circle equation:

\[
(x-a)^2+(y-b)^2=r^2
\]

Expanding it gives:

\[
x^2+y^2+Ax+By+C=0
\]

The implementation first centers and scales the input coordinates to improve numerical conditioning. For normalized coordinates \((u_i,v_i)\), let \(z_i=u_i^2+v_i^2\). It solves the normal equations:

\[
\begin{bmatrix}
\sum u_i^2 & \sum u_iv_i & \sum u_i\\
\sum u_iv_i & \sum v_i^2 & \sum v_i\\
\sum u_i & \sum v_i & n
\end{bmatrix}
\begin{bmatrix}A\\B\\C\end{bmatrix}
=
\begin{bmatrix}
-\sum u_i z_i\\
-\sum v_i z_i\\
-\sum z_i
\end{bmatrix}
\]

The normalized center is \((-A/2,-B/2)\), and the normalized radius is:

\[
r_n=\sqrt{\frac{A^2+B^2}{4}-C}
\]

The center and radius are then transformed back to the original coordinate scale.

The 3 × 3 system is solved using Gaussian elimination with partial pivoting: each elimination column selects the remaining row with the largest absolute pivot, swaps it into place, eliminates entries below it, and then back-substitutes. The fitter rejects singular or poorly conditioned systems, non-finite intermediate values, invalid radius-squared values, and inputs with fewer than three points. This is an algebraic least-squares fit, not a geometric least-squares fit based on radial distances.

## Controls

| Application | Input | Action |
|---|---|---|
| Circle Rasterization | Left mouse press, drag, release | Create a circle and rasterize its circumference |
| Both | `Esc` | Exit |
| Best-Fit Circle | Left-click a grid point | Select or deselect that point |
| Best-Fit Circle | `G` or `g` | Calculate and display a best-fit circle |
| Best-Fit Circle | `C` or `c` | Clear all selections, fit result, and error message |

## Build and run

Run these commands from the directory containing `Assignment.sln`. The first pair uses the projects' declared v120 toolset and requires Visual Studio 2013 build tools. On a machine with the toolset used for verification (v145 and Windows SDK 10.0.26100.0), add the two override properties shown in the second pair.

Build with the declared v120 toolset:

```bat
msbuild .\Assignment\Assignment.vcxproj /p:Configuration=Debug /p:Platform=Win32
msbuild .\Problem2\BestFitCircle.vcxproj /p:Configuration=Debug /p:Platform=Win32
```

Build with the verified v145 toolset:

```bat
msbuild .\Assignment\Assignment.vcxproj /t:Rebuild /p:Configuration=Debug /p:Platform=Win32 /p:PlatformToolset=v145 /p:WindowsTargetPlatformVersion=10.0.26100.0
msbuild .\Problem2\BestFitCircle.vcxproj /t:Rebuild /p:Configuration=Debug /p:Platform=Win32 /p:PlatformToolset=v145 /p:WindowsTargetPlatformVersion=10.0.26100.0
```

Run the applications from that same solution directory:

```bat
.\Assignment\Debug\Assignment.exe
.\Problem2\Debug\BestFitCircle.exe
```

The post-build steps place `glut32.dll` beside each executable. The default v120 build cannot run on the audit machine because its v120 toolset is absent; the override builds do not change the checked-in project configuration.

## Testing information

The solution does not include a test project, but [GeometryTests.cpp](./Tests/GeometryTests.cpp) is a standalone native harness for grid resizing, zero-spacing selection safety, circle-fit accuracy, and collinear-input rejection. Run it from a Visual Studio Developer Command Prompt in the directory containing `Assignment.sln`:

```bat
if not exist "%TEMP%\ArticulusGeometryTests" mkdir "%TEMP%\ArticulusGeometryTests"
cl /nologo /EHsc /W4 /I .\Assignment /I .\Problem2 /Fo%TEMP%\ArticulusGeometryTests\ /Fe%TEMP%\ArticulusGeometryTests\GeometryTests.exe .\Tests\GeometryTests.cpp .\Assignment\GridModel.cpp .\Problem2\CircleFitter.cpp
"%TEMP%\ArticulusGeometryTests\GeometryTests.exe"
```

Both Debug/Win32 applications were clean-rebuilt with the v145/SDK overrides with zero compiler warnings and errors, then launched for interactive visual checks. Genuine screenshots for the completed Problem 1 circle, Problem 2 fit, and Problem 2 cleared state are included in `Screenshots/`. Actual test cases, measured tolerances, and outstanding checks are in the [Testing Report](./Documentation/Testing_Report.md). Earlier PowerShell algorithm mirrors are not counted as C++ test results.

## Known limitations

- The projects target 32-bit Windows and the legacy v120 toolset; they are not configured for x64 or a modern cross-platform build. Reproducing the verified build on a newer toolchain requires equivalent command-line overrides unless the project configuration is deliberately upgraded.
- The grid is fixed at 20 × 20 points. Extremely small window dimensions can reduce calculated grid spacing to zero.
- Circles are drawn as 72-segment OpenGL line loops, so their display is an approximation.
- Rasterization can only select grid points that exist and meet the radial tolerance; sectors without eligible grid points remain empty, particularly for circles partly outside the grid.
- The algebraic fitter can reject nearly collinear or otherwise poorly conditioned selections. Its result minimizes algebraic residuals rather than geometric radial-distance error.
- Ellipse fitting is not implemented.
- Wrapped fit errors can overlay grid points near the top of the canvas.
- The standalone native test harness is not integrated into the Visual Studio solution.
