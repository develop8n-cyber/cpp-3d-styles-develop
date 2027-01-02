# Custom C++ story renderers

Place original story renderer files in this directory. The GitHub Actions workflow compiles the selected `.cpp`, `.cc` or `.cxx` file together with the headers from the selected catalogue style.

## Render contract

The compiled program is called as:

```text
story-render WIDTH HEIGHT FIRST_FRAME FRAME_COUNT TOTAL_FRAMES
```

It must write exactly one packed RGB24 frame to standard output for every requested frame, in row-major order, with no headers or separators. It may write diagnostics to standard error. The renderer runs at 24 fps.

For a 45-second story, the full render covers 1,080 frames. A story-preview request may pass first frame 432 and count 120 for a five-second sample beginning at second 18, while still passing total_frames=1,080. Use the absolute frame index to drive the authored timeline. For example, use `absolute_frame = first_frame + local_frame` and `t = float(absolute_frame) / 24.0f`. For timeline progress, normalise against `TOTAL_FRAMES`, not `FRAME_COUNT`, because an excerpt's frame count is only its output length. Frame 432 must look exactly like frame 432 in the eventual full film. Do not reuse a six-second sample's `frame / 143` timing without redesigning the action: beyond the original interval it may freeze, loop incorrectly or lose beats.

## Native portrait is a camera and staging requirement

The workflow passes the chosen width and height to the C++ renderer before drawing any pixels. Use the actual canvas dimensions to set the camera projection and composition. For 9:16 output, design the shot vertically:

- Put the main subject and critical action inside the portrait safe area.
- Recompose camera angle, focal length, camera target, subject path and set geometry for the taller frame.
- Do not draw a landscape frame and rely on a blur, letterbox, stretch or post-render crop.
- Check the top/bottom safe areas and action at the final output resolution.

The workflow verifies the encoded dimensions and exact frame count, but artistic composition still needs visual review.

## Working from a selected style

1. Extract the selected style with `python3 styles.py extract STYLE_NUMBER ./style-study`.
2. Read its `recipe.json`, README and the C++ entry point.
3. Include the selected style's headers in the new source where useful. The workflow automatically adds the extracted style source directory to the compiler include path.
4. Keep the original catalogue source unchanged. Put the adapted story's own C++ code here.
5. Run **story-preview** with the full timeline duration, a start second, and a 1–30 second excerpt.
6. Review the native-resolution MP4, revise the scene, and repeat the excerpt preview if needed.
7. Once the excerpt and composition are approved, run **full-video** for the complete timeline through GitHub Actions.

## Audio

Keep narration, music and sound effects as separate audio assets where possible. Commit only files you have the rights to use. Set `audio_path` in the workflow to a repository-relative file path; the pipeline muxes it after the picture is rendered and does not change the picture's framing or duration.
