# COD Ultrawide — maintainer handoff

Start with [README.md](README.md). Build two independent, single-file Windows x64 patchers with [build.ps1](build.ps1). The project uses the .NET Framework C# compiler and Windows Forms. Neither patcher requires the other EXE.

## World at War test build

- Compile [MW2-Ultrawide.cs](MW2-Ultrawide.cs) and [WaW-Ultrawide.cs](WaW-Ultrawide.cs) together with `/define:WAW`. The first file supplies the common presets and UI. The second supplies a separate game implementation. The MW2 build omits the define and WaW source. Keep executable selection at compile time.
- The WaW tool only targets a sibling `CoDWaW.exe` and creates `CoDWaW.exe.ultrawide.bak` on first apply. It defaults to 32:9 and does not read local player profiles. Never fall back to scanning another folder, patch multiplayer or ship a game file.
- This is an unverified heuristic. It expects a 32-bit x86 PE, a game identifier, an aspect setting and a single aligned 16:9 float in non-executable initialized data with 4:3 and 16:10 within 512 bytes. These assumptions may reject genuine versions or permit a false match. There is no known-good WaW hash or verified file offset. Never reuse the MW2 offset.
- The current file must match the backup after normalizing the candidate. Every output is generated from the backup and checked before and after replacement. A backup proves consistency only. It does not prove the original file is genuine.
- Run `pwsh -NoProfile -File .\test-waw.ps1` to test a fresh build or add `-UseRelease` for the repository EXE. All 24 synthetic checks passed, including malformed files, ambiguity, switching, unrelated constants, backup corruption and restoration. A separate GUI smoke test applied 3440 × 1440, switched to 5120 × 1440 and restored the simulated file using the buttons.
- **Next milestone** — with permission and a locally supplied clean game file, verify the layout, determine the exact build, size, hash and renderer offset, add a tested build profile and compare in-game views. Keep the experimental label until that work is complete. Never upload the game file.

## Release procedure

Use the public repository [michael31655/COD-Ultrawide](https://github.com/michael31655/COD-Ultrawide). Keep one EXE per game and attach every current patcher to each release. Keep asset names stable for the README links. The original v1.0.0 tag identifies the initial MW2 commit. The experimental WaW addition is a later commit on main. Link that source commit in the edited release notes without moving the tag.

1. Run the relevant tests in separate PowerShell 7 sessions. Check the UI and update this document. For a new game, update the build, the asset list in `release.ps1`, README, tests and ignore rules together.
2. Run `.\release.ps1` for local preparation. It builds and checks both outputs, prints hashes and does not publish by default. Copy tested, changed EXEs into the repository root before committing. Recompilation can change the PE timestamp and .NET module ID.
3. For an authorized **new** release only, use a clean checkout of remote main and authenticated GitHub CLI. Run `.\release.ps1 -Publish -Tag vX.Y.Z` with an unused numeric tag. This builds and attaches both fresh binaries. Manual GitHub releases still require selecting both assets. Check published asset names and SHA-256 digests. Keep original tags intact when editing a release.
4. Do not publish game files, private paths or the retired MW2 prototype. Keep release and README warnings accurate.

## Modern Warfare 2

The original goal was a usable 5120 × 1440 display in MW2 (2009) single-player. The game was already rendering at that resolution with `r_aspectRatio` on `auto`, but the engine selected the 16:9 constant. A generic widescreen utility had failed. The first local prototype applied 32:9 to a fixed installation path. It is retired and deliberately excluded from Git.

The current tool is portable. It offers five presets, shows the installed state, previews the proportions and restores the original. Preserve the requirement that **only the copy of iw4sp.exe beside the patcher can be changed**. Opening the menu must never modify the game.

The last inspected installation had the legacy 32:9 patch and an intact original backup. The new version recognizes both. Recheck local state before making changes. We have verified the file operations and menu behavior. We have no confirmed visual gameplay test yet.

### MW2 build and tests

1. Use a fresh PowerShell 7 session on 64-bit Windows with .NET Framework 4.x. Run `.\build.ps1`. The compiler is under `%WINDIR%\Microsoft.NET\Framework64\v4.0.30319`. The build uses UTF-8 input, optimization, x64 and a Windows GUI entry point.
2. Close MW2. Run `.\test.ps1 -OriginalFile 'C:\path\to\iw4sp.exe.original-25374375.bak'`. An unmodified `iw4sp.exe` also works. This rebuilds, verifies the supplied file, copies it to a temporary directory and exercises the real patcher methods. The supplied file is never written. Use a new shell for a second run because the test loads an assembly by name.
3. Confirm all 16 checks pass. For UI edits, put a copy of the original named `iw4sp.exe` beside a test build in a separate folder. Verify missing-file behavior, apply, switch between two 21:9 options, restore, and restart. Inspect the preview and labels at normal and high DPI.
4. The build leaves the repository root executables unchanged. After testing a release, copy the tested binary from `bin` to the root and refresh the screenshot if the interface changed. Review tracked files before publishing. Never include a game executable, backup, local configuration, save, log or personal path.

### MW2 code map

| Symbol | Behavior and maintenance notes |
| --- | --- |
| `Preset`, `Game.Choices` | Labels are display families. The stored value is the single-precision width divided by height. Only combine resolutions with identical proportions. |
| `Game.Preferred()` | Reads local `players/config.cfg` for `r_mode` when unpatched. Falls back to the last preset, currently 32:9. Keep that ordering or update the fallback and tests. |
| `Game.Detect()` | Returns -1 for stock or a zero-based preset index. Validates the recognized ratio, resets it to 16:9 in memory and checks the full original hash. Unknown changes fail closed. |
| `Game.Change(expected, selection)` | Requires the game to be closed and the detected state to match. Selection -1 restores. Generates every output from a verified backup, checks a same-directory temporary file, calls `File.Replace` and verifies the result. |
| `MenuWindow` | Uses -2 for an incompatible or missing game. `LoadState` updates the installed status, `RefreshButtons` gates actions, `DrawPreview` draws a 16:9 center and wider sides, and `RunChange` handles button clicks. |

### Verified MW2 Steam build

| Property | Value |
| --- | --- |
| Game | Steam app 10180, build 25374375, Windows x64 single-player |
| Executable size | 4,480,056 bytes |
| Original SHA-256 | `2F8C9CFDA1B8C0FB308FD9719577154E8222FC7654F5E8F1BF54579BCA69D805` |
| 32:9 SHA-256 | `B541A95A469C727173C8F7BFAF3ED6AD630D6650D33EB5EF9429ADA14C0BA7E6` |
| Renderer constant | File offset `0x384088`, four-byte little-endian float |
| Stock → 32:9 | `39 8E E3 3F` → `39 8E 63 40` |
| Original backup | `iw4sp.exe.original-25374375.bak` |

Two copies of the original float exist. Inspection of the aspect selector identified a reference to `0x384088` alongside the 4:3 and 16:10 branches. Leave the numeric table at `0x3661D0` untouched. A global byte replacement would change both. The signature becomes invalid when the game binary changes. Restoration was verified against the complete original hash.

### MW2 verification record and next work

- The automated suite checks folder isolation with a decoy working directory, config preferences, all five exact outputs, backup preservation, the legacy hash, stale state rejection, restoration, backup corruption and unknown modifications.
- Earlier menu tests used disposable copies and exercised Apply at 3440 × 1440, switching to 5120 × 1440 and restoring. Missing-file and already-applied states were inspected. A missing backup on a patched copy was also tested separately.
- Next, validate a reproducible in-game viewpoint at 5120 × 1440 against a 16:9 baseline. Compare object proportions, peripheral view, aiming, menus, HUD and cutscenes. Record observations separately from file-level tests. Close the game after a test.
- When adding a preset, retain recognition of existing installed values and update the independent ratios and index expectations in `test.ps1`. The two 21:9 modes reduce to 64:27 and 43:18.
- If Steam updates the executable, work on a clean copy. Verify the new build, size, hash and renderer reference independently. Use separate backup names and test fixtures for each supported build. Keep rejection of unknown files and preserve old restore support.
