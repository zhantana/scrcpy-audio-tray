# Third-party source

The native v2 work pins the official scrcpy source as a Git submodule at `third_party/scrcpy`.

Clone this repository with submodules enabled:

```powershell
git clone --branch v2-native-architecture --recurse-submodules https://github.com/zhantana/scrcpy-audio-tray.git
cd scrcpy-audio-tray
```

If the repository is already cloned:

```powershell
git submodule update --init --recursive
git -C third_party/scrcpy rev-parse HEAD
```

The expected scrcpy commit is:

```text
3d624f8bab1295f3e8afc104296024128f62189a
```

Do not commit direct edits inside the submodule. Follow `third_party/patches/scrcpy/README.md` and the OpenSpec controlled-fork policy for all local changes.
