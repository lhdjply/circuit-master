# Changelog

All notable changes to this project are recorded here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and the version
numbering follows [Semantic Versioning](https://semver.org/).
The single source of truth for the version is the `VERSION` file at the
repository root (same form as the tag, e.g. `v0.4.0`).

## [Unreleased]

### Changed

- **No unit tests when packaging for loong64 or riscv64**: those architectures are normally
  built under QEMU emulation, where the window-and-screenshot tests take far too long. They
  now only verify that the package compiles, leaving testing to native amd64 / arm64 builds.
  `DEB_BUILD_OPTIONS=nocheck` is honoured too.
- **Several windows have a fixed size now**: Settings, the colour picker, Print, Page Setup
  and the Waveform Monitor no longer resize — their layouts are fixed, so resizing only added
  blank space (or scroll bars).
- **The colour picker is drawn by the app**: clicking a colour no longer opens Qt's
  QColorDialog (system title bar, default buttons); it opens one of ours — a picking board
  (saturation/value square plus hue bar) above rows of preset swatches and a hex field, with
  the same title bar and buttons as the rest of the UI.
- **The toolbar has two rows with one continuous background**: files / undo / select /
  wire / run / zoom on the first, the sheet annotations (rectangle, line, circle, text box)
  on the second. Both rows share a flat background with no divider between them — the
  default style paints a vertical gradient per toolbar, which left a pale seam where the
  two rows meet.
- **Rectangles, lines and circles**: the second toolbar row and the Edit menu gained
  "Rectangle" (R), "Line" (L) and "Circle" (C). Two clicks draw one — the first sets the
  corner, the second confirms, like the wire tool. Hold Shift to constrain: a rectangle
  becomes a square, a circle a perfect circle, and a line horizontal or vertical. Once
  drawn, selecting one shows a small square at each corner — drag them to resize (dragging
  the body still moves it). Selecting one also opens its appearance in the property panel:
  stroke width and colour, and for rectangles and circles whether to fill and with what. All three are annotations rather than
  wires: not in the netlist, not simulated, just shapes on the sheet. They can be selected,
  dragged (snapped to the grid), copied, pasted and saved with the file. The tool stays
  active for the next shape; right-click or Esc cancels and returns to Select.
- **Text boxes**: the toolbar and the Edit menu gained "Text Box" (T). Picking the tool
  makes a text box follow the cursor; left-click places it (and you can type straight away).
  Double-click it any time to edit; selecting one opens font, size and text colour in the
  property panel.
  It is not a part — no pins, not in the netlist — just text on the sheet that can be
  dragged (snapped to the grid), copied, pasted and saved with the file. While editing,
  Enter confirms, Alt+Enter wraps and Esc finishes.
- **The IGBT and MOSFET symbols were redrawn**: the IGBT used to reuse the MOSFET drawing
  (three channel segments plus an arrow) with a small diode tacked on, and the MOSFET had no
  body diode at all. Both now follow the usual conventions — the IGBT with a gate bar and
  channel bar, collector and emitter running diagonally to a vertical line on the right
  (arrow pointing at the emitter) and its body diode in series on that line; the MOSFET with
  three separate channel segments, drain and source leaving the outer segments, the body tied
  to the source and a separate body diode on the right (pointing up for N-channel, down for
  P-channel). Both hit areas were widened so clicking the diode selects the part.
- **The property panel no longer has a "Rotation (°)" field**: it accepted any angle, but
  schematics are drawn in 90° steps and a stray value left parts sitting at odd angles.
  Rotation stays on the space bar and the context menu, 90° at a time.
- **Wires are drawn with right angles only, and the corner stays where it settled**:
  dragging diagonally no longer produces a slanted segment — an elbow is inserted so the run
  becomes one horizontal plus one vertical step. Once the corner is chosen it is kept: drag
  down and then right and it stays bottom-left; drag right and then down and it stays
  top-right. The choice is only reconsidered when the cursor lines up with the last point
  (one leg shrinks to zero) — retreat into a vertical line and then go right again and the
  corner is bottom-left once more. Both elbow coordinates come from the two endpoints, so it
  still lands on the grid or the pin, and the preview shows exactly what will be committed.
  Once you click, the segments you have committed turn **solid** and only the rubber band from
  the last point to the cursor stays dashed, so it is obvious what is fixed and what is not.
- **Right-click while wiring depends on how far the wire got**: with no points placed it
  returns to the select tool; with only the start point it drops that point and stays in
  wire mode; with at least one segment drawn it keeps the wire and starts a fresh,
  unconnected one, still in wire mode. Only the next right-click (nothing in progress)
  returns to select. Right-dragging the canvas still pans — only a click counts as
  finishing.

### Fixed

- **Blank sheets and sheets with only text or shapes could not be opened**: the loader
  treated "no parts" as an empty file, so a blank sheet or one holding just notes and boxes
  was rejected as damaged. Content size is no longer used as the test — starting a file and
  drawing on it days later is normal use.
- **The context menu offered canvas-only items on annotations**: "Add junction here" and
  "Page Setup" only make sense on empty canvas; they no longer appear when right-clicking a
  rectangle, circle, line or text box.
- **Annotations and text boxes could not be aligned**: align/distribute used to look at
  parts only. Components, shapes and text boxes now all count (wires follow their parts and
  stay out of it).
- **Check boxes were invisible in dark mode**: boxes like "polarized" on the property panel
  blended into the dark background. They now draw their own frame (bordered with the muted
  text colour) and tick (accent fill plus a white check), legible in both themes.
- **Switching between light and dark changed the toolbar row spacing until a restart**:
  re-applying the stylesheet reset each toolbar's layout margins back to 6 px, so the two
  rows grew from 31 px to 43 px with a gap in between. The margins are now zeroed again
  after every theme change.
- **The context menu had no "Copy"**: cut and copy only appeared when right-clicking a
  *part* — on a wire, a text box or empty canvas there was nothing, even with a selection.
  Any selection now offers Cut / Copy / Delete, and Paste is always there (greyed out when
  the clipboard is empty).
- **A frame edge went missing in the print preview**: the frame was 0.53 mm wide, which is
  less than a pixel once the preview scales the page down to the window, so a whole edge
  could be dropped (the print itself was fine). The line is now 0.79 mm — still thin on
  paper, and all four edges survive the preview.
- **1:1 printing hugged the corner when the sheet was smaller than the paper**: an A4 sheet
  printed 1:1 on A3 landed in the top-left of the printable area and left the other half of
  the page empty. A single page that fits is now centred.
- **The grid ran outside the frame**: the sheet has a double frame inset 5 mm and 10 mm
  (so 1:1 printing cannot clip it), but the grid still covered the whole sheet — the margin
  between the frame and the paper edge was full of squares, as if the paper had not been
  trimmed. The grid now stops at the inner frame and the margin is left clean, and it
  starts from the first line inside the area (it used to floor, which left one stray line
  in the margin).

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
