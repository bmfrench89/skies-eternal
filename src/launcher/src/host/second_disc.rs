//! Importing the European or Japanese disc (docs/language.md, "Importing a disc").

use super::job::{Ended, Job, Shared};
use super::system::{self, DiscId, DiscImported};
use crate::paths::to_path;

/// Imports the image at `disc` (a path or a content:// address) into `folder`, made if missing.
/// Does nothing while one runs.
pub fn start(job: &mut Job, id: DiscId, disc: Vec<u8>, folder: Vec<u8>) {
    job.start(move |shared| import(shared, id, &disc, &folder));
}

fn import(shared: &Shared, id: DiscId, disc: &[u8], folder: &[u8]) -> Ended {
    let to = [folder, b"/", &system::disc_import_name(id)].concat();
    let _ = std::fs::create_dir_all(to_path(folder)); // a failure shows as the file's
    let progress = |part: f32| {
        shared.show(|state| {
            state.total = 1000;
            state.done = (part * 1000.0) as u32;
        });
        !shared.is_cancelled()
    };
    match system::import_disc(id, disc, &to, progress) {
        DiscImported::Made { files, bytes } => Ended::Done {
            path: to,
            message: format!(
                "Imported and checked: {files} files, {:.0} MB. The game no longer reads the original image, so you \
                 can move it off this device. Keep a copy: a later version may need to import again.",
                bytes as f64 / 1e6
            ),
        },
        DiscImported::Cancelled => Ended::Cancelled,
        DiscImported::Failed(why) => Ended::Failed(why),
    }
}
