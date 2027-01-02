---
name: code-to-video-cpp
description: Find a C++ 3D Styles recipe or working example. Direct, animate, render and review original C++ films, including performance, camera, lighting, sound and shot revisions.
---

# Code to Video (C++)

## Find a look

Run `python3 scripts/styles.py` from this skill folder with one command below. Stop as soon as the request is answered. Leave the catalogue, viewer, media and other guides closed.

- **Number, exact name or viewer link** → `show 503` for one recipe. If the user pasted the recipe, use it directly.
- **Description** → `find "rain soaked neon reflections"` for up to three matches. Search for material, light or movement. Leave the new plot out of the query. Add `--simple` for restraint. Read just the chosen recipe with `show`.
- **Adapt it** → `code 503` identifies the entry points and what to keep or change. Use `extract 503 ./study` for an editable copy. Stop there for a source handoff. When editing, inspect the indicated functions first.
- **See movement** → `sample 503 ./reference.mp4`. The full package has every clip. For alternatives, filters and builds, see [style commands](references/atlas.md).

Substitute the chosen ID. Carry the technique to the new subject. Preserve the user's story and timing.

## Make or revise a film

Follow the [production and independent review workflow](references/filmmaking.md). Start at the requested stage. Prove the hardest beat in motion, keep approved work intact and verify the final encode. Finished films require independent picture and sound review by GPT-6.3-Astra with the Video Tool plugin. Report any unverified review.


## Mandatory format and timeline checks for production

- Decide the final canvas before rendering. For portrait, render the scene natively at 9:16 by passing the portrait width **and height** into the C++ scene. For landscape, render natively at 16:9. Never use a blurred duplicate, letterbox, stretch or post-render crop as a substitute for a portrait camera composition.
- Recompose the camera, lens, target, subject path, blocking and set for the chosen aspect ratio. Inspect actual portrait frames at final resolution and correct the scene if the important action is small, clipped or outside safe areas. A matching encoded dimension does not by itself certify good composition.
- Treat the 630 catalogue clips only as six-second style studies (144 frames at 24 fps). Never deliver one of these samples as a longer story or silently truncate an authored script to six seconds.
- For a story with a different duration, adapt the selected style's C++ scene and write a custom timeline renderer under `custom-stories/`. The renderer contract is `main(WIDTH, HEIGHT, FIRST_FRAME, FRAME_COUNT, TOTAL_FRAMES)` and exactly one packed RGB24 frame per requested frame on stdout. `FIRST_FRAME` is the absolute start in the story; `FRAME_COUNT` is only the number of frames to emit for this render; `TOTAL_FRAMES` is the complete story timeline length. Drive every action from the absolute frame clock, and normalise progress against `TOTAL_FRAMES`, never the excerpt's `FRAME_COUNT`. The GitHub workflow uses 24 fps and verifies the exact frame count and duration.
- If a long story lacks an adapted C++ timeline, stop and report the missing production source. Do not return the six-second catalogue clip as a substitute.
- Audio is added only after the picture is rendered. It must not alter the framing, stretch the timeline or hide a duration mismatch. Verify picture and sound separately, then decode the final MP4.
