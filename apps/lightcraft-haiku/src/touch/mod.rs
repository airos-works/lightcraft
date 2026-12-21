//! air/OS Mobile: the touch layout the main window shows while MobileShell runs (Mobile Kit's
//! `B_MOBILE_VIEW_CHANGED`, reported by the host as [`crate::host::kind::MOBILE_VIEW`]).
//!
//! - [`Touch`]: the presentation, Mobile Kit's touch metrics and materials (from the host, in
//!   egui points), and the native action sheets and toasts the layout opens.
//! - [`kit`]: Mobile Kit's look drawn with egui (bars, plates, segments, sliders, sheets), the
//!   same in every Craft host.
//! - [`light`]: LightCraft's touch layout around the app's own grid, loupe and commands.
//!
//! The desktop layout is untouched: nothing here runs while the flag is off.

// The same file in every Craft (but for its layout module): each uses the part it needs.
#![allow(dead_code)]

pub mod kit;
pub mod light;

/// Mobile Kit glyphs (`BMobileKit::Glyph`) for the native sheets' activities and the toasts.
pub mod glyph {
    pub const NONE: i32 = 0;
    pub const ADD: i32 = 18;
    pub const PAGES: i32 = 19;
    pub const ACTION: i32 = 21;
    pub const CLOCK: i32 = 22;
    pub const FOLDER: i32 = 23;
    pub const STAR: i32 = 24;
    pub const CHECK: i32 = 28;
    pub const MORE: i32 = 30;
    pub const DOWNLOAD: i32 = 32;
}

/// How an item of a native action sheet looks.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum ItemStyle {
    /// A button in the column.
    Action,
    /// A red button (an action that removes or discards something).
    Destructive,
    /// A large glyph button in the row above the column ([`glyph`]).
    Activity(i32),
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct SheetItem {
    pub label: String,
    pub style: ItemStyle,
}

impl SheetItem {
    pub fn action(label: impl Into<String>) -> Self {
        Self { label: label.into(), style: ItemStyle::Action }
    }
    pub fn destructive(label: impl Into<String>) -> Self {
        Self { label: label.into(), style: ItemStyle::Destructive }
    }
    pub fn activity(label: impl Into<String>, glyph: i32) -> Self {
        Self { label: label.into(), style: ItemStyle::Activity(glyph) }
    }
}

/// The host's spec for `lc_host_action_sheet`: `style\tglyph\tlabel` lines.
pub fn sheet_spec(items: &[SheetItem]) -> String {
    let clean = |s: &str| s.replace(['\t', '\n'], " ");
    items
        .iter()
        .map(|it| match it.style {
            ItemStyle::Action => format!("0\t0\t{}", clean(&it.label)),
            ItemStyle::Destructive => format!("1\t0\t{}", clean(&it.label)),
            ItemStyle::Activity(g) => format!("2\t{g}\t{}", clean(&it.label)),
        })
        .collect::<Vec<_>>()
        .join("\n")
}

/// The touch layout's state shared by its parts.
pub struct Touch {
    /// The main window shows the touch layout.
    pub mobile: bool,
    pub m: kit::Metrics,
    ui_scale: f32,
    next_id: i32,
    /// The native sheet on show: its id and what the layout called it.
    waiting: Option<(i32, u32)>,
    /// Answers not yet taken: the sheet's tag and the item's index (-1: dismissed).
    answers: Vec<(u32, i32)>,
}

impl Touch {
    pub fn new(ui_scale: f32) -> Self {
        let mut t = Self { mobile: false, m: kit::Metrics::default(), ui_scale, next_id: 1, waiting: None, answers: Vec::new() };
        t.refresh();
        t
    }

    /// The host's metrics and colours again (the font size or the panel colour changed).
    pub fn refresh(&mut self) {
        #[cfg(target_os = "haiku")]
        {
            let h = crate::host::mobile_metrics();
            let k = 1.0 / self.ui_scale.max(0.25);
            if h.target > 0.0 {
                self.m = kit::Metrics { target: (h.target * k).round(), control: (h.control_height * k).round(), font: h.font_size * k, skin: kit::Skin::from_host(&h.colors) };
            }
        }
    }

    pub fn set_ui_scale(&mut self, ui_scale: f32) {
        self.ui_scale = ui_scale;
        self.refresh();
    }

    /// Opens a native action sheet; its answer is [`Touch::take`]n by `tag`.
    pub fn open_sheet(&mut self, tag: u32, title: &str, items: &[SheetItem]) {
        #[cfg(target_os = "haiku")]
        self.request_sheet(tag, |id| crate::host::action_sheet(id, title, &sheet_spec(items)));
        #[cfg(not(target_os = "haiku"))]
        {
            let _ = (title, items);
            self.request_sheet(tag, |_| true);
        }
    }

    fn request_sheet(&mut self, tag: u32, show: impl FnOnce(i32) -> bool) {
        let id = self.next_id;
        self.next_id += 1;
        self.waiting = show(id).then_some((id, tag));
    }

    /// A sheet's answer from the host.
    pub fn answer(&mut self, id: i32, index: i32) {
        if let Some((waiting, tag)) = self.waiting
            && waiting == id
        {
            self.waiting = None;
            self.answers.push((tag, index));
        }
    }

    /// The answer to the sheet called `tag`: the item's index, -1 when it was dismissed.
    pub fn take(&mut self, tag: u32) -> Option<i32> {
        let at = self.answers.iter().position(|(t, _)| *t == tag)?;
        Some(self.answers.remove(at).1)
    }

    /// A native sheet is up (the layout waits for it).
    pub fn sheet_open(&self) -> bool {
        self.waiting.is_some()
    }

    /// Mobile Kit's toast in the middle of the window.
    pub fn toast(&self, text: &str, glyph: i32) {
        #[cfg(target_os = "haiku")]
        {
            crate::host::toast(text, glyph);
        }
        #[cfg(not(target_os = "haiku"))]
        {
            let _ = (text, glyph);
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn sheet_items_become_host_lines() {
        let spec = sheet_spec(&[SheetItem::activity("Open\tnow", glyph::FOLDER), SheetItem::action("Save"), SheetItem::destructive("Close")]);
        assert_eq!(spec, "2\t23\tOpen now\n0\t0\tSave\n1\t0\tClose");
    }

    #[test]
    fn answers_go_to_the_sheet_waiting_for_them() {
        let mut t = Touch { mobile: true, m: kit::Metrics::default(), ui_scale: 1.0, next_id: 7, waiting: None, answers: Vec::new() };
        // No host window is running in this test. Simulate the sheet being accepted.
        t.request_sheet(3, |id| id == 7);
        assert!(t.sheet_open());
        t.answer(99, 1);
        assert_eq!(t.take(3), None, "another sheet's answer is dropped");
        t.answer(7, 2);
        assert_eq!(t.take(3), Some(2));
        assert_eq!(t.take(3), None);
        t.request_sheet(4, |_| false);
        assert!(!t.sheet_open(), "a rejected sheet must not block the next one");
        t.answer(8, 1);
        assert_eq!(t.take(4), None);
    }
}
