# PinkRoseLittlePixel2DEngine v6.30 — Fluidum Integration

Derived from the validated v6.29 Sanitized Vendors branch. This patch only
replaces candidates that are actual improvements, keeps duplicates/current-
better vendors untouched, and adds new services behind explicit boundaries.

## Replacements

- `pbb_item_system_c89` -> `third_party/pbb_item_system`.
  The new action-gate is wired to `gkinventory`, so an interact pickup is not
  consumed when the inventory cannot accept it.
- `scanemu89` replaces the old float ScanEmu. The historical
  `scanemu89_reference` is not compiled.
- `condor_evact89` replaces the old singleton/global Condor with a host-owned
  context; PinkRoseLittlePixel2DEngine emits boot/tick/shutdown events.

## New integrated services

`src/prlp2d_fluidum_services.*` owns and probes 15 services:

1. actor_system89
2. equipment_system89
3. var_manager89
4. var_dsl89
5. var_runtime89
6. invariantSpecialoperations_89 (DDSL2 + flags adapters compiled)
7. gfaction89
8. class_manager89
9. thing_system89
10. geder_truth_gate_pipeline
11. cycler89
12. conf_total
13. scanemu89
14. condor_evact89
15. GBAR Industrial v0.3 + visual v0.4 fusion

The runner reports `fluidum: ready=1 services=15/15`.

## Architecture boundaries

- Actor remains ontology-light. Faction, inventory, equipment, weapons, AI and
  health do not become Actor fields.
- Equipment is provider-driven and separate from Actor.
- GFaction is a separate keyed system.
- ClassManager is built with `CM89_ENABLE_INTERNAL_INSTANCES=0`, so it does not
  create a second competing runtime instance identity.
- Thing is deliberately isolated. A Thing handle is **not** an ECS Entity or
  GFO Object handle. The bridge publishes this identity policy explicitly.
- GEDER is an independent truth/perception pipeline and does not replace
  GateCore.
- ConfTotal is for INI/YAML/TOML configuration and does not replace the DSLs.
- VarRuntime publishes `global.engine_frame` every engine tick; unknown dynamic
  variables fall back to the fixed-capacity var store unless a provider claims
  them.

## GBAR fusion

The existing `third_party/gbar89_agnostic` v0.3 Industrial remains canonical
for labels/text/themes/tasks/ETA and the existing HUD bridge.

Fluidum GBAR89 v0.4 is preserved untouched at
`third_party/gbar89_visual_v04_original`. A namespace-only derivative lives at
`third_party/gbar89_visual_v04_ns` (`gbar89v4_` / `GBar89V4_` /
`GBAR89V4_`) so both generations can link at once. `src/prlp2d_gbar89_fusion.*`
probes the pair and exposes v0.4's advanced radial/FX compositor without
breaking the Industrial API.

## Deliberately unchanged

Fluidum candidates for `ecs89`, `flags`, `gkinventory` and `numsys` were
already duplicates of the engine copies, so they are not re-vendored.

The engine GFO is also retained: it already carries the engine-side `var/let`
authoring extension that the Fluidum GFO candidate lacks.

## Validation

- Clean full GCC C89 build: PASS, no compiler warnings observed.
- 240-frame smoke: PASS; `projectiles=9`, `hits=0`, `pickups=1`,
  `gx2d_writes=1394`, `ddsl_emits=914`, Fluidum `15/15`.
- 6000-frame stress: PASS; `projectiles=9`, `hits=0`, `pickups=1`,
  `gx2d_writes=24434`, `ddsl_emits=12434`, Fluidum `15/15`.
- Full-engine ASan + UBSan, 6000 frames: PASS, status 0, no sanitizer or leak
  diagnostics.
- Strict C89/unit checks: Actor, Equipment, SpecialOperations core + adapters,
  ClassManager external-instance mode, GEDER, Condor, PBB Item, var_* chain,
  Thing, ConfTotal, GFaction and Cycler: PASS.

See `VALIDATION_V6_30.txt` and `FLUIDUM_V630_MANIFEST.md`.

## Scope note

This release does not claim that every historical PinkRoseLittlePixel2DEngine module is already
no-heap/fixed-point. Legacy float/double and heap work previously identified in
the runner numeric layer and unrelated codecs remains a separate sanitation
pass. v6.30 ensures this Fluidum integration does not regress the validated
v6.29 behavior and removes the old float ScanEmu from the default build.
