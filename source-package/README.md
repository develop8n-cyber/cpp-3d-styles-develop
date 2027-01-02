# The Rope That Stopped the Bridge — complete source package

This is the self-contained source package for the 45-second silent 3D film made with style **#216 — Split bamboo thunder** (style code `40d`).

## Included

- `custom-stories/the-rope-that-stopped-the-bridge.cpp` — complete custom scene, bridge, planks, rope supports, capstan, ratchet, cart, camera timeline, lighting and material treatment.
- `custom-stories/the-rope-that-stopped-the-bridge.ass` — burned-in Hinglish captions and title.
- `custom-stories/the-rope-that-stopped-the-bridge-script.md` — original story, timed narration, scene plan and production notes.
- `template-216/studio.hpp` — C++ geometry/raster, camera, lighting, shadows, material and image output core.
- `template-216/bamboo.hpp` — procedural bamboo/reed mesh and split-node geometry.
- `template-216/silk.hpp` — Mira/Dancer character mesh, articulated rig, face, clothing and pose system.
- `template-216/valley.hpp` — valley, mountain, temple, grove, atmospheric sky and environment.
- `tools/render_story_cpp.py` and `tools/prepare_native_renderer.py` — the native rendering helper scripts used by the GitHub workflow.
- `workflow/render-rope-bridge-216.yml` — exact GitHub Actions render and validation workflow.
- `template-216/LICENSE` — MIT licence notice for the reused library code.

## What is original and what is reused

The story, captions, bridge deck, support cables, vertical hangers, cart, capstan drum, lever, ratchet lock, far-bank anchor, shot/camera timeline and story-specific rendering orchestration were written for this project.

The four files under `template-216/` are existing style #216 dependencies reused by the film. The character's model/rig/clothing and its base performance system are from `silk.hpp`; the bamboo/reed and split-node construction is from `bamboo.hpp`; the environment is from `valley.hpp`; and the raster/geometry renderer is from `studio.hpp`. The animation clock was retimed for this story, but the character rig is not claimed as a new-from-scratch model.

## Procedural assets

There are no separate PNG/JPEG textures, stock images, downloaded models, external character models, audio tracks or sound files in this render. The bridge, cart, ropes, winch, ratchet and far anchor are generated from geometry in the custom C++ file. The reused #216 character, bamboo and valley assets are also procedural C++ geometry and materials in the four headers above.

## Re-render locally (Linux)

Install the tools:

```bash
sudo apt-get update
sudo apt-get install --yes clang ffmpeg fonts-dejavu-core
```

From this directory, run:

```bash
bash render.sh
```

The script compiles the C++ scene, generates all 1,080 frames at native 1080x1920 portrait resolution and 24 fps, encodes a silent H.264 picture, burns in the ASS captions, then probes and fully decodes the finished MP4.

Expected files:

- `build/story-picture.mp4` — picture before captions.
- `build/the-rope-that-stopped-the-bridge.mp4` — final silent MP4 with captions.

The full render is computationally intensive. The included `render_story_cpp.py` is the exact Python helper invoked by the GitHub Actions workflow. The standalone shell script provides a direct compile/render path using the four included headers.

## GitHub source and render history

Repository: https://github.com/develop8n-cyber/cpp-3d-styles-develop

Project branch: `story-rope-bridge-216`

Final render run: https://github.com/develop8n-cyber/cpp-3d-styles-develop/actions/runs/53296170690

