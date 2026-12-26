# Update policy

How new versions of the patchers are published. The owner of the project set this on December 26, 2026, starting with version 0.5.0.

## Rules

- **At most one release a night.** Nothing goes up during the day. A night with nothing ready has no release.
- **Every release is new.** It gets its own number and its own page. Published releases are not changed again: no new files, no new text, no moved tags.
- **Only confirmed fixes.** What has not been seen working in the game stays out.

## Version numbers

One number covers the whole project, not a single game.

| Number | Meaning | Example |
| --- | --- | --- |
| Last | Nightly fixes | 0.5.1, 0.5.2 |
| Middle | A milestone, such as a new game or a finished cutscene pass | 0.6.0 |
| 1.0 | Every game meets the four goals of the [polish pass](POLISH-PASS.md) and was played from start to finish | 1.0.0 |

## When a fix is ready

- [ ] The owner saw it work in the game, with the exact file that will be published.
- [ ] It has no hotkeys and no test wording in its window, name or file details.
- [ ] Its tests outside the game pass.
- [ ] The [checksums](CHECKSUMS.md), the README and the game's page are up to date.

Version 0.5.0 still has a few files with "test" or "Experimental" in the window. They stay until the next version of each is ready.

## What each release contains

- All patchers, one per game, also those that did not change. That keeps the download links in the README working.
- A short list of what is new, and the known issues.
- The source code at that point.

## If a release is bad

- **As a user:** close the game and undo the mod with **Restore original** or **Remove mod**. Then get the older patcher from the [list of releases](https://github.com/michael31655/COD-Ultrawide/releases) and install it.
- **As the owner:** publish a new release with the next number and the last good file for that game, and say so in its notes. The bad release stays, so nothing is hidden. This is the one case that does not have to wait for the night.
