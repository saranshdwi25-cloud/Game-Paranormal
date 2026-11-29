# Paranormal — UV flashlight upgrade notes

## Added modules

- `uv_light.h`: equip/power state, first-person animation and lifecycle.
- `uv_light_body.h`: cached indexed industrial torch mesh with stepped bezel, grip ribs, tail collars and raised controls.
- `uv_light_material.h`: cached GLES 3.0 material shader and generated body texture.
- `uv_light_sensor.h`: seeded world-space evidence placement and UV-beam-gated discovery.
- `uv_light_evidence.h`: cached world-space procedural handprint decals. Decals are drawn in the world scene pass, depth-tested, and culled against the active UV cone.

## Controls

- Equip UV flashlight with existing gadget selection (`3` or cycle).
- Press `U` to toggle power on desktop.
- On mobile, use the `UV ON` / `UV OFF` button in the former IR scan-button position.
- The button captures its finger pointer so it does not rotate the camera.
- Unequipping the UV torch switches it off.

## Rendering

The game renderer already had a spotlight path (`uFlashPos`, `uFlashDir`, `uFlashColor`, `uFlashParams`). The UV torch now drives that existing world-light shader with a violet colour, narrow cone and shorter range. This avoids an extra full-screen pass and keeps the beam in the 3D scene. The existing normal flashlight settings are restored when UV is not equipped.

The handprint renderer uses one cached quad mesh and one GLES 3.0 shader. It draws only when UV is on and the mark lies inside the spotlight range/cone. Depth testing keeps marks behind nearer geometry hidden.

## Validation notes

- ZIP structure and CRC integrity are checked at packaging.
- Source-level integration was inspected for includes, function signatures, lifecycle and UI input routing.
- **An Android/Cxxdroid compile was not performed in this environment.** Test on-device before treating this as a verified build.
- Evidence positions are currently seeded from the assigned room by the existing sensor architecture. They are not yet spawned from individual ghost interaction events.
- Decal occlusion uses the scene depth buffer, but the existing spotlight system does not cast a dedicated UV shadow map. The visible violet illumination is shader-based direct spotlight lighting, not volumetric fog.
