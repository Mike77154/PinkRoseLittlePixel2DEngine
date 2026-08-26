# CHANGELOG

## v0.4 giffany

- Added `pbb2d_mem.h` wrappers: `pbb2d_memzero`, `pbb2d_memcopy`, `pbb2d_memset`, with overridable `PBB2D_MEMZERO`, `PBB2D_MEMCOPY`, `PBB2D_MEMSET` macros.
- Added `pbb2d_broadphase_adapter.h` with `PBB2D_BroadphaseQuery`, `PBB2D_BroadphaseHit` and `PBB2D_BroadphaseAdapter` for external grid/tile/object bucket systems.
- Added formal collision categories and masks: `collision_category`, `collision_mask`, `PBB2D_COLLISION_CATEGORY_*`, `PBB2D_COLLISION_MASK_ALL`.
- Added projectile tags: `tag_mask`, `PBB2D_TAG_*`, tag payload in events and draw items, plus helpers for set/clear/count/kill by tag.
- Added event severity and queue filtering: `PBB2D_EVENT_SEVERITY_*`, `pbb2d_set_event_min_severity`, `pbb2d_get_event_min_severity`, `event_dropped_by_severity_count`.
- Added `pbb2d_spawn_batch` for compact multi-spawn calls.
- Added compact renderer iteration: `PBB2D_DrawItem`, `pbb2d_collect_draw_items`, `pbb2d_for_each_draw`.
- Added profiler counters by projectile type through `PBB2D_TypeStats`, `pbb2d_get_type_stats`, `pbb2d_collect_type_stats`, `pbb2d_reset_type_profile`.
- Added `PBB2D_WEAPON_REQUIRE_FULL_VOLLEY` so shotgun/radial/pattern/burst weapons can fail instead of firing partial salvos.
- Reworked `pbb2d_emitter_fire_spiral` into a real intra-salvo spiral using `spiral_step`.
- Added `tests/pbb2d_core_v04_test.c` covering batch spawn, tags, categories, draw iteration, event severity, broadphase adapter, full-volley weapons and real spiral.
- Extended `make check` and `make check_sanitized` with v0.4 tests.

## v0.3 giffany

- Added `pbb2d_events.h` and explicit event types for spawn, update, world hit, object hit, expire, release, split, bounce, pierce, explode and transform.
- Added event queue helpers: `pbb2d_clear_events`, `pbb2d_event_count`, `pbb2d_poll_event`, `pbb2d_peek_event`.
- Added `hooks.on_event` for direct event forwarding into an engine/runner/DSL layer.
- Added formal projectile shapes: `PBB2D_SHAPE_POINT`, `PBB2D_SHAPE_CIRCLE`, `PBB2D_SHAPE_AABB`, `PBB2D_SHAPE_CUSTOM`.
- Added collision metadata: `collision_flags`, `layer_mask`, `team_mask`.
- Added `pbb2d_collision.h` with shape validation, AABB helper, layer helper and normal-based reflection.
- Added `slot_index` and `active_list_pos` metadata to each projectile.
- Added fast active-list removal with swap-remove by default, plus stable mode through `PBB2D_ACTIVE_REMOVE_STABLE=1`.
- Added more complete stats: total spawns/releases and per-frame spawned, released, updated, traces, queries, hits, expired, split, bounce, pierce, explode and transform counters.
- Added helper APIs: `pbb2d_count_by_type`, `pbb2d_count_by_owner`, `pbb2d_count_by_owner_type`, `pbb2d_count_by_team`, `pbb2d_count_by_team_type`, `pbb2d_for_each_active`, `pbb2d_kill_by_type`, `pbb2d_kill_by_owner`, `pbb2d_kill_by_owner_type`, `pbb2d_kill_by_team`, `pbb2d_kill_by_team_type`, `pbb2d_kill_in_radius`.
- Added vector helpers: dot product, reflection, approximate phase lookup and deterministic RNG range.
- Upgraded weapon module with fire modes, multi-shot fire, burst/radial/shotgun/pattern behavior, clip/reload, heat/overheat, deterministic random spread and failed-fire callbacks.
- Upgraded emitter module with aimed spread, spiral, ring burst, wave, line, alternate pattern and sequenced `pbb2d_emitter_update`.
- Added v0.3 tests for core/collision/events/stats, weapons, emitters and stress behavior.
- Added docs for API, integration, performance and DSL binding notes.

## v0.2 patch

- Added configurable fixed-point storage with `PBB2D_FP_TYPE` and internal `PBB2D_FP_WIDE_TYPE`.
- Added `spawn_cursor` so allocation does not restart at slot 0 every time.
- Added optional active-list mode through `PBB2D_USE_ACTIVE_LIST` for O(active_count) update and renderer iteration.
- Added `frame` and `spawn_frame` tracking, plus `PBB2D_SKIP_NEWBORNS_THIS_FRAME` to avoid same-frame newborn updates.
- Added projectile metadata `weapon_slot` and `weapon_id`.
- Added weapon active-count cache keyed by the core mutation serial.
- Added definition validation with `pbb2d_validate_def`.
- Added stats/debug helpers: `pbb2d_get_stats`, `pbb2d_get_frame`, `pbb2d_get_mutation_serial`.
- Added safe active projectile accessors: `pbb2d_get_active` and `pbb2d_get_active_const`.
- Added `pbb2d_rebuild_active_list` for recovery after manual pool edits.
- Added `make check` for strict C89/pedantic builds.
