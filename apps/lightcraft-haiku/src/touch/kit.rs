//! air/OS Mobile Kit's look drawn with egui: the brushed-metal bars, glossy plates, segmented
//! controls, glyph buttons cut into a bar, touch sliders and the paper sheets of the kit's
//! native controls (`MobileKit.h`), with its colours (`CurrentSkin()`, handed over by the host,
//! so the graphite set follows a dark panel colour) and its touch metrics (`TargetSize()`,
//! `ControlHeight()`).
//!
//! The same file is in every Craft host (PhotoCraft, LightCraft, FilmCraft, …), so their touch
//! layouts look and behave alike. It depends on egui only.

// The same file in every Craft: each uses the part its layout needs.
#![allow(dead_code)]

use egui::epaint::{Mesh, PathShape, PathStroke};
use egui::{Align2, Color32, CornerRadius, FontId, Pos2, Rect, Response, Sense, Shape, Stroke, StrokeKind, Ui, Vec2, pos2, vec2};

/// The kit's materials (`BMobileKit::Skin`), as far as these widgets use them.
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Skin {
    pub bar_top: Color32,
    pub bar_bottom: Color32,
    pub bar_highlight: Color32,
    pub bar_edge: Color32,
    pub control_top: Color32,
    pub control_bottom: Color32,
    pub control_border: Color32,
    pub control_text: Color32,
    pub control_emboss: Color32,
    pub pressed_top: Color32,
    pub pressed_bottom: Color32,
    pub selected_top: Color32,
    pub selected_bottom: Color32,
    pub selected_text: Color32,
    pub track_top: Color32,
    pub track_bottom: Color32,
    pub track_fill: Color32,
    pub knob_top: Color32,
    pub knob_bottom: Color32,
    pub knob_border: Color32,
    pub page_top: Color32,
    pub page_bottom: Color32,
    pub page_text: Color32,
    pub page_secondary: Color32,
    pub stage: Color32,
    pub display_top: Color32,
    pub display_bottom: Color32,
    pub display_text: Color32,
    pub fill_top: Color32,
    pub fill_bottom: Color32,
    pub selected_emboss: Color32,
    pub display_active: Color32,
}

fn rgb(r: u8, g: u8, b: u8) -> Color32 {
    Color32::from_rgb(r, g, b)
}

fn rgba(r: u8, g: u8, b: u8, a: u8) -> Color32 {
    Color32::from_rgba_unmultiplied(r, g, b, a)
}

impl Skin {
    /// The colours `pc_host_mobile_metrics` lists (0xRRGGBBAA), in this struct's order.
    pub fn from_host(c: &[u32; 32]) -> Self {
        let k = |i: usize| {
            let v = c[i];
            rgba((v >> 24) as u8, (v >> 16) as u8, (v >> 8) as u8, v as u8)
        };
        Self {
            bar_top: k(0),
            bar_bottom: k(1),
            bar_highlight: k(2),
            bar_edge: k(3),
            control_top: k(4),
            control_bottom: k(5),
            control_border: k(6),
            control_text: k(7),
            control_emboss: k(8),
            pressed_top: k(9),
            pressed_bottom: k(10),
            selected_top: k(11),
            selected_bottom: k(12),
            selected_text: k(13),
            track_top: k(14),
            track_bottom: k(15),
            track_fill: k(16),
            knob_top: k(17),
            knob_bottom: k(18),
            knob_border: k(19),
            page_top: k(20),
            page_bottom: k(21),
            page_text: k(22),
            page_secondary: k(23),
            stage: k(24),
            display_top: k(25),
            display_bottom: k(26),
            display_text: k(27),
            fill_top: k(28),
            fill_bottom: k(29),
            selected_emboss: k(30),
            display_active: k(31),
        }
    }

    /// The kit's aluminium set (a light panel colour), for when the host has none.
    pub fn aluminium() -> Self {
        Self {
            bar_top: rgb(230, 231, 233),
            bar_bottom: rgb(168, 170, 175),
            bar_highlight: rgba(255, 255, 255, 210),
            bar_edge: rgb(82, 83, 87),
            control_top: rgb(251, 251, 252),
            control_bottom: rgb(207, 208, 212),
            control_border: rgb(112, 113, 118),
            control_text: rgb(62, 64, 69),
            control_emboss: rgba(255, 255, 255, 190),
            pressed_top: rgb(160, 162, 168),
            pressed_bottom: rgb(198, 200, 205),
            selected_top: rgb(126, 128, 134),
            selected_bottom: rgb(166, 168, 174),
            selected_text: rgb(255, 255, 255),
            track_top: rgb(142, 143, 147),
            track_bottom: rgb(204, 205, 208),
            track_fill: rgb(88, 90, 95),
            knob_top: rgb(255, 255, 255),
            knob_bottom: rgb(196, 198, 203),
            knob_border: rgb(104, 105, 110),
            page_top: rgb(248, 248, 249),
            page_bottom: rgb(224, 225, 228),
            page_text: rgb(22, 22, 24),
            page_secondary: rgb(108, 110, 115),
            stage: rgb(0, 0, 0),
            display_top: rgb(251, 252, 249),
            display_bottom: rgb(220, 223, 217),
            display_text: rgb(24, 24, 26),
            fill_top: rgb(70, 136, 232),
            fill_bottom: rgb(30, 92, 204),
            selected_emboss: rgba(0, 0, 0, 120),
            display_active: rgb(36, 112, 226),
        }
    }

    /// A dark page (graphite): light text on it.
    pub fn dark_page(&self) -> bool {
        let c = self.page_top;
        u32::from(c.r()) + u32::from(c.g()) + u32::from(c.b()) < 3 * 128
    }
}

/// Touch sizes in egui points and the materials.
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Metrics {
    /// `TargetSize()`: the smallest tap target.
    pub target: f32,
    /// `ControlHeight()`: the visible height of a bar control inside its target.
    pub control: f32,
    /// The plain font's size.
    pub font: f32,
    pub skin: Skin,
}

impl Default for Metrics {
    fn default() -> Self {
        Self { target: 45.0, control: 32.0, font: 12.0, skin: Skin::aluminium() }
    }
}

impl Metrics {
    /// Narrower than 18 targets is a phone (one column, a bottom bar): 810 px at the default font,
    /// so a 720 px portrait phone is one (the Mobile Kit brief's rule).
    pub fn is_phone(&self, width: f32) -> bool {
        width < self.target * 18.0
    }

    /// A bar's height: one target and a hairline at each edge.
    pub fn bar_height(&self) -> f32 {
        self.target + 2.0
    }

    pub fn text_font(&self) -> FontId {
        FontId::proportional(self.font * 1.1)
    }

    pub fn small_font(&self) -> FontId {
        FontId::proportional(self.font * 0.95)
    }

    pub fn title_font(&self) -> FontId {
        FontId::proportional(self.font * 1.4)
    }

    /// egui's spacing for touch: rows and buttons a target tall, room between them.
    pub fn apply_spacing(&self, style: &mut egui::Style) {
        let s = &mut style.spacing;
        s.interact_size.y = s.interact_size.y.max(self.target * 0.8);
        s.button_padding = vec2(s.button_padding.x.max(self.font * 0.8), s.button_padding.y.max(self.font * 0.5));
        s.item_spacing = vec2(s.item_spacing.x.max(self.font * 0.6), s.item_spacing.y.max(self.font * 0.5));
        s.icon_width = s.icon_width.max(self.font * 1.6);
        s.icon_width_inner = s.icon_width_inner.max(self.font);
        s.slider_width = s.slider_width.max(self.target * 4.0);
        s.combo_height = s.combo_height.max(self.target * 8.0);
        s.scroll.bar_width = s.scroll.bar_width.max(self.font * 0.6);
    }
}

/// Runs `add` in the app's own style: the desktop's panels inside the touch layout keep the
/// spacing they are laid out for (the touch spacing is for the layout's own controls).
pub fn app_style<R>(ui: &mut Ui, add: impl FnOnce(&mut Ui) -> R) -> R {
    let style = ui.ctx().global_style();
    ui.scope(|ui| {
        ui.set_style(style);
        add(ui)
    })
    .inner
}

// --------------------------------------------------------------------------------- painting

/// A rounded rectangle filled with a vertical gradient (the kit's `FillGradient`).
pub fn gradient_rect(painter: &egui::Painter, rect: Rect, radius: f32, top: Color32, bottom: Color32) {
    if !rect.is_positive() {
        return;
    }
    let r = radius.clamp(0.0, rect.width().min(rect.height()) / 2.0);
    let points = round_rect_points(rect, r, [true; 4]);
    fill_gradient_polygon(painter, &points, rect, top, bottom);
}

/// A rectangle with only its top corners rounded, filled with a vertical gradient.
pub fn gradient_rect_top(painter: &egui::Painter, rect: Rect, radius: f32, top: Color32, bottom: Color32) {
    if !rect.is_positive() {
        return;
    }
    let r = radius.clamp(0.0, rect.width().min(rect.height()) / 2.0);
    let points = round_rect_points(rect, r, [true, true, false, false]);
    fill_gradient_polygon(painter, &points, rect, top, bottom);
}

fn fill_gradient_polygon(painter: &egui::Painter, points: &[Pos2], rect: Rect, top: Color32, bottom: Color32) {
    let mut mesh = Mesh::default();
    let color = |y: f32| {
        let t = ((y - rect.top()) / rect.height().max(1.0)).clamp(0.0, 1.0);
        lerp_color(top, bottom, t)
    };
    let c = rect.center();
    mesh.colored_vertex(c, color(c.y));
    for p in points {
        mesh.colored_vertex(*p, color(p.y));
    }
    let n = points.len() as u32;
    for i in 0..n {
        mesh.add_triangle(0, 1 + i, 1 + (i + 1) % n);
    }
    painter.add(Shape::mesh(mesh));
}

/// The outline of a rounded rectangle, clockwise from the top left; `round` says which corners
/// (top left, top right, bottom right, bottom left) are rounded.
fn round_rect_points(rect: Rect, r: f32, round: [bool; 4]) -> Vec<Pos2> {
    let mut points = Vec::with_capacity(40);
    let corners = [
        (pos2(rect.left() + r, rect.top() + r), 180.0_f32, rect.left_top()),
        (pos2(rect.right() - r, rect.top() + r), 270.0, rect.right_top()),
        (pos2(rect.right() - r, rect.bottom() - r), 0.0, rect.right_bottom()),
        (pos2(rect.left() + r, rect.bottom() - r), 90.0, rect.left_bottom()),
    ];
    for (i, (center, start, corner)) in corners.into_iter().enumerate() {
        if !round[i] || r < 0.5 {
            points.push(corner);
            continue;
        }
        for step in 0..=6 {
            let a = (start + step as f32 * 15.0).to_radians();
            points.push(center + vec2(a.cos(), a.sin()) * r);
        }
    }
    points
}

pub fn lerp_color(a: Color32, b: Color32, t: f32) -> Color32 {
    let l = |x: u8, y: u8| (f32::from(x) + (f32::from(y) - f32::from(x)) * t).round() as u8;
    Color32::from_rgba_unmultiplied(l(a.r(), b.r()), l(a.g(), b.g()), l(a.b(), b.b()), l(a.a(), b.a()))
}

/// A brushed-metal bar (`MetalBar`) over `rect`; `top` puts its dark edge at the bottom (towards
/// the content below it), a bottom bar has it at the top.
pub fn paint_bar(painter: &egui::Painter, rect: Rect, m: &Metrics, top: bool) {
    let s = &m.skin;
    gradient_rect(painter, rect, 0.0, s.bar_top, s.bar_bottom);
    let (hl, edge) = if top {
        ([rect.left_top(), rect.right_top()], [rect.left_bottom() - vec2(0.0, 0.5), rect.right_bottom() - vec2(0.0, 0.5)])
    } else {
        ([rect.left_top() + vec2(0.0, 1.5), rect.right_top() + vec2(0.0, 1.5)], [rect.left_top() + vec2(0.0, 0.5), rect.right_top() + vec2(0.0, 0.5)])
    };
    painter.line_segment(hl, Stroke::new(1.0, s.bar_highlight));
    painter.line_segment(edge, Stroke::new(1.0, s.bar_edge));
}

/// A plate with an emboss below and a border (the kit's `DrawPlate`); returns its face.
pub fn plate(painter: &egui::Painter, rect: Rect, radius: f32, top: Color32, bottom: Color32, m: &Metrics) -> Rect {
    let s = &m.skin;
    painter.rect_filled(rect.translate(vec2(0.0, 1.0)), CornerRadius::same(radius as u8), s.control_emboss);
    painter.rect_filled(rect, CornerRadius::same(radius as u8), s.control_border);
    let face = rect.shrink(1.0);
    gradient_rect(painter, face, (radius - 1.0).max(0.0), top, bottom);
    face
}

/// Text cut into the material: an emboss one pixel below it.
pub fn engraved(painter: &egui::Painter, pos: Pos2, align: Align2, text: &str, font: FontId, color: Color32, emboss: Color32) -> Rect {
    painter.text(pos + vec2(0.0, 1.0), align, text, font.clone(), emboss);
    painter.text(pos, align, text, font, color)
}

/// The visible artwork of a control in a touch-sized `rect`, centred vertically.
fn visible(rect: Rect, m: &Metrics) -> Rect {
    let h = m.control.min(rect.height() - 2.0);
    Rect::from_min_size(pos2(rect.left() + 1.0, (rect.center().y - h / 2.0).floor()), vec2(rect.width() - 2.0, h))
}

// --------------------------------------------------------------------------------- glyphs

/// Vector symbols in the spirit of the kit's `DrawGlyph`, plus a few an editor needs.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Glyph {
    Back,
    Chevron,
    Undo,
    Redo,
    Action,
    More,
    Add,
    Play,
    Pause,
    Previous,
    Next,
    Close,
    Check,
    Folder,
    Grid,
    Compare,
    Sliders,
    Layers,
    ZoomIn,
    ZoomOut,
    Fit,
    Scissors,
    Trash,
    Film,
    Photo,
    Music,
    Text,
    Crop,
    Palette,
    Clock,
}

/// Paints `glyph` inside `rect` (a square works best) in `color`.
pub fn paint_glyph(painter: &egui::Painter, glyph: Glyph, rect: Rect, color: Color32) {
    let size = rect.width().min(rect.height());
    let r = Rect::from_center_size(rect.center(), Vec2::splat(size));
    let w = (size / 11.0).max(1.5);
    let stroke = Stroke::new(w, color);
    let p = |x: f32, y: f32| pos2(r.left() + x * size, r.top() + y * size);
    let line = |pts: Vec<Pos2>| painter.add(PathShape::line(pts, PathStroke::new(w, color)));
    let poly = |pts: Vec<Pos2>| painter.add(PathShape::convex_polygon(pts, color, Stroke::NONE));
    let closed = |pts: Vec<Pos2>| painter.add(PathShape::closed_line(pts, PathStroke::new(w, color)));
    match glyph {
        Glyph::Back => {
            line(vec![p(0.62, 0.18), p(0.3, 0.5), p(0.62, 0.82)]);
        }
        Glyph::Chevron => {
            line(vec![p(0.4, 0.22), p(0.66, 0.5), p(0.4, 0.78)]);
        }
        Glyph::Undo | Glyph::Redo => {
            let flip = glyph == Glyph::Redo;
            let fx = |x: f32| if flip { 1.0 - x } else { x };
            // A hook: from the tip on the left, round to the right and down.
            let c = p(fx(0.52), 0.56);
            let rad = size * 0.27;
            let mut pts = Vec::new();
            for i in 0..=12 {
                let a = (-90.0 + i as f32 * 15.0_f32).to_radians();
                let x = a.cos() * rad;
                pts.push(pos2(c.x + if flip { -x } else { x }, c.y + a.sin() * rad));
            }
            pts.reverse();
            let mut path = vec![p(fx(0.5), 0.83)];
            path.extend(pts.iter().rev().copied().rev());
            path.push(p(fx(0.25), 0.29));
            line(path);
            poly(if flip {
                vec![p(fx(0.12), 0.29), p(fx(0.32), 0.12), p(fx(0.32), 0.46)]
            } else {
                vec![p(0.12, 0.29), p(0.32, 0.12), p(0.32, 0.46)]
            });
        }
        Glyph::Action => {
            line(vec![p(0.34, 0.42), p(0.2, 0.42), p(0.2, 0.9), p(0.8, 0.9), p(0.8, 0.42), p(0.66, 0.42)]);
            line(vec![p(0.5, 0.64), p(0.5, 0.12)]);
            line(vec![p(0.33, 0.28), p(0.5, 0.1), p(0.67, 0.28)]);
        }
        Glyph::More => {
            for x in [0.22, 0.5, 0.78] {
                painter.circle_filled(p(x, 0.5), size * 0.085, color);
            }
        }
        Glyph::Add => {
            painter.line_segment([p(0.5, 0.18), p(0.5, 0.82)], stroke);
            painter.line_segment([p(0.18, 0.5), p(0.82, 0.5)], stroke);
        }
        Glyph::Play => {
            poly(vec![p(0.26, 0.14), p(0.84, 0.5), p(0.26, 0.86)]);
        }
        Glyph::Pause => {
            painter.rect_filled(Rect::from_min_max(p(0.24, 0.16), p(0.42, 0.84)), CornerRadius::ZERO, color);
            painter.rect_filled(Rect::from_min_max(p(0.58, 0.16), p(0.76, 0.84)), CornerRadius::ZERO, color);
        }
        Glyph::Previous | Glyph::Next => {
            let fx = |x: f32| if glyph == Glyph::Next { 1.0 - x } else { x };
            painter.rect_filled(Rect::from_min_max(p(fx(0.16).min(fx(0.28)), 0.2), p(fx(0.16).max(fx(0.28)), 0.8)), CornerRadius::ZERO, color);
            poly(if glyph == Glyph::Next { vec![p(0.18, 0.2), p(0.7, 0.5), p(0.18, 0.8)] } else { vec![p(0.82, 0.2), p(0.82, 0.8), p(0.3, 0.5)] });
        }
        Glyph::Close => {
            painter.line_segment([p(0.22, 0.22), p(0.78, 0.78)], stroke);
            painter.line_segment([p(0.78, 0.22), p(0.22, 0.78)], stroke);
        }
        Glyph::Check => {
            line(vec![p(0.18, 0.52), p(0.4, 0.74), p(0.82, 0.26)]);
        }
        Glyph::Folder => {
            closed(vec![p(0.1, 0.24), p(0.4, 0.24), p(0.48, 0.34), p(0.9, 0.34), p(0.9, 0.8), p(0.1, 0.8)]);
        }
        Glyph::Grid => {
            for (x, y) in [(0.14, 0.14), (0.54, 0.14), (0.14, 0.54), (0.54, 0.54)] {
                painter.rect_filled(Rect::from_min_size(p(x, y), Vec2::splat(size * 0.32)), CornerRadius::same(2), color);
            }
        }
        Glyph::Compare => {
            let b = Rect::from_min_max(p(0.14, 0.18), p(0.86, 0.82));
            painter.rect_stroke(b, CornerRadius::same(2), stroke, StrokeKind::Inside);
            poly(vec![b.left_top(), pos2(b.center().x, b.top()), pos2(b.center().x, b.bottom()), b.left_bottom()]);
            painter.line_segment([pos2(b.center().x, r.top() + size * 0.06), pos2(b.center().x, r.bottom() - size * 0.06)], stroke);
        }
        Glyph::Sliders => {
            for (y, x) in [(0.24, 0.66), (0.5, 0.34), (0.76, 0.56)] {
                painter.line_segment([p(0.12, y), p(0.88, y)], Stroke::new(w * 0.8, color));
                painter.circle_filled(p(x, y), size * 0.1, color);
            }
        }
        Glyph::Layers => {
            let diamond = |y: f32| vec![p(0.5, y), p(0.9, y + 0.17), p(0.5, y + 0.34), p(0.1, y + 0.17)];
            closed(diamond(0.44));
            poly(diamond(0.18));
        }
        Glyph::ZoomIn | Glyph::ZoomOut => {
            painter.circle_stroke(p(0.43, 0.43), size * 0.27, stroke);
            painter.line_segment([p(0.63, 0.63), p(0.88, 0.88)], Stroke::new(w * 1.4, color));
            painter.line_segment([p(0.3, 0.43), p(0.56, 0.43)], stroke);
            if glyph == Glyph::ZoomIn {
                painter.line_segment([p(0.43, 0.3), p(0.43, 0.56)], stroke);
            }
        }
        Glyph::Fit => {
            for (a, b, c) in [((0.14, 0.38), (0.14, 0.14), (0.38, 0.14)), ((0.62, 0.14), (0.86, 0.14), (0.86, 0.38)), ((0.86, 0.62), (0.86, 0.86), (0.62, 0.86)), ((0.38, 0.86), (0.14, 0.86), (0.14, 0.62))] {
                line(vec![p(a.0, a.1), p(b.0, b.1), p(c.0, c.1)]);
            }
        }
        Glyph::Scissors => {
            painter.circle_stroke(p(0.27, 0.74), size * 0.13, stroke);
            painter.circle_stroke(p(0.73, 0.74), size * 0.13, stroke);
            painter.line_segment([p(0.35, 0.64), p(0.72, 0.12)], stroke);
            painter.line_segment([p(0.65, 0.64), p(0.28, 0.12)], stroke);
        }
        Glyph::Trash => {
            closed(vec![p(0.24, 0.3), p(0.76, 0.3), p(0.7, 0.88), p(0.3, 0.88)]);
            painter.line_segment([p(0.14, 0.24), p(0.86, 0.24)], stroke);
            line(vec![p(0.4, 0.22), p(0.42, 0.12), p(0.58, 0.12), p(0.6, 0.22)]);
        }
        Glyph::Film => {
            let b = Rect::from_min_max(p(0.12, 0.16), p(0.88, 0.84));
            painter.rect_stroke(b, CornerRadius::same(2), stroke, StrokeKind::Inside);
            painter.line_segment([p(0.3, 0.16), p(0.3, 0.84)], stroke);
            painter.line_segment([p(0.7, 0.16), p(0.7, 0.84)], stroke);
            for y in [0.3, 0.5, 0.7] {
                painter.line_segment([p(0.12, y), p(0.3, y)], Stroke::new(w * 0.7, color));
                painter.line_segment([p(0.7, y), p(0.88, y)], Stroke::new(w * 0.7, color));
            }
        }
        Glyph::Photo => {
            let b = Rect::from_min_max(p(0.1, 0.18), p(0.9, 0.82));
            painter.rect_stroke(b, CornerRadius::same(2), stroke, StrokeKind::Inside);
            poly(vec![p(0.16, 0.76), p(0.4, 0.46), p(0.58, 0.66), p(0.68, 0.56), p(0.84, 0.76)]);
            painter.circle_filled(p(0.68, 0.36), size * 0.07, color);
        }
        Glyph::Music => {
            painter.circle_filled(p(0.3, 0.74), size * 0.12, color);
            painter.circle_filled(p(0.74, 0.66), size * 0.12, color);
            line(vec![p(0.4, 0.74), p(0.4, 0.2), p(0.84, 0.12), p(0.84, 0.66)]);
        }
        Glyph::Text => {
            painter.line_segment([p(0.2, 0.2), p(0.8, 0.2)], Stroke::new(w * 1.3, color));
            painter.line_segment([p(0.5, 0.2), p(0.5, 0.84)], Stroke::new(w * 1.3, color));
        }
        Glyph::Crop => {
            line(vec![p(0.28, 0.08), p(0.28, 0.72), p(0.92, 0.72)]);
            line(vec![p(0.08, 0.28), p(0.72, 0.28), p(0.72, 0.92)]);
        }
        Glyph::Palette => {
            painter.circle_stroke(p(0.5, 0.5), size * 0.38, stroke);
            for (x, y) in [(0.36, 0.34), (0.6, 0.3), (0.7, 0.5), (0.34, 0.6)] {
                painter.circle_filled(p(x, y), size * 0.07, color);
            }
        }
        Glyph::Clock => {
            painter.circle_stroke(p(0.5, 0.5), size * 0.38, stroke);
            line(vec![p(0.5, 0.26), p(0.5, 0.5), p(0.68, 0.6)]);
        }
    }
}

/// What a button or segment shows.
#[derive(Clone, Copy)]
pub enum Face<'a> {
    Text(&'a str),
    Glyph(Glyph),
    /// The app's own icon, painted in the rectangle with the colour.
    Icon(&'a dyn Fn(&Ui, Rect, Color32)),
    /// An icon above a caption (a tool bar's tools).
    IconText(&'a dyn Fn(&Ui, Rect, Color32), &'a str),
    GlyphText(Glyph, &'a str),
}

fn paint_face(ui: &Ui, face: Face<'_>, rect: Rect, color: Color32, emboss: Color32, m: &Metrics) {
    let painter = ui.painter();
    let glyph_box = |rect: Rect, k: f32| Rect::from_center_size(rect.center(), Vec2::splat((rect.height() * k).floor()));
    match face {
        Face::Text(t) => {
            engraved(painter, rect.center(), Align2::CENTER_CENTER, t, m.text_font(), color, emboss);
        }
        Face::Glyph(g) => {
            let b = glyph_box(rect, 0.55);
            paint_glyph(painter, g, b.translate(vec2(0.0, 1.0)), emboss);
            paint_glyph(painter, g, b, color);
        }
        Face::Icon(f) => f(ui, glyph_box(rect, 0.6), color),
        Face::IconText(_, t) | Face::GlyphText(_, t) => {
            if rect.height() < m.font * 3.2 {
                // No room for the caption.
                f_icon(face, ui, glyph_box(rect, 0.6), color);
            } else {
                let icon = (rect.height() * 0.42).floor();
                let b = Rect::from_center_size(pos2(rect.center().x, rect.top() + rect.height() * 0.38), Vec2::splat(icon));
                f_icon(face, ui, b, color);
                let font = FontId::proportional(m.font * 0.8);
                painter.text(pos2(rect.center().x, rect.bottom() - m.font * 0.75), Align2::CENTER_CENTER, t, font, color);
            }
        }
    }
}

fn f_icon(face: Face<'_>, ui: &Ui, rect: Rect, color: Color32) {
    match face {
        Face::IconText(f, _) | Face::Icon(f) => f(ui, rect, color),
        Face::GlyphText(g, _) | Face::Glyph(g) => paint_glyph(ui.painter(), g, rect, color),
        Face::Text(_) => {}
    }
}

// --------------------------------------------------------------------------------- controls

/// A glyph cut into a bar with no plate (`B_PLAIN_BUTTON`), which glows while pressed;
/// `highlighted` keeps the glow and tints it for a mode that is on.
pub fn plain_button(ui: &mut Ui, m: &Metrics, face: Face<'_>, enabled: bool, highlighted: bool) -> Response {
    let width = match face {
        Face::Text(t) => text_width(ui, t, m.text_font()) + m.font * 1.6,
        _ => m.target,
    }
    .max(m.target);
    let (rect, resp) = ui.allocate_exact_size(vec2(width, m.target), if enabled { Sense::click() } else { Sense::hover() });
    let s = &m.skin;
    let pressed = enabled && resp.is_pointer_button_down_on();
    if pressed || highlighted {
        let glow = if highlighted && !pressed { rgba(90, 160, 255, 90) } else { rgba(255, 255, 255, 120) };
        let c = rect.center();
        for (k, a) in [(0.5, 0.35), (0.38, 0.6), (0.26, 1.0)] {
            painter_glow(ui.painter(), c, m.target * k, glow, a);
        }
    }
    let mut color = if highlighted { s.fill_bottom } else { s.control_text };
    if !enabled {
        color = color.gamma_multiply(0.35);
    }
    paint_face(ui, face, rect, color, s.control_emboss, m);
    resp
}

fn painter_glow(painter: &egui::Painter, c: Pos2, r: f32, color: Color32, alpha: f32) {
    painter.circle_filled(c, r, color.gamma_multiply(alpha));
}

pub fn text_width(ui: &Ui, text: &str, font: FontId) -> f32 {
    ui.fonts_mut(|f| f.layout_no_wrap(text.to_owned(), font, Color32::WHITE).size().x)
}

/// The shape of a [`button`]'s plate (`MetalButton`).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Shape2 {
    Rounded,
    Pill,
    /// Pointed on the left: Back, labelled with the page it returns to.
    Back,
    /// A blue plate for the main action of a bar (Done, Export).
    Primary,
}

/// A glossy plate button in a bar (`MetalButton`).
pub fn button(ui: &mut Ui, m: &Metrics, shape: Shape2, face: Face<'_>, enabled: bool) -> Response {
    let s = &m.skin;
    let content = match face {
        Face::Text(t) => text_width(ui, t, m.text_font()),
        Face::GlyphText(_, t) => text_width(ui, t, m.text_font()) + m.control * 0.7,
        _ => m.control * 0.6,
    };
    let point = if shape == Shape2::Back { m.control * 0.35 } else { 0.0 };
    let width = (content + m.font * 1.8 + point).max(m.target * if matches!(face, Face::Text(_) | Face::GlyphText(..)) { 1.4 } else { 1.0 });
    let (rect, resp) = ui.allocate_exact_size(vec2(width, m.target), if enabled { Sense::click() } else { Sense::hover() });
    let plate_rect = visible(rect, m);
    let pressed = enabled && resp.is_pointer_button_down_on();
    let (top, bottom, text, emboss) = match (shape, pressed) {
        (Shape2::Primary, false) => (s.fill_top, s.fill_bottom, Color32::WHITE, rgba(0, 0, 0, 110)),
        (Shape2::Primary, true) => (s.fill_bottom, s.fill_top, Color32::WHITE, rgba(0, 0, 0, 110)),
        (_, true) => (s.pressed_top, s.pressed_bottom, s.control_text, s.control_emboss),
        _ => (s.control_top, s.control_bottom, s.control_text, s.control_emboss),
    };
    let radius = match shape {
        Shape2::Pill => plate_rect.height() / 2.0,
        _ => (plate_rect.height() / 6.0).ceil(),
    };
    let painter = ui.painter();
    let face_rect = if shape == Shape2::Back {
        back_plate(painter, plate_rect, point, radius, top, bottom, m)
    } else {
        plate(painter, plate_rect, radius, top, bottom, m)
    };
    let text = if enabled { text } else { text.gamma_multiply(0.4) };
    let label_rect = if shape == Shape2::Back { Rect::from_min_max(face_rect.min + vec2(point * 0.6, 0.0), face_rect.max) } else { face_rect };
    match face {
        Face::GlyphText(g, t) => {
            let gs = (face_rect.height() * 0.5).floor();
            let total = gs + m.font * 0.4 + text_width(ui, t, m.text_font());
            let left = label_rect.center().x - total / 2.0;
            let gb = Rect::from_min_size(pos2(left, label_rect.center().y - gs / 2.0), Vec2::splat(gs));
            paint_glyph(painter, g, gb, text);
            engraved(painter, pos2(gb.right() + m.font * 0.4, label_rect.center().y), Align2::LEFT_CENTER, t, m.text_font(), text, emboss);
        }
        _ => paint_face(ui, face, label_rect, text, emboss, m),
    }
    resp
}

/// The Back button's plate, pointed on the left; returns its face.
fn back_plate(painter: &egui::Painter, rect: Rect, point: f32, radius: f32, top: Color32, bottom: Color32, m: &Metrics) -> Rect {
    let s = &m.skin;
    let shape = |r: Rect| {
        let mut pts = vec![pos2(r.left(), r.center().y), pos2(r.left() + point, r.top())];
        let body = Rect::from_min_max(pos2(r.left() + point, r.top()), r.max);
        let rounded = round_rect_points(body, radius, [false, true, true, false]);
        // top-left corner, then the rounded right side, then bottom-left.
        pts.extend(rounded.into_iter().skip(1).take_while(|p| p.x > r.left() + point + 0.1 || p.y < r.bottom() - 0.1));
        pts.push(pos2(r.left() + point, r.bottom()));
        pts
    };
    painter.add(PathShape::convex_polygon(shape(rect.translate(vec2(0.0, 1.0))), s.control_emboss, Stroke::NONE));
    painter.add(PathShape::convex_polygon(shape(rect), s.control_border, Stroke::NONE));
    let face = rect.shrink(1.0);
    fill_gradient_polygon(painter, &shape(face), face, top, bottom);
    face
}

/// One segment of a [`segmented`] control.
#[derive(Clone, Copy)]
pub struct Segment<'a> {
    pub face: Face<'a>,
    pub enabled: bool,
}

impl<'a> Segment<'a> {
    pub fn text(t: &'a str) -> Self {
        Self { face: Face::Text(t), enabled: true }
    }
    pub fn glyph(g: Glyph) -> Self {
        Self { face: Face::Glyph(g), enabled: true }
    }
}

/// A row of joined glossy segments (`SegmentedControl`) `width` wide (0: as wide as its
/// segments); `selected` lights one. Returns the segment tapped.
pub fn segmented(ui: &mut Ui, m: &Metrics, id: egui::Id, width: f32, selected: Option<usize>, segments: &[Segment<'_>]) -> Option<usize> {
    let s = &m.skin;
    let natural: Vec<f32> = segments
        .iter()
        .map(|seg| match seg.face {
            Face::Text(t) => (text_width(ui, t, m.text_font()) + m.font * 2.4).max(m.target * 1.4),
            _ => m.target * 1.25,
        })
        .collect();
    let total: f32 = natural.iter().sum();
    let width = if width > 0.0 { width } else { total };
    let (rect, resp) = ui.allocate_exact_size(vec2(width, m.target), Sense::click());
    let plate_rect = visible(rect, m);
    let radius = (plate_rect.height() / 6.0).ceil();
    let painter = ui.painter().clone();
    let face = plate(&painter, plate_rect, radius, s.control_top, s.control_bottom, m);
    let k = if total > 0.0 { face.width() / total } else { 1.0 };
    let mut x = face.left();
    let rects: Vec<Rect> = natural
        .iter()
        .map(|w| {
            let r = Rect::from_min_max(pos2(x, face.top()), pos2(x + w * k, face.bottom()));
            x += w * k;
            r
        })
        .collect();
    let pointer = resp.interact_pointer_pos().or_else(|| resp.hover_pos());
    let pressed = resp.is_pointer_button_down_on().then_some(()).and(pointer).and_then(|p| rects.iter().position(|r| r.contains(p)));
    for (i, seg) in segments.iter().enumerate() {
        let r = rects[i];
        let on = selected == Some(i);
        if on || pressed == Some(i) {
            let clip = painter.with_clip_rect(r);
            let (t, b) = if on { (s.selected_top, s.selected_bottom) } else { (s.pressed_top, s.pressed_bottom) };
            gradient_rect(&clip, face, (radius - 1.0).max(0.0), t, b);
            clip.line_segment([r.left_top(), r.right_top()], Stroke::new(1.0, rgba(0, 0, 0, 60)));
        }
        if i > 0 {
            painter.line_segment([pos2(r.left() - 0.5, plate_rect.top()), pos2(r.left() - 0.5, plate_rect.bottom())], Stroke::new(1.0, s.control_border));
        }
        let (mut text, emboss) = if on { (s.selected_text, s.selected_emboss) } else { (s.control_text, s.control_emboss) };
        if !seg.enabled {
            text = text.gamma_multiply(0.35);
        }
        let _ = id;
        paint_face(ui, seg.face, r, text, emboss, m);
    }
    if resp.clicked()
        && let Some(p) = resp.interact_pointer_pos()
        && let Some(i) = rects.iter().position(|r| r.contains(p))
        && segments[i].enabled
    {
        return Some(i);
    }
    None
}

/// The page title engraved into a bar (`TitleView`), centred in `rect`, cut to fit.
pub fn title(ui: &Ui, m: &Metrics, rect: Rect, text: &str) {
    let s = &m.skin;
    let font = FontId::proportional(m.font * 1.25);
    let mut shown = text.to_owned();
    while !shown.is_empty() && text_width(ui, &shown, font.clone()) > rect.width() {
        shown.pop();
        while !shown.is_empty() && !shown.is_char_boundary(shown.len()) {
            shown.pop();
        }
        if shown.is_empty() {
            break;
        }
        let cut = format!("{}…", shown.trim_end());
        if text_width(ui, &cut, font.clone()) <= rect.width() {
            shown = cut;
            break;
        }
    }
    engraved(&ui.painter().with_clip_rect(rect), rect.center(), Align2::CENTER_CENTER, &shown, font, s.control_text, s.control_emboss);
}

/// A bar across `ui`'s top or bottom with three parts: `left` and `right` button rows and a
/// title between them. `ui` should be a full-width panel's.
pub fn bar_contents(ui: &mut Ui, m: &Metrics, top: bool, title_text: &str, left: impl FnOnce(&mut Ui), right: impl FnOnce(&mut Ui)) {
    let rect = ui.max_rect();
    paint_bar(ui.painter(), rect, m, top);
    let inner = rect.shrink2(vec2(m.font * 0.5, 1.0));
    let mut left_ui = ui.new_child(egui::UiBuilder::new().max_rect(inner).layout(egui::Layout::left_to_right(egui::Align::Center)));
    left_ui.spacing_mut().item_spacing.x = m.font * 0.3;
    left(&mut left_ui);
    let left_end = left_ui.min_rect().right();
    let mut right_ui = ui.new_child(egui::UiBuilder::new().max_rect(inner).layout(egui::Layout::right_to_left(egui::Align::Center)));
    right_ui.spacing_mut().item_spacing.x = m.font * 0.3;
    right(&mut right_ui);
    let right_start = if right_ui.min_rect().width() > 0.0 { right_ui.min_rect().left() } else { inner.right() };
    // Centred on the bar when it fits between the buttons, else between them.
    let half = (inner.center().x - left_end).min(right_start - inner.center().x) - m.font * 0.5;
    let title_rect = if half > m.target * 1.5 {
        Rect::from_center_size(inner.center(), vec2(half * 2.0, inner.height()))
    } else {
        Rect::from_min_max(pos2(left_end + m.font * 0.5, inner.top()), pos2(right_start - m.font * 0.5, inner.bottom()))
    };
    if title_rect.width() > m.font * 2.0 && !title_text.is_empty() {
        title(ui, m, title_rect, title_text);
    }
}

/// A full-width top bar panel (`MetalBar`, `B_MOBILE_TOP_BAR`).
pub fn top_bar(ui: &mut Ui, m: &Metrics, id: &str, title_text: &str, left: impl FnOnce(&mut Ui), right: impl FnOnce(&mut Ui)) {
    egui::Panel::top(id).exact_size(m.bar_height()).resizable(false).show_separator_line(false).frame(egui::Frame::NONE).show(ui, |ui| {
        bar_contents(ui, m, true, title_text, left, right);
    });
}

/// A full-width bottom bar panel (`MetalBar`, `B_MOBILE_BOTTOM_BAR`), `rows` targets tall.
pub fn bottom_bar<R>(ui: &mut Ui, m: &Metrics, id: &str, rows: f32, add: impl FnOnce(&mut Ui) -> R) -> R {
    egui::Panel::bottom(id)
        .exact_size(m.target * rows + 2.0)
        .resizable(false)
        .show_separator_line(false)
        .frame(egui::Frame::NONE)
        .show(ui, |ui| {
            paint_bar(ui.painter(), ui.max_rect(), m, false);
            add(ui)
        })
        .inner
}

/// A strip of touch-sized buttons that scrolls sideways under a finger when it is wider than
/// the space (finger drags arrive as scrolling).
pub fn scroll_strip<R>(ui: &mut Ui, id: &str, add: impl FnOnce(&mut Ui) -> R) -> R {
    egui::ScrollArea::horizontal()
        .id_salt(id)
        .scroll_bar_visibility(egui::scroll_area::ScrollBarVisibility::AlwaysHidden)
        .auto_shrink([false, true])
        .show(ui, |ui| ui.horizontal_centered(add).inner)
        .inner
}

/// A level slider with its label and value (`MetalSlider` without the speakers): a tap or a
/// press-drag moves the knob, and so does a finger sliding along it (touch scrolling sideways),
/// by its pixels. Returns whether the value changed.
#[allow(clippy::too_many_arguments)]
pub fn slider(ui: &mut Ui, m: &Metrics, label: &str, value: &mut f32, range: std::ops::RangeInclusive<f32>, text: &str, on_page: bool) -> Response {
    let s = &m.skin;
    let width = ui.available_width();
    let row = m.font * 1.7;
    let (rect, mut resp) = ui.allocate_exact_size(vec2(width, row + m.target), Sense::click_and_drag());
    let (lo, hi) = (*range.start(), *range.end());
    let painter = ui.painter();
    let (fg, fg2) = if on_page { (s.page_text, s.page_secondary) } else { (s.control_text, s.control_text.gamma_multiply(0.75)) };
    painter.text(pos2(rect.left() + m.font * 0.2, rect.top() + row / 2.0), Align2::LEFT_CENTER, label, m.text_font(), fg);
    painter.text(pos2(rect.right() - m.font * 0.2, rect.top() + row / 2.0), Align2::RIGHT_CENTER, text, m.text_font(), fg2);
    let knob = m.control * 0.8;
    let track_y = rect.top() + row + m.target / 2.0;
    let left = rect.left() + knob / 2.0;
    let right = rect.right() - knob / 2.0;
    let span = (right - left).max(1.0);
    let old = *value;
    if let Some(p) = resp.interact_pointer_pos()
        && (resp.dragged() || resp.clicked() || resp.is_pointer_button_down_on())
    {
        *value = lo + ((p.x - left) / span).clamp(0.0, 1.0) * (hi - lo);
    }
    // A finger sliding along the slider: touch scrolling, sideways (content moving right is a
    // positive delta), the knob following the finger.
    if resp.hovered() {
        let d = wheel_delta(ui);
        if d.x != 0.0 && d.x.abs() >= d.y.abs() {
            *value = (*value + d.x / span * (hi - lo)).clamp(lo, hi);
        }
    }
    let t = ((*value - lo) / (hi - lo).max(f32::EPSILON)).clamp(0.0, 1.0);
    let th = (m.font * 0.55).max(4.0);
    let track = Rect::from_min_max(pos2(left, track_y - th / 2.0), pos2(right, track_y + th / 2.0));
    gradient_rect(painter, track.expand(1.0), th / 2.0 + 1.0, s.control_border, s.control_border);
    gradient_rect(painter, track, th / 2.0, s.track_top, s.track_bottom);
    let filled = Rect::from_min_max(track.min, pos2(left + span * t, track.max.y));
    gradient_rect(painter, filled, th / 2.0, s.fill_top, s.fill_bottom);
    let kc = pos2(left + span * t, track_y);
    painter.circle_filled(kc + vec2(0.0, 1.5), knob / 2.0, rgba(0, 0, 0, 60));
    painter.circle_filled(kc, knob / 2.0, s.knob_border);
    let kr = Rect::from_center_size(kc, Vec2::splat(knob - 2.0));
    gradient_rect(painter, kr, knob / 2.0 - 1.0, s.knob_top, s.knob_bottom);
    if (*value - old).abs() > f32::EPSILON {
        resp.mark_changed();
    }
    resp
}

/// This frame's scrolling as it came (no smoothing): MobileShell's finger slides and touchpads,
/// in points; a wheel's lines.
pub fn wheel_delta(ui: &Ui) -> Vec2 {
    ui.input(|i| i.raw.events.iter().map(|e| if let egui::Event::MouseWheel { delta, .. } = e { *delta } else { Vec2::ZERO }).fold(Vec2::ZERO, |a, b| a + b))
}

/// The paper of a sheet or a side column (the kit's `DrawPage`).
pub fn paint_page(painter: &egui::Painter, rect: Rect, m: &Metrics, round_top: bool) {
    let s = &m.skin;
    if round_top {
        gradient_rect_top(painter, rect, m.font, s.page_top, s.page_bottom);
        painter.line_segment([rect.left_top() + vec2(m.font, 0.5), rect.right_top() + vec2(-m.font, 0.5)], Stroke::new(1.0, rgba(255, 255, 255, 140)));
    } else {
        gradient_rect(painter, rect, 0.0, s.page_top, s.page_bottom);
    }
}

/// Where a sheet shows: from the bottom (a phone) or as a column at the side (a tablet).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum SheetPlace {
    Bottom,
    Side,
}

/// A sheet panel with a title, a Done button and `add`'s contents on paper, scrolled when
/// taller than the sheet. Add it before the content panel. Returns false when Done was tapped.
pub fn sheet(ui: &mut Ui, m: &Metrics, id: &str, place: SheetPlace, title_text: &str, add: impl FnOnce(&mut Ui)) -> bool {
    sheet_with(ui, m, id, place, title_text, true, add)
}

/// A [`sheet`] whose contents lay themselves out in the whole body (`ui.max_rect()`), without
/// scrolling it (a panel that scrolls on its own).
pub fn sheet_fixed(ui: &mut Ui, m: &Metrics, id: &str, place: SheetPlace, title_text: &str, add: impl FnOnce(&mut Ui)) -> bool {
    sheet_with(ui, m, id, place, title_text, false, add)
}

fn sheet_with(ui: &mut Ui, m: &Metrics, id: &str, place: SheetPlace, title_text: &str, scroll: bool, add: impl FnOnce(&mut Ui)) -> bool {
    let full = ui.max_rect();
    let mut open = true;
    let contents = move |ui: &mut Ui, open: &mut bool, round: bool| {
        let rect = ui.max_rect();
        paint_page(ui.painter(), rect, m, round);
        let s = m.skin;
        let mut y = rect.top();
        if round {
            // The grabber.
            let g = Rect::from_center_size(pos2(rect.center().x, rect.top() + m.font * 0.6), vec2(m.font * 3.0, m.font * 0.35));
            ui.painter().rect_filled(g, CornerRadius::same((g.height() / 2.0) as u8), s.page_secondary.gamma_multiply(0.6));
            y += m.font * 0.6;
        }
        let head = Rect::from_min_max(pos2(rect.left() + m.font, y), pos2(rect.right() - m.font * 0.5, y + m.target));
        ui.painter().text(pos2(head.left(), head.center().y), Align2::LEFT_CENTER, title_text, m.title_font(), s.page_text);
        let mut done_ui = ui.new_child(egui::UiBuilder::new().max_rect(head).layout(egui::Layout::right_to_left(egui::Align::Center)));
        if button(&mut done_ui, m, Shape2::Primary, Face::Text("Done"), true).clicked() {
            *open = false;
        }
        let line_y = head.bottom() + 0.5;
        ui.painter().line_segment([pos2(rect.left(), line_y), pos2(rect.right(), line_y)], Stroke::new(1.0, s.page_secondary.gamma_multiply(0.4)));
        let body = Rect::from_min_max(pos2(rect.left(), head.bottom() + 1.0), rect.max);
        let inset = if scroll { vec2(m.font, m.font * 0.4) } else { vec2(1.0, 1.0) };
        let mut body_ui = ui.new_child(egui::UiBuilder::new().max_rect(body.shrink2(inset)).layout(egui::Layout::top_down(egui::Align::Min)));
        body_ui.set_clip_rect(body);
        if scroll {
            egui::ScrollArea::vertical().id_salt((id, "scroll")).auto_shrink([false, false]).show(&mut body_ui, |ui| {
                ui.visuals_mut().override_text_color = Some(s.page_text);
                add(ui);
                ui.add_space(m.font);
            });
        } else {
            add(&mut body_ui);
        }
    };
    match place {
        SheetPlace::Bottom => {
            let h = (full.height() * 0.45).clamp(m.target * 5.0, full.height() * 0.7);
            egui::Panel::bottom(id).exact_size(h).resizable(false).show_separator_line(false).frame(egui::Frame::NONE).show(ui, |ui| contents(ui, &mut open, true));
        }
        SheetPlace::Side => {
            let w = (m.target * 7.5).min(full.width() * 0.45);
            egui::Panel::right(id).exact_size(w).resizable(false).show_separator_line(false).frame(egui::Frame::NONE).show(ui, |ui| {
                let r = ui.max_rect();
                contents(ui, &mut open, false);
                ui.painter().line_segment([r.left_top() + vec2(0.5, 0.0), r.left_bottom() + vec2(0.5, 0.0)], Stroke::new(1.0, m.skin.bar_edge));
            });
        }
    }
    open
}

/// A section heading on a page (a grouped table's header).
pub fn section(ui: &mut Ui, m: &Metrics, text: &str) {
    ui.add_space(m.font * 0.6);
    let s = m.skin;
    ui.label(egui::RichText::new(text.to_uppercase()).font(m.small_font()).color(s.page_secondary));
    ui.add_space(m.font * 0.2);
}

/// A grouped table row on a page (`TableRow`): a title, an optional detail on the right, and a
/// chevron or a check mark. Returns its response (tap it).
pub fn row(ui: &mut Ui, m: &Metrics, title_text: &str, detail: &str, accessory: Option<Glyph>, selected: bool) -> Response {
    let s = m.skin;
    let width = ui.available_width();
    let (rect, resp) = ui.allocate_exact_size(vec2(width, m.target), Sense::click());
    let painter = ui.painter();
    let (bg, fg) = if resp.is_pointer_button_down_on() || selected {
        (s.fill_bottom, Color32::WHITE)
    } else if s.dark_page() {
        (rgba(255, 255, 255, 14), s.page_text)
    } else {
        (rgba(255, 255, 255, 235), s.page_text)
    };
    painter.rect_filled(rect, CornerRadius::same((m.font * 0.6) as u8), bg);
    painter.rect_stroke(rect, CornerRadius::same((m.font * 0.6) as u8), Stroke::new(1.0, s.page_secondary.gamma_multiply(0.35)), StrokeKind::Inside);
    let pad = m.font * 0.9;
    let mut right = rect.right() - pad;
    if let Some(g) = accessory {
        let b = Rect::from_center_size(pos2(right - m.font * 0.5, rect.center().y), Vec2::splat(m.font * 1.1));
        paint_glyph(painter, g, b, if selected { Color32::WHITE } else if g == Glyph::Check { s.fill_bottom } else { s.page_secondary });
        right = b.left() - m.font * 0.5;
    }
    if !detail.is_empty() {
        let r = painter.text(pos2(right, rect.center().y), Align2::RIGHT_CENTER, detail, m.text_font(), if selected { Color32::WHITE } else { s.page_secondary });
        right = r.left() - m.font * 0.5;
    }
    let clip = painter.with_clip_rect(Rect::from_min_max(rect.min, pos2(right, rect.bottom())));
    clip.text(pos2(rect.left() + pad, rect.center().y), Align2::LEFT_CENTER, title_text, m.text_font(), fg);
    ui.add_space(m.font * 0.15);
    resp
}

/// A round floating plate over a canvas with momentary glyph buttons (zoom out, fit, zoom in…);
/// returns the one tapped.
pub fn floating_buttons(ui: &mut Ui, m: &Metrics, at: Pos2, glyphs: &[Glyph]) -> Option<usize> {
    let s = m.skin;
    let size = vec2(m.target * glyphs.len() as f32, m.target);
    let rect = Rect::from_min_size(at - size, size);
    let painter = ui.painter();
    painter.rect_filled(rect.translate(vec2(0.0, 2.0)), CornerRadius::same((m.target / 2.0) as u8), rgba(0, 0, 0, 70));
    gradient_rect(painter, rect, m.target / 2.0, s.bar_top, s.bar_bottom);
    painter.rect_stroke(rect, CornerRadius::same((m.target / 2.0) as u8), Stroke::new(1.0, s.bar_edge), StrokeKind::Inside);
    let mut hit = None;
    for (i, g) in glyphs.iter().enumerate() {
        let r = Rect::from_min_size(rect.min + vec2(m.target * i as f32, 0.0), Vec2::splat(m.target));
        let resp = ui.interact(r, ui.scope_id().with(("float", i)), Sense::click());
        if resp.is_pointer_button_down_on() {
            ui.painter().circle_filled(r.center(), m.target * 0.4, rgba(255, 255, 255, 90));
        }
        let b = Rect::from_center_size(r.center(), Vec2::splat((m.target * 0.5).floor()));
        paint_glyph(ui.painter(), *g, b.translate(vec2(0.0, 1.0)), s.control_emboss);
        paint_glyph(ui.painter(), *g, b, s.control_text);
        if resp.clicked() {
            hit = Some(i);
        }
    }
    hit
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn host_colours_unpack_in_order() {
        let mut c = [0u32; 32];
        c[0] = 0x11223344;
        c[31] = 0xAABBCCFF;
        let s = Skin::from_host(&c);
        assert_eq!(s.bar_top, Color32::from_rgba_unmultiplied(0x11, 0x22, 0x33, 0x44));
        assert_eq!(s.display_active, Color32::from_rgb(0xAA, 0xBB, 0xCC));
    }

    #[test]
    fn phones_are_narrower_than_eighteen_targets() {
        let m = Metrics { target: 45.0, ..Metrics::default() };
        assert!(m.is_phone(720.0)); // a portrait phone
        assert!(!m.is_phone(810.0));
        assert!(!m.is_phone(1280.0)); // a landscape tablet
    }

    #[test]
    fn rounded_outlines_close_around_the_rectangle() {
        let r = Rect::from_min_size(pos2(10.0, 10.0), vec2(100.0, 40.0));
        let pts = round_rect_points(r, 8.0, [true; 4]);
        assert!(pts.iter().all(|p| r.expand(0.01).contains(*p)));
        let square = round_rect_points(r, 8.0, [true, true, false, false]);
        assert!(square.contains(&r.right_bottom()) && square.contains(&r.left_bottom()));
    }

    #[test]
    fn colours_mix_linearly() {
        assert_eq!(lerp_color(Color32::BLACK, Color32::WHITE, 0.5), Color32::from_gray(128));
    }
}
