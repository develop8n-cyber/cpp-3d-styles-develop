# Render any C++ 3D style on GitHub

The Actions workflow renders the C++ scene at the requested canvas dimensions. It does not turn landscape media into portrait by blurring, padding or cropping after the render.

## Render a catalogue style

1. Open the repository's **Actions** tab.
2. Select **Render a C++ 3D Style**, then click **Run workflow**.
3. Choose a style number from **1 to 630**.
4. Choose **preview** for selected stills or **full-video** for the complete six-second catalogue study.
5. Select a native canvas:
   - 576 × 1024 or 720 × 1280 for faster portrait tests.
   - 1080 × 1920 for final 9:16 portrait output.
   - 1024 × 576 or 1280 × 720 for 16:9 landscape output.
6. Start the workflow and download the artifact named `cpp-3d-style-<number>-<run>`.

The C++ renderer receives the selected width and height before it draws any frames. Portrait and landscape are not post-render aspect conversions. A style whose source cannot render the requested canvas fails rather than falling back to blurred padding.

## Render an original story longer than six seconds

Catalogue samples are fixed at 144 frames, six seconds at 24 fps. They are visual references, not finished long-form stories. The workflow will reject a duration other than six seconds unless you supply an adapted C++ story renderer.

1. Create a C++ source file under `custom-stories/` (start from the chosen style's extracted C++ files and recipe).
2. Implement the render contract described in [custom-stories/README.md](custom-stories/README.md).
3. Commit the source file to this repository.
4. Start the workflow in **full-video** mode.
5. Set **duration_seconds** to the intended length (1–180 seconds).
6. Set **story_cpp_path** to the committed file, for example `custom-stories/my-story.cpp`.
7. Select the intended native resolution and optional audio file.
8. Download the final MP4 and editable C++ source from the artifact.

For example, a 45-second story at 24 fps is rendered as 1,080 frames. The workflow compiles the custom story renderer, passes the chosen width, height, first-frame index and frame count, and verifies the exact number of frames and duration. It cannot silently substitute the six-second catalogue clip.

## Audio

- Optional audio is read from a file committed to the repository, such as `assets/audio/narration.wav`.
- The finalizer muxes audio as AAC and pads or trims it to the rendered film's duration.
- Set audio gain between 0.0 and 2.0. No narration, music or effects are invented by the catalogue renderer.
- A temporary test tone is used only by the automatic workflow smoke test.

## Output checks

Every full render must pass these checks before the artifact is considered complete:

- Exact native aspect ratio: 9:16 or 16:9.
- Exact requested width and height.
- H.264 video, 24 fps, and expected frame count / duration.
- Optional AAC audio when a track is supplied.
- Full MP4 decode with FFmpeg.
- If any dimensions or timing differ, the workflow fails instead of resizing, letterboxing, cropping or shortening the film.

## Build tools

GitHub Actions installs Clang and FFmpeg on an Ubuntu runner. The process does not use your laptop GPU or require a model API key. Each artifact includes the final MP4, extracted style source, custom story source from the checkout, and recipe where available. Artifacts are retained for 14 days.

## Important production distinction

A vertical output must be designed as a vertical scene, not merely encoded into a tall file. For each new story, adapt the selected style's camera, staging, movement and timeline to the selected canvas. Review the actual portrait frames for safe margins, subject scale and action continuity before approving the final render. Do not treat a successful encode as proof that the composition works.
