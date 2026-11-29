# DOTS Projector

The DOTS projector uses a full-360-degree horizontal, surface-only projection model inspired by Phasmophobia.

- `dots_projector.h` — controller, equip/holster animation, placement, power and render orchestration.
- `dots_projector_body.h` — reusable indexed low-poly device model and emitter/lens geometry.
- `dots_projector_material.h` — lighting shader and cached procedural enclosure texture.
- `dots_projector_sensor.h` — 360-degree azimuth grid, incremental nearest-surface ray queries, ghost coverage checks and manifestation lifecycle.
- `dots_projector_evidence.h` — cached point-sprite batches for surface dots and the dotted ghost silhouette.

## Projection behavior

- The beam is directional (default 64-degree horizontal by 70-degree vertical field of view), not spherical.
- Dots are generated only at ray intersections with room geometry. There is no floating-particle fallback. The grid covers 360 degrees horizontally with a limited vertical fan.
- Raycasts include merged static geometry, dynamic-transform batches and instanced furniture prototypes. The world keeps the CPU vertex/index arrays alive after GPU upload for this placement-time query; they are not rebuilt per frame.
- The grid is built when the projector is placed or its projection settings change; the point VBO is uploaded only when the sensor revision changes.
- A DOTS-capable ghost can manifest only inside the active beam and when the projector has an unobstructed view of it.
- The manifestation is rendered as a dotted human-shaped silhouette.

Placement is low to the floor. Its projection covers a full horizontal 360-degree ring with a limited vertical fan. The projector must have actual room geometry in range to display surface dots. Ray queries are processed incrementally (4 per frame) to avoid a placement-time freeze; the full grid fills in progressively.


## CPU geometry requirement

Do not release `TwentyFirstStreet::geometry.vertices` or `geometry.indices` after VBO/IBO upload. The DOTS sensor reads those arrays when the projector is placed. Releasing them leaves valid GPU rendering but an empty CPU raycast scene, so no projection points are generated.
