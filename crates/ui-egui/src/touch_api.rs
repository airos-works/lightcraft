//! What an embedding host's touch layout (air/OS Mobile, `apps/lightcraft-haiku/src/touch`)
//! needs from the app: drawing the window's panels with the host's own layout instead of the
//! desktop's top bar, tool strip and dock (the UI pass's input handling, shortcuts, notices,
//! dialogs and tasks stay the app's), and a tap on a grid photo opening it. Kept in this one file
//! (and two calls into it) so merges from upstream stay easy.

use std::cell::RefCell;

use crate::LightcraftApp;

/// A host's layout for the window's panels: it draws them into the `Ui`.
pub type Layout = Box<dyn FnMut(&mut LightcraftApp, &mut egui::Ui)>;

thread_local! {
    static LAYOUT: RefCell<Option<Layout>> = const { RefCell::new(None) };
}

/// Draws the window's panels with `layout` instead of the desktop layout (`None`: the desktop's
/// again). Set on the interface thread.
pub fn set_layout(layout: Option<Layout>) {
    LAYOUT.with(|slot| *slot.borrow_mut() = layout);
}

/// The panels drawn with the host's layout, when one is set; false when it is not.
pub(crate) fn draw(app: &mut LightcraftApp, ui: &mut egui::Ui) -> bool {
    let Some(mut layout) = LAYOUT.with(|slot| slot.borrow_mut().take()) else { return false };
    // The layout is out of its slot while it draws: say it is active all the same.
    DRAWING.with(|d| d.set(true));
    layout(app, ui);
    DRAWING.with(|d| d.set(false));
    LAYOUT.with(|slot| {
        let mut slot = slot.borrow_mut();
        if slot.is_none() {
            *slot = Some(layout);
        }
    });
    true
}

thread_local! {
    static DRAWING: std::cell::Cell<bool> = const { std::cell::Cell::new(false) };
}

/// A tap on a grid photo opens it in the touch layout.
pub(crate) fn tap_opens() -> bool {
    DRAWING.with(std::cell::Cell::get)
}

/// The photo in the loupe, as the touch layout shows it: fitted, without the filmstrip and the
/// desktop's tool overlays (the desktop's settings are left as they were).
pub fn loupe(app: &mut LightcraftApp, ui: &mut egui::Ui) {
    let film = std::mem::replace(&mut app.ui.filmstrip, false);
    let right = std::mem::replace(&mut app.ui.right, crate::state::RightPanel::Edit);
    crate::panels::detail::show(app, ui);
    app.ui.filmstrip = film;
    app.ui.right = right;
}
