# scrcpy v5.1 host rendering and Qt interop audit

Audit date: 2026-12-13  
Upstream: Genymobile/scrcpy v5.1, commit `3d624f8bab1295f3e8afc104296024128f62189a`.

## 1. Upstream rendering path

- The video decoder exposes decoded frames through `sc_decoder.frame_source`.
- `scrcpy.c` currently attaches `s->screen.frame_sink` to that source.
- `screen.c` owns the SDL window, SDL renderer, input bindings, frame presentation and screen lifecycle.
- The D3D11VA interop implementation in `interop_d3d11va.c` is explicitly coupled to an SDL Direct3D 11 renderer. It retrieves the SDL renderer's D3D11 device and immediate context, creates an SDL NV12 texture, then copies the decoded D3D11 texture-array slice into the SDL texture using `ID3D11DeviceContext_CopySubresourceRegion`.
- `hwdec.c` also obtains the D3D11 device from SDL renderer properties and enables D3D11 multithread protection before creating FFmpeg's D3D11VA device context.

This means the current upstream D3D11VA fast path is not a renderer-neutral FFmpeg frame output. It relies on SDL owning the renderer/device integration.

## 2. Qt Quick native texture compatibility

Official Qt documentation for Qt 6.12 states:
- `QNativeInterface::QSGD3D11Texture::fromNative()` wraps an existing D3D11 texture but does not own it.
- This API is currently suitable for 2D RGBA textures only.
- It must be called on the Qt Quick scene-graph render thread.
- Qt Quick supports sharing native graphics resources when the graphics device/context is shared, but rendering and scene-graph interaction must happen on the render thread.

References:
- https://doc.qt.io/qt-6/qnativeinterface-qsgd3d11texture.html
- https://doc.qt.io/qt-6/qquickwindow.html

The FFmpeg D3D11VA frames used by scrcpy are NV12 surfaces stored in a D3D11 texture array. They cannot be passed directly to `QSGD3D11Texture::fromNative()` as if they were 2D RGBA textures.

## 3. Integration consequences

1. A Qt-owned video surface is feasible, but direct wrapping of the existing NV12 D3D11VA frame is not supported by the documented Qt 6.12 D3D11 texture wrapper.
2. The first correct implementation should use a software-decoded frame path and a bounded conversion/upload stage into a Qt-compatible RGBA texture. This establishes correctness and a clean frame-sink contract.
3. A later hardware path can add a GPU conversion step (for example, D3D11 video processor or shader conversion from NV12 to BGRA/RGBA) and wrap the resulting 2D texture through Qt's native D3D11 interface.
4. Any native D3D11 texture must be reference-counted and transferred to the Qt render thread safely. The engine must never destroy a texture while the scene graph may still sample it.
5. The SDL D3D11 interop should remain intact for the untouched upstream CLI baseline and rollback path.

## 4. Recommended staged implementation

- Stage A: extract a session API and add an application frame sink; use software decode for Qt presentation.
- Stage B: establish frame pacing, bounded queue, frame lifetime and CPU/GPU/RAM metrics.
- Stage C: add D3D11 NV12-to-RGBA GPU conversion and compare against Stage A.
- Stage D: only then decide whether the original SDL hardware interop can be replaced or should remain as a fallback renderer.

No source modifications or Qt/Windows runtime tests were performed for this audit.
