# 0066: The launcher says when a newer version is out

Status: accepted (Endymion, 2027-01-01). Replaces his choice of 2026-12-13 that the launcher never goes
online.

**Decision.** On Windows, the Mac and Linux, the launcher asks GitHub for the newest release's version as
it opens, and shows a notice with a button to the release page when this build is older
([launcher.md](../launcher.md#new-versions)).

1. **A notice, not an updater.** It downloads and installs nothing, so a wrong or forged answer can at most
   show a wrong number. The button's address is built in.
2. **Nothing of the player is sent**, and a switch in What's new turns it off. Nothing is asked before the first Set Sail,
   so that a new player can find the switch first.
3. **The system's curl asks**, rather than a TLS library in the game: no new dependency, licence or set of
   certificates to keep current. A system without curl has no notice.
4. **The release page's redirect is read**, not GitHub's API: no JSON to parse, no notes by someone else to
   draw, and not the API's hourly limit.
5. **Android has none of it** and keeps having no network permission. The Flatpak gets `--share=network`
   (Endymion, 2027-01-01): installed from a file, it has no other way to hear of a new version.
