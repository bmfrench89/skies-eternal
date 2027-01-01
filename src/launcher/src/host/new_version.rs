//! Whether a newer version is out (docs/launcher.md, "New versions"): asks GitHub once, from a thread of
//! its own, for the address its "latest release" page leads to, which ends in that release's version.
//! Nothing is downloaded, and the launcher never waits for the answer: none, or a strange one, is only
//! a line in the log.
//!
//! The system's own curl asks, so the game carries no TLS or certificates of its own. What is sent is the
//! page's address and a program name that is the same for everyone.

use crate::notes::{parse_release, Version};
use crate::screen::{RELEASES_URL, RELEASE_TAG_URL};
use std::io::Read;
use std::process::{Child, Command, Stdio};
use std::sync::mpsc::{channel, Receiver};
use std::sync::{Arc, Mutex, PoisonError};

/// Set by a test: "ask" asks GitHub in a run that otherwise would not (`Look::for_run`), and a version is
/// taken for GitHub's answer without asking.
const TEST: &str = "SKIES_NEWEST_VERSION";

/// The whole request's time limit, in seconds.
const LIMIT: &str = "10";

/// More than the address is ever long.
const LONGEST_ANSWER: u64 = 512;

/// Where the newest version's number comes from.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Look {
    Ask,
    Given(Version),
}

impl Look {
    /// None when this run doesn't look: a build with no version has nothing to compare, a game launcher
    /// (docs/launchers.md) brings new versions itself, a script's pages should not change with the day, and on
    /// the first run the player has not seen the switch yet.
    pub fn for_run(version: &str, scripted: bool, first_run: bool) -> Option<Look> {
        crate::notes::parse_version(version)?;
        let set = |name| std::env::var(name).ok().filter(|value| !value.is_empty());
        match set(TEST) {
            Some(value) if value == "ask" => Some(Look::Ask),
            Some(value) => parse_release(&value).map(Look::Given),
            None => (!scripted && !first_run && !under_game_launcher()).then_some(Look::Ask),
        }
    }

    pub fn start(self) -> Looking {
        self.start_at(RELEASES_URL, "=https")
    }

    fn start_at(self, url: &'static str, protocols: &'static str) -> Looking {
        let (tell, answer) = channel();
        let curl = Arc::new(Mutex::new(Curl::None));
        let looking = Looking { answer, curl: curl.clone() };
        // Starting a program can take a while too, so that is the thread's work as well. Nothing waits for the
        // thread. With none, no answer comes.
        let _ = std::thread::Builder::new().name("new version".into()).spawn(move || {
            let answer = match self {
                Look::Given(version) => Ok(version),
                Look::Ask => ask(url, protocols, LIMIT, &curl).and_then(|answer| read(&answer)),
            };
            let _ = tell.send(answer); // the launcher may be gone
        });
        looking
    }
}

/// A game launcher started the game (docs/launchers.md).
pub fn under_game_launcher() -> bool {
    std::env::var_os("RECOMPLAUNCHER_DATA").is_some_and(|folder| !folder.is_empty())
}

/// The program asking.
enum Curl {
    /// Not started yet, or done.
    None,
    Running(Child),
    /// The launcher is gone: it is to stop.
    Unwanted,
}

/// A look on its way. Dropped, it stops curl, which on Windows holds the log open as the game's child and
/// would keep a game started again from renaming it.
pub struct Looking {
    answer: Receiver<Result<Version, String>>,
    curl: Arc<Mutex<Curl>>,
}

impl Looking {
    /// The answer, or why there is none: once, when it is there.
    pub fn take(&self) -> Option<Result<Version, String>> {
        self.answer.try_recv().ok()
    }
}

impl Drop for Looking {
    fn drop(&mut self) {
        let mut curl = self.curl.lock().unwrap_or_else(PoisonError::into_inner);
        if let Curl::Running(child) = &mut *curl {
            let _ = child.kill(); // it may have ended by itself
        }
        *curl = Curl::Unwanted;
    }
}

/// curl, where the system keeps it. By its whole path where there is one place, so nothing of the same name
/// is run instead.
fn curl() -> Command {
    #[cfg(windows)]
    {
        let windows = std::env::var_os("SystemRoot").unwrap_or_else(|| r"C:\Windows".into());
        let mut command = Command::new(std::path::Path::new(&windows).join(r"System32\curl.exe"));
        const CREATE_NO_WINDOW: u32 = 0x0800_0000;
        std::os::windows::process::CommandExt::creation_flags(&mut command, CREATE_NO_WINDOW);
        command
    }
    #[cfg(target_os = "macos")]
    {
        Command::new("/usr/bin/curl")
    }
    #[cfg(not(any(windows, target_os = "macos")))]
    {
        let mut command = Command::new("curl");
        // Steam's own libraries and overlay are for the game: the system's curl may not start with them.
        command.env_remove("LD_LIBRARY_PATH").env_remove("LD_PRELOAD");
        command
    }
}

/// The address the page at `url` leads to, which is not followed; empty when it leads nowhere.
fn ask(url: &str, protocols: &str, limit: &str, running: &Mutex<Curl>) -> Result<Vec<u8>, String> {
    let mut command = curl();
    command.args(["--disable"]); // first: no .curlrc, which could add to what is sent
    command.args(["--silent", "--head", "--proto", protocols, "--max-time", limit]);
    command.args(["--user-agent", "skies-eternal"]);
    command.args(["--output", if cfg!(windows) { "NUL" } else { "/dev/null" }, "--write-out", "%{redirect_url}"]);
    command.args(["--url", url]);
    command.stdin(Stdio::null()).stdout(Stdio::piped()).stderr(Stdio::null());
    let mut child = command.spawn().map_err(|why| format!("curl did not start: {why}"))?;
    let output = child.stdout.take();
    {
        // Not locked while it started, which the launcher would wait for as it leaves.
        let mut running = running.lock().unwrap_or_else(PoisonError::into_inner);
        if matches!(*running, Curl::Unwanted) {
            let _ = child.kill();
        }
        *running = Curl::Running(child);
    }
    let mut answer = Vec::new();
    if let Some(output) = output {
        let _ = output.take(LONGEST_ANSWER).read_to_end(&mut answer); // what is missing makes it no version
    }
    // Its output has ended, so it is exiting.
    let ended = match std::mem::replace(&mut *running.lock().unwrap_or_else(PoisonError::into_inner), Curl::None) {
        Curl::Running(mut child) => child.wait(),
        _ => return Err("the launcher is gone".into()),
    };
    match ended {
        Ok(status) if !status.success() => Err(format!("no answer (curl: {status})")),
        // How it ended can't be known where the parent ignores its children's ends; what it said still counts.
        _ => Ok(answer),
    }
}

/// The version in the address of one of our own releases. Anything else is no answer.
fn read(answer: &[u8]) -> Result<Version, String> {
    let tag = std::str::from_utf8(answer).ok().and_then(|address| address.strip_prefix(RELEASE_TAG_URL));
    tag.and_then(parse_release).ok_or_else(|| "the answer names no release".into())
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::io::Write;
    use std::net::{TcpListener, TcpStream};
    use std::time::{Duration, Instant};

    fn version(major: u32, minor: u32, patch: u32) -> Version {
        Version { major, minor, patch }
    }

    fn ask_at(url: &str, protocols: &str, limit: &str) -> Result<Vec<u8>, String> {
        ask(url, protocols, limit, &Mutex::new(Curl::None))
    }

    /// A web server for one request: what `ask` made of its answer, and what it was sent.
    fn served(answer: &'static str) -> (Result<Vec<u8>, String>, String) {
        let server = TcpListener::bind("127.0.0.1:0").unwrap();
        let address = server.local_addr().unwrap();
        let url = format!("http://{address}/releases/latest");
        let serving = std::thread::spawn(move || {
            let (mut caller, _) = server.accept().unwrap();
            let mut asked = Vec::new();
            let mut part = [0; 1024];
            while !asked.ends_with(b"\r\n\r\n") {
                let size = caller.read(&mut part).unwrap();
                assert!(size > 0, "it hung up");
                asked.extend(&part[..size]);
            }
            let _ = caller.write_all(answer.as_bytes());
            String::from_utf8(asked).unwrap()
        });
        let got = ask_at(&url, "=http", "5");
        // If curl never called (there is none), this does, and the server fails instead of waiting on.
        drop(TcpStream::connect(address));
        (got, serving.join().unwrap())
    }

    #[test]
    fn a_release_s_address_gives_its_version() {
        let (got, asked) = served(
            "HTTP/1.1 302 Found\r\nLocation: https://github.com/itsendymion/skies-eternal/releases/tag/v2.4.1\r\n\
             Set-Cookie: who=you\r\nContent-Length: 0\r\n\r\n",
        );
        assert_eq!(read(&got.unwrap()), Ok(version(2, 4, 1)));
        // Everything that is sent: nothing of the player, their system or their version.
        let lines: Vec<&str> = asked.trim_end().split("\r\n").collect();
        assert_eq!(lines[0], "HEAD /releases/latest HTTP/1.1");
        assert!(lines[1].starts_with("Host: 127.0.0.1:"), "{asked}");
        assert_eq!(lines[2..], ["User-Agent: skies-eternal", "Accept: */*"]);
    }

    #[test]
    fn an_answer_that_leads_nowhere_is_none() {
        for answer in [
            "HTTP/1.1 429 Too Many Requests\r\nRetry-After: 60\r\nContent-Length: 0\r\n\r\n",
            "HTTP/1.1 200 OK\r\nContent-Length: 0\r\n\r\n",
            "HTTP/1.1 500 Oh no\r\nContent-Length: 0\r\n\r\n",
        ] {
            assert!(read(&served(answer).0.unwrap()).is_err(), "{answer}");
        }
        assert!(served("what?\r\n\r\n").0.is_err());
        assert!(served("").0.is_err());
    }

    #[test]
    fn no_connection_and_a_slow_one_end() {
        let closed = TcpListener::bind("127.0.0.1:0").unwrap().local_addr().unwrap();
        assert!(ask_at(&format!("http://{closed}/"), "=http", "5").is_err());
        // It takes the call and never says a word.
        let silent = TcpListener::bind("127.0.0.1:0").unwrap();
        let start = Instant::now();
        assert!(ask_at(&format!("http://{}/", silent.local_addr().unwrap()), "=http", "1").is_err());
        assert!(start.elapsed() < Duration::from_secs(4), "{:?}", start.elapsed());
    }

    #[test]
    fn only_https_is_asked() {
        let server = TcpListener::bind("127.0.0.1:0").unwrap();
        assert!(ask_at(&format!("http://{}/", server.local_addr().unwrap()), "=https", "5").is_err());
        assert!(RELEASES_URL.starts_with("https://") && RELEASE_TAG_URL.starts_with("https://"));
    }

    #[test]
    fn only_our_own_releases_count() {
        let ours = |tag: &str| read(format!("{RELEASE_TAG_URL}{tag}").as_bytes());
        assert_eq!(ours("v2.5.0"), Ok(version(2, 5, 0)));
        assert_eq!(ours("v3.0"), Ok(version(3, 0, 0)));
        for tag in [
            "", "v", "latest", "v2.5.0-rc1", "v2.5.0/../../evil", "v2.5.0\n", "v2.5.0 ", "v2..0", "v2.5.0.1",
            "v99999999999.0.0", "v-1.0.0", "v2.5.0%0a", "v\u{0662}.5.0",
        ] {
            assert!(ours(tag).is_err(), "{tag:?}");
        }
        for address in [
            "",
            "https://github.com/itsendymion/skies-eternal/releases",
            "https://github.com/someone/skies-eternal/releases/tag/v9.0.0",
            "https://github.com.evil.example/itsendymion/skies-eternal/releases/tag/v9.0.0",
            "http://github.com/itsendymion/skies-eternal/releases/tag/v9.0.0",
        ] {
            assert!(read(address.as_bytes()).is_err(), "{address}");
        }
        assert!(read(b"\xff\xfe").is_err());
    }

    #[test]
    fn a_given_version_is_the_answer() {
        let looking = Look::Given(version(9, 1, 0)).start();
        assert_eq!(looking.answer.recv(), Ok(Ok(version(9, 1, 0))));
        assert_eq!(looking.take(), None);
    }

    #[test]
    fn leaving_stops_the_asking() {
        let silent = TcpListener::bind("127.0.0.1:0").unwrap();
        let url = format!("http://{}/", silent.local_addr().unwrap()).leak();
        let looking = Look::Ask.start_at(url, "=http");
        let (mut caller, _) = silent.accept().unwrap();
        let start = Instant::now();
        drop(looking);
        // curl's end closes the call, long before its own limit.
        let _ = caller.read_to_end(&mut Vec::new());
        assert!(start.elapsed() < Duration::from_secs(4), "{:?}", start.elapsed());
    }
}
