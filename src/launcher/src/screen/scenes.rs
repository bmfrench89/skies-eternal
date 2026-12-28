//! The Cutscenes deck: the story's scenes to watch again (docs/cutscene-viewer.md).

use super::look::{Look, CREAM, DIM};
use super::Screen;
use crate::imgui::at;
use crate::options::SHOW_ALL_SCENES;
use crate::scenes::Scene;

/// `ready`: the settings can sail.
pub fn scenes_section(look: &Look, screen: &mut Screen, width: f32, ready: bool) {
    let all = screen.settings.values.get(SHOW_ALL_SCENES.as_bytes()).is_some_and(|value| value == b"on");
    let pressed = look.switch("##all_scenes", all);
    look.mark("set", SHOW_ALL_SCENES);
    if pressed {
        screen.settings.set(SHOW_ALL_SCENES, if all { "off" } else { "on" });
    }
    let right = look.ui.local_cursor().x + width;
    look.beside(12.0);
    let room = right - look.ui.local_cursor().x;
    look.paragraph(look.fonts.body, CREAM, room, "Show scenes my saves haven't reached (spoilers)");
    look.gap(10.0);
    let can_watch = ready && screen.sail_time.is_none();
    for (i, scene) in screen.scenes.iter().enumerate() {
        if look.ui.with_index(i, || scene_row(look, scene, all || scene.reached, can_watch, width)) {
            screen.scene = Some(scene.id);
            screen.sail_time = Some(screen.time);
        }
    }
}

/// Whether Watch was pressed.
fn scene_row(look: &Look, scene: &Scene, known: bool, can_watch: bool, width: f32) -> bool {
    let (ui, u) = (look.ui, look.u);
    let p = ui.local_cursor();
    let (title, about) = match known {
        true => (scene.title, scene.about),
        false => ("Not reached yet", "It opens once a save of yours has seen it."),
    };
    look.font_text(look.fonts.heading, if known { CREAM } else { DIM }, title);
    look.paragraph(look.fonts.body, DIM, width - u.px(110.0), about);
    let end = ui.local_cursor().y;
    let mut watch = false;
    if known {
        ui.set_local_cursor(at(p.x + width - u.px(90.0), p.y + u.px(4.0)));
        watch = ui.disabled_if(!can_watch, || {
            let pressed = look.small_button("Watch");
            look.mark("watch", scene.id);
            pressed
        });
    }
    ui.set_local_cursor(at(p.x, end.max(p.y + u.px(48.0)) + u.px(10.0)));
    ui.dummy(at(0.0, 0.0)); // ImGui wants an item after a cursor that was set
    watch
}
