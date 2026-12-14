# SOWFA-v2412 — SOWFA ported to OpenFOAM v2412 (ESI) + OpenFAST 5

This is a port of NREL's **SOWFA-6** (`github.com/NREL/SOWFA-6`, branch `dev`,
commit `4069483`, 13 Mar 2026) from OpenFOAM-6 (Foundation) to
**OpenFOAM v2412 (openfoam.com)**, with the actuator-line coupling updated to
the **OpenFAST ≥ 4 C++ API (tested with v5.0.0)**.

NREL's full git history is kept; every change of the port is a separate commit
on top of `4069483`:

```bash
git log --oneline 4069483..HEAD      # list of port changes
git diff 4069483 HEAD --stat         # files touched
```

The original SOWFA README is in `README.md` / `README.SOWFA`. Licence: GPL-3
(see `COPYING`), plus the NREL disclaimer referenced there.

| Component | Tested version |
|---|---|
| OpenFOAM | v2412 (ESI), `linux64GccDPInt32Opt`, gcc 13.3, OpenMPI 4.1.6, Ubuntu 24.04 |
| OpenFAST | v5.0.0 (`-DBUILD_OPENFAST_CPP_API=ON -DBUILD_SHARED_LIBS=ON`) |

---

## 1. Install

```bash
# 0) OpenFOAM v2412 must already be compiled
source ~/VenturiX/openfoam/OpenFOAMv2412/OpenFOAM-v2412/etc/bashrc

# 1) OpenFAST (skip if already installed); see the script header for apt/HPC deps
./install-openfast.sh v5.0.0 ~/VenturiX/openfoam/openfast-5.0.0

# 2) SOWFA
#    edit OPENFAST_DIR in sowfa-env.sh if OpenFAST is elsewhere
source sowfa-env.sh
./Allwmake                 # prints "SOWFA-v2412 build: ALL OK"
```

Put the two `source` lines in your job scripts / `~/.bashrc`.
On HPC, build OpenFAST and SOWFA with the **same compiler and MPI** as OpenFOAM.

Built:

* libraries (`$SOWFA_LIBBIN`): `libSOWFAmiscTools`, `libSOWFAturbulenceModels`,
  `libSOWFAincompressibleTurbulenceModels`, `libSOWFAboundaryConditions`,
  `libSOWFAmeshTools`, `libSOWFAABLForcing`, `libSOWFAsampling`,
  `libSOWFAfileFormats`, `libSOWFAfieldFunctionObjects`,
  `libSOWFAutilityFunctionObjects`, `libSOWFATurbineModelsStandard`,
  `libSOWFATurbineModelsOpenFAST`
* applications (`$SOWFA_APPBIN`): `superDeliciousVanilla`, `setFieldsABL`,
  `writeCellCenters`, `renumberMeshForRefineHexMesh` (wrapper, see below)

## 2. Quick test

```bash
cd exampleCases/test.NREL5MW.OpenFAST5 && ./Allrun     # ~2 min, serial (run as a normal user, not root)
```

Runs the NREL 5 MW turbine (rigid, 9.16 rpm, uniform 8 m/s) once as
standalone OpenFAST (BEM) and once as a SOWFA actuator line coupled to
OpenFAST, then compares thrust and power.

---

## 3. What changed (and what you must change in your cases)

### Things that affect existing SOWFA-6 cases

1. **OpenFAST input files must be in the format of the OpenFAST version you
   link** (v5 adds/changes lines vs. the OpenFAST 3.x files shipped in
   `exampleCases/tut.actuatorDiskOpenFAST`). Start from the OpenFAST r-test
   inputs of the same release, as `test.NREL5MW.OpenFAST5` does.
2. **Time step**: OpenFAST ≥ 4 takes its step from `DT` in the `.fst` file.
   SOWFA now checks that `deltaT_CFD = nFASTSubSteps × DT` and stops with a
   message telling you the `DT` to use. The CFD time step must be **fixed**
   (`adjustTimeStep no`) when turbines are present — checked at run time.
3. In AeroDyn set **`Wake_Mod 0`** for actuator-line coupling (the CFD provides
   the induction).
4. **MPI ranks ≥ number of turbines** (OpenFAST distributes turbines
   round-robin, SOWFA expects turbine *i* on rank *i*); checked at start-up.
5. `bladePointDistType`: `"uniform"` → OpenFAST `nodeClusterType 0`; anything
   else (e.g. the old `"chordClustered"`) → `1` (tip-clustered, the only
   non-uniform option in OpenFAST ≥ 4).
6. `checkPointInterval` is still in **OpenFAST steps** (converted internally).
   New optional `FASToutputFrequency` (CFD steps, default 100; `0` = off)
   controls OpenFAST's `turb_XX_output.nc`.
7. **Turbines without tower points** (`numTowerPoints 0`): OpenFAST v5 crashes
   writing its NetCDF output/restart files in that case (it defines a
   length-0 NetCDF dimension). SOWFA therefore disables OpenFAST NetCDF
   output and checkpoints for such runs and prints a warning. Use tower points
   (+ `TwrAero True`) if you need OpenFAST restarts.
8. `timeVaryingMappedInletOutlet`: now built on ESI's `MappedFile`, so all of
   `timeVaryingMappedFixedValue`'s options work (`mapMethod`, `setAverage`,
   `offset`, `perturb`, `fieldTable`, `dataDir`, `points`, `sample`,
   `sampleFormat`). The old `format` key is ignored (format is read from the
   file header). If precursor and successor meshes share the same boundary
   faces, use **`mapMethod nearest`**: ESI's planar triangulation of a perfectly
   regular grid gives small interpolation errors at some faces (identical to
   ESI's stock `timeVaryingMappedFixedValue`).
9. Boundary data: use ESI's built-in `boundaryData` surface writer
   (`surfaceFormat boundaryData; formatOptions { boundaryData { format binary; } }`).
   SOWFA's own copy was removed (it duplicated it).
10. `vtkStructured` set writer: one file per field,
    `<field>_<set>.vtk` (ESI `coordSetWriter` naming).
11. `temporalAveraging`: field names no longer get a trailing `_`
    (`UMean`, not `UMean_`) when no `averageName` is set. This fixes
    sampling of the mean fields.
12. `renumberMeshForRefineHexMesh` is a wrapper around v2412's `renumberMesh`,
    which already renumbers the `refineHexMesh` data (`cellLevel`, `pointLevel`).
13. `tut.ABLflatTerrain.precursor`: `controlDict` now includes
    `system/schemeBlending` (needed for the `localBlended` schemes since the
    blending moved into the `geometricBlendingFactor` function object upstream).
14. Deprecated v1612 keywords in old cases (`functionObjectLibs`,
    `basePoint/normalVector`, `writeCompression uncompressed`) still work in
    v2412 but print warnings; modern names: `libs`, `point/normal`,
    `writeCompression off`.
15. OpenFOAM refuses `#codeStream`/`#calc` when run as **root** (security);
    run as a normal user.

### Code changes (summary)

* Foundation → ESI API: `small/vSmall/great` → `SMALL/VSMALL/GREAT`,
  `NamedEnum` → `Enum`, `findStrings` → `wordRes::matching`,
  `dict.lookup()` assignments → `dict.get<T>()`, `pimple.finalPimpleIter()` →
  `pimple.finalIter()`, `writeTime` → `writeCurrentTime`,
  `HashPtrTable::insert(ptr)` → `set`, ESI `logFiles` semantics,
  `coordSetWriter` API, `MappedFile`.
* gcc 13 conformance (member overload definitions in `dampingLayer`).
* OpenFAST ≥ 4 API: `dtDriver`, `restartFreq/outputFreq`, `nodeClusterType`,
  `sType = EXTINFLOW`, `TurbineBasePos` as float, OpenFAST nacelle drag
  disabled (SOWFA projects its own nacelle force).
* Robustness: floating-point traps are masked **only inside OpenFAST calls**
  (OpenFAST intentionally creates IEEE Inf/NaN at start-up, which OpenFOAM's
  `FOAM_SIGFPE` would otherwise trap); MPI is initialised for serial runs.
* Link lines simplified: OpenFAST ≥ 4 provides `libopenfastcpplib` +
  `libopenfastlib`; HDF5 is no longer needed at SOWFA build time.

---

## 4. Verification done

All on the coarse meshes that fit a 2-core machine (functional and
consistency checks, **not** a production-resolution validation):

| Test | Result |
|---|---|
| Clean build of all libraries/apps on v2412 + OpenFAST 5.0.0 | OK |
| ABL precursor (`tut.ABLflatTerrain.precursor`, 30×30×20 cells, 1800 s) | runs; hub-height wind held at 7.99 m/s / 270.0° (target 8 / 270); inversion intact |
| Serial vs 2 MPI ranks, same case, fixed Δt, 300 s | planar-averaged U, T agree to ~1e-8 relative |
| `timeVaryingMappedInletOutlet` successor driven by precursor boundaryData | inflow/outflow switching correct (west 100 % inflow, east ~0 %); total mass flux 0; mapped values identical to ESI stock `timeVaryingMappedFixedValue`, exact with `mapMethod nearest` |
| NREL 5 MW, OpenFAST 5 coupled actuator line (D/7, ε = 36 m) | runs; momentum balance: force projected into CFD = 98 % of OpenFAST thrust (rest = Gaussian truncation); thrust tilt component matches 5° shaft tilt |
| Same, vs standalone OpenFAST BEM | see `exampleCases/test.NREL5MW.OpenFAST5`; coarse ALM over-predicts loads, converging toward BEM with refinement (numbers below) |

NREL 5 MW, uniform 8 m/s, rigid rotor 9.16 rpm (TSR 7.6), mean over the
converged part of the run. Reference = standalone OpenFAST 5.0.0 (BEM with
Prandtl tip/hub loss): thrust 383 kN, aero power 1.88 MW (Cp 0.487, Ct 0.79),
matching published NREL 5 MW values.

| SOWFA actuator line + OpenFAST | Thrust | Power |
|---|---|---|
| dx = 18 m (D/7), eps = 36 m, no tip correction | +22 % | +59 % |
| dx = 18 m (D/7), eps = 36 m, Glauert tip correction (example default) | +17 % | +47 % |
| dx = 9 m (D/14), eps = 18 m, no tip correction, 2 MPI ranks | +17 % | +45 % |

The loads move toward the BEM reference with both refinement and the tip
correction, as expected for actuator lines whose Gaussian width eps is much
larger than the chord (here eps/c ~ 5-10; see Martinez-Tossas, Churchfield &
Meneveau 2017 for eps ~ 0.25 c). The coupling itself is verified by the
momentum balance above. Production runs need finer grids (dx <= D/30 near the
rotor) and should be compared against your own SOWFA-6 / reference results
before use.

Not yet tested here: terrain cases, WRF/mesoscale forcing, hurricane source,
lidar function objects at run time, `turbineModelsStandard` at run time,
OpenFAST restart (`restartDriverInitFAST`), multi-turbine runs, BeamDyn/ServoDyn
controllers. Please report problems with a log.
