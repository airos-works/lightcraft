//! LightCraft's touch layout (air/OS Mobile), after Lightroom mobile and iPhoto: the library's
//! grid, where a tap opens a photo, and the edit view with the photo fitted, a before/after
//! button over it and the adjustment groups (Light, Color, Effects, Detail) as segments whose
//! sliders open in a sheet: from the bottom on a phone, as a column on the right of a tablet. ⋯
//! is the share sheet (Export, Edit in PhotoCraft, Copy and Paste Settings…), a native action
//! sheet.
//!
//! The app draws it through `lightcraft_ui_egui::touch_api` in its own UI pass, so the library,
//! the edits, their undo, the dialogs and the tasks are the same objects as on the desktop, whose
//! layout is untouched.

use egui::{Ui, pos2, vec2};
use lightcraft_engine::develop::{ControlSpec, DevelopSettings, Section, Track, controls};
use lightcraft_ui_egui::LightcraftApp;
use lightcraft_ui_egui::i18n::tr;
use lightcraft_ui_egui::state::{BeforeAfter, ViewMode};
use serde_json::json;

use super::kit::{self, Face, Glyph, Metrics, Segment, Shape2, SheetPlace};
use super::{SheetItem, Touch, glyph};

/// The adjustment groups, each a segment with its sliders.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Group {
    Light,
    Color,
    Effects,
    Detail,
}

const GROUPS: [(Group, &str); 4] = [(Group::Light, "Light"), (Group::Color, "Color"), (Group::Effects, "Effects"), (Group::Detail, "Detail")];

impl Group {
    /// The group's controls (develop control ids), in the order the desktop's Edit panel has them.
    fn controls(self) -> &'static [&'static str] {
        match self {
            Group::Light => &["light.exposure", "light.contrast", "light.highlights", "light.shadows", "light.whites", "light.blacks"],
            Group::Color => &["wb.temp", "wb.tint", "color.vibrance", "color.saturation"],
            Group::Effects => &["effects.texture", "effects.clarity", "effects.dehaze", "vignette.amount", "grain.amount"],
            Group::Detail => &["detail.sharpenAmount", "detail.nrLuminance", "detail.nrColor"],
        }
    }
}

/// Rendered files' white balance, relative (−100…+100), as the desktop's Edit panel shows it.
const REL_TEMP: ControlSpec = ControlSpec {
    id: "wb.temp",
    label: "Temp",
    section: Section::Color,
    min: -100.0,
    max: 100.0,
    default: 0.0,
    step: 1.0,
    decimals: 0,
    track: Track::Temp,
};
const REL_TINT: ControlSpec = ControlSpec {
    id: "wb.tint",
    label: "Tint",
    section: Section::Color,
    min: -100.0,
    max: 100.0,
    default: 0.0,
    step: 1.0,
    decimals: 0,
    track: Track::Tint,
};

fn k_to_rel(k: f64) -> f64 {
    ((1e6 / 6500.0 - 1e6 / k) / 0.8).clamp(-100.0, 100.0)
}

fn rel_to_k(r: f64) -> f64 {
    1e6 / (1e6 / 6500.0 - r * 0.8)
}

/// The ⋯ sheet in the edit view: activities (with glyphs) first, then the photo's commands; red
/// ones remove it.
const SHARE_PHOTO: &[(&str, i32, bool)] = &[
    ("dialog.export", glyph::ACTION, false),
    ("photo.editInPhotoCraft", glyph::PAGES, false),
    ("app.exportPrevious", 0, false),
    ("develop.copy", 0, false),
    ("develop.paste", 0, false),
    ("photo.virtualCopy", 0, false),
    ("photo.rotateLeft", 0, false),
    ("photo.rotateRight", 0, false),
    ("develop.reset", 0, false),
    ("app.settings", 0, false),
    ("photo.delete", 0, true),
];

/// The ⋯ sheet in the library.
const SHARE_LIBRARY: &[(&str, i32, bool)] = &[
    ("file.addPhotos", glyph::ADD, false),
    ("file.addFolder", glyph::FOLDER, false),
    ("dialog.export", glyph::ACTION, false),
    ("library.selectAll", 0, false),
    ("library.selectNone", 0, false),
    ("app.settings", 0, false),
];

const SHEET_SHARE: u32 = 1;

/// The layout's own state, kept across frames and presentations.
#[derive(Default)]
pub struct Layout {
    group: Option<Group>,
    /// The commands of the action sheet on show, by item index.
    sheet: Vec<String>,
    /// The control a slider is changing (one undo step), and when it last changed.
    interacting: Option<String>,
    last_change: f64,
}

/// The touch layout's state: the shared touch parts and this layout's.
pub struct State {
    pub touch: Touch,
    pub layout: Layout,
}

fn run(app: &mut LightcraftApp, ctx: &egui::Context, id: &str) {
    if let Err(e) = lightcraft_ui_egui::menus::menubar::run_item(app, id, json!({})) {
        app.toast(ctx, e);
    }
}

fn editing(app: &LightcraftApp) -> bool {
    matches!(app.ui.view, ViewMode::Detail | ViewMode::Compare | ViewMode::Survey | ViewMode::Reference) && app.session.active().is_some()
}

/// The window's panels in the touch layout (the app's UI pass calls it; the notices, dialogs and
/// tasks are drawn after it by the app).
pub fn frame(app: &mut LightcraftApp, ui: &mut Ui, st: &mut State) {
    let ctx = ui.ctx().clone();
    let m = st.touch.m;
    if let Some(index) = st.touch.take(SHEET_SHARE) {
        let chosen = usize::try_from(index).ok().and_then(|i| st.layout.sheet.get(i).cloned());
        st.layout.sheet.clear();
        if let Some(id) = chosen {
            run(app, &ctx, &id);
        }
    }
    settle(app, &ctx, &mut st.layout);
    m.apply_spacing(ui.style_mut());
    let phone = m.is_phone(ui.max_rect().width());
    if editing(app) {
        edit_view(app, ui, st, &m, phone);
    } else {
        library(app, ui, st, &m);
    }
}

/// Ends a slider's undo step once the finger has been off it for a moment (a finger's slide comes
/// as scrolling, without a press).
fn settle(app: &mut LightcraftApp, ctx: &egui::Context, layout: &mut Layout) {
    if layout.interacting.is_none() {
        return;
    }
    let now = ctx.input(|i| i.time);
    if ctx.input(|i| i.pointer.any_down()) || now - layout.last_change < 0.4 {
        ctx.request_repaint_after(std::time::Duration::from_millis(200));
        return;
    }
    end_interaction(app, layout);
}

fn end_interaction(app: &mut LightcraftApp, layout: &mut Layout) {
    if layout.interacting.take().is_some() {
        let _ = app.run("develop.endInteraction", json!({}));
        app.ui.dragging_control = None;
    }
}

fn open_share(app: &LightcraftApp, st: &mut State, items: &[(&str, i32, bool)], title: &str) {
    let entries = lightcraft_ui_egui::menus::menu_entries(app);
    let mut sheet = Vec::new();
    st.layout.sheet.clear();
    for (id, g, red) in items {
        let Some(e) = entries.iter().find(|e| e.id == *id) else { continue };
        if !e.enabled {
            continue;
        }
        let label = tr(&e.label).to_owned();
        sheet.push(if *g != 0 {
            SheetItem::activity(label.trim_end_matches('…').to_owned(), *g)
        } else if *red {
            SheetItem::destructive(label)
        } else {
            SheetItem::action(label)
        });
        st.layout.sheet.push((*id).to_owned());
    }
    st.touch.open_sheet(SHEET_SHARE, title, &sheet);
}

// ------------------------------------------------------------------------------ the library

fn library(app: &mut LightcraftApp, ui: &mut Ui, st: &mut State, m: &Metrics) {
    let ctx = ui.ctx().clone();
    let mut share = false;
    kit::top_bar(
        ui,
        m,
        "lc-touch-top",
        tr("Library"),
        |_| {},
        |ui| {
            if kit::plain_button(ui, m, Face::Glyph(Glyph::More), true, false).clicked() {
                share = true;
            }
            if kit::plain_button(ui, m, Face::Glyph(Glyph::Add), true, false).clicked() {
                run(app, &ctx, "file.addPhotos");
            }
        },
    );
    if share {
        open_share(app, st, SHARE_LIBRARY, tr("Library"));
    }
    let rect = ui.available_rect_before_wrap();
    let bg = lightcraft_ui_egui::theme::Tokens::get(&ctx).grid_bg;
    ui.painter().rect_filled(rect, 0.0, bg);
    let mut child = ui.new_child(egui::UiBuilder::new().max_rect(rect).layout(egui::Layout::top_down(egui::Align::Min)));
    child.set_clip_rect(rect);
    child.set_style(ctx.global_style());
    lightcraft_ui_egui::panels::grid::show(app, &mut child);
}

// ------------------------------------------------------------------------------ the edit view

fn edit_view(app: &mut LightcraftApp, ui: &mut Ui, st: &mut State, m: &Metrics, phone: bool) {
    let ctx = ui.ctx().clone();
    let Some(id) = app.session.active() else { return };
    let name = app.session.catalog.photo(id).map(|p| p.file_name.clone()).unwrap_or_default();
    let entries = lightcraft_ui_egui::menus::menu_entries(app);
    let can = |id: &str| entries.iter().any(|e| e.id == id && e.enabled);
    let (undo, redo) = (can("edit.undo"), can("edit.redo"));
    let mut share = false;
    // The left side only says what was tapped: the right one has the app.
    let mut back = false;
    kit::top_bar(
        ui,
        m,
        "lc-touch-top",
        &name,
        |ui| {
            if kit::button(ui, m, Shape2::Back, Face::Text(tr("Library")), true).clicked() {
                back = true;
            }
        },
        |ui| {
            if kit::plain_button(ui, m, Face::Glyph(Glyph::More), true, false).clicked() {
                share = true;
            }
            if kit::plain_button(ui, m, Face::Glyph(Glyph::Redo), redo, false).clicked() {
                end_interaction(app, &mut st.layout);
                run(app, &ctx, "edit.redo");
            }
            if kit::plain_button(ui, m, Face::Glyph(Glyph::Undo), undo, false).clicked() {
                end_interaction(app, &mut st.layout);
                run(app, &ctx, "edit.undo");
            }
            if !phone {
                ui.add_space(m.font);
                group_segments(ui, m, &mut st.layout, 0.0);
            }
        },
    );
    if back {
        end_interaction(app, &mut st.layout);
        app.ui.before_after = BeforeAfter::Off;
        run(app, &ctx, "view.photoGrid");
        return;
    }
    if share {
        open_share(app, st, SHARE_PHOTO, &name);
    }
    if phone {
        kit::bottom_bar(ui, m, "lc-touch-bottom", 1.0, |ui| {
            let r = ui.max_rect().shrink2(vec2(m.font * 0.5, 1.0));
            let mut row = ui.new_child(egui::UiBuilder::new().max_rect(r).layout(egui::Layout::left_to_right(egui::Align::Center)));
            let w = row.available_width();
            group_segments(&mut row, m, &mut st.layout, w);
        });
    }
    if let Some(group) = st.layout.group {
        let place = if phone { SheetPlace::Bottom } else { SheetPlace::Side };
        let title = GROUPS.iter().find(|(g, _)| *g == group).map_or("", |(_, t)| tr(t));
        let open = kit::sheet(ui, m, "lc-touch-group", place, title, |ui| sliders(app, ui, st, m, id, group));
        if !open {
            end_interaction(app, &mut st.layout);
            st.layout.group = None;
        }
    }
    let rect = ui.available_rect_before_wrap();
    let bg = lightcraft_ui_egui::theme::Tokens::get(&ctx).canvas;
    ui.painter().rect_filled(rect, 0.0, bg);
    let mut child = ui.new_child(egui::UiBuilder::new().max_rect(rect).layout(egui::Layout::top_down(egui::Align::Min)));
    child.set_clip_rect(rect);
    child.set_style(ctx.global_style());
    lightcraft_ui_egui::touch_api::loupe(app, &mut child);
    // Before/after over the photo's bottom right corner.
    let at = pos2(rect.right() - m.font, rect.bottom() - m.font);
    if kit::floating_buttons(ui, m, at, &[Glyph::Compare]).is_some() {
        let original = app.ui.before_after != BeforeAfter::Original;
        app.ui.before_after = if original { BeforeAfter::Original } else { BeforeAfter::Off };
        st.touch.toast(tr(if original { "Before" } else { "After" }), glyph::NONE);
    }
}

fn group_segments(ui: &mut Ui, m: &Metrics, layout: &mut Layout, width: f32) {
    let selected = layout.group.and_then(|g| GROUPS.iter().position(|(h, _)| *h == g));
    let segments: Vec<Segment<'_>> = GROUPS.iter().map(|(_, t)| Segment::text(tr(t))).collect();
    if let Some(i) = kit::segmented(ui, m, egui::Id::unique("lc-touch-groups"), width, selected, &segments) {
        layout.group = if selected == Some(i) { None } else { Some(GROUPS[i].0) };
    }
}

/// Whether the photo's white balance is in Kelvin (a raw with colour matrices); rendered files and
/// raws without them have the relative scale, as in the desktop's Edit panel.
fn kelvin_wb(app: &LightcraftApp, id: lightcraft_engine::catalog::PhotoId) -> bool {
    app.session.catalog.photo(id).is_some_and(|p| p.develops_raw() && !p.relative_wb())
}

/// A control's spec as the slider shows it, and its value in that spec's units.
fn shown(app: &LightcraftApp, id: lightcraft_engine::catalog::PhotoId, d: &DevelopSettings, control: &str) -> Option<(ControlSpec, f64)> {
    let photo = app.session.catalog.photo(id)?;
    let kelvin = kelvin_wb(app, id);
    // As Shot on the relative scale is its middle.
    let as_shot = photo.relative_wb() && d.wb.mode == lightcraft_engine::develop::WbMode::AsShot;
    match control {
        "wb.temp" | "wb.tint" if kelvin => {
            let (temp, tint) = lightcraft_engine::pipeline::local::effective_wb(&app.session.source_info(id), d);
            Some((*controls::find(control)?, if control == "wb.temp" { temp } else { tint }))
        }
        "wb.temp" => Some((REL_TEMP, if as_shot { 0.0 } else { k_to_rel(d.wb.temp) })),
        "wb.tint" => Some((REL_TINT, if as_shot { 0.0 } else { d.wb.tint.clamp(-100.0, 100.0) })),
        _ => {
            let spec = *controls::find(control)?;
            Some((spec, controls::get(d, control).unwrap_or(spec.default)))
        }
    }
}

fn sliders(app: &mut LightcraftApp, ui: &mut Ui, st: &mut State, m: &Metrics, id: lightcraft_engine::catalog::PhotoId, group: Group) {
    let ctx = ui.ctx().clone();
    if group == Group::Light {
        ui.horizontal(|ui| {
            if kit::button(ui, m, Shape2::Rounded, Face::Text(tr("Auto")), true).clicked() {
                end_interaction(app, &mut st.layout);
                run(app, &ctx, "develop.auto");
            }
            if kit::button(ui, m, Shape2::Rounded, Face::Text(tr("Reset")), true).clicked() {
                end_interaction(app, &mut st.layout);
                run(app, &ctx, "develop.reset");
            }
        });
        ui.add_space(m.font * 0.5);
    }
    let d = app.session.develop_of(id).unwrap_or_default();
    let relative = !kelvin_wb(app, id);
    for &control in group.controls() {
        let Some((spec, v)) = shown(app, id, &d, control) else { continue };
        // The track's position, so the Kelvin scale's halves behave as on the desktop.
        let mut p = spec.position(v) as f32;
        let resp = kit::slider(ui, m, tr(spec.label), &mut p, 0.0..=1.0, &spec.format(v), true);
        if resp.double_clicked() {
            // A double tap puts the control back to its default, as on the desktop.
            set(app, &mut st.layout, &ctx, control, spec.label, if relative && control == "wb.temp" { rel_to_k(0.0) } else { spec.default });
            end_interaction(app, &mut st.layout);
        } else if resp.changed() {
            let step = spec.step.max(1e-6);
            let nv = (spec.value_at(f64::from(p)) / step).round() * step;
            if (nv - v).abs() > step * 0.5 {
                let value = if relative && control == "wb.temp" { rel_to_k(nv) } else { nv };
                set(app, &mut st.layout, &ctx, control, spec.label, value);
            }
        }
        ui.add_space(m.font * 0.2);
    }
}

/// One slider step: the first opens the control's undo step.
fn set(app: &mut LightcraftApp, layout: &mut Layout, ctx: &egui::Context, control: &str, label: &str, value: f64) {
    if layout.interacting.as_deref() != Some(control) {
        end_interaction(app, layout);
        let _ = app.run("develop.beginInteraction", json!({ "label": label }));
        app.ui.dragging_control = Some(control.to_owned());
        layout.interacting = Some(control.to_owned());
    }
    layout.last_change = ctx.input(|i| i.time);
    if let Err(e) = app.run("develop.set", json!({ "control": control, "value": value })) {
        app.toast(ctx, e);
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn every_group_control_exists() {
        for (g, _) in GROUPS {
            for c in g.controls() {
                assert!(controls::find(c).is_some(), "{c}");
            }
        }
    }

    #[test]
    fn relative_white_balance_round_trips() {
        for r in [-100.0, -40.0, 0.0, 25.0, 100.0] {
            assert!((k_to_rel(rel_to_k(r)) - r).abs() < 1e-6, "{r}");
        }
    }

    #[test]
    fn the_sheets_list_each_command_once() {
        for list in [SHARE_PHOTO, SHARE_LIBRARY] {
            let mut seen = std::collections::HashSet::new();
            for (id, _, _) in list {
                assert!(seen.insert(*id), "{id}");
            }
        }
    }
}
