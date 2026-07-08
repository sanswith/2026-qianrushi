# drawLine Mobile Migration Memory

## Goal

Move the current Qt Widgets and ElaWidgetTools desktop application toward a maintainable mobile app architecture without breaking the desktop product on the way.

The first target is not "ship every feature to Android immediately." The near-term goal is:

1. A reusable shared core
2. Durable migration memory inside the repo
3. An optional mobile shell that can grow without destabilizing desktop builds

## Confirmed Direction

### 1. This is not a direct "package the existing desktop app as APK" project

- The current main shell is built on `QWidget`, `QMainWindow`, and `ElaWindow`
- `ElaWidgetTools` includes desktop and Windows-oriented behavior
- The existing UI depends on desktop file dialogs, QWidget plotting, and desktop navigation patterns

### 2. Migration route

- Primary target platform: `Android tablet`
- First connection path: `TCP / Wi-Fi`
- Mobile UI stack: `Qt Quick / QML`
- Preserve existing data and algorithm layers where possible, and replace the desktop shell gradually

### 3. Not in the first phase

- Android USB Host serial support
- iOS port work
- Direct reuse of QWidget-based plotting
- Cross-platform reconstruction of ElaWidgetTools

## Architecture Boundary

### Shared-core candidates

These modules are the current preferred shared-core boundary:

- `data/FrameRecord.*`
- `data/FrameProcessingService.*`
- `data/TransportTypes.h`
- `data/TransportSessionState.*`
- `data/IFrameSource.*`
- `data/CsvFrameFileReader.*`
- `data/ImportedSessionData.*`
- `data/ChannelModel.*`
- `data/SessionDataStore.*`
- `data/StoragePathManager.*`
- `data/SignalFilterProcessor.*`
- `data/detect_pattern.*`

These modules depend on Qt Core and Qt Gui only, and are not directly QWidget-bound.

### Desktop-shell-only for now

- `ui/`
- `display/`
- `ElaWidgetTools/`
- Controllers that still coordinate QWidget-specific rendering or navigation
- Desktop-specific serial and transport adapters

## Completed Migration Work

### 1. Build system baseline

- Added a shared `drawLineCore` static library in the root `CMakeLists.txt`
- Linked the desktop app against `drawLineCore`
- Added the optional mobile switch `DRAWLINE_BUILD_MOBILE_SKELETON`
- Added `CMakePresets.json` for Ninja + MinGW builds with the local Qt 6.11 toolchain

### 2. Optional mobile shell

Added `mobile/`:

- `mobile/CMakeLists.txt`
- `mobile/main.cpp`
- `mobile/MobileSessionFacade.*`
- `mobile/qml/Main.qml`

This shell stays optional and exists to prove the shared core can be consumed from a QML UI.

### 3. Durable migration memory

Added repo-local migration memory:

- `docs/mobile-migration-memory.md`
- `.codex/skills/drawline-mobile-migration/`

This allows future turns to continue the migration without rediscovering prior decisions.

### 4. Shared display-processing extraction

- Added `data/FrameProcessingService.*`
- `ViewStateController::applyFilterToFrames(...)` now delegates to `FrameProcessingService::processForDisplay(...)`
- This moves the imported-session display processing contract into the shared core so both desktop and mobile can call the same logic

### 5. Imported-session metadata cleanup

- Added `ImportedSessionData::frameCount()`
- Corrected imported frame counts to use the actual stored frame count instead of `latest index + 1`
- Updated `ImportController` to emit the real imported frame count

### 6. Mobile shell now consumes real shared-core state

`MobileSessionFacade` now exposes:

- imported CSV file path
- imported frame count
- imported channel count
- import filter enabled state
- import filter cutoff

The QML shell now supports:

- entering a CSV path
- importing and clearing CSV session data
- showing imported session summary
- toggling shared-core display processing
- adjusting the import filter cutoff
- viewing current storage directories and startup flags

This is still a scaffold, but it is now stateful and wired to real repository logic instead of placeholder text.

### 7. Shared transport configuration model

- Added `data/TransportTypes.h` as a core-safe transport configuration contract
- Moved shared transport semantics into `TransportConfig`, `TransportKind`, and serial config enums that are no longer defined directly in desktop-only headers
- Updated desktop acquisition start flow to pass a single shared `ConnectionConfig` object end to end instead of splitting `endpoint` and `config`
- Kept desktop-specific receiver implementations in `serial/`, while making their inputs match the shared-core transport contract
- Extended `MobileSessionFacade` and the Connect page so the QML shell now edits the same transport configuration concepts as the desktop shell

### 8. Shared live transport/session state

- Added `data/TransportSessionState.*` as a shared runtime-state object for transport/session status
- The shared state now carries transport configuration, running state, received-data flag, latest frame metadata, status text, and last error text
- Desktop acquisition/transport flow now updates the shared state from real runtime events such as start, stop, first data receipt, frame updates, and transport errors
- `MobileSessionFacade` now consumes a full shared transport session state instead of only owning a standalone transport config object
- The QML Connect page now shows both editable transport configuration and live shared transport/session status fields

### 9. Shared transport/session service boundary

- Added `data/TransportSessionService.*` as the first shared service layer above `TransportSessionState`
- The new service centralizes transport/session status generation for acquisition start, stop, restored-history, frame updates, and transport or acquisition errors
- Desktop `MainWindow` now owns a `TransportSessionService`, routes the main live-session state transitions through it, and mirrors the service-backed status text into the desktop status label
- `ConnectionPanel` now emits config-change notifications so the shared transport config can stay synchronized before acquisition starts, not only when the user clicks Start
- `MobileSessionFacade` now supports injecting a full `TransportSessionService` and `mobile/main.cpp` constructs the shell around a service-backed state object rather than a facade-local state instance

### 10. Shared imported-session playback service

- Added `data/ImportedPlaybackService.*` as a shared imported-session playback snapshot service for future mobile and non-widget shells
- The playback service sits above `ImportedSessionData` and `SignalFilterProcessor`, exposing a current frame index, a bounded playback window, channel labels, current-frame values, and windowed display points
- The playback snapshot uses the same `FrameProcessingService` path as desktop history playback, so imported-session filtering semantics stay aligned across desktop and mobile shells
- `MobileSessionFacade` now owns and exposes this playback service through Q_PROPERTY accessors and invokable frame-navigation methods
- The mobile `Display` page is no longer a pure placeholder: it now renders imported-session playback with frame stepping, a window-size selector, a multi-channel canvas waveform preview, and current-frame channel readouts

### 11. Desktop transport-state cleanup

- `MainWindow::wireAcquisitionSignals()` no longer keeps a second transport-state update path beside `TransportSessionService`
- Desktop acquisition start, stop, data receipt, frame updates, restored history, and transport or acquisition errors now flow through the shared service boundary only
- The desktop display status label still subscribes to `TransportSessionState::statusTextChanged`, but the transport/session message source is now centralized instead of being duplicated in the acquisition wiring
- The import-success status text remains desktop-local because it describes imported offline playback rather than live transport/session runtime state

### 12. Shared transport client-connection state

- Added `clientConnected` runtime state to `TransportSessionState` so shared shells can distinguish "transport running" from "client/device connected"
- Extended `TransportSessionService` with `markTransportConnected(bool)` and TCP-aware status text transitions for:
  - listening with no client yet
  - client connected but no acquisition data yet
  - client disconnected after a prior session
- Wired desktop `SerialController::transportConnectedChanged` into the shared transport service so the QWidget shell now reflects the same TCP connection-phase model as future mobile shells
- Extended `MobileSessionFacade` and the QML Connect page with a `transportClientConnected` view of the shared runtime state
- This keeps the migration moving toward a reusable TCP-first live-session contract without pulling desktop-only socket classes into the shared core

### 13. Shared live TCP capture service

- Added `data/TcpFrameStreamDecoder.*` as a shared TCP protocol byte-stream decoder so the frame-splitting logic is no longer private to the desktop TCP receiver
- Refactored desktop `serial/TcpDataReceiver` to reuse that shared decoder while preserving the existing desktop acquisition flow
- Added `data/LiveTcpCaptureService.*` as a shared TCP-first live capture boundary for non-widget shells
- The new service owns:
  - TCP listening lifecycle
  - client connection tracking
  - frame indexing for a live session
  - bounded live preview snapshots
  - optional shared-core filtering through `FrameProcessingService`
- `MobileSessionFacade` now owns this live capture service and exposes:
  - start/stop live capture actions
  - live preview frame/window/channel metadata
  - live preview waveform points and current-frame values
- The mobile QML shell can now start a real shared-core TCP listener and render live preview data without going through the desktop `SerialController` or QWidget plotting stack
- This is the first migration slice where the mobile shell performs real TCP-first live acquisition work rather than only editing config or replaying imported CSV data

### 14. Desktop TCP adapter convergence

- Extended `LiveTcpCaptureService` so it now also exposes:
  - parsed-frame signals
  - connection-state signals
  - TCP command send support for connected clients
- Refactored desktop `serial/TcpDataReceiver` from a full socket/decoder implementation into a thin adapter over `LiveTcpCaptureService`
- The desktop TCP live path still enters through `SerialController`, but its TCP socket lifecycle and protocol parsing are no longer owned in a separate desktop-only implementation
- This reduces divergence between desktop and mobile TCP live acquisition while keeping serial-specific desktop behavior separate

### 15. Shared frame preview snapshot service

- Added `data/FramePreviewSnapshot.h` as a small shared snapshot value object for frame-preview state
- Added `data/FramePreviewService.*` as a shared preview builder that takes raw `FrameRecord` windows plus an optional filter processor and produces:
  - latest frame index
  - channel labels
  - current-frame values
  - windowed waveform points
- Refactored both `ImportedPlaybackService` and `LiveTcpCaptureService` to use this shared preview builder instead of maintaining duplicate snapshot-construction logic
- This creates a cleaner shared display-state layer above raw frame storage/acquisition and below shell-specific QML or QWidget presentation
- The migration now has one reusable preview contract for both imported playback and live TCP preview, which will make future mobile view switching and richer display surfaces easier to evolve

### 16. Mobile display-source workflow

- `MobileSessionFacade` now owns an explicit display-source mode for the Display page instead of exposing imported and live preview as two unrelated parallel surfaces
- The Display page can now switch between:
  - imported playback mode
  - live TCP preview mode
- The QML Display workflow now reuses one shared workspace shell while swapping:
  - navigation affordances
  - source summary text
  - preview canvas
  - current-frame value cards
- Imported CSV load now automatically switches the display-source mode back to imported playback, which makes the shell behavior feel more app-like than a loose collection of independent preview widgets
- This is the first step toward a single mobile display experience that can later grow into richer multi-source plotting and C-scan views without duplicating page structure

### 17. Shared heatmap / C-scan preview path

- Added `data/FrameHeatmapSnapshot.h` as a shared value object for C-scan-style heatmap state
- Added `data/FrameHeatmapService.*` as a shared builder that converts windowed display frames into:
  - heatmap frame count
  - channel count
  - value range
  - flattened heatmap cell values
- Refactored `data/FramePreviewService.*` to become a higher-level shared display-snapshot builder that now produces both:
  - waveform preview data
  - heatmap preview data
- This keeps waveform and heatmap preview paths aligned on the same processed `displayFrames`, so filter-enabled display semantics do not drift between two separate snapshot builders
- Extended both `ImportedPlaybackService` and `LiveTcpCaptureService` so each now exposes shared heatmap snapshot data alongside the existing waveform preview data
- `MobileSessionFacade` now exposes:
  - display visualization mode (`waveform` / `heatmap`)
  - imported playback heatmap snapshot properties
  - live TCP heatmap snapshot properties
- The mobile `Display` workspace can now switch not only between imported and live sources, but also between:
  - waveform view
  - C-scan heatmap view
- The QML shell now renders the heatmap preview through shared-core data instead of introducing a second shell-local display-processing path
- This is the first mobile slice where the Display page starts to resemble the desktop product's dual plotting/C-scan mental model while still staying QWidget-free

### 18. Android-ready mobile shell scaffolding

- Extended `mobile/CMakeLists.txt` to link `Qt6::QuickDialogs2`, which lets the QML shell move away from desktop-only manual path entry for imported sessions
- Added an Android package template under `mobile/android/` and wired it into the mobile target through `QT_ANDROID_PACKAGE_SOURCE_DIR`
- The package template now includes:
  - `AndroidManifest.xml`
  - `res/values/strings.xml`
  - `res/xml/qtprovider_paths.xml`
- The manifest currently declares:
  - Internet permission for the TCP-first live path
  - a landscape-oriented tablet shell
  - Qt activity metadata and a `FileProvider` placeholder path setup
- This does **not** mean Android builds are fully validated locally yet; the current machine still lacks a Qt-for-Android kit and Android SDK/NDK setup, so this slice is "Android-ready repository scaffolding" rather than a proven APK pipeline
- The mobile QML Session page now also exposes a `FileDialog`-based CSV browse action instead of relying only on typed file paths
- `MobileSessionFacade` now accepts both plain path imports and `QUrl`-based imports, which is the right shell boundary for future Android document-picker work
- The facade currently handles:
  - plain filesystem paths
  - `file://` local-file URLs
- The shared CSV import path no longer rejects Android `content://` URIs at the facade layer
- `CsvFrameFileReader` now allows `content://` sources to proceed directly to `QFile` open/read instead of failing early on desktop-style existence checks
- This means Android picker results can now flow through the same shared import path as normal files when the underlying Qt/Android file integration supports opening the URI
- This is a meaningful step toward a real Android document-access flow without polluting the shared core with platform-specific URI translation logic
- What remains unverified is device-level behavior: the current machine still does not have a Qt-for-Android kit or Android SDK/NDK setup, so `content://` import is now repository-supported but not yet proven on a real Android runtime

### 19. Tablet-ready display workspace layouts

- Extended `MobileSessionFacade` with an explicit display layout mode alongside display source and visualization mode
- The Display page now supports two workspace layouts:
  - `focus`: show one primary view at a time (waveform or C-scan)
  - `compare`: show waveform and C-scan together as a stacked comparison workspace
- The new layout mode is shell-level state only; it reuses the same shared-core waveform and heatmap snapshot data instead of introducing a second display-processing path
- This makes the mobile shell feel more like a tablet analysis surface than a phone-style single-canvas preview page
- The compare layout now lets the operator inspect:
  - waveform trend context
  - C-scan spatial pattern context
  - current-frame channel values
  in one workspace without repeatedly toggling the primary visualization selector
- Imported CSV load now also restores the Display page to a comparison-first workflow by resetting the layout mode back to `compare`
- While revisiting the import path, fixed a remaining `content://` handling bug in `MobileSessionFacade`: content URIs are no longer converted through `QFileInfo::absoluteFilePath()` before entering the shared importer
- This means the repository now truly passes `content://` sources through to the shared CSV importer instead of only partially supporting them in the normalization step

### 20. Display inspection cursor workflow

- The mobile Display workspace now supports an inspection-frame interaction layer implemented in QML on top of the existing shared-core preview snapshots
- Users can now tap or drag across:
  - the focused waveform canvas
  - the focused C-scan canvas
  - the compare-layout waveform canvas
  - the compare-layout C-scan canvas
  to select an inspection frame inside the currently displayed preview window
- The selected inspection frame is visualized as a vertical cursor/inspection line in both waveform and heatmap views
- The bottom value cards no longer only describe the latest/current frame; when an inspection frame is active, they now switch to the selected frame's channel values
- The Display toolbar now also exposes a `Clear inspect` action so the workspace can return to the default current/latest-frame summary
- This interaction state stays shell-local for now rather than moving into the shared core:
  - shared core still owns frame/heatmap snapshot generation
  - QML currently owns inspection selection semantics and gesture mapping
- That keeps the shared core free of premature gesture/UI assumptions while still making the tablet shell feel more like an operator-facing analysis surface

### 21. Mobile live-session persistence and CSV export

- Added `data/LiveSessionRecordingService.*` as a shared live-session persistence/export boundary above `SessionDataStore`
- The new shared service owns:
  - whether live recording is enabled
  - current live session CSV file preparation
  - starting a fresh live session file
  - current recorded frame count / latest recorded frame index
  - exporting the current recorded live session to a timestamped CSV snapshot
- `MobileSessionFacade` now owns this recording service alongside `LiveTcpCaptureService`
- The live TCP path now connects `LiveTcpCaptureService::dataParsed(...)` into the shared recording service, so recorded mobile live-session data uses the same `SessionDataStore` CSV persistence path as the desktop product instead of introducing a second shell-local file format
- Starting live TCP capture from the mobile shell now first verifies that the live session CSV file can be prepared, which prevents "listening but silently not recording" startup states
- The mobile Session page is now a fuller session workspace instead of only an import form:
  - create a new live session file
  - toggle live recording on or off
  - inspect the current live session file path
  - inspect the recorded frame count and latest recorded frame index
  - export the currently recorded live session as a CSV snapshot
  - continue importing historical CSV sessions in the same page
- The live-session export currently targets the shared CSV directory and produces timestamped snapshot files derived from the current session file name
- This gives the mobile shell its first real "acquire -> persist -> export" workflow instead of only "acquire -> preview" and moves the migration closer to a usable tablet app
- The current implementation still keeps live-session browsing/export UX shell-level and minimal:
  - no Android share sheet yet
  - no storage-directory editing UI in the mobile shell yet
  - no explicit retention policy for long-running live sessions yet

### 22. Recent-session catalog and quick replay workflow

- Added `data/RecentSessionCatalogService.*` as a small shared catalog boundary for recent CSV session files in the shared capture directory
- The catalog service now:
  - scans the shared CSV directory for recent `.csv` session files
  - keeps the current live session file and the last exported snapshot pinned/prioritized
  - classifies entries as current live session, exported snapshot, captured session, or generic CSV session
  - exposes a QML-friendly `QVariantList` with file name, path, timestamp, size, and kind labels
- Extended `SessionDataStore` with `flushToDisk()` so shells can explicitly flush pending live-session CSV writes before re-importing the current capture file
- Extended `LiveSessionRecordingService` with `flushCurrentSession(...)` so shell-level replay/import flows can safely consume the active live session file without missing buffered tail data
- `MobileSessionFacade` now owns a `RecentSessionCatalogService` and keeps it synchronized with:
  - the current live session file path
  - the last exported live-session snapshot path
- The mobile Session workspace now supports app-like quick replay actions:
  - replay the current live session without manually locating the CSV file
  - replay the last exported live-session snapshot
  - browse a recent-session list and replay any listed CSV session with one tap
- This means the mobile shell is no longer only "record to a file path and maybe export later"; it now has the beginning of a real session-history workflow that feels closer to a tablet operator tool
- The current recent-session catalog is intentionally simple:
  - it is limited to the shared CSV directory only
  - it does not yet support delete/rename/favorite actions
  - it does not yet distinguish Android scoped-storage collections beyond whatever file paths Qt already exposes

### 23. Display range control workflow

- Extended `data/FramePreviewSnapshot.h` so shared waveform preview snapshots now also carry preview value-range metadata (`valueMin` / `valueMax`) instead of forcing each shell to recalculate its own auto-range from raw point lists
- `FramePreviewService` now computes the waveform preview range once in the shared core while it is already traversing display frames
- Extended both `ImportedPlaybackService` and `LiveTcpCaptureService` with shared waveform auto-range accessors above their preview snapshots
- `MobileSessionFacade` now owns explicit display-range state for the Display workspace:
  - range mode: `auto` / `manual`
  - manual min/max
  - auto min/max derived from the currently active shared preview source
  - active min/max used by the waveform view
- The mobile Display workspace now exposes a real range-control workflow instead of relying only on shell-local per-canvas auto-scan behavior:
  - switch between Auto and Manual range modes
  - capture the current auto range into manual controls
  - edit manual min/max directly
  - see the active range summarized in the workspace metadata
- The focused waveform canvas and compare-layout waveform canvas now both use the same facade-driven active range, which keeps visual scale semantics aligned across source switches and layout switches
- Heatmap/C-scan color range still follows the shared heatmap snapshot's own min/max path for now; only waveform range was promoted to explicit user-controlled state in this slice
- This makes the mobile Display page feel more like an analysis tool surface and less like a passive preview page, while still keeping the reusable range primitives shell-agnostic until there is enough evidence to promote more of them into a broader shared display-state service

### 24. Display channel visibility and legend workflow

- `MobileSessionFacade` now owns a shared `ChannelModel` instance for the mobile Display workspace instead of keeping any shell-only duplicate channel-visibility state
- The facade now exposes QML-friendly `displayChannelEntries` metadata with:
  - channel index
  - channel label
  - visibility state
  - channel color derived from the same HSV formula used by the desktop channel model
- The display channel model is now synchronized against the currently active display source:
  - imported playback window channel count
  - live TCP preview channel count
- Channel synchronization now also handles source shrink/switch correctly by resetting stale higher-count channel state before rebuilding the current active count
- The mobile Display page now includes a real channel legend / control strip with:
  - per-channel visibility chips
  - `Show all` action
  - `Hide all` action
  - visible-channel count summary
- Focused waveform and compare-layout waveform rendering now both consume channel colors from the shared `ChannelModel` rather than a shell-local palette array
- Hidden channels are now skipped in mobile waveform drawing, so legend state and plotted traces stay aligned
- Heatmap visibility is intentionally unchanged in this slice:
  - channel visibility currently affects waveform ergonomics only
  - current-frame value cards still show all channels
- This keeps the mobile analysis workflow closer to the desktop operator mental model while still reusing shared channel-state infrastructure instead of introducing a second mobile-only visibility contract

### 25. Display-wide channel visibility semantics

- Extended the mobile Display workspace so shared channel visibility now affects more than waveform traces
- Focused and compare-layout C-scan heatmap canvases now:
  - keep using the shared flattened heatmap snapshot data
  - render only the currently visible channels as rows
  - relabel the top/bottom heatmap row markers using the currently visible channel entries instead of assuming `CH 1 ... CH N`
- When every channel is hidden, waveform and heatmap views now both present a clear empty-state message instead of showing stale or misleading visuals
- The bottom current/inspected frame value cards now also respect channel visibility:
  - only visible channels are shown
  - each value card now carries the same shared channel color accent as the legend / waveform
- This keeps the Display workspace semantically consistent:
  - legend state
  - waveform traces
  - heatmap rows
  - frame-value summaries
  now all describe the same visible channel subset
- The implementation intentionally stayed shell-level in `mobile/qml/Main.qml`:
  - shared core snapshot formats are unchanged
  - desktop behavior is unchanged
  - the mobile shell simply consumes the existing shared `ChannelModel` state more consistently
- This makes the mobile shell feel more like a coherent tablet analysis app rather than a set of partially connected preview widgets

### 26. Display viewport zoom and pan workflow

- Added a shell-level display viewport model in `mobile/qml/Main.qml` so the mobile Display workspace can inspect only part of the current preview window instead of always rendering the full shared snapshot extent
- The new viewport state currently includes:
  - zoom factor
  - visible start offset inside the current preview window
  - a `follow latest` mode for live-leaning workflows
- The Display toolbar now exposes explicit viewport controls:
  - zoom presets (`Full`, `2x`, `4x`, `8x`)
  - back / forward panning
  - return-to-latest
  - reset viewport
- Focused and compare-layout waveform canvases now both render through the same viewport-sliced point list instead of always consuming the full preview point list
- Focused and compare-layout heatmap canvases now also slice the shared flattened heatmap snapshot to the same viewport frame segment, so waveform and C-scan stay aligned on one visible frame range
- Inspection interactions now also operate in viewport coordinates:
  - tap/drag selection chooses a frame from the visible viewport slice
  - inspection selection is cleared automatically when viewport changes push the selected frame outside the visible segment
- The viewport logic intentionally remains shell-level for now:
  - shared core still owns preview snapshot generation
  - desktop behavior is unchanged
  - mobile shell now owns "which subrange of the shared preview window is visible"
- This is the first real zoom/pan-style ergonomics slice for the mobile Display workspace and moves the shell closer to a tablet analysis surface rather than a static preview dashboard

### 27. Viewport-aware axis and tick labeling

- Extended the mobile Display workspace canvases so the new viewport controls are accompanied by readable axis/tick cues instead of only visual cropping
- Added shared QML helpers in `mobile/qml/Main.qml` for:
  - waveform plot margins
  - heatmap plot margins
  - formatted value-axis labels
  - viewport frame tick selection
- Focused and compare-layout waveform canvases now render:
  - a left value axis
  - viewport-aware frame ticks along the bottom
  - consistent plot margins that leave room for labels
- Focused and compare-layout heatmap canvases now render:
  - viewport-aware frame ticks along the bottom
  - the same visible-channel row labels as before
  - range labels positioned with stable margins that leave room for the new axis treatment
- Updated inspection hit-testing so tap/drag selection uses the new plot margins rather than the old hardcoded edge offsets
- This slice stayed shell-level and presentation-focused:
  - shared preview data contracts are unchanged
  - desktop rendering is unchanged
  - mobile shell now makes the viewport state legible to an operator instead of treating it as hidden internal math
- Together with the previous zoom/pan slice, this makes the mobile Display page feel much closer to a real tablet analysis tool rather than a canvas-only prototype

### 28. Gesture-driven viewport zoom and pan

- Extended the shell-level viewport workflow in `mobile/qml/Main.qml` so the Display workspace no longer depends only on toolbar buttons for zoom and panning
- Added shared QML gesture helpers for:
  - pinch-driven zoom around the touched plot anchor instead of only around the current viewport edge
  - drag-driven viewport panning based on plot pixel movement
  - gesture lifecycle tracking so repeated pinch updates scale from a stable starting zoom factor
- Focused and compare-layout waveform / heatmap canvases now all expose `PinchHandler` interactions that:
  - zoom the visible frame range in or out
  - keep the pinch anchor approximately stable inside the viewport while scaling
  - clamp the mobile viewport zoom range to a bounded shell-level factor
- The existing inspection drag behavior was preserved, but it is now context-sensitive:
  - when the viewport is effectively full-width, drag still behaves like frame inspection scrubbing
  - when the viewport is zoomed in and panning is meaningful, drag now pans the viewport instead of fighting the zoom interaction
- This slice intentionally stayed in the QML shell:
  - shared preview snapshots are unchanged
  - desktop behavior is unchanged
  - mobile shell now owns the higher-level gesture semantics that sit above shared preview data
- This makes the current mobile Display page feel much closer to a tablet analysis workspace rather than a desktop-derived canvas with button-only navigation

### 29. Adaptive viewport tick density

- Extended the viewport-axis helpers in `mobile/qml/Main.qml` so waveform and heatmap tick labeling now responds to the actual visible plot size instead of always forcing a fixed tick count
- Added shell-level adaptive tick helpers for:
  - waveform range-axis tick count derived from the current plot height
  - viewport frame-axis tick count derived from plot width plus an estimated frame-label width
  - value label precision derived from the effective tick step instead of only from absolute magnitude
- Focused and compare-layout waveform canvases now request range ticks with the current plot height, which keeps the value grid denser on taller tablet canvases and less cluttered on smaller regions
- Focused and compare-layout waveform / heatmap canvases now request viewport frame ticks with the current plot width, so heavily zoomed or narrow comparison surfaces no longer try to render the same fixed label cadence as wide layouts
- Heatmap min/max labels now also reuse the step-aware numeric formatter so small dynamic ranges stay legible instead of collapsing into over-rounded text
- This slice remained shell-level and presentation-only:
  - shared snapshot contracts are unchanged
  - desktop rendering is unchanged
  - mobile shell now expresses viewport scale not only through cropping and gestures, but also through more context-aware axis density
- Together with the gesture slice, this makes the mobile Display workspace feel more like a purpose-built tablet analysis surface rather than a static desktop preview transplanted into QML

### 30. Compare-layout analysis summary strip

- Extended the mobile Display compare layout in `mobile/qml/Main.qml` with a compact horizontal summary strip above the waveform/C-scan panels so the operator does not need to scan back up through the broader settings grid to recover context
- Added shell-level summary helpers for:
  - source kind and short artifact label (`file name` or live `host:port`)
  - active viewport summary
  - current inspected/current frame summary
  - active range summary
  - visible-channel summary
  - live/imported session-status summary
- The compare workspace now surfaces one tighter analysis context row that stays close to the plots and summarizes:
  - source
  - file / endpoint
  - viewport
  - frame / inspection state
  - range mode and bounds
  - visible channel count
  - current session state
- The summary strip uses only existing shell/runtime state:
  - no shared-core contracts changed
  - no desktop behavior changed
  - the mobile shell simply presents existing state with higher local information density
- This makes the compare layout feel more like a tablet review surface where the plot context stays visible near the analysis canvases instead of being scattered across separate control sections

### 31. Plot-adjacent comparison cues

- Extended the compare-layout plot headers in `mobile/qml/Main.qml` so each comparison panel now carries its own short analysis cues instead of relying only on the shared summary strip
- Added shell-level cue helpers for:
  - waveform visible-frame count, inspection target, active scale range, and dominant displayed channel/value
  - heatmap visible-frame window, visible-row span, inspection target, local value band, and current hotspot cell
  - viewport frame labeling that reuses the current viewport slice for heatmap cue text
- The waveform comparison panel now surfaces plot-adjacent cues such as:
  - visible frame count
  - current inspected/current frame summary
  - visible channel summary
  - active waveform scale
  - dominant displayed channel/value
- The heatmap comparison panel now surfaces plot-adjacent cues such as:
  - current visible frame window
  - visible row span
  - current inspected/current frame summary
  - local heatmap value band
  - hotspot frame/channel/value inside the current viewport
- This slice stayed shell-level and analytical:
  - shared preview/heatmap contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell derives richer comparison hints from existing viewport, inspection, and display state
- Together with the earlier summary strip, this makes the compare layout feel more like a tablet analysis workspace where each plot explains its own local context at a glance

### 32. Difference-aware comparison statistics

- Extended the compare-layout cue helpers in `mobile/qml/Main.qml` so the plot-adjacent cue rows now describe not only local context but also simple cross-channel / local-band differences for the currently displayed frame or viewport
- Added shell-level statistics helpers for:
  - displayed frame/channel min, max, mean, and spread across the currently visible channels
  - heatmap viewport min/max spread derived from the currently visible C-scan slice
- The waveform comparison cue row now also surfaces:
  - current visible-channel spread
  - the channel pair defining that spread
  - current visible-channel mean value
- The heatmap comparison cue row now also surfaces:
  - the current visible-band spread between viewport minimum and maximum
  - alongside the existing hotspot cue
- This slice still stays entirely in the shell:
  - shared preview and heatmap contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell computes lightweight analysis statistics from existing displayed values and viewport heatmap data
- This makes the compare workspace feel more like an operator tool that can hint at "how different is this frame / viewport right now?" without requiring a deeper modal workflow

### 33. Outlier and contrast anomaly cues

- Extended the compare-layout cue helpers in `mobile/qml/Main.qml` so the local analysis rows now surface simple anomaly-style hints rather than only neutral summary statistics
- Added shell-level anomaly helpers for:
  - signed numeric cue formatting around a local baseline
  - current frame outlier channel relative to the visible-channel mean
  - heatmap viewport hot/cold contrast relative to the viewport mean
- The waveform comparison cue row now also highlights:
  - which visible channel is the strongest outlier in the current displayed frame
  - how far that channel deviates from the current visible-channel mean
- The heatmap comparison cue row now also highlights:
  - hot and cold contrast relative to the current viewport mean
  - alongside the existing hotspot and spread cues
- This slice remains shell-level and lightweight:
  - no shared-core contracts changed
  - no desktop behavior changed
  - the mobile shell derives anomaly hints directly from the same displayed-value and heatmap-window state it already owns
- This makes the compare workspace feel a bit closer to an operator aid by answering not only "what is visible?" but also "what currently stands out?" without introducing a heavier analysis workflow

### 34. Android readiness audit and validation path

- Audited the current local workspace for Android build readiness before adding any Android-specific build presets or claiming a real APK path
- Confirmed the repository-side Android scaffolding already exists:
  - `mobile/android/AndroidManifest.xml`
  - `QT_ANDROID_PACKAGE_SOURCE_DIR` wiring in `mobile/CMakeLists.txt`
  - QML `FileDialog` import flow
  - `content://`-aware import normalization in `MobileSessionFacade`
- Confirmed the current local machine is still missing the minimum Qt-for-Android toolchain for real validation:
  - `D:\tools\QT\6.11.0` currently contains only `mingw_64`
  - `JAVA_HOME` points to JDK 8
  - no Android SDK/NDK environment variables were present
  - `adb` was not available on `PATH`
- Added `docs/android-mobile-readiness.md` to capture:
  - the current repository Android state
  - the exact local toolchain gaps
  - the documented Qt 6.11 Android requirements
  - a concrete validation sequence for future Qt-for-Android configure/build/deploy work
- Deliberately did **not** add an Android-specific CMake preset in this slice:
  - repository-side scaffolding already exists
  - the current machine cannot validate a real Android configure/build loop yet
  - adding an unvalidated preset now would increase repository noise without proving a deployable path
- This keeps the migration honest: the repo is Android-shaped, but Android delivery still requires a real Qt-for-Android kit plus SDK/NDK installation before the next build-system slice is worth doing

### 35. Visual anomaly emphasis in compare view

- Extended the mobile compare workspace in `mobile/qml/Main.qml` so the anomaly cues now have light visual follow-through instead of existing only as text
- Added shell-level helpers for:
  - current displayed outlier channel index
  - current heatmap hotspot cell lookup from the active viewport heatmap extremes
- The bottom current/inspected frame value cards now visually emphasize the detected outlier channel by:
  - changing the card background
  - thickening the border
  - adding a small `Outlier` badge
- The compare-layout heatmap canvas now also draws a hotspot marker over the current maximum-value cell inside the visible viewport
- This slice stayed shell-level and presentation-oriented:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell simply gives the existing anomaly calculations a more glanceable visual target
- This makes the compare workspace feel less like a text-only diagnostic overlay and more like a tablet analysis surface that can point toward what deserves attention

### 36. Threshold-style warning cues

- Extended the compare-layout anomaly helpers in `mobile/qml/Main.qml` so outlier and contrast signals now carry a lightweight warning severity instead of always reading as neutral observations
- Added shell-level warning helpers for:
  - anomaly severity bucketing (`normal` / `watch` / `high`)
  - severity-aware foreground colors and surface colors
  - waveform outlier warning classification from outlier-vs-spread ratio
  - heatmap contrast warning classification from viewport contrast-vs-spread ratio
- The compare workspace now upgrades stronger anomaly states into more explicit warning cues by:
  - adding `Alert` cue entries when waveform outlier or heatmap contrast exceeds the warning thresholds
  - upgrading outlier card colors/badges based on warning severity
  - upgrading the heatmap hotspot marker color/weight based on warning severity
- This slice stayed shell-level and heuristic:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell interprets existing anomaly metrics into a light warning model that can later be replaced by more domain-specific thresholds if needed
- This makes the compare workspace feel closer to an operator aid by distinguishing "interesting" from "probably worth immediate attention" without introducing a heavier alarm system yet

### 37. Configurable anomaly sensitivity

- Extended the mobile Display workspace so the shell-level anomaly warnings are no longer locked to one hardcoded threshold profile
- Added shell-level anomaly sensitivity state in `mobile/qml/Main.qml` with three modes:
  - `Low`
  - `Balanced`
  - `High`
- Wired the sensitivity mode into:
  - anomaly severity bucketing for waveform outlier warnings
  - anomaly severity bucketing for heatmap contrast warnings
  - the compare summary strip
  - the Display metadata grid
  - the Display control row through a new `Alerts` combo box near the viewport controls
- This keeps the implementation shell-level:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell now lets the operator choose whether warnings should be more conservative or more eager without pretending that this is already a calibrated domain threshold model
- This makes the warning workflow more practical for tablet use because the operator can tune how chatty the current anomaly cues should be before the project grows a richer domain-specific alert model

### 38. Context-aware alert basis

- Extended the mobile Display warning workflow so shell-level anomaly thresholds now account for more of the current analysis context instead of depending only on the operator-selected sensitivity mode
- Added shell-level alert-context helpers in `mobile/qml/Main.qml` that summarize:
  - raw vs pattern-filtered view
  - auto vs manual waveform range
  - imported vs live source
- Adjusted anomaly severity thresholding so:
  - pattern-filtered view is slightly more sensitive
  - manual range is slightly more conservative
  - live preview is slightly more conservative
  - the operator-selected `Low` / `Balanced` / `High` sensitivity mode still remains the main control
- The compare summary strip and Display metadata grid now expose the active `Alert basis`, so the operator can see not only the selected sensitivity level but also the contextual modifiers currently shaping warnings
- This slice stays shell-level and heuristic:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell simply makes the existing warning model more honest about the current display/source/filter/range context
- This moves the warning workflow one step closer to domain-aware behavior without prematurely baking calibration policy into shared core

### 39. Viewport-baseline drift cues

- Extended the mobile compare-workspace warning cues so waveform anomalies are no longer judged only by "current frame channels versus each other"
- Added shell-level baseline helpers in `mobile/qml/Main.qml` that:
  - compute a per-channel mean across the currently visible waveform viewport
  - compare the current/inspected frame value against that channel's viewport baseline
  - identify the strongest baseline drift among the visible channels
- The waveform comparison cue row now also surfaces:
  - a `Drift` cue that names the channel with the strongest viewport-baseline offset
  - a `Baseline` warning cue when that drift exceeds the current warning sensitivity
- This slice stays shell-level and analysis-oriented:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply using the already-available viewport waveform points to add another layer of operator-facing interpretation
- This makes the compare workspace feel more useful for real inspection work because it can now hint at "which channel is departing from its recent local baseline" instead of only "which channel is largest right now"

### 40. Drift-channel visual emphasis

- Extended the compare waveform canvas in `mobile/qml/Main.qml` so the strongest viewport-baseline drift channel is no longer only described in text cues
- Added a small shell-level rendering hook that:
  - resolves the current drift channel index from the existing baseline-warning helper
  - redraws that channel as a stronger overlay in the compare waveform canvas
  - adds a small endpoint marker to the emphasized drift trace
- This keeps the change presentation-only:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - mobile shell now simply gives the drift cue a visual target inside the waveform itself
- Together with the existing outlier cards and heatmap hotspot marker, this makes the compare workspace more consistent about not only naming anomalies but also pointing at them in the plots

### 41. Drift baseline-reference visualization

- Extended the compare waveform canvas in `mobile/qml/Main.qml` so the strongest viewport-baseline drift channel now also shows the local baseline it is drifting away from
- Added a restrained shell-level baseline-reference overlay that:
  - resolves the strongest drift entry from the existing baseline-warning helper
  - draws a subtle horizontal baseline guide at that channel's viewport-local mean
  - draws a short endpoint connector between the drift trace's latest point and that baseline reference
  - adds a small baseline marker at the connector origin so the operator can visually separate "current value" from "recent baseline"
- This slice stays shell-level and presentation-oriented:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply making the existing drift interpretation easier to read inside the waveform itself
- This makes the compare workspace more legible for inspection work because the operator can now see not only which channel is drifting, but also the local reference level that defines that drift

### 42. Shared inspection-cursor emphasis

- Extended the mobile Display canvases in `mobile/qml/Main.qml` so an inspected frame is no longer represented only by a thin vertical line
- Added shell-level inspection rendering helpers that:
  - derive a short frame label from the current inspection selection
  - draw a subtle highlighted band around the inspected waveform/heatmap column
  - draw a consistent cursor line and frame badge inside the plot area
- Applied that shared cursor treatment across:
  - focused waveform view
  - focused heatmap view
  - compare waveform view
  - compare heatmap view
- This slice stays shell-level and interaction-oriented:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply making the existing inspection selection state more explicit and easier to track across plot types
- This makes the tablet workspace feel more like a real shared-cursor analysis surface because the operator can now follow the selected frame more easily in both waveform and C-scan contexts

### 43. Inspection sample emphasis

- Extended the mobile Display inspection rendering in `mobile/qml/Main.qml` so the selected frame is not only highlighted as a shared cursor column, but also marked at the per-sample level inside each plot type
- Added shell-level inspection sample helpers that:
  - draw explicit per-channel sample markers on the selected waveform frame
  - outline the selected heatmap cells across the currently visible rows
- Applied that additional emphasis across:
  - focused waveform view
  - focused heatmap view
  - compare waveform view
  - compare heatmap view
- This slice stays shell-level and presentation-oriented:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply making the current inspection target easier to localize inside both waveform traces and heatmap cells
- This makes the tablet workspace feel more analysis-ready because the operator can now see not only which frame is selected, but also the exact sampled points and cells being inspected within that frame

### 44. Inspection delta cards

- Extended the bottom value-card workflow in `mobile/qml/Main.qml` so inspected-frame cards now explain how the selected frame differs from the current frame instead of only replacing the displayed values
- Added shell-level value-entry comparison fields that:
  - keep the inspected/current value card data on the existing displayed-value path
  - compute per-channel delta versus the current frame when an inspection selection is active
- The value cards now surface:
  - the inspected frame value
  - a signed `vs current` delta line for each visible channel while inspection is active
- This slice stays shell-level and analysis-oriented:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply making the inspection state more comparative and operator-readable without changing frame-source semantics
- This makes the tablet workspace feel more useful for review work because selecting a frame now answers not only "what is the value here?" but also "how far is it from the current state?" at a glance

### 45. Inspection shift emphasis

- Extended the inspection-delta workflow in `mobile/qml/Main.qml` so the strongest inspected-vs-current channel shift is now surfaced explicitly instead of being left to manual scanning across all value cards
- Added shell-level inspection-shift helpers that:
  - derive the strongest per-channel `deltaFromCurrent` entry from the existing displayed-value path
  - reuse that result in both comparison cues and value-card emphasis
- The mobile Display workspace now also surfaces:
  - a `Shift` cue in the waveform comparison summary row when inspection is active
  - a stronger bottom-card emphasis for the channel with the largest inspected-vs-current shift
- This slice stays shell-level and analytical:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply turning existing inspection delta data into a more glanceable operator signal
- This makes the tablet workspace feel more purposeful for review work because the operator no longer has to visually compare every card to discover which channel changed the most relative to the current frame

### 46. Inspection shift review severity

- Extended the inspection-shift workflow in `mobile/qml/Main.qml` so the strongest inspected-vs-current channel change now also carries a lightweight review severity instead of being presented only as a raw signed delta
- Added shell-level inspection-shift warning helpers that:
  - normalize the strongest inspected-vs-current delta against the current displayed spread
  - reuse the existing shell-level severity model to classify that shift
  - expose severity-aware colors and labels for review cues and value-card emphasis
- The mobile Display workspace now also surfaces:
  - `Review` wording in the waveform comparison cues when the strongest inspection shift is meaningfully large
  - a `Shift level` cue that reports the current shift severity and rough ratio versus spread
  - severity-aware styling for the strongest-shift value card
- This slice stays shell-level and heuristic:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply turning existing inspection delta data into a more graded review signal
- This makes the tablet workspace feel more practical for operator review because the strongest inspected change is now framed not only as "largest" but also as "probably worth another look"

### 47. Cross-plot inspection review cues

- Extended the inspection-review workflow in `mobile/qml/Main.qml` so the strongest inspected-vs-current shift is no longer emphasized only in waveform cues and value cards
- Reused the existing shell-level inspection-shift warning state to:
  - strengthen the selected waveform sample marker for the strongest-shift channel
  - strengthen the selected heatmap cell outline for that same channel row
  - surface matching `Shift` / `Review` plus `Shift level` cues in the heatmap comparison row
- This slice stays shell-level and presentation-oriented:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply making one inspection-review signal visible in more than one plot context
- This makes the tablet workspace feel more coherent because the same reviewed channel shift now reads consistently across waveform samples, heatmap rows, cue text, and value cards instead of being stranded in only one surface

### 48. Inspection review summary strip

- Extended the mobile Display value-card panel in `mobile/qml/Main.qml` with a compact inspection review strip that appears only while an inspection frame is active
- Added shell-level review-summary helpers that consolidate:
  - the inspected frame label
  - the current frame/session summary
  - the strongest inspected-vs-current shift
  - the current review level when the shift is meaningful
- The summary strip sits above the bottom value cards so the operator can read the inspection context before scanning individual channel values
- This slice stays shell-level and workflow-oriented:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply making the existing inspection/review state easier to consume as one compact operator summary
- This makes the tablet workspace feel less fragmented because the selected frame, current reference, strongest channel shift, and review severity are now grouped in one place rather than scattered across plot cues and cards

### 49. Inspection review panel sizing

- Hardened the mobile Display value-card panel sizing in `mobile/qml/Main.qml` after adding the inspection review summary strip
- The bottom value panel now:
  - keeps the existing compact height when no inspection frame is active
  - grows only while the inspection review strip is visible
  - gives the card scroller a higher minimum height when inspection cards include the extra `vs current` line
- This slice stays shell-level and layout-focused:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply giving the new review summary and taller inspection value cards stable vertical space
- This keeps the tablet review workflow usable by avoiding cramped or clipped value cards once inspection mode is active

### 50. Inspection current-value fallback

- Hardened the mobile Display inspection comparison path in `mobile/qml/Main.qml` so inspected-vs-current review data stays safe when the active current-frame values are missing or not ready yet
- The shell now:
  - normalizes `activeCurrentFrameValues()` to an empty list when the backend has no current values
  - computes `vs current` deltas only when both inspected and current channel values exist and are finite
  - suppresses comparison state for channels that cannot be compared instead of emitting misleading zero deltas
- This slice stays shell-level and defensive:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply protecting the inspection/review workflow during empty live-preview or no-current-frame states
- This keeps the tablet review workflow stable while switching sources, waiting for live frames, or inspecting data before a current reference is available

### 51. Display filter semantics summary

- Clarified the mobile Display filter semantics in `mobile/qml/Main.qml` so the operator can see not only whether the view is raw or pattern-filtered, but also the active cutoff value when filtering is enabled
- Added a shell-level filter summary helper that reports:
  - `Raw | filter off` when display filtering is disabled
  - `Pattern | cutoff <N> Hz` when display filtering is enabled
- Reused that summary in:
  - the compare-layout summary strip
  - the Display metadata grid
- This slice stays shell-level and semantic:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply making the already-active shared filter state clearer in the analysis context
- This moves the mobile workspace closer to an explicit cutoff story across imported/live and waveform/heatmap views without changing the underlying filter pipeline

### 52. Display filter scope clarification

- Extended the mobile Display filter semantics in `mobile/qml/Main.qml` so the operator can also see the scope affected by the current raw/pattern filter state
- Added a shell-level filter-scope summary that reports whether the active filter context is:
  - imported preview
  - live preview
  - shared across waveform and C-scan display surfaces
- Reused that scope in:
  - the compare-layout summary strip
  - the Display metadata grid
  - the inspection review summary strip
- This slice stays shell-level and semantic:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply making the already-shared preview/filter behavior explicit to the operator
- This further clarifies the cutoff story by making it visible that waveform and C-scan are not separate filter domains in the mobile workspace; they reflect the same active imported/live preview processing state

### 53. Plot-local filter cues

- Extended the compare-layout plot cue rows in `mobile/qml/Main.qml` so filter semantics are now visible near each plot instead of only in the higher-level summary and metadata sections
- Added shell-level plot-local filter cues that surface:
  - the current raw/pattern filter state for waveform comparison
  - the current raw/pattern filter state plus shared preview scope for heatmap comparison
- This slice stays shell-level and contextual:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply repeating the already-shared filter state closer to where the operator is visually reading the plots
- This makes the tablet workspace easier to scan because the operator no longer has to look back up to the summary strip to confirm how the current waveform or C-scan view is being processed

### 54. Filter effect clarification

- Clarified the mobile Display filter effect semantics in `mobile/qml/Main.qml` after verifying the real data flow in the shared preview and recording services
- The shell now explicitly communicates that the active raw/pattern filter affects:
  - preview surfaces only
  - not imported source data
  - not live recording persistence, which stays raw
- Reused that effect summary in:
  - the compare-layout summary strip
  - the Display metadata grid
  - the inspection review summary strip
- This slice stays shell-level and evidence-driven:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply making the already-implemented preview-only filter effect explicit to the operator
- This closes another part of the cutoff story by distinguishing "how the data is viewed" from "what is actually stored or imported"

### 55. Desktop TCP session-state source convergence

- Routed the desktop TCP receiver path one step closer to the shared live-capture boundary
- `SerialController` can now receive the shared `TransportSessionService` and passes it down only to the TCP receiver adapter
- `TcpDataReceiver` now injects that service into its `LiveTcpCaptureService`, so TCP listening, client connection, disconnect, data-received, and transport-error state can originate from the shared TCP capture service instead of being reinterpreted in `MainWindow`
- Added a `LiveTcpCaptureService` switch for transport-session frame-index updates:
  - mobile live TCP keeps using the shared service's internal live-preview frame index
  - desktop TCP disables that frame-index update because the desktop authoritative frame index is produced after `AcquisitionController` appends to `SessionDataStore`
- `MainWindow::wireAcquisitionSignals()` no longer manually forwards `SerialController::transportConnectedChanged` or raw `dataParsed` events into `markTransportConnected(...)` / `markDataReceived()`
- Desktop acquisition lifecycle and stored-frame updates still remain in the desktop controller flow:
  - generic start/stop UI state stays in `MainWindow`
  - stored frame index/channel count still flows from `AcquisitionController::dualDataReady`
- This keeps serial adapters desktop-specific while letting the TCP transport/session phase model continue converging with the mobile shared-core TCP service

### 56. Acquisition start-stop ownership split cleanup

- Continued the desktop live-session cleanup so acquisition started/stopped state is no longer written from `MainWindow`
- `SerialController` now updates the shared `TransportSessionService` directly for serial-mode acquisition start/stop after the receiver is successfully opened and when it is later stopped
- TCP-mode acquisition start/stop continues to originate from `LiveTcpCaptureService`, which already owns TCP listen lifecycle and therefore remains the correct shared-state source for TCP shells
- `MainWindow::wireAcquisitionSignals()` now keeps only desktop-shell responsibilities for acquisition start/stop:
  - nav/button running state
  - page switching
  - auto-calibration availability
  - display-range refresh
- This leaves the shared transport/session lifecycle split as:
  - serial: `SerialController`
  - TCP: `LiveTcpCaptureService`
  - stored frame index/channel count: `AcquisitionController`
- That split is closer to a reusable core boundary because the desktop shell no longer needs to know which transport path should emit shared start/stop session state

### 57. Shared imported-session status boundary

- Added `data/ImportedSessionState.*` as a shared runtime-state object for imported offline playback summary
- Added `data/ImportedSessionService.*` as a shared service boundary above that state
- The shared imported-session state now carries:
  - imported file path
  - imported frame count
  - imported channel count
  - imported status text
  - last import error text
- Desktop `ImportController` now reports import success/failure through `ImportedSessionService` instead of leaving imported-session summary semantics purely in `MainWindow`
- `MainWindow` now subscribes to the shared imported-session status text and mirrors it into the desktop status label while the app is not in live acquisition mode
- `MobileSessionFacade` now owns and consumes the same shared imported-session state instead of keeping separate shell-local cached fields for:
  - imported file path
  - imported frame count
  - imported channel count
- This keeps the boundary narrow on purpose:
  - `ImportedSessionService` owns import-summary semantics
  - `ImportedPlaybackService` still owns playback window/current-frame snapshot semantics
  - desktop-specific panel switching and status-bar toasts remain in `MainWindow`
- This gives imported offline playback the first reusable shared status layer parallel to the existing transport/session state without over-collapsing playback UI concerns into the core

### 58. Imported reset/error status closure

- Tightened the imported offline playback status boundary after adding `ImportedSessionService`
- Mobile `clearImportedData()` now treats clear/reset as a shared imported-session state transition through `ImportedSessionService::markImportedCleared()`
- Mobile import failure paths now also report errors into the shared imported-session service instead of only setting the facade-level `lastError`
- `MobileSessionFacade` now exposes the shared imported-session status fields directly to QML:
  - `importedStatusText`
  - `importedLastError`
- The mobile Session page now renders those shared imported status/error fields in the Imported session panel
- This means imported success, clear/reset, and import error status now share one core-backed state source across desktop and mobile shells
- The global mobile `lastError` remains available as a broad shell-level notification channel, but imported-session-specific errors now have their own shared state path

### 59. Compare-workspace alert focus summary

- Extended the mobile compare Display workspace in `mobile/qml/Main.qml` with a shell-level `currentAlertFocus()` summary layer
- The new summary does not add a new shared-core anomaly service; it deliberately reuses existing shell-level signals that already existed in the workspace:
  - waveform outlier warning
  - waveform viewport drift warning
  - heatmap contrast warning
  - inspection shift warning
- The compare summary strip now includes an `Alert focus` entry, and the workspace also renders a dedicated focus card that surfaces:
  - which surface currently deserves attention (`Waveform`, `C-scan`, or `Inspect`)
  - the current severity (`Alert`, `Watch`, or `Normal`)
  - the strongest candidate detail line and ratio
- Candidate focus items are ranked in QML by severity first and ratio second, so the operator sees one unified "what to look at now" hint instead of manually reconciling multiple cue rows
- This slice stays shell-level and workflow-oriented:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply consolidating already-derived anomaly/review cues into one more glanceable operator summary
- This gives future migration slices a cleaner landing zone for threshold tuning, cross-plot linked highlighting, or richer review workflows because the workspace now has an explicit "current alert focus" concept instead of only parallel independent cues

### 60. Alert-focus linked highlighting

- Extended the compare Display workspace in `mobile/qml/Main.qml` so the new shell-level `currentAlertFocus()` concept now also drives plot-local rendering instead of only summary text
- Added shell-level focus targeting details to the existing alert-focus candidates, such as the relevant:
  - channel index
  - frame index
  - viewport-local heatmap frame index when needed
- Reused those target details to add linked highlight treatment across the compare workspace:
  - waveform compare view now draws a stronger alert-focus overlay for the focused channel plus a focused sample marker at the relevant frame
  - heatmap compare view now outlines the focused heatmap cell and shades the full focused row/column context
  - bottom value cards now visually elevate whichever channel matches the current alert focus, even when that focus is distinct from the older outlier/inspection-shift emphasis
- This slice stays shell-level and presentation-oriented:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply letting one already-derived operator focus read consistently across summary, plot, and value-card surfaces
- This makes the tablet compare workflow feel less fragmented because the operator no longer has to mentally map a summary cue back onto the waveform, C-scan, and channel cards by hand

### 61. Focus-aware cue filtering and ordering

- Extended the compare cue rows in `mobile/qml/Main.qml` so they now react to the shell-level `currentAlertFocus()` state instead of staying as one flat unordered list
- Added shell-level cue-decoration helpers that:
  - determine whether the current alert focus is relevant to the waveform or heatmap surface
  - identify which cue labels are most relevant to the current focus type
  - classify lower-priority context cues so they can visually step back without being removed
- Reused those helpers so both waveform and heatmap comparison cue rows now:
  - prepend a compact `Focus` cue when the current alert focus matches that surface
  - move focus-relevant cues such as `Alert`, `Review`, `Outlier`, `Drift`, `Hotspot`, or `Contrast` ahead of purely contextual cues
  - render focus-priority cues as lightly framed chips while dimming secondary context cues
- This slice stays shell-level and workflow-oriented:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply changing how already-derived cues are ordered and emphasized so the operator can scan them faster
- This makes the compare workspace less chatty because the most relevant explanation for the current focus now surfaces first, while viewport/filter/context cues still remain available without competing equally for attention

### 62. Manual alert-focus pinning

- Extended the compare Display workspace in `mobile/qml/Main.qml` with a shell-local manual pinning path for the existing alert-focus workflow
- Added shell-level pinning state:
  - `displayAlertFocusPinned`
  - `pinnedAlertFocus`
  - an `effectiveAlertFocus()` helper that lets summary, cue ordering, linked highlighting, and value cards all read one shared effective focus source
- The compare toolbar now exposes a `Pin focus` / `Pinned focus` toggle so the operator can freeze the current alert focus instead of always following the latest auto-ranked anomaly/review cue
- The alert-focus summary card and compare summary strip now show the pinned state explicitly, while the existing linked-highlighting surfaces continue to read the effective focus instead of the raw auto focus
- Added shell-level pinning cleanup rules so pinned focus is cleared or invalidated when:
  - the display source changes
  - compare layout is exited
  - the pinned channel is no longer visible
  - an inspection-derived pinned focus loses its active inspected frame
- This slice stays shell-level and workflow-oriented:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply giving the operator a way to hold attention on one already-derived focus target while the underlying live or imported state keeps moving
- This makes the tablet workflow feel less jumpy because the operator can now pause on one anomaly/review target long enough to compare waveform, C-scan, and value cards without the focus immediately shifting elsewhere

### 63. Focus-to-inspection handoff

- Extended the compare Display workspace in `mobile/qml/Main.qml` so the current effective alert focus can now hand off directly into the existing inspection workflow
- Added shell-level helpers that:
  - determine whether the current effective focus has a valid inspectable frame index
  - move the current inspection target to that focus frame when requested
  - summarize whether the current focus is only pinned, already inspected, or still waiting to be inspected
- Reused those helpers so the compare workspace now exposes `Inspect focus` actions in:
  - the compare toolbar
  - the alert-focus summary card
- The inspection review summary strip now also includes a compact `Focus` state line that explains whether the current focus is:
  - auto/pinned only
  - available to inspect
  - already aligned with the current inspected frame
- This slice stays shell-level and workflow-oriented:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply reducing the friction between "this is the current anomaly/review target" and "now inspect that frame in detail"
- This makes the compare workflow feel more continuous because the operator no longer has to manually retarget the plots after deciding that the highlighted focus is worth deeper frame-by-frame review

### 64. Focus-channel isolation

- Extended the mobile Display focus/review workflow in `mobile/qml/Main.qml` with a shell-level focus-channel isolation action
- Added QML helpers that:
  - derive the current effective alert-focus channel
  - determine whether that focus channel can be isolated
  - detect whether the focus channel is already the only visible channel
  - temporarily hide all other channels and keep the focused channel visible
  - summarize the focus-channel visibility state in the channel legend
- Reused the existing `MobileSessionFacade` channel-visibility invokables instead of adding new shared-core or C++ state:
  - `setAllDisplayChannelsVisible(false)`
  - `setDisplayChannelVisible(focusChannel, true)`
  - `setAllDisplayChannelsVisible(true)` for restore
- The mobile Display workspace now exposes `Solo focus` / `Restore channels` actions in:
  - the compare toolbar
  - the channel legend header
  - the alert-focus summary card
- This slice stays shell-level and workflow-oriented:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply making the current focus easier to review by reducing visual channel clutter on demand
- This pairs with the earlier focus-to-inspection handoff: after jumping to a focus frame, the operator can now isolate the relevant channel without manually toggling every chip in the legend

### 65. Focus-channel restore snapshot

- Tightened the mobile focus-channel isolation workflow in `mobile/qml/Main.qml` so restoring channels no longer means blindly showing every channel
- Added shell-local `focusChannelVisibilitySnapshot` state plus helpers that:
  - capture the channel visibility set before `Solo focus` hides other channels
  - restore each channel back to its prior visible/hidden state
  - clear the snapshot when the user manually changes channel visibility through `Show all`, `Hide all`, or individual channel chips
  - discard stale snapshots when the display source/layout or active channel model changes
- `Restore channels` / `Restore focus` now uses the snapshot restore path when available, and only falls back to `Show all` when no snapshot exists
- The channel legend summary now distinguishes a normal isolated focus from one that can restore the previous visibility set
- This slice stays shell-level and workflow-oriented:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply preserving the operator's pre-existing channel selection while using focus-channel isolation as a temporary review aid
- This makes the `Solo focus` workflow less destructive because operators who had already hidden noisy channels can review one focused channel and then return to their curated set instead of losing that context

### 66. Alert-threshold context summary

- Clarified the mobile Display alert threshold workflow in `mobile/qml/Main.qml`
- Extracted the warning threshold calculation out of `anomalySeverityLevel(...)` into a shared QML helper:
  - `anomalySeverityThresholds()`
- The classification path and the display path now read the same computed threshold values, so UI text cannot drift away from the actual Watch/Alert decision logic
- Added shell-level alert-threshold summaries that expose:
  - the current Watch threshold
  - the current Alert threshold
  - the current focus ratio relative to those thresholds
- Reused those summaries in:
  - the Display metadata grid
  - the compare summary strip
  - the alert-focus summary card
- This slice stays shell-level and explanatory:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply making the already-existing alert sensitivity model legible to the operator
- This gives the next threshold/highlight workflow a cleaner foundation because the active thresholds are now first-class QML values instead of being buried inside one classification function

### 67. Alert-threshold distance explanation

- Extended the mobile Display alert-threshold workflow in `mobile/qml/Main.qml` so the operator can see how close the current effective alert focus is to the next warning boundary
- Added a shell-level `alertFocusThresholdDistanceSummary()` helper that reuses `anomalySeverityThresholds()` and reports:
  - how far a normal focus is from `Watch`
  - how far a watch-level focus has passed `Watch` and how far it remains from `Alert`
  - how far an alert-level focus has passed `Alert`
- Reused that distance summary in:
  - the alert-focus summary card
  - the inspection review strip
- This slice stays shell-level and explanatory:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply turning the existing threshold math into review-readable context
- This improves pinned-focus review because a frozen focus now communicates not only its current severity, but whether it is barely over a threshold or strongly beyond it

### 68. Alert-threshold position bar

- Extended the mobile Display alert-focus card in `mobile/qml/Main.qml` with a lightweight threshold-position bar
- Added `alertFocusThresholdPosition()` as a small QML helper that clamps the current effective focus ratio to the 0-100% range for presentation
- The alert-focus card now renders:
  - a neutral 0-100% basis bar
  - a filled segment up to the current focus ratio
  - a Watch threshold marker from `anomalySeverityThresholds().watch`
  - an Alert threshold marker from `anomalySeverityThresholds().high`
  - a colored focus marker at the current ratio
- Increased the alert-focus card height slightly so the ratio text, distance explanation, and threshold bar have stable space
- This slice stays shell-level and explanatory:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply making the existing threshold math more visually scannable
- This makes pinned-focus review faster because the operator can now see whether the current focus is below Watch, between Watch and Alert, or beyond Alert without parsing only text

### 69. Pinned-focus threshold reinterpretation

- Tightened the mobile pinned-focus threshold workflow in `mobile/qml/Main.qml`
- Before this slice, pinning an alert focus froze not only the target/ration detail, but also the severity level and colors that were computed under the old alert sensitivity context
- Added a shell-level `reinterpretAlertFocus(...)` helper so `effectiveAlertFocus()` now:
  - keeps the pinned target, ratio, frame, channel, and detail stable
  - recomputes the severity level from the current `anomalySeverityThresholds()`
  - recomputes card/cue colors from the current interpreted level
  - preserves inspection-shift delta direction for inspect-derived pinned focus coloring
- The `Alerts` sensitivity selector now also requests plot repaint after changing sensitivity so threshold/color interpretation updates immediately on the canvases
- This slice stays shell-level and semantic:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply making pinned focus behave as "same target under current threshold context" rather than "old target plus stale old threshold interpretation"
- This makes pinned-focus review more consistent because changing Low/Balanced/High sensitivity now changes the interpretation of the frozen focus without losing the focus itself

### 70. Pinned-focus interpretation delta

- Extended the pinned-focus threshold workflow in `mobile/qml/Main.qml` so the shell now remembers the interpretation context that existed when the focus was pinned
- The pinned focus snapshot now keeps:
  - the original pinned severity level
  - the alert sensitivity label active at pin time
  - the existing target, ratio, frame, channel, detail, and inspection delta
- Added `pinnedAlertFocusInterpretationSummary()` so the alert-focus card can explain whether the current threshold context:
  - leaves the pinned interpretation unchanged
  - keeps the same severity under a different sensitivity mode
  - changes the pinned focus from one severity to another, such as `Pinned Watch (Balanced) -> Alert (High)`
- The extra interpretation line is shown only while a focus is pinned, so automatic focus review stays visually quieter
- This slice stays shell-level and explanatory:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply preserving and comparing the threshold interpretation context around one pinned review target
- This makes sensitivity tuning during pinned-focus review more understandable because the operator can see whether changing `Low` / `Balanced` / `High` actually changed the judgment or only the displayed threshold basis

### 71. Inspection review pinning

- Extended the mobile inspection-review workflow in `mobile/qml/Main.qml` so the operator can pin the current inspected-vs-current shift directly as the active alert focus
- Added shell-level helpers:
  - `currentInspectionShiftFocus()`
  - `canPinInspectionShiftFocus()`
  - `pinInspectionShiftFocus()`
- These helpers reuse the existing inspection-shift warning data and build a pinned `Inspect` focus from:
  - strongest inspected-vs-current channel
  - current inspection frame
  - current shift ratio/severity
  - signed delta direction
- The bottom inspection review panel now exposes a `Pin review` / `Review pinned` action beside the inspected-frame header
- This gives inspection review an explicit handoff back into the shared alert-focus workflow, even when automatic waveform or heatmap anomalies would otherwise outrank the current inspected shift
- Increased the active inspection review panel height slightly so the new header action and existing review/value rows do not feel cramped
- This slice stays shell-level and workflow-oriented:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply making the reviewed frame/channel shift eligible for the same pinned focus, threshold, cue, linked-highlight, and solo-channel workflows as auto-derived alert focus

### 72. Inspection review pin toggle

- Tightened the inspection review pinning workflow in `mobile/qml/Main.qml`
- Added `inspectionShiftFocusIsPinned()` so the shell can tell whether the current inspected-vs-current shift is already the active pinned `Inspect` focus
- `Pin review` now behaves as a toggle:
  - when the current review shift is not pinned, it pins that shift as before
  - when the current review shift is already pinned, the action changes to `Unpin review` and clears the pinned focus
- This slice stays shell-level and interaction-oriented:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply making the review pin action reversible from the same place it was created
- This reduces review friction because the operator no longer has to move back to the top toolbar or focus card just to release a review-specific pinned focus

### 73. Inspection clear and review pin alignment

- Tightened the mobile inspection-review clear workflow in `mobile/qml/Main.qml`
- `clearInspection()` now intentionally clears a pinned `Inspect` review focus when the currently inspected shift is the active pinned focus, instead of relying only on later invalidation through inspection-frame change handlers
- The Display toolbar now changes `Clear inspect` to `Clear review` while the current inspected shift is pinned, making the destructive scope of the action visible before the operator taps it
- The inspection review summary strip now includes a `Review pin` status entry that distinguishes:
  - `Pinned to review`
  - `Ready to pin`
  - `Other focus pinned`
  - no review focus states
- This slice stays shell-level and interaction-oriented:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is simply making review clear/pin state explicit and reversible in the tablet Display workspace
- This reduces ambiguity around pinned inspection review because clearing the active review now has one deliberate outcome: both the inspection cursor and its review-specific pinned focus are released together

### 74. Inspection review focus alignment

- Extended the mobile inspection-review summary in `mobile/qml/Main.qml` with explicit review-vs-alert focus alignment status
- Added `alertFocusMatchesInspectionShift(...)` so the shell can compare an arbitrary alert focus against the current inspected-vs-current review shift by:
  - source
  - inspected frame index
  - strongest shifted channel
- Added `inspectionReviewFocusAlignmentSummary()` and surfaced it in the inspection review strip as `Review focus`
- The new summary distinguishes whether the current review shift is:
  - the active automatic alert focus
  - pinned as the effective alert focus
  - superseded by another pinned alert focus
  - lower priority than a different automatic alert source
- This slice stays shell-level and review-oriented:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - the mobile shell is making the relationship between inspection review, alert focus, and pinned focus legible without changing the ranking model
- This improves the tablet APP review loop because operators can now tell whether the frame/channel they are reviewing is the same target driving global alert highlights, or whether another anomaly currently leads the workspace

### 75. Android package identity and network metadata

- Tightened the Android package template under `mobile/android/`
- Added a repository-owned vector launcher icon at `mobile/android/res/drawable/icon.xml`
  - the manifest already referenced `@drawable/icon`
  - before this slice the package template did not contain a drawable icon resource, which would be a packaging-time gap on a real Android build path
- Extended `mobile/android/AndroidManifest.xml` with:
  - `ACCESS_NETWORK_STATE`, matching the TCP/Wi-Fi live-capture direction and allowing the app to inspect network state when Android runtime validation begins
  - an optional `android.hardware.wifi` feature declaration, keeping the APK installable on devices without Wi-Fi while documenting the TCP-first operating mode
  - `android:description="@string/app_description"` on the application node
- Extended `mobile/android/res/values/strings.xml` with an app description for the Android package metadata
- This slice stays Android-packaging-only:
  - shared-core contracts are unchanged
  - desktop behavior is unchanged
  - QML behavior is unchanged
  - the current host-side mobile shell still builds without needing Android SDK/NDK tooling
- This does not prove a complete APK build yet, because the local Qt-for-Android ABI, Android SDK/NDK, JDK 21+, and `adb` gaps still remain
- It does make the repo-side Android template closer to a real app package by resolving a manifest resource reference and making the TCP/Wi-Fi package intent explicit

### 76. Shared storage root visibility

- Tightened the shared storage-path boundary used by both desktop and mobile
- Added `StoragePathManager::defaultStorageRootDirectory()` in `data/StoragePathManager.*`
  - the existing default CSV directory remains `<storage root>/captures`
  - the existing default image directory remains `<storage root>/images`
  - the root now has an explicit shared-core API instead of being hidden as a file-local helper
- Rewrote `StoragePathManager.cpp` as ASCII-only text while preserving the existing settings keys, default values, and behavior
- Replaced corrupted directory error strings with stable English messages:
  - `Failed to create <name>: <path>`
  - `<name> is not a valid directory: <path>`
- Exposed the storage root through `MobileSessionFacade::storageRootDirectory`
- Updated the mobile Settings snapshot in `mobile/qml/Main.qml` so operators can see:
  - storage root
  - CSV directory
  - image directory
- This slice changes a shared-core contract in a small, additive way:
  - desktop callers continue using the existing CSV/image directory APIs
  - mobile gains a clearer explanation of where Android app-local captures and exports are rooted
  - error reporting is safer across Windows, MinGW, and future Android logs because it no longer depends on damaged source encoding
- This improves the tablet APP migration because live-session recording, CSV export/replay, recent-session discovery, and Settings diagnostics now share an explicit root-directory concept that can later be validated on real Android app storage

### 77. Mobile storage readiness status

- Tightened the mobile Settings diagnostics in `mobile/MobileSessionFacade.*` and `mobile/qml/Main.qml`
- Added dedicated storage-check state to the mobile facade:
  - `storageStatusText`
  - `storageReady`
  - `storageStatusChanged`
- `ensureDirectories()` now updates this storage-specific status after checking:
  - shared CSV directory
  - shared image directory
  - live-session CSV file preparation
- The mobile Settings snapshot now displays the storage status independently from the general `lastError`
- `lastError` is still shown when it contains a different error, so import/TCP/playback failures remain visible without being mistaken for the latest storage check result
- This slice stays mobile-shell oriented:
  - shared storage behavior is unchanged
  - desktop behavior is unchanged
  - the mobile shell now has a clearer diagnostic surface for Android runtime validation
- This improves the tablet APP migration because real-device testing can distinguish "app storage is ready" from unrelated transport/import errors when validating live-session recording, CSV export, replay, and app-local file paths

### 78. Android readiness helper script

- Added `scripts/check_android_readiness.ps1` as a read-only local Android readiness diagnostic
- The helper checks:
  - Qt root
  - Qt-for-Android ABI directory, defaulting to `android_arm64_v8a`
  - Qt Android `qt-cmake.bat`
  - `ANDROID_SDK_ROOT` / `ANDROID_HOME`
  - Android platform `android-36`
  - Android Build Tools `36.0.0`
  - Android NDK `27.2.12479018`
  - repository Android manifest, launcher icon, and FileProvider path resources
  - `java` on `PATH`
  - `adb` on `PATH`
- Updated `docs/android-mobile-readiness.md` so the validation sequence starts with the helper script, including a full `powershell.exe -ExecutionPolicy Bypass` invocation for machines where direct script execution is blocked
- Ran the helper on this workspace:
  - repository Android package resources were found
  - Qt root was found
  - Qt-for-Android ABI, Android SDK/NDK, `java`, and `adb` remain missing
- This slice stays tooling/documentation oriented:
  - no app runtime behavior changed
  - no desktop behavior changed
  - no unvalidated Android preset was added
- This improves the migration because future Android setup work now has an executable gate instead of relying only on a prose checklist

### 79. Guarded Android configure helper

- Added `scripts/configure_android_mobile.ps1` as a guarded Android configure helper
- The helper:
  - accepts Qt root, Android ABI, build directory, generator, Android platform, Build Tools, and NDK version parameters
  - runs `scripts/check_android_readiness.ps1` first
  - exits before invoking `qt-cmake` if readiness checks fail
  - defaults the Android build directory to `build/qt-android-arm64`
  - invokes the Qt-for-Android `qt-cmake.bat` with `DRAWLINE_BUILD_MOBILE_SKELETON=ON` only after the local Android toolchain gate passes
- Updated `docs/android-mobile-readiness.md` so the Android configure step points first to this guarded helper, while still documenting the underlying `qt-cmake` command
- Ran the helper on this workspace:
  - it reported the existing missing Android toolchain prerequisites
  - it did not attempt Android configure
  - it did not create `build/qt-android-arm64`
- This slice stays tooling/documentation oriented:
  - no app runtime behavior changed
  - no desktop behavior changed
  - no Android preset was added before a real Qt-for-Android configure path can be validated
- This improves the migration because once the Android SDK/NDK/JDK/Qt ABI are installed, the first configure attempt is scripted and guarded instead of being copied manually from docs

### 80. Guarded Android package build helper

- Added `scripts/build_android_mobile.ps1` as a guarded Android package build helper
- The helper:
  - accepts Qt root, Android ABI, build directory, package target, CMake path, parallelism, Android platform, Build Tools, and NDK version parameters
  - runs `scripts/check_android_readiness.ps1` first
  - exits before invoking CMake if readiness checks fail
  - requires the Android build directory and `CMakeCache.txt` to already exist
  - verifies the cache looks like an Android CMake build rather than a host MinGW build
  - verifies `DRAWLINE_BUILD_MOBILE_SKELETON=ON` before building a package target
  - defaults to the Qt Android `apk` target, with `aab` and `aar` also accepted for later packaging flows
  - reports candidate package artifacts after a successful build
- Updated `docs/android-mobile-readiness.md` so the validation sequence now uses this helper for the package-build step and documents the underlying `cmake --build ... --target apk` command
- Ran the helper on this workspace:
  - it reported the existing missing Android toolchain prerequisites
  - it did not attempt the Android package build
  - it kept the host-side build directories unchanged
- This slice stays tooling/documentation oriented:
  - no app runtime behavior changed
  - no desktop behavior changed
  - no Android build success is claimed before a real Qt-for-Android toolchain exists
- This improves the migration because once Android prerequisites are installed, the configure and package-build path is scripted end to end through guarded repository commands instead of relying on manual command transcription

### 81. Guarded Android deploy helper

- Added `scripts/deploy_android_mobile.ps1` as a guarded Android device deployment helper
- The helper:
  - accepts Qt root, Android ABI, build directory, APK path, package name, activity name, device serial, downgrade allowance, Android platform, Build Tools, and NDK version parameters
  - runs `scripts/check_android_readiness.ps1` first
  - exits before searching for APKs, calling `adb`, or installing anything if readiness checks fail
  - finds the newest APK under the Android build directory when `-ApkPath` is not supplied
  - resolves `adb` from `PATH` or the configured Android SDK Platform Tools directory
  - checks connected/authorized devices and requires `-DeviceSerial` when more than one device is available
  - installs the APK with `adb install -r`, adding `-d` only when `-AllowDowngrade` is requested
  - uses `aapt` or `aapt2` when available to infer the package name and launchable activity
  - launches the app with `am start` when the activity is known, otherwise falls back to `monkey` when the package name is known
  - allows `-PackageName` and `-ActivityName` overrides for APKs whose metadata cannot be detected locally
- Updated `docs/android-mobile-readiness.md` so the validation sequence now includes guarded deploy/launch after package build
- Ran the helper on this workspace:
  - it reported the existing missing Android toolchain prerequisites
  - it did not search for an APK
  - it did not invoke `adb`
  - it did not attempt device deployment
- This slice stays tooling/documentation oriented:
  - no app runtime behavior changed
  - no desktop behavior changed
  - no real device launch is claimed before Android SDK/JDK/adb/Qt-for-Android are installed and an APK exists
- This improves the migration because the eventual Android validation path is now scripted through readiness, configure, package build, install, and launch gates rather than stopping at APK creation

### 82. Mobile TCP listener network diagnostics

- Tightened the mobile TCP/Wi-Fi setup workflow in `mobile/MobileSessionFacade.*` and `mobile/qml/Main.qml`
- Added mobile facade diagnostics:
  - `localIpv4Addresses`
  - `preferredLocalIpv4Address`
  - `tcpListenerEndpointSummary`
  - `networkDiagnosticsChanged`
- The facade now enumerates non-loopback IPv4 addresses through Qt Network and exposes a preferred local IPv4 candidate for tablet-side listener setup
- The Connect page now shows:
  - the configured TCP listener endpoint
  - the preferred local IPv4 when it differs from the configured host
  - all detected local IPv4 candidates
  - a `Use local IP` action that copies the preferred detected address into the TCP host field
- This slice stays mobile-shell and diagnostics oriented:
  - shared acquisition protocol behavior is unchanged
  - desktop behavior is unchanged
  - Android packaging behavior is unchanged
- This improves the tablet APP migration because TCP-first field setup now gives operators a visible answer to "which tablet IP should the device connect to?" before real Android runtime validation begins

## Validation Status

- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-debug --parallel`: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe -S . -B build/qt-mingw-mobile ... -D DRAWLINE_BUILD_MOBILE_SKELETON=ON`: configured successfully
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-mobile --target drawLineMobileShell --parallel`: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-debug --parallel` after alert-focus summary slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-mobile --target drawLineMobileShell --parallel` after alert-focus summary slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-mobile --target drawLineMobileShell --parallel` after alert-focus linked-highlighting slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-debug --parallel` after alert-focus linked-highlighting slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-mobile --target drawLineMobileShell --parallel` after focus-aware cue filtering slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-debug --parallel` after focus-aware cue filtering slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-mobile --target drawLineMobileShell --parallel` after manual alert-focus pinning slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-debug --parallel` after manual alert-focus pinning slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-mobile --target drawLineMobileShell --parallel` after focus-to-inspection handoff slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-debug --parallel` after focus-to-inspection handoff slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-mobile --target drawLineMobileShell --parallel` after focus-channel isolation slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-debug --parallel` after focus-channel isolation slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-mobile --target drawLineMobileShell --parallel` after focus-channel restore snapshot slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-debug --parallel` after focus-channel restore snapshot slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-mobile --target drawLineMobileShell --parallel` after alert-threshold context summary slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-debug --parallel` after alert-threshold context summary slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-mobile --target drawLineMobileShell --parallel` after alert-threshold distance explanation slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-debug --parallel` after alert-threshold distance explanation slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-mobile --target drawLineMobileShell --parallel` after alert-threshold position bar slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-debug --parallel` after alert-threshold position bar slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-mobile --target drawLineMobileShell --parallel` after pinned-focus threshold reinterpretation slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-debug --parallel` after pinned-focus threshold reinterpretation slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-mobile --target drawLineMobileShell --parallel` after pinned-focus interpretation delta slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-debug --parallel` after pinned-focus interpretation delta slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-mobile --target drawLineMobileShell --parallel` after inspection review pinning slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-debug --parallel` after inspection review pinning slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-mobile --target drawLineMobileShell --parallel` after inspection review pin toggle slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-debug --parallel` after inspection review pin toggle slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-debug --parallel` after inspection clear/review pin alignment slice: passed (`ninja: no work to do`)
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-mobile --target drawLineMobileShell --parallel` after inspection clear/review pin alignment slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-debug --parallel` after inspection review focus alignment slice: passed (`ninja: no work to do`)
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-mobile --target drawLineMobileShell --parallel` after inspection review focus alignment slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-debug --parallel` after Android package identity/network metadata slice: passed (`ninja: no work to do`)
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-mobile --target drawLineMobileShell --parallel` after Android package identity/network metadata slice: passed (`ninja: no work to do`)
- Static package-resource check after Android package identity/network metadata slice: `@drawable/icon`, `@string/app_description`, `ACCESS_NETWORK_STATE`, and optional `android.hardware.wifi` are present in `mobile/android/`
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-debug --parallel` after shared storage root visibility slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-mobile --target drawLineMobileShell --parallel` after shared storage root visibility slice: passed
- Static storage check after shared storage root visibility slice: corrupted storage-path error text is no longer present in `StoragePathManager.*`, and `storageRootDirectory` is exposed through the mobile facade/QML Settings snapshot
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-debug --parallel` after mobile storage readiness status slice: passed (`ninja: no work to do`)
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-mobile --target drawLineMobileShell --parallel` after mobile storage readiness status slice: passed
- Static QML/facade check after mobile storage readiness status slice: `storageStatusText`, `storageReady`, `setStorageStatus(...)`, and `storageStatusChanged` are present and used by the Settings snapshot
- `C:\Windows\System32\WindowsPowerShell\v1.0\powershell.exe -ExecutionPolicy Bypass -File scripts/check_android_readiness.ps1` after Android readiness helper slice: ran successfully and reported missing Android toolchain prerequisites, with repository Android template resources present
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-debug --parallel` after Android readiness helper slice: passed (`ninja: no work to do`)
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-mobile --target drawLineMobileShell --parallel` after Android readiness helper slice: passed (`ninja: no work to do`)
- `C:\Windows\System32\WindowsPowerShell\v1.0\powershell.exe -ExecutionPolicy Bypass -File scripts/configure_android_mobile.ps1` after guarded Android configure helper slice: ran successfully as a gate, reported missing Android toolchain prerequisites, skipped `qt-cmake`, and did not create `build/qt-android-arm64`
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-debug --parallel` after guarded Android configure helper slice: passed (`ninja: no work to do`)
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-mobile --target drawLineMobileShell --parallel` after guarded Android configure helper slice: passed (`ninja: no work to do`)
- `C:\Windows\System32\WindowsPowerShell\v1.0\powershell.exe -ExecutionPolicy Bypass -File scripts/build_android_mobile.ps1` after guarded Android package build helper slice: ran successfully as a gate, reported missing Android toolchain prerequisites, and skipped the package build
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-debug --parallel` after guarded Android package build helper slice: passed (`ninja: no work to do`)
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-mobile --target drawLineMobileShell --parallel` after guarded Android package build helper slice: passed (`ninja: no work to do`)
- `C:\Windows\System32\WindowsPowerShell\v1.0\powershell.exe -ExecutionPolicy Bypass -File scripts/deploy_android_mobile.ps1` after guarded Android deploy helper slice: ran successfully as a gate, reported missing Android toolchain prerequisites, and skipped APK discovery/adb deployment
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-debug --parallel` after guarded Android deploy helper slice: passed (`ninja: no work to do`)
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-mobile --target drawLineMobileShell --parallel` after guarded Android deploy helper slice: passed (`ninja: no work to do`)
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-mobile --target drawLineMobileShell --parallel` after mobile TCP listener network diagnostics slice: passed
- `D:\tools\QT\Tools\CMake_64\bin\cmake.exe --build build/qt-mingw-debug --parallel` after mobile TCP listener network diagnostics slice: passed (`ninja: no work to do`)

## Known Environment Gaps

- Local Python still lacks `PyYAML`, so the skill validator cannot run out of the box
- The local Qt 6.11 MinGW install still warns about missing `Qt6TaskTree` through a QML dependency chain during configure
- Despite that warning, the `drawLineMobileShell` target built successfully in `build/qt-mingw-mobile`
- The current machine still lacks a Qt-for-Android ABI plus Android SDK/NDK/JDK/adb tooling, so Android configure/build/deploy validation remains blocked by environment setup rather than repository structure

## Next Migration Slice

1. Continue evolving the mobile Display workspace toward richer analysis ergonomics such as threshold/highlight workflows, pinned-focus threshold tuning, or deeper inspection-review actions driven from the current focus
2. Validate the new `content://` import path on a real Android runtime and only add a dedicated JNI/document bridge if Qt's built-in file integration proves insufficient
3. Consider whether a future desktop clear-import workflow should reuse `ImportedSessionService::markImportedCleared()`
4. Revisit filter semantics so the desktop, imported playback, live waveform preview, and live/imported heatmap previews all use the same explicit cutoff story
5. Decide whether the new session-workspace flow should grow richer shared-core contracts for retention limits, export naming/policy, resumable sessions, or curated recent-session metadata
6. Once a Qt-for-Android kit plus Android SDK/NDK/JDK/adb are available locally, validate the new `mobile/android/` package template plus the live-session CSV recording/export/replay workflow on a real Android configure/build/package/deploy/launch path

## Working Rules

1. Before continuing migration work, read this file and the repo-local migration skill
2. Record any new architecture decision back into this file in the same turn
3. Keep the desktop build working by default
4. Prefer mobile increments that stay optional, isolated, and independently verifiable
