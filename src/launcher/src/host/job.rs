//! An import running on a thread of its own, and dcaudio running for it.

use super::system::show;
use crate::paths::to_path;
use crate::screen::{DiscImport, Phase};
use std::io::{BufRead, BufReader};
use std::process::{Child, Command, ExitStatus, Stdio};
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::{Arc, Mutex, MutexGuard, PoisonError};
use std::thread::JoinHandle;
use std::time::Instant;

/// How an import ended.
pub enum Ended {
    /// What it made is at `path`; `message` says so to the player.
    Done {
        path: Vec<u8>,
        message: String,
    },
    Cancelled,
    Failed(String),
}

fn lock<T>(mutex: &Mutex<T>) -> MutexGuard<'_, T> {
    mutex.lock().unwrap_or_else(PoisonError::into_inner)
}

/// What the import's thread and the launcher's share.
#[derive(Default)]
pub struct Shared {
    state: Mutex<DiscImport>,
    /// Where a finished import is, until `Job::take_finished`.
    made: Mutex<Option<Vec<u8>>>,
    cancelled: AtomicBool,
    /// The program running for it. `cancel` sets `cancelled` before it looks here, and `run` looks
    /// at `cancelled` with this locked, so none is started that isn't stopped.
    child: Mutex<Option<Child>>,
}

impl Shared {
    pub fn cancelled(&self) -> &AtomicBool {
        &self.cancelled
    }
    pub fn is_cancelled(&self) -> bool {
        self.cancelled.load(Ordering::SeqCst)
    }

    /// Changes what the screen shows of it.
    pub fn show(&self, change: impl FnOnce(&mut DiscImport)) {
        change(&mut lock(&self.state));
    }

    /// Runs a program, giving `line` each line it prints, on its output or its errors, without its
    /// end. Why it did not start, or how it ended.
    pub fn run(&self, program: &[u8], args: &[Vec<u8>], line: &mut dyn FnMut(&[u8])) -> Result<ExitStatus, String> {
        let could_not = |why: std::io::Error| format!("could not start {}: {why}", show(program));
        let (reader, writer) = std::io::pipe().map_err(could_not)?;
        let mut command = Command::new(to_path(program));
        command.args(args.iter().map(|arg| to_path(arg))).stdin(Stdio::null());
        command.stdout(writer.try_clone().map_err(could_not)?).stderr(writer);
        #[cfg(windows)]
        {
            const CREATE_NO_WINDOW: u32 = 0x0800_0000;
            const BELOW_NORMAL_PRIORITY_CLASS: u32 = 0x4000;
            std::os::windows::process::CommandExt::creation_flags(
                &mut command,
                CREATE_NO_WINDOW | BELOW_NORMAL_PRIORITY_CLASS,
            );
        }
        {
            let mut child = lock(&self.child);
            if self.is_cancelled() {
                return Err("cancelled".into());
            }
            *child = Some(command.spawn().map_err(could_not)?);
        }
        drop(command); // it holds the pipe's writing end, which would never close
        let mut reader = BufReader::new(reader);
        let mut text = Vec::new();
        while reader.read_until(b'\n', &mut text).is_ok_and(|size| size > 0) {
            if let Some(whole) = text.strip_suffix(b"\n") {
                line(whole.strip_suffix(b"\r").unwrap_or(whole));
            }
            text.clear();
        }
        // Its output has ended, so it is exiting.
        match lock(&self.child).take() {
            Some(mut child) => child.wait().map_err(could_not),
            None => Err("the importer is gone".into()),
        }
    }
}

/// One import: none, running, or how the last one ended.
#[derive(Default)]
pub struct Job {
    shared: Arc<Shared>,
    started: Option<Instant>,
    thread: Option<JoinHandle<()>>,
}

impl Job {
    /// Runs `work` on a thread. Does nothing while one runs.
    pub fn start(&mut self, work: impl FnOnce(&Shared) -> Ended + Send + 'static) {
        if self.is_running() {
            return;
        }
        self.join();
        self.shared = Arc::default();
        self.shared.show(|state| state.phase = Phase::Running);
        self.started = Some(Instant::now());
        let shared = self.shared.clone();
        self.thread = Some(std::thread::spawn(move || {
            let (phase, message) = match work(&shared) {
                Ended::Done { path, message } => {
                    *lock(&shared.made) = Some(path);
                    (Phase::Done, message)
                }
                Ended::Cancelled => (Phase::Idle, "Import cancelled.".into()),
                // What cancelling cuts short may call it a failure.
                Ended::Failed(_) if shared.is_cancelled() => (Phase::Idle, "Import cancelled.".into()),
                Ended::Failed(why) => (Phase::Failed, why),
            };
            shared.show(|state| {
                state.phase = phase;
                state.message = message;
            });
        }));
    }

    /// Says why one can't start.
    pub fn refuse(&mut self, why: &str) {
        if !self.is_running() {
            self.shared = Arc::default();
            self.shared.show(|state| {
                state.phase = Phase::Failed;
                state.message = why.into();
            });
        }
    }

    pub fn is_running(&self) -> bool {
        lock(&self.shared.state).phase == Phase::Running
    }

    pub fn cancel(&self) {
        if self.is_running() {
            self.shared.cancelled.store(true, Ordering::SeqCst);
            if let Some(child) = &mut *lock(&self.shared.child) {
                let _ = child.kill(); // it may have ended by itself
            }
        }
    }

    pub fn state(&self) -> DiscImport {
        let mut state = lock(&self.shared.state).clone();
        if state.phase == Phase::Running {
            state.seconds = self.started.map_or(0.0, |started| started.elapsed().as_secs_f64());
        }
        state
    }

    /// Where what it made is: once, after it finished.
    pub fn take_finished(&self) -> Option<Vec<u8>> {
        lock(&self.shared.made).take()
    }

    /// Waits for it to end.
    pub fn join(&mut self) {
        if let Some(thread) = self.thread.take() {
            let _ = thread.join();
        }
    }
}

impl Drop for Job {
    fn drop(&mut self) {
        self.cancel();
        self.join();
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[cfg(unix)]
    fn shell(script: &str) -> Vec<Vec<u8>> {
        vec![b"-c".into(), script.into()]
    }

    #[cfg(unix)]
    #[test]
    fn a_program_gives_its_lines_and_status() {
        let mut lines = Vec::new();
        let script = shell("echo one; echo two >&2; printf 'three\\r\\nunended'; exit 3");
        let status = Shared::default().run(b"/bin/sh", &script, &mut |line| lines.push(show(line).into_owned()));
        assert_eq!(status.unwrap().code(), Some(3));
        assert_eq!(lines, ["one", "two", "three"]);
    }

    #[test]
    fn a_missing_program_says_so() {
        let why = Shared::default().run(b"/nowhere/dcaudio", &[], &mut |_| ()).unwrap_err();
        assert!(why.starts_with("could not start /nowhere/dcaudio: "), "{why}");
    }

    #[cfg(unix)]
    #[test]
    fn cancelling_stops_the_program() {
        let mut job = Job::default();
        let (told, tell) = std::sync::mpsc::channel();
        job.start(move |shared| {
            let script = shell("echo up; exec sleep 60");
            match shared.run(b"/bin/sh", &script, &mut |_| told.send(()).unwrap()) {
                Ok(status) if status.success() => Ended::Done { path: Vec::new(), message: String::new() },
                _ => Ended::Failed("stopped".into()),
            }
        });
        tell.recv().unwrap();
        assert_eq!(job.state().phase, Phase::Running);
        job.cancel();
        job.join();
        let state = job.state();
        assert_eq!((state.phase, state.message.as_str()), (Phase::Idle, "Import cancelled."));
        assert_eq!(job.take_finished(), None);
    }

    #[test]
    fn a_finished_job_hands_over_once() {
        let mut job = Job::default();
        job.start(|_| Ended::Done { path: b"/there".into(), message: "aboard".into() });
        job.join();
        assert_eq!(job.state().phase, Phase::Done);
        assert_eq!(job.take_finished().as_deref(), Some(&b"/there"[..]));
        assert_eq!(job.take_finished(), None);
    }
}
