# Monitor plan: showing how fast the repeats lose quality

Status: **plan only**. Build it once:
1. every degeneration stage has its real parameters in the GUI,
2. the effect is running (the stages process audio, `lostworld_Set` is wired),
3. the plugin has a designated monitor / display area.

A first prototype (the "echo trail") is kept in `temp/EchoTrail/` for reference, with a screenshot
(`echo_trail_stages.png`). It is **not** built: it is not in `CMakeLists.txt`.

---

## The idea

The monitor is not about the level of the repeats getting quieter: every delay does that. It is
about **how fast the repeats lose quality**, given the mix of degeneration settings.

Two linked views:

| View | Where | What it shows | Driven by |
|---|---|---|---|
| **The Memory** | Degeneration side (right) | One image that you mould: each stage distorts it in its own way, live, as you turn its controls | the five stages |
| **Recall** | Delay side (left) | The image played back as the repeats: every delay time it takes one more pass of damage and gets dimmer, until it is gone. Then it loops | time, feedback, Degrade Input + the Memory's settings |

So you **shape** the loss on the right, and **watch its rate** on the left, with the classic delay
timing and feedback.

### The look: a phosphor screen

The monitor looks like the screen of vintage measurement equipment (an old oscilloscope / analyser):
- a dark, slightly green-black screen with a faint **graticule** (the measurement grid) and a soft
  vignette at the edges, like curved CRT glass,
- one bright **phosphor trace** (P1 green `#33FF66`; amber P3 `#FFB000` as an alternative theme),
- the trace **glows**: `melatonin::DropShadow` (already in the project, `modules/melatonin_blur`)
  rendered under the stroked path with zero offset, in the trace colour. Two layers: a tight bright
  one (radius ~3) and a wide faint one (radius ~12). Melatonin caches the blur, so it only
  recomputes when the path changes.

### The Memory (right): one fixed image, five distortions

The image is **fixed and simple**: a single trace drawn once, like a test signal on a scope:
```
 ___      ┌──┐                  
    \_____│  │____/\  /\/\/\____
          └──┘       \/          
 flat     square     sine burst, getting smaller
          pulse      (curves + fine wiggles)
```
It has sharp corners (the pulse), smooth curves (the sine) and fine detail (the small wiggles),
so every stage has something to damage. Nothing else is in the picture.

Rule from the prototype, kept: **each stage owns ONE visual property that no other stage touches**,
so its effect is recognisable even with all five on.

| Stage | Owns | What it does to the trace | Animated? |
|---|---|---|---|
| Soften | sharpness | corners round off, the fine wiggles disappear, the line gets thicker and its glow wider (out of focus) | no |
| Drift | position | the trace sways and wobbles sideways, like an unstable timebase | **yes**, slow sway |
| Blur | persistence | ghost copies linger beside the trace, like slow phosphor afterglow | no |
| Fade | brightness | the beam dims: trace and glow lose intensity until they barely show | no |
| Grit | noise | fuzzy "grass" along the trace, sparkles on the screen, short gaps in the line | **yes**, noise flickers |

Each stage is one transform of the same trace (points moved, smoothed, dimmed...), then the glow
is drawn under it, so the damage also changes the glow (a dim trace glows less, a soft one glows wider).

The Memory shows the damage of **one pass** at the current settings, so small moves are visible.
A small "after N repeats" toggle can show the result of N passes instead.

### Recall (left): the rate of decay, with delay timing

Same phosphor screen style. The trace is swept across the screen once per repeat, like a scope
triggering on each echo.

- Every *delay time* (real milliseconds, but at least ~120 ms so short delays stay readable) the image
  takes one more pass: `passes(n) = n + degradeInput` (as `delay_Process`: Degrade Input on = the
  live input is degraded too).
- Its brightness follows the repeat's level, `feedback^n`, so timing and feedback read like a classic
  delay.
- When the level drops below -60 dB the image is gone, and Recall restarts from the clean image.
- A thin **quality curve** under it: quality against time, with the current repeat marked, and a readout
  such as "unrecognisable after 6 repeats (2.4 s)". This is the number that summarises the decay rate.

Quality per pass (deterministic, from parameters):
```
strength(stage, n) = 1 - (1 - amount)^passes(n)        // grows with each pass, saturates at 1
quality(n)         = product over stages of (1 - weight_stage * strength(stage, n))
"unrecognisable"   = first n where quality(n) < 0.2
```
The weights let you tune which stages count most toward "lost". Start with all at 1.

---

## Real time, and why the prototype wasn't

The echo trail only redrew when a value changed (a 30 Hz check), so it was a static picture.
The monitor is animated:
- a `juce::Timer` (or `juce::VBlankAttachment`, in time with the screen) at ~30-60 fps,
- Drift and Grit move constantly, so the image feels alive even when nothing is touched,
- Recall moves forward with the delay time,
- knob changes appear on the next frame.

Later, optionally, real audio: the processor sends the input level through a lock-free FIFO, and the
Memory "breathes" with it (brighter on loud input), and Recall starts a new playback on each onset.

---

## Implementation outline

```
Source/UI/Monitor/
  PhosphorScreen.h/.cpp  the shared look: screen, graticule, vignette, and drawTrace (path + melatonin glow)
  MemoryImage.h/.cpp     the fixed trace (points) built once, and one function per stage distortion
  MemoryView.h/.cpp      right side: draws the trace with the current stage amounts (Component)
  RecallView.h/.cpp      left side: playback of the passes + the quality curve (Component)
  MonitorModel.h/.cpp    reads the parameters, computes strength / quality / passes; no drawing
```
- `MonitorModel` reads the parameters with `apvts.getRawParameterValue (...)` (the same way
  `PluginProcessor.cpp` fills `controls`), ids from `LostWorldParams::JuceParam` (`Source/Params/ParamTable.h`).
  Both views share it, so they always agree.
- One function per stage distortion (`applySoften`, `applyDrift`...) so each look is easy to find and tune.
- The screen background (colour, graticule, vignette) is drawn once into a cached `juce::Image` and
  redrawn only on resize. The trace and its glow are drawn every frame; `melatonin::DropShadow` keeps its
  blur cached while the path is unchanged, so only the animated stages (Drift, Grit) cost a new blur.
- `melatonin_blur` is already linked (`CMakeLists.txt`, `target_link_libraries`), so nothing to add.
- A fixed random seed per frame / per repeat avoids random flicker.
- Focus on hover / drag (from the prototype): while a stage's control is in use, only that stage's
  effect is shown at full strength and the others are dimmed.
- If CPU use is too high in hosts, move the drawing to OpenGL (`juce::OpenGLContext`) later.

Reusable from `temp/EchoTrail/EchoTrail.cpp`: the parameter reading and timer pattern, the
`StageAmounts` struct, `passes = n + degradeInput`, the `1 - (1 - a)^n` strength rule, the dB
mapping for heights (`heightFor`), the fixed-seed random, focus on hover.

## Verification (when it is built)
- With all stages at 0: a sharp green trace with a soft glow on a dark gridded screen.
- Turn each stage on its own: the Memory shows that stage's distortion only, and it is recognisable.
- Set Time 400 ms, Feedback 0.5: Recall shows a new pass every 400 ms and stops after the level
  is below -60 dB. Degrade Input on: the first image is already damaged.
- The quality readout changes as the stages change, and matches the playback (the image looks lost
  around the repeat it names).
- CPU with the editor open stays low in a host (check in Task Manager / Activity Monitor).
- After changing an editor header: if the Standalone crashes on start, the incremental build missed a
  file. Rebuild with `scripts/build.sh --clean` (seen while prototyping: `PluginProcessor.cpp` was not
  recompiled after `PluginEditor.h` changed).
