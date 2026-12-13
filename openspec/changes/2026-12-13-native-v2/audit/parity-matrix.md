# v1 → v2 capability parity matrix (static audit)

Status meanings:
- **v1 documented**: present in v1 code/spec; still requires runtime reproduction.
- **v2 implemented claim**: existing v2 code and archived tasks indicate implementation; not independently revalidated.
- **Native v2 required**: must be specified and tested in the new implementation.
- **Decision required**: product semantics must be clarified before coding.

| Capability | v1 evidence | Existing C# v2 evidence | Native v2 disposition | Acceptance evidence |
|---|---|---|---|---|
| Audio-only forwarding | Start-Audio, --no-video path in spec | ScrcpyProcess has --no-video/--no-window; archived parity task claims | Preserve; native audio pipeline | Audio loopback capture, latency/jitter and disconnect tests |
| Audio + screen mirroring | v1 Start-Audio/Set-Screen | Same scrcpy process with screen flag | Preserve; independent media state and synchronized A/V | A/V sync, screen toggle, no duplicate audio |
| USB device discovery | Get-Devices | AdbClient.ListDevices | Preserve | USB attach/detach and unauthorized/offline cases |
| Wi-Fi ADB connect | Connect-Address, saved targets | DeviceService.Connect/ConnectSaved | Preserve and improve | Manual IP, remembered address, timeout, retry |
| Wireless pairing | Pair-Address | PairDevice/AdbClient.Pair | Preserve | Pairing code success/failure, mDNS discovery |
| mDNS discovery | Connect-All-Mdns | ListMdns | Preserve | Multiple services, IPv4/IPv6 and service expiry |
| Device deduplication | v1 Get-SelectableDevices/spec | MergeDuplicates by model name | Redesign identity algorithm | Two same-model phones remain distinct; duplicate transport collapses |
| USB/Wi-Fi preference | Update-Transport | TransportCheck/SwitchTransportAsync | Preserve with deterministic policy | Plug/unplug, manual selection precedence, cooldown |
| Device aliases | Read/Save-Names | DeviceService | Preserve; move to AppData | Rename, reset, migration |
| Multi-device selection | Set-Device | Single selected serial | Preserve; decide simultaneous sessions separately | Switch sessions without leaking stream/process state |
| Multiple simultaneous streams | Not established as v1 behavior | Not implemented as independent app sessions | Decision required; design one session per device | Concurrent resource and audio routing tests |
| Audio codec/buffer | Set-Buffer/Set-Codec | Settings + BuildArgs | Preserve and expose profiles | Supported codec probe and buffer underrun tests |
| Video codec/bitrate/FPS/size | v1 FPS control; v2 extends quality | Settings + BuildArgs | Expand with capability negotiation | H.264/H.265/AV1 per-device matrix |
| Audio path wake-up | Wake-AudioPath | WakeAudioPathAsync | Preserve only if device-specific evidence supports it | Verify no audible volume change or unintended media side effects |
| Audio recovery when another scrcpy takes stream | Get-OtherScrcpyCount/Restart-IfRunning | DevicePoller global process count | Replace with session/stream health ownership | External scrcpy process start/stop must not cause false recovery |
| Global hotkeys | Parse/Register/Set-Hotkey | HotkeyService | Preserve | Conflicts, key-up/down, modifier combinations, sleep/resume |
| Tray icon and menu | WinForms NotifyIcon | TrayIconService/AppMenus | Rebuild modern shell plus tray | Double-click branches, hide/show, exit, single-instance |
| Embedded/native window | Attach-ScrcpyWindow/Undo-Attach | EmbedService + native mode | Native renderer default; embedding optional | DPI, multi-monitor, resize, focus, fullscreen, fallback |
| Orientation/window sizing | Update-Orientation/Remember-Current-Size | DevicePoller + ScreenService | Preserve with render-surface sizing | Rotation in both directions, HiDPI, saved portrait/landscape |
| Auto wake/unlock | Invoke-Unlock/Send-PinKeys | UnlockService | Preserve but secure redesign | PIN prompt, incorrect PIN, Android/OEM differences |
| PIN persistence | Read-Pins/Save-Pins | device-pin.json plaintext | Migrate to Credential Manager/DPAPI | Explicit migration, no plaintext/log disclosure |
| Keep-awake and restore | Push/Pop-KeepAwake | KeepAwake | Preserve with crash-safe journal | Normal stop, crash, disconnect, restart recovery |
| Manual stop suppression | userStopped | App._userStopped | Preserve | Manual stop remains stopped through reconnect/poll |
| Corrupt settings recovery | Read/Save settings | JsonStore corrupt backup | Preserve and version schema | Truncated/invalid/old schema/permission-denied cases |
| Logging/diagnostics | tray.log/error log | Logger/tray-error.log | Expand to structured metrics and support bundle | Redaction, rotation, export and diagnostics |
| Installer and shortcuts | installer.iss | installer-v2.iss | Rebuild reproducibly; v1/v2 coexist | Clean machine, upgrade, rollback, independent uninstall |
| Startup with no device | retry loop | RunStartupAsync | Preserve and make observable | Delayed attach, retry budget, user cancel |
| Power/system sleep | screen timeout and sleep checks | KeepAwake/DevicePoller | Add explicit Windows suspend/resume policy | Suspend/resume with active device and Wi-Fi loss |

## Open product decisions

1. Should v2 support multiple simultaneous devices, or only fast switching among independent single-device sessions?
2. If multiple audio streams are active, should the app mix them, select one, or route each to a separate Windows output?
3. Should audio-only forwarding start automatically on application launch, as current v1/v2 behavior specifies, or should startup be user-configurable?
4. Should auto-unlock remain enabled by default, and what exact secret migration consent is required?
5. Is embedded video required as a first-class mode, or is native render surface in the main window sufficient?
6. Which Windows versions and CPU architectures are release targets (Windows 10/11 x64 only, or ARM64 too)?

## Evidence needed to close parity

- Capture a screen recording and log bundle for every v1 capability on a known-good device.
- Run each existing v2 capability on the same device and compare behavior.
- Convert each parity row into one or more automated or scripted acceptance tests.
- Mark a row complete only when the test evidence and test environment are recorded.
