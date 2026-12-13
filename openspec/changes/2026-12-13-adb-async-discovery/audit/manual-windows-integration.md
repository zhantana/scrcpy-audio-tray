# Manual Windows ADB integration checklist

Status: not executed. This checklist is a gate for real-host integration; hosted fake-ADB CI must not be substituted for it.

## Environment record

- Windows edition/build:
- Phone model / Android version:
- USB driver and cable:
- Android SDK Platform Tools version and SHA-256:
- ADB executable path:
- Test date/time:
- App build commit:

## Preconditions

- [ ] Use a Windows machine with Android SDK Platform Tools installed by the user.
- [ ] Record the exact `adb.exe` path and `adb version` output.
- [ ] Confirm the app does not download, replace or modify Platform Tools.
- [ ] Confirm no unrelated scrcpy/ADB process is terminated by app startup or shutdown.

## Discovery

- [ ] Start with no phone attached; refresh and confirm a successful empty device list is shown distinctly from ADB failure.
- [ ] Attach one phone over USB with USB debugging authorized; refresh and record serial, model, transport ID and state.
- [ ] Attach two phones of the same model; confirm both remain distinct.
- [ ] Revoke USB debugging authorization; confirm `unauthorized` is displayed without claiming a ready device.
- [ ] Disconnect/reconnect the USB cable and refresh; confirm the snapshot updates without stale entries.
- [ ] If available, test an already paired Wi-Fi debugging device and record TCP identity.
- [ ] If available, record `adb mdns services` output and confirm service instance/endpoint mapping.
- [ ] Cause mDNS query failure while `adb devices -l` succeeds; confirm USB/TCP device results remain visible with an optional diagnostic.
- [ ] Stop/cancel discovery during a long-running ADB command; confirm the UI returns and no owned transient process remains.
- [ ] Rapidly refresh several times; confirm only the newest generation is displayed.

## ADB server lifecycle

- [ ] Record ADB server state before discovery.
- [ ] Confirm discovery starts/uses the expected server behavior without killing a pre-existing shared server.
- [ ] Close the application and verify no application-owned transient ADB child remains.
- [ ] Verify a shared ADB server that was intentionally allowed to persist remains usable by Android Studio/other tools.
- [ ] Capture process IDs and relevant app logs with secrets/serials redacted as appropriate.

## Acceptance record

- Result:
- Deviations:
- Logs/artifacts:
- Tester:
- Follow-up issues:

Do not mark the real-host task complete until the environment, outputs and evidence above are recorded.
