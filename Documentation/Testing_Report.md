# Testing Report

## Scope and environment

Both standalone applications were built and launched on Windows. The projects declare Win32 and the v120 toolset, but this machine has Visual Studio 18 Community with MSVC 14.52 (v145) and Windows SDK 10.0.26100.0; v120 is not installed. Final builds therefore used command-line toolset/SDK overrides without changing either project file.

The GUI checks below were performed against the actual executables. Visual inspection can verify behavior and appearance, but it does not provide instrumented pixel-accuracy measurements. There is no automated C++ unit-test target in the solution.

**Status:** PASS means the stated build or GUI behavior was executed and observed. NOT RUN means no execution evidence was collected. BLOCKED means the requested configuration could not run because a required toolset is absent.

## Problem 1 — Circle Rasterization

| Test ID | Feature | Input | Expected Result | Actual Result | Status |
|---|---|---|---|---|---|
| P1-01 | Initial grid | Launch the Debug/Win32 application | 400 gray points in 20 rows and 20 columns | The launched application displayed the 20 × 20 gray grid. | PASS (GUI) |
| P1-02 | Mouse drag and release | Drag from (250, 280) to (330, 280) | A circle is drawn from the mouse-down center with radius from the drag distance | The application showed a circle, selected circumference points, and the inner/outer boundaries after release. | PASS (GUI visual) |
| P1-03 | Circle rendering layers | Medium and large drags | Selected points and original circle are blue; inner and outer circles are thin red | Blue rasterized points and original circle, plus two red boundary circles, were visible. | PASS (GUI) |
| P1-04 | New-circle reset | Draw a second circle after an earlier result | Earlier selections and circles are cleared | The second circle replaced the previous displayed result. | PASS (GUI) |
| P1-05 | Zero-radius input | Click without moving | No crash; no invalid circle is rendered | The prior result cleared, the grid remained visible, and the application stayed responsive. | PASS (GUI) |
| P1-06 | Boundary circle | Drag from (20, 50) to (55, 50) | Circle is clipped by the canvas; no out-of-range access | A partial circle and available raster points were displayed at the canvas edge without a crash. | PASS (GUI) |
| P1-07 | Large circle | Drag from (250, 280) to (430, 280) | Large circumference is rasterized; inner/outer circles remain centered | The large blue circumference and red inner/outer boundaries were visible. | PASS (GUI) |
| P1-08 | Exact center/radius measurement | Compare instrumented event coordinates and stored floating-point radius | Center matches mouse-down coordinates; radius matches Euclidean distance | No in-app numerical diagnostic or automated assertion was available; only visual behavior was checked. | NOT RUN |
| P1-09 | Window resize | Maximize the 520 × 549 window | Grid recalculates and remains centered at the resized canvas dimensions | The grid remained evenly spaced and centered after resizing; the native model test also verified 400 × 300 to 800 × 600 coordinate updates. | PASS (GUI + native) |

## Problem 2 — Best-Fit Circle

| Test ID | Feature | Input | Expected Result | Actual Result | Status |
|---|---|---|---|---|---|
| P2-01 | Initial grid | Launch the Debug/Win32 application | 400 gray points in a 20 × 20 grid | The launched application displayed the 20 × 20 gray grid. | PASS (GUI) |
| P2-02 | Select and deselect | Click grid points, then click one selected point again | Only clicked points toggle blue/gray | Multiple points became blue; toggling one off left the others selected. | PASS (GUI) |
| P2-03 | Outside-grid click | Click at (8, 300), left of the grid | No point changes selection | All points remained gray. | PASS (GUI) |
| P2-04 | Exact-circle fit | Select four cardinal grid points on a circle centered at (239, 275), radius 125; press G | Fitted circle overlays the selected points and preserves them | A red circle visually matched the four blue points; selected points remained blue. | PASS (GUI visual) |
| P2-05 | Repeated fitting | Press lowercase G twice on the same valid selection | Repeated fits complete without a crash or stale rendering | Both operations completed; the same fitted circle remained visible. | PASS (GUI) |
| P2-06 | Stale-fit invalidation | Deselect one point after a successful fit | Old fit is cleared when input changes | Initially the old circle remained; after fixing the mouse-selection handler, deselecting a point immediately removed the fit. | PASS (GUI, regression fixed) |
| P2-07 | Clear after successful fit | Press uppercase C after fitting | All points gray; circle and error removed | Selection and fitted circle were cleared. | PASS (GUI) |
| P2-08 | Insufficient input | Press G with no selected points | No circle; complete explanatory error displayed | No circle was drawn; the full minimum-point message wrapped onto multiple lines without clipping. | PASS (GUI) |
| P2-09 | Collinear input | Select three points on one grid row and press G | Fitter safely rejects an unstable circle | No circle was drawn; the full collinearity/conditioning message wrapped onto multiple lines without clipping. | PASS (GUI + native) |
| P2-10 | Near-collinear and non-finite numeric inputs | Direct fitter inputs outside normal mouse/grid range | Unstable or invalid input is rejected without a fabricated result | Not exercised against the C++ fitter in this run. | NOT RUN |
| P2-11 | Numeric fit accuracy | Native harness: exact circles at (100, -50), radius 5 and (123456789, -987654321), radius 1000 | Fitted center and radius fall within defined tolerances | Both fits passed center/radius assertions at tolerances 1e-7 and 1e-4 respectively. | PASS (native) |

## Native model tests

The standalone [GeometryTests.cpp](../Tests/GeometryTests.cpp) harness was compiled with MSVC `/W4` and run successfully. From a Visual Studio Developer Command Prompt at the solution directory, the test can be reproduced with:

```bat
if not exist "%TEMP%\ArticulusGeometryTests" mkdir "%TEMP%\ArticulusGeometryTests"
cl /nologo /EHsc /W4 /I .\Assignment /I .\Problem2 /Fo%TEMP%\ArticulusGeometryTests\ /Fe%TEMP%\ArticulusGeometryTests\GeometryTests.exe .\Tests\GeometryTests.cpp .\Assignment\GridModel.cpp .\Problem2\CircleFitter.cpp
"%TEMP%\ArticulusGeometryTests\GeometryTests.exe"
```

It tests the model and fitter directly, independently of OpenGL rendering.

| Test ID | Feature | Input | Expected Result | Actual Result | Status |
|---|---|---|---|---|---|
| MOD-01 | Grid dimensions and centering | Resize GridModel to 400 × 300 and 800 × 600 | 400 points, expected spacing, centered endpoints | All point-count, spacing, and endpoint assertions passed. | PASS |
| MOD-02 | Repeated and zero-spacing resize | Repeat 800 × 600, then resize to 10 × 15 | Unchanged size is a no-op; zero spacing safely rejects selection | Both assertions passed. | PASS |
| MOD-03 | Small exact circle accuracy | Eight integer points on a radius-5 circle centered at (100, -50) | Successful fit within 1e-7 for center and radius | Center X/Y and radius assertions passed. | PASS |
| MOD-04 | Large translated circle accuracy | Eight integer points on a radius-1000 circle centered at (123456789, -987654321) | Successful fit within 1e-4 for center and radius | Center X/Y and radius assertions passed. | PASS |
| MOD-05 | Collinear input | Four points on one line | Fit rejected with a non-empty error | Rejection assertion passed. | PASS |

## Build and dependency checks

| Test ID | Feature | Input | Expected Result | Actual Result | Status |
|---|---|---|---|---|---|
| BUILD-01 | Problem 1 clean build | Debug/Win32 with v145 and Windows SDK 10.0.26100.0 overrides | Compile and link; copy bundled GLUT DLL | `MSBuild /t:Rebuild` succeeded with 0 warnings and 0 errors; post-build copied `glut32.dll`. | PASS |
| BUILD-02 | Problem 2 clean build | Debug/Win32 with v145 and Windows SDK 10.0.26100.0 overrides | Compile and link; copy bundled GLUT DLL | `MSBuild /t:Rebuild` succeeded with 0 warnings and 0 errors; post-build copied `glut32.dll`. | PASS |
| BUILD-03 | Default declared toolset | Build either project without overrides | Build using v120 | The build is blocked with MSB8020 because v120 build tools are not installed. | BLOCKED |
| CFG-01 | Project file registrations | Inspect both project files and resolve registered source/header paths | Required sources and shared files resolve | Both projects' required source/header registrations were present; the independent builds compiled and linked them. | PASS |
| CFG-02 | GLUT/OpenGL dependencies | Inspect project settings and perform builds | Bundled GLUT library/DLL and Windows OpenGL libraries resolve | Both builds linked with `glut32.lib`; post-build copied the bundled DLL beside each executable. | PASS |
| RUN-01 | Independent runtime launch | Start Problem 1 executable | Window opens and accepts mouse interaction | Application launched and GUI tests above were completed. | PASS |
| RUN-02 | Independent runtime launch | Start Problem 2 executable | Window opens and accepts mouse/keyboard interaction | Application launched and GUI tests above were completed. | PASS |
| EVID-01 | Saved screenshot evidence | Check the `Screenshots` folder | Screenshots demonstrate Problem 1, the Problem 2 fit, and the cleared Problem 2 state | All three named PNGs are present and were visually inspected. | PASS |

## Remaining issues and untested behavior

- The project files still declare v120. On machines without that toolset, use the documented v145/SDK overrides or intentionally update the project configuration.
- Wrapped Problem 2 error messages can overlap grid points in the upper canvas rows.
- Screenshots are saved in `Screenshots/Problem1_Circle.png`, `Screenshots/Problem2_BestFitCircle.png`, and `Screenshots/Problem2_Cleared.png`.
- Exact mouse-center/radius numeric values in Problem 1 and direct near-collinear/non-finite fitter inputs were not instrumentally tested.
- The native harness is a standalone source file, not an automated target integrated into the Visual Studio solution. Earlier PowerShell algorithm mirrors are not counted as C++ execution results.
- Ellipse fitting is not implemented.
