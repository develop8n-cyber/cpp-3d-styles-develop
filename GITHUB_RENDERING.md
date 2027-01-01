# Render any C++ 3D style on GitHub

This repository includes a GitHub Actions workflow for the 630 numbered C++ 3D style studies.

## Start a render

1. Open the repository's **Actions** tab.
2. If GitHub asks, enable Actions for this fork.
3. Select **Render a C++ 3D Style** from the workflow list.
4. Click **Run workflow**.
5. Choose a style number from **1 to 630**.
6. Choose **preview** to render selected frames, or **full-video** to render the complete six-second study.
7. Choose 512 or 1024 pixels wide, then start the workflow.
8. When it finishes, open the run and download the artifact named `cpp-3d-style-<number>-<run>`.

## Render settings

- **Style number:** any catalogue number, 1–630.
- **Preview:** renders frames 0, 72 and 143 by default. Change the comma-separated frame list if needed. Frames are zero-based.
- **Full video:** renders the complete 144-frame study at 24 fps (six seconds).
- **Width:** 1024 is the library's original width; 512 is a faster preview size. Output is 16:9.
- **Artifact:** includes the rendered media, the extracted C++ project and the recipe used for the render.
- **Audio:** the catalogue's six-second sample renders are silent. This workflow does not generate narration or sound effects.

## Important: sample render vs. a new story

The workflow reproduces the selected catalogue study as authored by the repository. It does not turn arbitrary text prompts into a new film automatically.

To make a new story in a selected style, use the extracted C++ project as the starting point: adapt the scene, action, camera and timing, then render and review the revised film. Each style has its own implementation, so adaptation effort varies.

## Build tools

The workflow installs Clang and FFmpeg on a GitHub-hosted Ubuntu runner. Style extraction uses the repository's bundled Python tools. No API key or local GPU is required for a catalogue-study render.
