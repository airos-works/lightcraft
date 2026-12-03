# LightCraft on air/OS Mobile

LightCraft declares the Mobile Kit (`MOBV` resource in
`apps/lightcraft-haiku/resources/LightCraft.rdef`). Under MobileShell the
window drops its border and its size limits, and the app draws a touch
layout after Lightroom mobile and iPhoto instead of its top bar, tool strip
and dock. Back on the desktop the window gets its frame and limits back, and
the desktop layout is exactly as it was: the touch layout borrows the
filmstrip and right-panel settings only while it draws and puts them back.
The library, the selection, the edits and their undo are the same objects in
both layouts, so switching keeps everything.

The layout comes from the window's width:

- **Phone**: narrower than 18 × `TargetSize()` (810 px at the default 12 pt
  font), for example 720×1280 in portrait.
- **Tablet**: anything wider, for example 1280×800.

## Layout

**Library**: a top bar with the title, **+** (Add Photos) and **⋯**, and the
app's own photo grid, which a finger slide scrolls. A tap on a photo opens it
(on the desktop a click selects and a double click opens). **⋯** is a native
action sheet: Add Photos, Add Folder and Export as activities, then Select
All, Select None and Settings.

**Edit view**

- Top bar: **‹ Library**, the photo's file name, **↶ Undo**, **↷ Redo** and
  **⋯**; on a tablet also the Light | Color | Effects | Detail segments.
- The photo fitted in the rest of the window (the app's loupe without the
  filmstrip), and a round **before/after** button over its bottom right
  corner: it shows the original (labelled "Before") and back, with a toast.
- Phone: a bottom bar with the Light | Color | Effects | Detail segments.
- A segment opens its sliders in a sheet: from the bottom on a phone, as a
  column on the right of a tablet.

| Group | Sliders |
|-------|---------|
| Light | Auto and Reset buttons; Exposure, Contrast, Highlights, Shadows, Whites, Blacks |
| Color | Temp and Tint (Kelvin for a raw with colour matrices, otherwise relative −100…+100 with 0 as shot, as in the desktop panel), Vibrance, Saturation |
| Effects | Texture, Clarity, Dehaze, Vignette, Grain |
| Detail | Sharpening, Noise Reduction, Color Noise Reduction |

A slider follows a tap, a press-drag, or a finger sliding along it (touch
scrolling). One gesture is one undo step (`develop.beginInteraction` …
`develop.endInteraction`, closed when the finger has been off it for 0.4 s).
A double tap puts a slider back to its default.

**⋯** in the edit view is the share sheet: **Export…** (the app's export
dialog) and **Edit in PhotoCraft** as activities, then Export with Previous,
Copy and Paste Settings, Virtual Copy, Rotate Left and Right, Reset Edits,
Settings, and Delete in red.

## How it works

- `apps/lightcraft-haiku-host/native/host.cpp`: `BMobileKit::PrepareWindow`
  on the window; on `B_MOBILE_VIEW_CHANGED` it lifts or restores the size
  limits and sends `LC_MOBILE_VIEW` to Rust. `lc_host_mobile_metrics`,
  `lc_host_action_sheet` (answers with `LC_SHEET_ANSWER`) and
  `lc_host_toast`, bound in `src/lib.rs`. `native/mobile-kit/MobileKit.h` is a
  pinned copy of the header-only kit (see its `UPSTREAM.md`).
- `apps/lightcraft-haiku/src/touch/`: `kit.rs` draws the kit's materials with
  egui; it is the same file in every Craft. `mod.rs` holds the presentation
  flag, the metrics and the native sheets. `light.rs` is this layout.
  `src/shell.rs` installs it on `LC_MOBILE_VIEW`.
- `crates/ui-egui/src/touch_api.rs`: lets the host draw the window's panels
  with its own layout inside the app's UI pass (notices, dialogs, toasts,
  tasks and shortcuts stay the app's), the loupe as the touch layout shows
  it, and a tap opening a grid photo. One call in `app/frame.rs` and one in
  `panels/grid.rs` lead to it, so merges from upstream stay easy.

## Testing

Build with `tools/haiku/build.sh`, give the binary its resources (as
`tools/haiku/package.sh` does) and copy it to
`~/config/non-packaged/apps/LightCraft` after quitting the installed copy.
Start `/Data/MobileShell` (from `build/mobile/bin`), then LightCraft with a
photo or a folder to import; quit the shell
(`hey application/x-vnd.airOS-MobileShell quit`) to come back to the desktop.
Phone and tablet were tested at 720×1280 and 1280×800 screen modes (in a
VM, start it with that mode: `screenmode` may refuse a portrait mode live).

In a VM with virtio-vga there is no Vulkan adapter: LightCraft develops and
draws on the CPU, so a slider's preview takes a moment to follow; the layout
works the same.

## Not done

- No pinch to zoom the photo: MobileShell has no multi-touch. A tap zooms
  as the loupe's click does, and a finger slide pans.
- The masking, crop, healing and red-eye tools, curves, the color mixer and
  grading are only in the desktop layout.
- Dialogs (Export, Settings, Import) are the desktop's egui windows, sized
  for a mouse.
- The library's albums, folders, filters and keywords (the left panel) are
  not in the touch layout; the grid shows the current source.
