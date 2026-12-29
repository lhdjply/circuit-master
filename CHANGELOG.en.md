# Changelog

All notable changes to this project are recorded here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and the version
numbering follows [Semantic Versioning](https://semver.org/).
The single source of truth for the version is the `VERSION` file at the
repository root (same form as the tag, e.g. `v0.4.0`).

## [Unreleased]

### Changed

- **Consistent component symbol fill**: the OB2362, optocoupler and TL431 symbols in the library now use a white fill instead of transparent, matching op-amps, logic gates and other filled symbols (follows the theme background in dark mode).

### Fixed

- **Clipped OB2362 pin labels**: fixed the GND and other pin names inside the OB2362 symbol losing strokes in small library icons or at high-DPI scaling; all pin labels now display in full.

## [v1.1.0] - 2026-12-28

### Added

- **Current transformer**: adds a current transformer component (default ratio 100:1) with adjustable current ratio and polarity.
- **Flip shortcuts**: press `X` to flip selected parts horizontally and `Y` vertically; shortcuts appear in the Edit and context menus and can be remapped or cleared in Settings → Shortcuts.
- **Align and Distribute shortcuts**: adds default shortcuts to the eight Edit → Align and Distribute commands, remappable or clearable in Settings → Shortcuts.
- **Relays**: adds relays in six contact configurations (1 NO, 1 NC, 2 NO, 2 NC, 1 NO+1 NC SPDT pair, and 2 NO+2 NC pairs) in the Switches library category, with galvanically isolated coils and hysteresis pull-in/release driven by coil current; contact blades animate between pull-in and release with an energized coil highlight during simulation; coil rated voltage, resistance, inductance and contact resistances are adjustable.
- **Noise on the signal generator**: adds a Noise waveform outputting bounded uniform white noise plus DC offset using sample-and-hold; Frequency sets the sample update rate (noise bandwidth, defaulting to 1 MHz when switched on), the sequence is reproducible, and the schematic symbol shows a noise icon.

### Changed

- **Default redo shortcut**: the default shortcut for Redo is now `Ctrl+Y` across platforms (still remappable in Settings → Shortcuts).

### Fixed

- **Junction pulled apart when dragging a segment at a T-junction**: fixed the junction end moving sideways off the branch when dragging one side of a T-junction left or right or grabbing the junction end itself, detaching the wire; the junction end now slides only along the branch, and the constraint is kept even after the branch joint moves with it (dragging up/down still extends or shrinks it as before).
- **Branch disconnecting after dragging a horizontal segment**: fixed an L-shaped branch wire (e.g. a feedback resistor coming down onto the op-amp output wire) not following the dragged segment and the junction breaking apart; the branch now follows the segment adjacent to the joint and extends or shrinks accordingly.
- **Wire stub after dragging a horizontal segment attached to a vertical wire**: fixed the vertical wire not following back and leaving a dangling stub above the junction when the segment was dragged up and back, dragged past the junction, dragged back after clicking the vertical wire (split at the T-junction), or moved in several steps within one drag; the wire end now trims back to the nearest connection (pin or other wire) and redundant split pieces are removed on release.
- **Dragging a segment at a three-wire junction disconnecting the wire**: fixed the junction endpoint being dragged away (e.g. a horizontal segment meeting the vertical wire to GND) and breaking the connection; the junction end now stays anchored while the vertical wire extends or shrinks.
- **Junction dot not following a dragged wire segment**: fixed dragging a horizontal segment attached to a vertical wire leaving a stale junction dot at the old spot until release; the endpoint now slides along the vertical wire (extending it when dragged past its ends) so only the current junction is shown.
- **Junction dots not updating live while dragging a wire**: fixed junction dots only recomputing on release when dragging a segment of an ordinary wire; they now update during the drag.
- **Undo after wires merge**: fixed `Ctrl+Z` after dragging two wires together (auto-merged into one) restoring an intermediate state with the two wires touching instead of their original positions.
- **Dragging wires**: fixed dragging branch segments, parts or pin-ended vertical wires disconnecting wires, leaving overlapping segments unmerged, or junction dots not updating live / lingering at old positions; overlapping segments are now merged into one.
- **Multi-selection drag pulling neighbor wires**: fixed dragging a box-selected group of parts causing wires on an unselected neighboring part to be displaced repeatedly and stretched out of place.
- **Cursor on rotated parts**: fixed labels beside a part rotated by 90° showing the crosshair (pin) cursor instead of the normal move cursor.
- **Crosshair over pins**: fixed the cursor occasionally reverting to a normal arrow instead of showing a crosshair when hovering component pins in Select mode (more likely under heavy load or with parallel tasks).
- **Delayed auto-zoom after startup**: fixed a delayed startup fit-to-page scaling the canvas while the mouse was already hovering over a target, shifting the point under the cursor.
- **Save As default name**: fixed "Save As" on an already opened or saved `.csm` circuit appending `.csm` a second time (suggesting `xxx.csm.csm`) in the file dialog.
- **Dragging GND detaching circuit**: fixed a ground symbol connected to a wire via a short branch losing that branch when dragged upward past the wire, leaving the circuit ungrounded. The ground branch now follows smoothly and reconnects cleanly.
- **Undo after moving labels**: fixed undo (`Ctrl+Z`) not reverting a moved component reference or value label (and instead undoing an earlier edit); potentiometer wiper and switch state changes are also undoable now.
- **Cleaner console log**: undo and redo no longer append repeated Undo/Redo messages to the bottom console log.

## [v1.0.1] - 2026-12-24

### Changed

- **Simulation performance**: transient solving and live-scope updates are faster, so examples 08/09 start about twice as fast, with unchanged results.
- **Schematic interaction during simulation**: zooming and panning while the live simulation runs are no longer blocked by solver work.
- **Simultaneous simulations in multiple documents**: the current document's live waveform now gets priority while other simulations keep running at a reduced rate, so the visible waveform is no longer slowed by background simulations.

### Fixed

- **Transient convergence**: improved MOSFET / op-amp switching iteration limiting fixes Newton non-convergence errors partway through transient analysis on some circuits.
- **Live scope first frame**: the first waveform frame now appears immediately after starting or resuming a simulation instead of waiting for the next refresh tick.

## [v1.0.0] - 2026-12-21

### Added

- **SPWM signal generator**: adds an SPWM waveform with carrier frequency and modulation index, plus an SPWM full-bridge inverter example.
- **Hover coordinates on waveform traces**: hovering over a trace shows the point's x/y values with units and marks it with a dot; the live scope requires pausing first.
- **Easier wiring and wire editing**: click a pin to start wiring, finish on an existing wire, Ctrl-select multiple segments, double-click to select a whole wire, drag segments, drag a pin-connected segment into a step, and drag one side of a T-junction independently.
- **Paused live-scope export**: CSV/image export is disabled while running and exports the current on-screen window when paused.

### Changed

- **MOSFET parameters use on-resistance**: NMOS/PMOS now use Rds(on); old K values are no longer compatible. IGBTs keep Vth and K.
- **Clearer waveform display and export**: probe labels show type and unit, voltage/current axes and labels automatically use V / mV / µV and A / mA / µA, and CSV data is scaled to the header units on both axes.
- **Box-selecting wires highlights only covered segments**: the whole polyline is no longer highlighted.

### Fixed

- **Crash when closing a multi-tab window**: fixed a crash on macOS when closing a multi-tab window.
- **Crash when switching themes**: fixed a theme-change callback that could access a destroyed window.
- **Ground symbol**: its text can be dragged independently, and dragging it upward no longer leaves a short wire stub.
- **Measurement probes and waveform monitor**: measurement probes no longer appear in static/live waveforms; live voltage/current units follow the range; the monitor window is wider and its range dropdowns are no longer clipped.
- **Wire editing**: fixed T-junction sides merging incorrectly, branches detaching, diagonal segments after dragging, overlapping wires not merging, missing junction dots, and deleting a whole polyline when only one segment was selected.
- **Component dragging**: fixed branch wires dropping, duplicated wires after dragging, and missing junction dots when a pin lies in the middle/corner of a wire.
- **Net labels**: no longer show or save a designator; rotated labels use the actual flag/text hit area.
- **Copy/paste across tabs**: all tabs in a window now share one clipboard.
- **Live simulation**: long runs no longer stop with a Newton non-convergence error; the live step follows the static Max Step.
- **UI and shortcuts**: completed shortcut settings and tooltips show real shortcuts; fixed several wiring, selection and zoom interactions.
- **Update downloads**: mirrors are chosen by download speed and slow downloads switch to the next mirror.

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
