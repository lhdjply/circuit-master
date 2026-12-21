# Changelog

All notable changes to this project are recorded here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and the version
numbering follows [Semantic Versioning](https://semver.org/).
The single source of truth for the version is the `VERSION` file at the
repository root (same form as the tag, e.g. `v0.4.0`).

## [Unreleased]

### Added

- **Hover coordinates on waveform traces**: hovering over a waveform trace shows
  only that trace's point coordinates (x time/frequency and y with units) and
  marks the point with a dot; the readout and dot stay visible while the mouse is
  on the trace and hide only when it leaves the trace/window; the live scope
  shows it only when paused.
- **Added an SPWM full-bridge inverter example**: 220 V DC is switched by four
  MOSFETs through an LC filter to produce a 50 Hz sine, using SPWM signal generators
  with optocoupler-isolated gate drives and bootstrap supplies.
- **Signal generator supports SPWM**: added an SPWM waveform; the existing frequency
  is the modulation frequency, with carrier frequency and modulation index fields.
  The live simulation's suggested step also follows the SPWM carrier frequency.
- **Click a pin to start wiring**: in Select mode the cursor turns into a crosshair over
  a component pin, and clicking it enters wire mode with the wire starting at that pin
  (also when a wire is already attached — the grab area matches the wire endpoint
  handle); after finishing a wire the tool stays in wire mode and the crosshair remains,
  so the next one can be drawn straight away. The Select-mode status hint and the Quick
  Start guide are updated to match.
- **Ctrl+click to select multiple wire segments**: clicking a polyline segment highlights
  only that segment; holding Ctrl and clicking other segments selects them too (click
  again to toggle off). Delete / Cut / Copy act on the selected segments.
- **Double-click a wire to select the whole polyline**: double-clicking any segment
  selects the entire wire (not just that segment), and Delete removes the whole wire;
  a single click still selects only the clicked segment.
- **Dragging a wire segment**: dragging a selected segment moves only that segment's
  endpoints (adjacent segments stretch or shrink) and leaves other vertices in place —
  horizontal segments only move vertically and vertical segments only horizontally, so
  dragging the bottom of a loop does not skew its sides. Dragging the right side of a
  loop expands only the right side.
- **Dragging a segment with one pinned endpoint**: the segment folds into a right-angle
  step at the pinned endpoint — the pinned side stays put and the other side rises or drops.
  Dragging the top-right horizontal line of the loop produces the step shape.
- **Finishing a wire on an existing wire**: clicking an existing wire (including the
  middle of a segment) completes the wire and creates a T-junction; no double-click or
  right-click needed, and the Wire tool stays active.

### Changed

- **MOSFETs use on-resistance**: NMOS / PMOS no longer use K (A/V²); they use
  Rds(on) (Ω), and the simulation computes on-state current from that resistance.
  K is no longer read for MOSFETs; IGBTs keep Vth and K.
- **Box-selecting a wire highlights only the covered segments**: when a rubber band
  touches only some segments of a polyline, only those segments are highlighted (and
  deleted / copied), not the whole polyline; the highlight narrows to the current
  rubber band while dragging, not only after release.
- **Waveform test-point labels show type and unit**: waveform lists no longer show
  node numbers; labels now read `TP1 [Voltage(V)]`, `DP1 [Voltage(V)]`,
  `IP1 [Current(A)]` (localized).

### Fixed

- **Live-scope voltage/current units did not follow the ranges**: the voltage
  axis always used V and the current axis A, producing too many decimals at low
  ranges; they now follow the volt/div and amp/div settings (V / mV / µV,
  A / mA / µA), with the labels and paused CSV export matching.
- **Waveform monitor was too narrow**: the fixed 1040×620 window clipped the live
  scope toolbar; it now defaults to 1280×760, shrinking to the available screen
  area but never below 1040×620.
- **Live-scope range dropdowns were truncated**: values such as `500 µs/`,
  `500 m` and `200 µ` were cut off; the dropdowns now size to their contents and
  show `500 µs/div`, `500 mV` and `200 µA` in full.
- **Static waveform CSV voltage/current data did not match the header units**:
  headers showed mA / mV while the values were still in A / V; y values are now
  scaled to the same unit.
- **Voltage/current probe waveform labels now match the axis units**: TP/DP
  labels used to say `Voltage(V)` and IP labels `Current(A)` while the axes
  switched to mV / µV and mA / µA; labels now follow the selected voltage/current
  signals' actual unit.
- **Live-scope CSV and image export**: the live scope's export buttons still
  read the static result or stayed clickable while running; both are now disabled
  while running, export the current on-screen window's data (time starts at 0 for
  that window) or image when paused, and disable again on resume.
- **Waveform CSV x column now includes the time/frequency unit**: the header
  used to be just `x` with time in seconds; it now selects the unit from the
  analysis type and data range (e.g. `Time(µs)`, `Time(ms)`, `Frequency(kHz)`)
  and scales the values to match.
- **Measurement probes no longer appear in static or live waveforms**:
  measurement probes show their readings in their own readout box; waveform
  monitoring now lists only voltage, current and differential test points, not
  measurement probes.
- **Fixed a crash when closing a multi-tab window on macOS**: during window
  destruction, `m_documents` was destroyed before child scenes; a
  `selectionChanged` signal emitted while the scenes were being destroyed still
  called back into the window and accessed `doc()`, causing a use-after-free.
  All child-to-window connections are now disconnected before destruction.
- **Ground symbol text could not be moved independently**: the ground label is
  drawn separately and the drag offset was not applied when painting; it now
  moves like other labels, with the hit area covering the whole text.
- **Dragging a ground symbol upward left a small extra wire segment**: during a
  component drag, the other endpoint of the same wire could be matched against an
  already-moved anchor and get pulled along; points now match the drag-start
  anchors, so each endpoint moves once.
- **Fixed a theme-change callback that could access a destroyed window**: the
  global theme callback held a raw `MainWindow` pointer; if a theme event arrived
  after the window was destroyed, it could dereference a dangling pointer. It now
  uses `QPointer`.
- **Select one side of a T-junction wire**: when a branch meets the middle of a
  main wire, pressing one side splits the wire at the junction immediately, and
  dragging that side moves only that side while the branch stays connected to the
  other side and the moved side joins it at the new height. When both sides are
  dragged to the same height, the branch is trimmed to the new top wire live
  during the drag, not only on release; the old junction dot disappears and the
  new one appears immediately, and no dangling segment appears above it. The
  split pieces stay independent and are not automatically merged back.
- **Net labels no longer show or store a designator**: a net label only has a net
  name; the panel title shows just "Net Label", `refdes` is no longer written on
  save, and legacy `refdes` values are dropped on load.
- **Long live-scope runs no longer stop with a Newton failure**: optocoupler and
  switching circuits can need more than 150 Newton iterations at a switching point;
  the iteration cap is now 500, so the live simulation keeps running.
- **Live scope step now respects the static Max Step**: the live simulation used
  only its automatic circuit step and could be coarser than the static analysis's
  Max Step; it now also uses the static Max Step, so live and static waveforms
  line up more closely.
- **Rotated net labels were hard to select**: the hit area only covered a fixed
  square near the pin, so after rotation the flag could sit outside it; the hit area
  now follows the flag's actual direction and text width, so all four orientations
  can be clicked directly and empty space beyond the flag is not selectable.
- **Copy/paste across tabs**: the clipboard used to live on each canvas, so copying
  in one tab and pasting into another produced nothing; all tabs in the same window
  now share one clipboard for components, wires, text and shapes.
- **Branches dropped off wires when dragging a component**: when a wire had other wire
  endpoints or component pins attached along its interior (T-junctions), dragging a
  component connected to one end rerouted the whole wire and left those branches
  disconnected; the connection points are now split into wire vertices before the
  drag, so only the segment from the component to the nearest junction stretches while
  the branches and the other end stay connected, and dragging either end behaves the
  same. When the dragged wire overlaps an existing wire, the overlapping part is merged
  while dragging, leaving no extra junction or dangling end. Undo / redo history
  records the merged state as well, so undoing and redoing will not bring the unmerged
  wire ends back.
- **Update download mirror order**: the installer download no longer prefers whichever
  mirror fetched the manifest — that could be `cdn.gh-proxy.org`, which is fast for the
  small manifest but only tens of KB/s for large files; downloads now follow the built-in
  download-speed order starting at `v4.gh-proxy.org`, while custom mirrors are still
  tried first. Also fixed the recorded mirror when hedged requests race (it recorded the
  last request sent instead of the one that actually succeeded); and a mirror now gets
  dropped when it has received less than 300 KB after 8 seconds.
- **Wires hidden under components could not be selected**: wires are now drawn above
  component symbols (still below the wire preview). A wire shorting a resistor's two
  pins used to be covered by the body so every click selected the resistor; it can now
  be clicked and deleted directly.
- **White pin circles were covered by wires**: after wires were drawn above
  components, a wire ending at a pin center covered the white pin circle; pin circles
  are now repainted after the wires, so they cover the wire while junction dots stay
  on top.
- **Highlight did not update immediately when selecting another segment/wire**:
  switching from one segment to another (or to another wire) left the old highlight
  until the mouse moved; the new selection now repaints immediately.
- **Single-segment wires could not move along their length**: a 2-point wire was also
  subject to the segment-direction constraint, so a vertical wire could not be dragged
  up or down. A single-segment wire now translates freely; multi-segment polylines
  keep the directional constraint.
- **Dragging a multi-segment selection collapsed it to one segment**: after
  box-selecting several segments of a polyline, pressing one of them narrowed the
  selection to that segment; clicking an already-selected segment now keeps the whole
  selection so the group moves together.
- **A wire attached to another wire detached when dragged**: when a wire's endpoint
  sits on another wire (T-junction), dragging the wire moved the connected endpoint
  too; endpoints on other wires are now treated as anchored, so dragging the body
  keeps the connection and extends or shortens the wire.
- **Dragging a wire endpoint produced a diagonal segment**: endpoint drags moved the
  endpoint without inserting right-angle elbows; endpoint drags now use the same
  orthogonal routing, so no diagonal segments appear.
- **A wire dragged onto another wire left a duplicate**: dragging a wire so it lies
  entirely on an existing collinear wire left two overlapping wires; a wire fully
  covered by other wires is now removed and merged into them.
- **Partially overlapping wires were not merged**: when only one segment of a wire
  was covered by another wire, the duplicate segment remained; covered segments are
  now trimmed while the uncovered parts remain, connected to the other wire (e.g. a
  small L's horizontal segment lying on a large U's horizontal is absorbed, leaving
  its vertical segment).
- **Dragging a wire with attached branches detached them**: when another wire's
  endpoint sits on the dragged wire (T-junction), dragging the wire left the
  connection behind; during a whole-wire translation, endpoints of other wires
  attached to it now follow, keeping the connection.
- **A pin on a wire segment showed no junction dot**: when a wire passed straight
  through a component pin, no junction was drawn; this case now shows a dot.
- **A pin at a wire corner showed no junction dot**: a corner of a single wire
  counted as one wire vertex, so a pin at that corner got no dot; branch counting
  now counts incident segments, so pins at wire corners or pass-through points show
  a junction.
- **Dragging a component left attached wires behind**: if a pin connected to the
  middle or a corner of a wire, moving the component left the wire behind (or dragged
  the corner along and deformed it); a new branch wire is now pulled out from the
  original connection point to the pin, and the original wire stays put.
- **Branch wires created by dragging were not merged**: a branch wire pulled out
  during a component drag could overlap an existing collinear wire (e.g. dragging a
  pin along the wire direction), leaving two overlapping wires after release; created
  wires now go through the same merge logic on release, trimming or merging the
  overlap.
- **Cursor sometimes not a crosshair in Wire mode**: after finishing a wire the tool
  stays in Wire mode, but the cursor could revert to an arrow / hand (the new wire had
  no cursor, and components kept their Select-mode hand). Switching to a drawing tool
  now sets the cursor on all items, wires use the current tool cursor, and finishing a
  wire keeps the crosshair; moving off a component onto empty canvas no longer reverts
  to the old arrow.
- **Complete shortcut settings**: Settings → Shortcuts now also covers Ground, Net
  label, Text Box, Rectangle, Line, Circle, Quit and Settings…, matching the default
  keys on the toolbar and menus; when the platform provides no standard key, Settings
  falls back to `Ctrl+,` and Quit to `Ctrl+Q`.
- **Tool tooltips kept the old shortcut**: the tooltips for Select, Wire, Ground, Net
  label, Text Box, Rectangle, Line and Circle hard-coded V/W/G/N/T/R/L/C; they now
  show the current binding.
- **Zoom In / Zoom Out tooltips had no shortcut**: the zoom HUD and the left-rail zoom
  buttons now show the current Zoom In / Zoom Out bindings in their tooltips and update
  when rebound; the Fit to Window / Fit to Sheet tooltips carry their shortcuts too.
- **Toolbar buttons showed the mnemonic instead of the shortcut**: New, Open, Save,
  Undo, Redo and the other file/edit buttons used to show "New(N)" (the menu mnemonic);
  they now show "New (Ctrl+N)" and follow rebinding.
- **Deleting a highlighted wire segment removed the whole polyline**: clicking a
  polyline's segment highlights only that segment; Delete (and Cut / Copy) now acts on
  that segment only, leaving the rest of the polyline in place.

## [v0.10.0] - 2026-12-18

### Added

- **Fourier analysis**: a new "Fourier" analysis type samples a transient run (using the
  selected stop time and max step) and displays the DC-removed FFT spectrum on a linear
  frequency axis in dB; choose Rectangular / Hann / Hamming / Blackman windows and
  average across multiple segments.
- **SPDT / DPDT switches**: two new switches under the "Switches" category — a 3-pin
  single-pole double-throw switch and a 6-pin double-pole double-throw switch with both
  poles ganged. Toggle them with the "Switch in position 1" checkbox in the property
  panel, or click them while the simulation is running.
- **Configurable switch resistances**: the on and off resistance of switches, push
  buttons, SPDT and DPDT switches can be set separately in the property panel (defaults
  remain 1 mΩ / 1 GΩ) and are saved in the `.csm` file.

### Changed

- **Stop Simulation button**: the main-toolbar button turns red while a simulation is
  running and returns to the blue Run style when it stops.
- **Canvas zoom control**: the Fit to Sheet button is gone; zoom-out and zoom-in now use
  the same coloured resource icons as the toolbar instead of "− / +" text characters,
  and the percentage can be clicked and typed in (press Enter to apply).
- **Ground and Net Label**: moved from the component library to the main toolbar; after
  clicking the button the symbol follows the mouse, and a click on the sheet places it.
  The former "Switches and Grounds" category is now "Switches" and keeps only switch
  devices.

### Fixed

- **Voltage divider example run state**: a circuit with an operating-point analysis and
  no probes now enters the running state after Run Simulation, so the button shows
  Stop Simulation instead of appearing to do nothing.
- **220 V to 12 V example**: the capacitors now carry voltage ratings (C1 400 V,
  C2 630 V, C3 50 V, C5 25 V), so running the example no longer blows them up.

## [v0.9.0] - 2026-12-18

### Added

- **New-tab button**: a "+" button at the far right of the document tab bar creates a new
  blank tab, equivalent to File → New.
- **Reworked workspace UI**: the top area is one title bar (brand wordmark, menus, a
  document-name chip and the window buttons); the main toolbar is a single row and the
  drawing / view tools live on a vertical rail on the left. Run Simulation and Waveform
  Monitor now sit directly after Wire. The brand wordmark follows the translation table
  and reads "电路仿真大师" in the Chinese UI.
- **Unified document-tab styling**: the tab bar and the content area share one background,
  and the active tab is joined to the current workspace by a thin light-grey outline.
  The Settings dialog and Waveform Monitor tabs use the same styling.
- **Component library improvements**: two-column icon cards with a search box, category
  chips and a part-count badge; narrowing the dock switches to a compact single column
  with the icon on the left and the name on the right.
- **Floating canvas zoom control**: zoom-out, zoom-in, Fit to Sheet and a live zoom
  percentage at the bottom-right of the canvas.

### Changed

- **Documentation screenshots**: all screenshots under `docs/screenshots` were retaken
  with the new UI, covering the main window, properties, component library, symbols,
  canvas close-ups and update dialogs.
- **Dock panels**: headers are Chinese-only again; the right panel is "Properties" again;
  the bottom "Messages" panel is now "Console", collapsed by default and spanning the
  full row; the empty Properties state is plain text.
- **Colours**: the original palette is restored — white with blue-grey in light mode and
  blue-black in dark mode, keeping the original blue accent, orange selection and wire
  colours; toolbar and menu icons are coloured again.
- **Other control styling**: buttons, inputs, combo boxes, spin boxes, radio buttons,
  tabs and scroll bars share the new styling; the Page Setup spin buttons and radio
  states are adjusted as well.
- **Startup and zoom**: the startup fit waits for the window layout to settle; Fit to
  Sheet temporarily disables scroll bars during calculation so repeated clicks give the
  same result.
- **Translations**: all new interface strings from this round were synced to every
  language.

### Fixed

- **Tab scroll buttons**: when tabs overflow, the left / right buttons now sit at the
  two ends of the tab bar with wider blue resource icons, no longer clipped by the
  shared button style.
- **Tab separators**: unselected tabs now have a short vertical separator between
  them; the selected tab keeps its own outline.
- **Junction at crossing wires**: right-clicking a wire now shows "Add junction
  here" — enabled at a crossing, disabled on a plain segment — and the action is
  no longer shown on blank canvas.
- **Context menu order**: Delete now follows Paste, grouping Cut / Copy / Paste /
  Delete together.
- **Disabled context-menu items**: both the icon and the text of a disabled item are
  now grey.
- **Rotated OB2362 labels**: when vertical, the refdes and value now clear the ±30
  pins instead of being covered by the symbol or pins.
- **Rotated transformer labels**: a normal two-winding transformer now keeps its
  refdes and value close to the symbol when vertical; the three-winding version
  still leaves room for the ±60 windings.
- **Simulation after closing a file**: after running and stopping a simulation, closing
  the last file tab, and drawing a resistor, source and ground, Run Simulation now starts
  normally. Closing the tab restores the document's live scope, and Run Simulation also
  checks for a missing scope as a fallback.

## [v0.8.4] - 2026-12-16

### Added

- **Capacitor rated voltage**: capacitors get a "Rated voltage (V)" field in the properties
  panel (16 V by default, must be positive); exceeding it breaks the capacitor down with the
  same explosion and log entry as a reversed electrolytic capacitor.

### Changed

- **Probe symbols**: the circles of the differential voltage probe (V) and the current
  probe (A) now match the voltage source's circle in size and line width (radius 14,
  default stroke).
- **Library icons**: every component icon is now centred on what is actually drawn
  (both horizontally and vertically); the fixed frame used before left ground, probes,
  the net label and others off-centre.
- **Measurement probe**: the readout box now matches the component symbols in colour
  and line width (symbol-coloured border and fill; the lead to the contact and the
  readout text follow the selection colour too) instead of yellow; the library icon now
  shows the lead and the text inside the box as well.
- **Voltage / current sources**: the "Waveform" dropdown is gone from the properties
  panel; the library now lists DC, AC (sine) and pulse voltage sources and current
  sources separately, each with its own icon.
- **Capacitor polarity**: the "Polarized (electrolytic)" checkbox is gone from the
  properties panel; the library now lists "Non-polarized capacitor" and "Polarized
  capacitor" separately, each with its own icon.
- **Current-source symbol**: an AC (sine) or pulse current source now shows the matching
  waveform mark at the upper right of the circle (DC keeps the plain circle and arrow),
  so you can tell the kind at a glance.
- **Wiring**: clicking another component's pin now finishes that wire — no need to
  double-click or right-click to end it, and the wire no longer keeps extending from that
  pin. The Wire tool stays active, so the next click starts a new wire.

### Fixed

- **Menu bar drag**: clicking the empty part of the menu bar while a menu is open no longer
  makes the pointer jump back to "File"; dragging that area now behaves like a direct press
  (the window manager moves the window, so it can be dragged to the screen edge).
- **Transformer turns ratio**: entering 2:1 now stays 2:1 instead of being normalized to
  1:0.5.
- **Library selection**: clicking a part highlights the row without an extra focus frame
  around the text.
- **Menus follow the window**: an open menu now moves with the window instead of staying at
  its old screen position.

## [v0.8.3] - 2026-12-15

### Added

- **More languages**: the interface now speaks eleven — Simplified Chinese, Traditional
  Chinese, English, Japanese, Korean, German, French, Spanish, Russian, Italian and
  Portuguese (Brazil). Switch under "Edit → Settings → Appearance → Language"; it applies
  after a restart.
- **About dialog**: shows the Qt version in use.
- **Localized installers**: the desktop menu and the Windows / macOS installers show the
  program name in the system language too.

### Changed

- **Selection colour**: text boxes, component values, ground labels and wire junctions all
  use the selection colour like designators do.
- **Rotated labels**: reference designators and values stay close to the symbol after a
  90° rotation.
- **Translations as files**: translations are shipped in `translations/` instead of being
  compiled into the program — the executable is about 0.5 MB smaller, and a translation
  can be replaced or added by dropping in a file.

### Fixed

- **Potentiometer panel**: the resistance field is back.
- **Drawing cursor**: the rectangle / line / circle / text tools no longer leave the
  crosshair cursor over existing shapes.
- **Portable TLS**: the package spammed TLS warnings on machines without OpenSSL 3 and the
  update check could not connect.
- **Portable startup**: running the executable directly could not find the bundled Qt
  libraries.
- **Changelog dialog**: the text was truncated.

## [v0.8.2] - 2026-12-14

### Added

- **Controlled sources**: VCVS, VCCS, CCVS and CCCS, in the library's "Sources" category.
  Four terminals — the right pair is the output, the left pair the control input — with the
  gain set in the property panel.
- **Potentiometer (RW)**: a three-terminal variable resistor. A slider under the symbol sets
  the wiper position — just click or drag it.
- **Differential voltage probe**: a two-terminal probe that measures the voltage between two
  points, not just node-to-ground.

### Changed

- Reference designators and values now sit close to their symbol instead of floating away.
- Opening a file fits the whole sheet into the view.

## [v0.8.1] - 2026-12-03

This release rounds out what happens after you draw: annotations and wires rotate too,
dragging a part away from a touching pin wires itself up, and the context menus gained icons.

### Added

- **Annotations and wires rotate as well**: select a rectangle, line, circle, text box or wire
  and press Space to turn it 90° counter-clockwise. With several items selected they turn
  **as a group** around their shared centre, so relative positions are preserved. Rectangles
  and circles swap width and height, a line changes direction, and a text box's angle is
  saved with the file.
- **Dragging away from a touching pin keeps the connection**: when two pins meet directly
  (with no wire between them), the wire appears while you drag and follows the pin, then
  stays once you let go; dragging back removes it again.
- **Icons in the context menus**: rotate, flip, reset labels, cut/copy/paste/delete, edit
  parameters and page setup on the canvas, plus the Align and Distribute submenu. Text fields
  (value fields, reference fields, the log) use the same icon set — read-only areas such as the
  log keep just copy and select all.
- **The Windows executable now carries version information**: Properties → Details shows the
  product, version and publisher, which is also what Task Manager and the UAC prompt display.

### Changed

- **A shape is selected as soon as it is drawn**: after the second click the new rectangle,
  line or circle is selected, ready to be rotated, resized or styled; the drawing tool stays
  active so the next one is a click away.

### Fixed

- **Pressing Esc while wiring threw the drawn wire away**: Esc only leaves the wire tool, so
  the polyline already laid out should stay (right-click already kept it). Both now behave the
  same: two or more points are kept, a single point is discarded.
- **Rotating a selection detached wires from parts and drifted every turn**: rotation was not
  quite a rigid transform, leaving parts and wires a few pixels apart. It now matches exactly,
  and four turns bring the selection back where it started.
- **A wire that shrank away left a stray dot behind**, which looked like a junction; it is now
  removed, so repeated drags keep exactly one wire.

## [v0.8.0] - 2026-11-30

This release lets you draw on the sheet: text boxes, rectangles, lines and circles, each
with its own styling. The toolbar also gained a second row.

### Added

- **Sheet annotations**: text box (T), rectangle (R), line (L) and circle (C), on the second
  toolbar row and in the Edit menu. A text box follows the cursor and drops on left-click;
  the others take two clicks, and holding Shift gives a square, a perfect circle or a
  horizontal/vertical line. Drag a corner to resize; align, distribute, copy and paste them;
  they are saved with the file. They are not parts — no pins, not in the netlist.
- **Annotation styling**: stroke width and colour; rectangles and circles can be filled;
  text boxes take a font, size and colour.
- **A colour picker drawn by the app**: saturation/value board with a hue bar, preset
  swatches and a hex field, matching the rest of the window chrome.
- **Two toolbar rows**: files, undo, select/wire, run and zoom on the first; annotation
  tools on the second.

### Changed

- **Wires only run at right angles and the corner stays put**: dragging diagonally still
  produces orthogonal wire, with the committed part solid and the rubber band dashed.
- **Right-click while wiring follows the stage**: back to Select when nothing is drawn,
  clears the start point, or keeps the finished segment and starts a new one.
- **IGBT and MOSFET symbols redrawn** in the usual style, both with a body diode.
- **The rotation field is gone from the property panel**: rotate with Space or the context
  menu, in 90° steps.
- **Several windows have a fixed size**: Settings, the colour picker, Print, Page Setup and
  the Waveform Monitor no longer resize.
- **No unit tests when packaging for loong64 or riscv64**: those builds run under QEMU,
  where the tests are too slow; testing stays on amd64 / arm64.

### Fixed

- **Blank sheets and sheets holding only text or shapes could not be opened**: "no parts"
  was used as the test for an empty file. Content size is no longer the criterion.
- **Check boxes were invisible in dark mode** — legible in both themes now.
- **Toolbar row spacing changed after switching light/dark** until a restart.
- **The context menu had no Copy when a wire or annotation was selected**, and offered
  canvas-only items such as "Add junction here" when right-clicking an annotation.
- **Annotations and text boxes could not take part in align/distribute**.
- **Printing**: the grid ran outside the frame; a sheet smaller than the paper sat in the
  top-left corner at 1:1 instead of being centred; the frame could lose an edge in preview.


## [v0.7.0] - 2026-11-28

This release takes the sheet of paper seriously: the canvas *is* a sheet, and it
prints and exports at that size. Op-amps also gained power pins.

### Added

- **Page setup**: A5, A4, A3, A2, A1 or a custom size in millimetres, either
  orientation; the grid is drawn only inside the sheet and the border is a double
  frame. The paper is stored with the file, and all eight examples were re-centred.
- **Printing and print preview**: *File → Print* (Ctrl+P) puts the printer on the
  left and a live preview on the right; paper, orientation, scale (fit to sheet,
  actual size or custom) and colour or black-and-white are adjustable. A drawing
  that does not fit spills onto more pages, with previous/next in the preview.
- **PDF export**: *Save As* offers PDF, using the paper size from the page setup.
- **Op-amp power pins**: optional V+ / V- pins take the output swing from the real
  supply, so changing the supply no longer means editing parameters.
- **Zener diode**: a new DZ part that clamps at its breakdown voltage.
- **"Fit to Sheet" button**: fills the view with the whole sheet.

### Changed

- The diode forward drop is adjustable (0.7 V by default) and shown on the canvas.
- The AC multimeter measures over one period of its own frequency (20-500 Hz)
  instead of a fixed 50 Hz.
- Dragging the canvas with the right button now pans.

### Fixed

- **Editing a parameter during a live run reset the capacitor voltage** to the DC
  operating point, so a half-charged capacitor jumped to its steady-state value.
- **File loading is validated**: duplicate ids, unknown part types and non-finite
  numbers are reported instead of silently changing the circuit.
- **A failed crash-recovery copy is now reported** — previously a full disk left no
  trace and the only message after a crash was "nothing to recover".
- **Printing**: landscape paper came out portrait, the frame was clipped at the
  paper edge, and pagination was off.
- The transformer's property panel no longer clips; the parts library matches the
  property panel background.

## [v0.6.0] - 2026-11-27

This release turns the op-amp from an ideal part into a usable model — saturation,
bandwidth, slew rate, offset, bias current and both port resistances are adjustable —
and halves the size of `.csm` files, plus a batch of transformer, optocoupler and
live-scope fixes.

### Added

- **The op-amp is no longer ideal**: the property panel gained eight parameters — output
  swing high / low, gain-bandwidth product, slew rate, input offset, input bias current,
  input resistance and output resistance. Defaults match a general-purpose part; leave
  them alone and you get the old ideal model back. Without these, comparators,
  oscillators, clipping and loop stability cannot be simulated correctly.
- **Save As can write a PNG**: it renders the whole schematic (not just the viewport)
  at 2× pixels with the grid background.

### Changed

- **`.csm` only stores the parameters a component actually uses**: every element used to
  record all forty-odd fields (a resistor carried the op-amp's offset voltage), now only
  its own. Zero rotation, no mirroring and untouched labels are left out too. The sample
  file went from 12.9 KB to 3.9 KB; old files still load.

### Fixed

- **Op-amp outputs were wrong at the limit**: a follower with a ±7 V limit produced
  thousands of volts, and a tight limit could leave the output stuck on the rail. It now
  sits firmly on the rail and leaves saturation in a single step.
- **Transformer currents read as 0**: the report and the waveforms showed `I(T1)` as
  zero even though the circuit solved correctly. Multi-winding transformers now get one
  current per winding.
- **Live-scope test points read 0 V**: in circuits with a transformer, every test point
  after it was shifted.
- **The optocoupler's AC analysis disagreed with the transient**: flyback loop sweeps
  came out systematically low; both now use the same model.
- **Live scope**: clicking Select All / Clear crashed the app; the test-point list gained
  checkboxes; the time base is picked from the fastest signal in the circuit (a 1 MHz
  circuit no longer packs into a solid block of ink); and switching the time base no
  longer aborts the run.
- **Double-clicking a broken `.csm` no longer closes the app**: it shows the reason and
  keeps the window open.
- **Saving is safer**: a failed write leaves the original file untouched (it used to be
  emptied first).
- **Dialogs no longer take an extra taskbar slot**, and the update checker uses the same
  self-drawn title bar as everything else.

## [v0.5.2] - 2026-11-26

Every window now draws its own title bar, plus a couple of small fixes.

### Changed

- **Custom title bar**: the main window and every dialog (save-changes prompt, Quick
  Start, About, Changelog, settings, waveform monitor, multimeter) drop the system title
  bar. On the main window the top row carries the app icon, the menus and the
  minimise / maximise / close buttons, giving the content about 34 px more height.
  The **whole top row can be dragged** and double-clicking it maximises or restores;
  windows that stay resizable get eight edge / corner drag zones, while the multimeter
  is fixed-size with no maximise. The trade-off is losing the system window menu and
  edge snapping.

### Fixed

- **A circuit opened after discarding a tab would not simulate**: closing a tab with
  Discard tears down that document's live scope, and the example loaded next reuses the
  same document without rebinding it — the live simulation was skipped, so the button
  stayed on Run and the waveform monitor stayed greyed out.
- **Invisible input borders in the dark theme**: the numeric fields in the property panel
  had no visible edge, because Fusion draws frames by darkening the background. QLineEdit
  now gets an explicit hairline; combo boxes and the rest are left alone.

## [v0.5.1] - 2026-11-21

This release adds autosave and crash recovery, customisable shortcuts, and an icon
for every menu command.

### Added

- **Autosave and crash recovery**: two independent switches, each with its own
  interval, under Settings → Saving. Autosave (default 10 minutes) writes unsaved
  changes **back to the `.csm`**, exactly like pressing Save; crash recovery
  (default 2 minutes) keeps a separate copy covering untitled circuits and
  whatever changed between two saves, and offers to restore it on the next start.
- **Customisable shortcuts**: rebind any command under Settings → Shortcuts —
  typing a combination another command already uses warns you and snaps the row
  back; the × at the end of a row clears it and Restore Defaults brings everything
  back. The waveform monitor defaults to **F6** and Esc (cancel wiring / clear
  selection) is in the table too; the key names shown in the status bar, the
  startup tip and Quick Start follow them.
- **Every menu command has an icon**: the five menus, the Align and Distribute and
  Example Circuits submenus, and the three panel toggles — 46 entries in total,
  recoloured automatically in the dark theme.

## [v0.5.0] - 2026-11-21

This release adds a measurement probe and a signal generator, and gives the
sources and probes consistent + / − polarity marks.

### Added

- **Measurement probe**: drop it on a wire and a pale-yellow readout box appears
  (like Multisim's probe) — voltage and current peak-to-peak / RMS / DC for that
  segment, plus the frequency when a period can be estimated. The arrow runs
  along the wire, current is positive along it and rotating 180° flips the sign;
  the readings refresh while the live simulation runs.
- **Signal generator**: a new two-terminal part under Sources with **sine /
  square (adjustable duty) / triangle / sawtooth** waveforms, plus peak amplitude,
  frequency, phase and DC offset. It is drawn as a rounded instrument body, easy
  to tell apart from the round voltage source.

### Changed

- **Voltage source symbols**: DC is now drawn as a battery (long plate positive,
  short plate negative) while sine and pulse keep their waveform inside the
  circle; all three show + / −, in the same place and size as the multimeter.
- **Current source symbol**: the arrow inside the circle now runs along the wire
  and points in the reference direction of the current.
- **Current probe**: now shows + / − polarity, in the multimeter's position.

### Fixed

- **Editing shortcuts did nothing on a new tab**: they were only attached to the
  first tab's view.
- **Dragging a part dragged unrelated wires along**: only wires attached at the
  moment of the press follow now.

## [v0.4.1] - 2026-11-20

A settings window, light and dark themes, a Chinese/English interface, and wider
oscilloscope ranges.

### Added

- **Settings window**: Edit → Settings (Ctrl+,) collects the theme, grid size and
  interface language in one place. All three apply when you press OK; Cancel
  changes nothing.
- **Light and dark themes**: Follow System / Light / Dark. The canvas, symbols,
  wires, waveform charts, dialogs and hint text each get their own dark values,
  and switching applies immediately. Toolbar icons keep their original colours
  in light mode and are hue-preserving brightened in dark mode.
- **Interface language: Chinese / English**: switching prompts for a restart.
  Qt's own widget strings (line-edit context menus and so on), the built-in
  example names, the changelog and the update window all follow the setting.
- **Adjustable grid size**: 1 / 2 / 5 / 10 px (10 by default). It sets the canvas
  grid, the snap step for parts and wires, and the netlist's "are these two pins
  connected" test.
- **Scope ranges up to 1000 V and 10 A**: previously capped at 100 V/div and
  1 A/div, which flattened the rectified mains rail (around 300 V), the flyback
  drain spike (above 500 V) and the primary peak current (1–2 A) into flat tops.

### Changed

- **The live scope takes its step size the way a real oscilloscope does**: the
  time base only decides how wide a window you look at, while the integration
  step follows the circuit's dynamics. Coarsening it with the time base used to
  skip thousands of switching cycles at 1 s/div, collapsing a flyback output from
  ±300 V to 0; a steady 30 V / 12 V envelope is visible at 1 s/div now.
- **Each document owns its own live scope**: background sheets keep advancing,
  "sheet A simulating, sheet B not" are independent states, and the engine stops
  only when the document is closed.
- **Library and example menus lost their redundant suffixes**: no more
  "Resistor R" or "RC charge and discharge (transient)".

### Fixed

- **Follow System was sampled only at startup**, so switching the desktop theme
  mid-session left a dark canvas inside a light interface. The system colour
  scheme is now watched, with the system palette as a fallback when the platform
  does not report one.
- **The .deb only installed on Deepin**: packages are now built on Debian 12 and
  install on Debian 12/13, Ubuntu 24.04+, Linux Mint 22 and Kali.
- **Switching tabs interrupted the simulation**: see "each document owns its own
  live scope" above.

### Development

- UI strings are English source plus `.ts` catalogues (421 entries);
  `scripts/update-translations.py` extracts them and checks for untranslated
  ones. This file has a Chinese counterpart, `CHANGELOG.md`.

## [v0.4.0] - 2026-11-19

Logic gates, a momentary push button, canvas layout tools, the license, and the
start of the Android port.

### Added

- **Logic gates**: AND / OR / NOT / XOR / XNOR, under the "Digital logic"
  category. Inputs are high-impedance; the output behaves as "level + 100 Ω
  series resistance" and can drive LEDs, MOSFETs and transistors directly. The
  only parameter is the output high level (3.3 V by default).
- **Push button SB**: a momentary button — it acts while held during simulation
  and resets on release, normally open or normally closed. Plain switches still
  toggle on click, and a left click flips them while the simulation runs.
- **Align and distribute**: left / centre horizontally / right / top / centre
  vertically / bottom, plus horizontal and vertical distribution. Alignment uses
  the symbol body, so label text length makes no difference; attached wires move
  along and the whole thing is undoable.
- **Built-in changelog**: `CHANGELOG.md` is compiled into the program and opened
  from the About window, offline.
- **License added**: the project is released under GPL-3.0-or-later, with the
  full `LICENSE` text at the repository root.

### Android (experimental)

The code is on the mainline, but **the installer is only published in continuous
builds (pre-releases); tagged releases do not include it** — touch interaction
is still being polished.

- Builds an APK: CMake packaging (package `io.github.lhdjply.circuitmaster`,
  versionCode derived from `VERSION`), verified by CI
- Mobile shell: menu bar and status bar hidden, actions moved to an icon-only
  bar at the bottom; the five menus live in a left drawer opened by ☰
- Long press = right click: rotate / flip / clipboard / edit parameters
- Pinch to zoom; dialogs go full screen and the category filter became a row of
  buttons — working around Qt 6.7.3's broken popup handling on Android
  (QTBUG-135253 / QTBUG-137407)
- All of it is wrapped in `#if defined(Q_OS_ANDROID)`; the desktop build never
  compiles it

### Changed

- **The multimeter window only opens while the live simulation runs**: without a
  running simulation every reading is a dash.
- **The waveform monitor lists probes only (TP / IP)**: multimeter readings go to
  their own seven-segment window.
- **Ground rules relaxed**: the reference node is picked as GND → any ground
  kind → multimeter negative terminal, so a schematic with only AGND, or with a
  single multimeter, simulates too.

### Fixed

- **Redundant Library / Properties buttons on the desktop toolbar**: the panel
  toggles already exist under View; the two icon-less text buttons tucked after
  "Fit to Window" were just noise.

## [v0.3.3] - 2026-11-18

Editing got a lot better: multiple tabs in one window, opening a second `.csm`
reuses the running instance, the live scope no longer stutters or jumps ranges,
and the message boxes got a consistent look.

### Added

- **Multiple tabs**: one circuit per tab, each with its own canvas, undo history,
  analysis settings and last simulation result. New / Open / Load example all
  open a tab; Ctrl+W closes, Ctrl+Tab switches, tabs can be reordered and show a
  dirty marker. Closing the window asks about unsaved documents one by one.
- **Single instance**: double-clicking a `.csm` again does not start a second
  window; the file is handed to the running process and opened as a new tab.

### Improved

- **Live scope no longer stutters**: the step used to be dictated by the
  steepest pulse edge (a 1 µs edge demanded 200 ns), so a 5 s window needed 25
  million steps. It is now constrained by pulse width instead — the same circuit
  went from 200 ns to 10 ms and fills the window within a second.
- **Live scope ranges behave**: a manually chosen volt/div is no longer
  overridden, changing time/div no longer re-picks the voltage range, and Auto
  Scale now adapts the time base too (fitting a few signal periods) and lives in
  the live section.
- **Message boxes restyled**: circular accent-coloured badges instead of stock
  icons, system-theme button icons removed, consistent radius and spacing. The
  About window was rebuilt with an icon, a version pill and a short blurb.

### Fixed

- The waveform monitor's vertical axis could clip peaks (-891…587 mV squeezed
  into -1000…500 mV).
- The property panel's range combo was widened by long entries until the right
  half of the text was cut off.

## [v0.3.2] - 2026-11-17

A batch of "that looks wrong" fixes, and the SPICE netlist export was removed.

### Fixed

- A 1 kΩ resistance range displayed as 100.00 Ω (rounding shifted the decimal
  point by a factor of ten).
- Clicks landed in the wrong place after rotating a component — test points
  especially — and label hit areas were tightened to the text itself.
- Net labels rotated in the opposite direction to every other component.
- The property panel's empty-state hint was off-centre, with a stray scrollbar on
  the right.
- The multimeter window ignored range changes and kept showing the previous
  reading after the circuit was edited.

### Changed

- Removed "Export SPICE netlist" and the code behind it (previously Ctrl+E).

## [v0.3.1] - 2026-11-17

Update checking and downloading got fixed: mirrors are ranked by measured
download speed, a stalled download switches mirrors, and the UI shows the
current mirror and live speed.

### Fixed

- **Downloads hanging**: a mirror was only abandoned when the request finished
  with an error, so a mirror that connected but barely produced data meant
  minutes of waiting. Now 10 s without data, or under 200 KB in 8 s, switches to
  the next mirror.
- Net-label names appeared intermittently in reports (unordered QHash iteration);
  the report now shows them reliably.

### Improved

- Mirrors are ordered by measured **package download** speed: v4.gh-proxy.org →
  ghfast.top → gh-proxy.org → cdn.gh-proxy.org. The perpetually timing-out
  ghproxy.net and axisnow were dropped.
- The download view shows the **current mirror and live speed** (downloaded /
  total, time remaining), and the address can be selected and copied.

## [v0.3.0] - 2026-11-17

Multimeters and net labels, movable labels, and a reorganised component library.

### Added

- **Multimeter XMM**: five ranges (volts / amps / ohms / AC volts / AC amps); a
  seven-segment readout window opens on click during simulation, 3½ to 6½ digits,
  units shown with engineering prefixes.
- **Net label NET**: labels with the same name become one net, connecting two
  places without drawing a wire.
- **macOS support**: build, tests and packaging in CI, shipping a `.dmg`.

### Improved

- Reference designators and values can be dragged independently and snap back on
  rotate / flip.
- The library is grouped: Basic / Semiconductors / Analog ICs / Sources /
  Switches and Grounds / Measurement.

## [v0.2.2] - 2026-11-17

Three new part types (ground kinds, transformers, a switching controller),
free-angle rotation, manual junctions, and a complete flyback example.

### Added

- **Ground kinds**: GND / AGND / DGND / PGND / EARTH, each kind forming its own
  net, all five isolated from each other; the library still has a single Ground
  entry and the kind is chosen in the property panel.
- **Voltage probes can pick a reference ground**: choosing AGND shows the
  differential V(probe, reference).
- **Transformer**: single winding or primary + auxiliary + secondary, turns ratio
  written as N1:N2(:N3), dot polarity can be inverted.
- **OB2362A switching controller**: 65 kHz peak-current mode, with FB bias
  (starts at about 4.5 V open circuit), 17 V / 7.3 V VCC undervoltage and 28 V
  overvoltage clamp.

### Improved

- The property panel accepts **any rotation angle** (15°/45°/60°); pins snap to a
  10 px grid so angled parts still connect.
- Crossing wires are not connected by default and no junction dot is drawn; the
  context menu adds a junction explicitly, and automatic merging only happens
  where there is no crossing.
- A "Snap wires to grid" entry in the Edit menu fixes offsets left by pasting in
  older versions.
- The example became "220 V to 12 V flyback supply (OB2362)": rectifier, RCD
  snubber, peak-current mode, TL431 + optocoupler feedback, 12 V output.
- Update checking now offers "Download and install"; Qt's own widgets (context
  menus, standard buttons) are localised.

### Changed

- Sine source amplitude is now the **RMS** value: 220 V means mains 220 V. Older
  projects open with the same waveforms.

### Fixed

- Pasting snapped components to the grid but only translated wires, leaving
  crooked connections; the whole block now moves by whole 10 px steps.
- The auxiliary winding pins of a three-winding transformer sat off-grid, so no
  wire could be drawn to them.
- A step coarser than the switching dynamics (1 ms at 65 kHz, say) produced no
  log warning at all — all you saw was "the output is 0 V".
- On Windows, a package missing Qt's translation files left context menus in
  English without any build-time error.

## [v0.2.1] - 2026-11-16

A patch release: TL431 added, file association wired up, and a few rough edges
in the operating-point analysis and ground symbols fixed.

### Added

- **TL431 adjustable reference** (REF / anode / cathode): once REF exceeds the
  reference voltage (2.495 V by default) the cathode starts sinking current and
  holds Vka at the set value. REF tied to the cathode gives a 2.5 V reference,
  and with a divider it becomes an adjustable regulator; the reference voltage
  is edited in the property panel.
- **Example "TL431 5 V regulator"**: 12 V through a 470 Ω limiter and a 10 k/10 k
  divider, regulated to 5 V with a 1 kΩ load and probes. Open it and press F5 to
  see Vout = 4.99 V.
- **`.csm` file association**: double-clicking a `.csm` opens it after installing
  the Windows package (also listed under "Open with"); Linux registers the
  `application/x-circuit-master` MIME type; `CircuitMaster circuit.csm` works
  from the command line.

### Improved

- Rotation is now **90° counter-clockwise**, matching common EDA tools.
- Ground symbols can be rotated, with the label placed outside the symbol:
  horizontal when pointing down or up, vertical when pointing left or right — it
  never covers a wire and is never upside down.
- The operating-point report no longer interrupts with a dialog: the result goes
  to the log, the static waveform page shows the full report, and "Run again"
  refreshes in place.

### Fixed

- After an operating-point analysis the button stayed on "Run Simulation",
  looking as if clicking it stopped things. The cause was `applyProbeSignals`
  returning false when there is no time series, which was read as "the circuit
  has no probes" and prevented even the continuous simulation from starting.
- Desktop and Start-menu shortcuts and the uninstall entry were named
  "Circuit Master" in English; they are now consistently "电路仿真大师" (the
  install directory keeps an ASCII path).

## [v0.2.0] - 2026-11-16

Drawing circuits got much more complete: usable semiconductors, editable wires,
and update checking that can actually download the new version.

### Added

- **Transistors** (NPN / PNP), **MOSFETs** (N / P channel), **IGBTs**: drag them
  out of the Semiconductors category; parameters (β, Vth, K, Vf) are edited in the
  property panel.
- **LEDs**: they really light up when the simulation runs — brightness follows the
  forward current, and both the static and live views update.
- **Optocoupler**: four pins (LED anode/cathode, output collector/emitter);
  defaults come from LTV-817S-TA1-C (Vf = 1.2 V, CTR = 3.0, Vce(sat) = 0.2 V).
  High CTR saturates properly instead of pushing the emitter above the
  collector.
- **Polarized capacitors**: when enabled they are drawn as electrolytics (flat
  plus curved plate with a + sign). More than 1 V of reverse voltage glows red
  and then blows up into a mushroom cloud that stays until the simulation ends.
- **Waveform monitor window**: static waveforms and the live scope are two tabs
  of one independent window that can be dragged to another screen. Running a
  simulation no longer pops it open; click Waveform Monitor, and closing the
  window leaves the simulation running.
- **Update checking can download**: the right package is chosen for your system
  and install style (deb for a deb install, tar.gz for an unpacked portable
  build, and likewise on Windows); pick a save path and download.

### Improved

- A single toolbar button runs and stops the simulation, switching its label to
  "Stop Simulation".
- Editing the circuit during a live simulation (flipping switches, changing
  values) takes effect immediately without resetting the time axis.
- Wire editing is much stronger: wires follow a dragged component, keep
  orthogonal, can be dragged by individual endpoints, merge when they meet
  end-to-end, and only the clicked segment is highlighted.
- Added Cut (Ctrl+X); pasting lands at the mouse position instead of a fixed
  offset.
- A category combo at the top of the library (Basic / Semiconductors / Sources /
  Switches and Grounds / Probes).
- Rotation is **counter-clockwise** (Space or the rotate menu), matching common
  EDA tools.
- Space is the rotate shortcut, so repeated presses keep rotating the selection.
- Analysis settings (kind, stop time, step, sweep range) moved into the static
  waveform page; press "Run again" after changing them. The scope's time/div and
  volt/div are saved with the project.

### Fixed

- The optocoupler input used the wrong clamp model, so the input current was tens
  of µA and the downstream LED never lit.
- The optocoupler output had no saturation, computing 10 V at high CTR (above the
  supply).
- Static waveforms collapsed to a flat line hugging the bottom in purely DC
  circuits.
- Wires could not be selected or deleted with Del, and flashed red and vanished.

## [v0.1.0] - 2026-11-14

The first release. The goal was simple: a usable Multisim replacement on Linux —
draw a schematic, press run, look at the waveforms.

### What it does

- **Schematic capture**: drag parts from the library on the left; wires snap to
  pins. Parts can be rotated, flipped horizontally or vertically, copied and
  pasted, and dragged as a group after a rubber-band selection; `Ctrl+Z` undoes
  and `Ctrl+Shift+Z` redoes.
- **Parts**: resistors, capacitors, inductors, diodes, op-amps, switches, voltage
  and current sources, grounds, plus voltage and current probes.
- **Values**: type `10kΩ`, `4.7µF`, `5V`, `1kHz`; without a unit the component
  default applies, and a wrong unit is flagged in red immediately.
- **Analyses**: DC operating point, transient, AC sweep (Bode plot).
- **Waveforms**: a static plot, or a scrolling oscilloscope; time/div, volt/div
  and amp/div are all adjustable. Only the probes you placed are plotted.
- **Files**: projects are saved as `.csm` (JSON, editable by hand) together with
  the analysis settings; SPICE netlists can be exported for cross-checking with
  ngspice.
- **Getting started**: Simulate → Example Circuits has six ready-made examples,
  including RC charging, diode rectification, RLC oscillation and an inverting
  op-amp stage.
- **Update check**: Help → Check for Updates, and the program also looks once at
  startup.

### Fixed

- Wires drawn as a T junction (one end landing in the middle of another wire)
  were sometimes not considered connected, leaving an op-amp feedback path
  floating and the simulation failing.
- The scope showed a flat 0 V line at some time bases.
- After a rubber-band selection, dragging by a wire did not move the group.
- Closing the window right after editing a component value occasionally crashed.
- Toolbar icons appeared blank on some systems.

### Known limitations

- No transistors, MOSFETs, controlled sources or transformers yet.
- Transient analysis uses a fixed step; adaptive stepping is not available.
- A wire cannot be re-shaped by dragging a single endpoint afterwards; delete and
  redraw it.

### Downloads

- **Debian / Ubuntu / Deepin**: download the `.deb` and run
  `sudo apt install ./circuit-master_0.1.0_*.deb`
- **Other Linux**: unpack the `.tar.gz` and run `circuit-master` inside
- **Windows**: run `*-setup.exe`, or unpack the `.zip` and run
  `CircuitMaster.exe`
