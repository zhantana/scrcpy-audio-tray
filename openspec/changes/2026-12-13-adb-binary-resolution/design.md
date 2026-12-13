# Design: deterministic ADB binary resolution

## Candidate order

1. User-configured absolute executable path.
2. ANDROID_SDK_ROOT/platform-tools/adb.exe.
3. ANDROID_HOME/platform-tools/adb.exe.
4. LOCALAPPDATA/Android/Sdk/platform-tools/adb.exe on Windows.
5. QStandardPaths::findExecutable("adb.exe") from PATH.

On non-Windows systems, use the platform executable name "adb" and standard SDK environment variables. The application target remains Windows-first.

## Resolution algorithm

- Accept an optional configured path and an injected QProcessEnvironment for deterministic tests.
- Add candidate path and source label to an ordered list.
- Normalize absolute paths and deduplicate case-insensitively on Windows.
- For each candidate, call AdbClient::probe. This performs --version with TerminateTree, verifies the adb executable basename, and parses protocol/platform-tools versions.
- Select the first validated candidate and replace AdbBinaryInfo.source with the candidate source label.
- Retain one diagnostic per rejected candidate. If none validate, return an empty resolution with an actionable error.

## Security and distribution

- Do not download ADB, modify PATH, or bundle platform-tools in this change.
- The persistent-child policy remains reachable only through AdbClient after a candidate passes the version probe.
- The selected absolute path and version must be visible in diagnostics/settings later; do not log sensitive command output or pairing codes.

## Verification

- Test candidate ordering and deduplication with injected environment values.
- Test configured path precedence using the staged adb.exe fixture.
- Test invalid candidate fall-through and all-candidates-invalid diagnostics.
- Windows CI builds and executes the resolver tests.
