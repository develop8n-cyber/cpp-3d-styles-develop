# Render any C++ 3D style on GitHub

This repository includes a GitHub Actions workflow for the 630 numbered C++ 3D style studies. Rendering and video finishing run on a GitHub-hosted Ubuntu runner; no local GPU or API key is required.

## Start a render

1. Open the repository's **Actions** tab.
2. Select **Render a C++ 3D Style**, then click **Run workflow**.
3. Choose a style number from **1 to 630**.
4. Choose **preview** to render selected frames, or **full-video** to render the complete six-second study.
5. Choose the source render width (512 or 1024) and final aspect ratio (portrait or landscape).
6. For an audio track, first commit the file to the repository, then enter its repository-relative path, for example `assets/audio/narration.wav`. Keep the file in a folder you control.
7. Set audio gain if needed (1.0 is the original level; allowed range is 0.0–2.0), then start the workflow.
8. When it finishes, download the artifact named `cpp-3d-style-<number>-<run>`. The finished MP4 is at `final/render.mp4` inside the artifact.

## Render settings

- **Style number:** any catalogue number, 1–630.
- **Preview:** renders frames 0, 72 and 143 by default. Change the comma-separated frame list if needed. Frames are zero-based.
- **Full video:** renders the complete 144-frame study at 24 fps (six seconds).
- **Source width:** 1024 is the library's original width; 512 is a faster preview size.
- **Portrait:** creates a 1080 × 1920 (9:16) H.264 MP4. The complete original landscape frame stays visible in the centre; a softened, darkened crop of the same moving footage fills the surrounding canvas. This avoids cutting off important scene content.
- **Landscape:** retains the catalogue render's native frame dimensions.
- **Audio:** optional. Supply an audio file committed to the repository. The workflow muxes it as AAC, padding short audio with silence or trimming it to the video duration. Audio gain can be set from 0.0 to 2.0.
- **Smoke test:** a push that changes this workflow automatically runs style 503 as a portrait full render with a temporary test tone. This verifies the vertical conversion and audio mux without requiring a real narration file. Normal manual runs do not add a test tone unless selected.
- **Artifact:** includes the finished MP4, rendered source study, recipe and extracted editable C++ project. Artifacts are retained for 14 days.

## Important: catalogue study vs. a new story

This workflow reproduces the selected catalogue study and prepares it for social delivery. It does not turn arbitrary text prompts into a new film automatically. Catalogue studies are six seconds long.

The portrait conversion is a delivery layout, not a newly composed vertical camera shot: the complete landscape picture remains visible over a softened background. A true native 9:16 composition, custom scene, different camera path or longer story requires adapting the selected style's C++ scene and timeline, then rendering and reviewing that new cut. Follow the repository's Code to Video (C++) skill and keep the original study intact.

## Build tools

The workflow installs Clang and FFmpeg on the GitHub-hosted Ubuntu runner. Style extraction uses the repository's bundled Python tools. The finishing helper uses FFmpeg/ffprobe to create and validate the final MP4. The source catalogue studies are silent; audio is added only when an audio file is supplied (or when the smoke test is explicitly enabled by the workflow's own push check).
