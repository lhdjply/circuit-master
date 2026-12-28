<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<!--
  Español 翻译表。源码里的文案是英文（CSM_TR("Open File")），这里是 Español 的译文。

  改完不用手动编译：构建时 lrelease 会把它编成 .qm 嵌进资源。
  源码里新增文案后跑一次：
      python3 scripts/update-translations.py
  （或构建 update_translations 目标）
  新条目会以空译文加入，界面在这些地方退回英文。
-->
<TS version="2.1" language="es" sourcelanguage="en">
<context>
    <name>csm</name>
    <message>
        <source>
Waveform exceeds the range (scale locked), click Auto Scale to restore</source>
        <translation>
La forma de onda supera el rango (escala bloqueada); pulse Escala automática para restablecerla</translation>
    </message>
    <message>
        <source> (This release has no changelog; open the release page.)</source>
        <translation> (Esta versión no tiene registro de cambios; abra la página de la versión.)</translation>
    </message>
    <message>
        <source> (local)</source>
        <translation> (local)</translation>
    </message>
    <message>
        <source> comes before </source>
        <translation> va antes que </translation>
    </message>
    <message>
        <source> is formatted as </source>
        <translation> se formatea como </translation>
    </message>
    <message>
        <source> minutes</source>
        <translation> minutos</translation>
    </message>
    <message>
        <source> mm</source>
        <translation> mm</translation>
    </message>
    <message>
        <source>"%1" has unsaved changes. Save them?</source>
        <translation>«%1» tiene cambios sin guardar. ¿Guardarlos?</translation>
    </message>
    <message>
        <source>"%1" is not a finite number, using %2.</source>
        <translation>«%1» no es un número finito; se usa %2.</translation>
    </message>
    <message>
        <source>%1 %2 (%3 × %4 mm)</source>
        <translation>%1 %2 (%3 × %4 mm)</translation>
    </message>
    <message>
        <source>%1 (%2): both control pins sit on the same net, so the control quantity is always zero. Wire the control pair to the sensing points.</source>
        <translation>%1 (%2): ambos pines de control están en la misma red, así que la magnitud de control siempre es cero. Conecte el par de control a los puntos de detección.</translation>
    </message>
    <message>
        <source>%1 is already used by %2; pick another shortcut.</source>
        <translation>%1 ya lo usa %2; elija otro atajo.</translation>
    </message>
    <message>
        <source>%1 s left</source>
        <translation>Quedan %1 s</translation>
    </message>
    <message>
        <source>%1 signals, %2 selected
%3 data points</source>
        <translation>%1 señales, %2 seleccionadas
%3 puntos de datos</translation>
    </message>
    <message>
        <source>%1 × %2 mm · %3 × %4 units on the canvas</source>
        <translation>%1 × %2 mm · %3 × %4 unidades en el lienzo</translation>
    </message>
    <message>
        <source>%1 — Multimeter</source>
        <translation>%1 — Multímetro</translation>
    </message>
    <message>
        <source>%1%2 — Circuit Master</source>
        <translation>%1%2 — Maestro de Circuitos</translation>
    </message>
    <message>
        <source>%1/s</source>
        <translation>%1/s</translation>
    </message>
    <message>
        <source>%1: both ends sit on the same net, so the reading is 0 V.</source>
        <translation>%1: ambos extremos están en la misma red, así que la lectura es 0 V.</translation>
    </message>
    <message>
        <source>%1: output pins are shorted.</source>
        <translation>%1: los pines de salida están en cortocircuito.</translation>
    </message>
    <message>
        <source>&amp;Edit</source>
        <translation>&amp;Edición</translation>
    </message>
    <message>
        <source>&amp;File</source>
        <translation>&amp;Archivo</translation>
    </message>
    <message>
        <source>&amp;Help</source>
        <translation>A&amp;yuda</translation>
    </message>
    <message>
        <source>&amp;New</source>
        <translation>&amp;Nuevo</translation>
    </message>
    <message>
        <source>&amp;Open…</source>
        <translation>&amp;Abrir…</translation>
    </message>
    <message>
        <source>&amp;Print…</source>
        <translation>Im&amp;primir…</translation>
    </message>
    <message>
        <source>&amp;Quit</source>
        <translation>&amp;Salir</translation>
    </message>
    <message>
        <source>&amp;Save</source>
        <translation>&amp;Guardar</translation>
    </message>
    <message>
        <source>&amp;Simulate</source>
        <translation>&amp;Simulación</translation>
    </message>
    <message>
        <source>&amp;View</source>
        <translation>&amp;Ver</translation>
    </message>
    <message>
        <source>(unbound)</source>
        <translation>(sin asignar)</translation>
    </message>
    <message>
        <source>**Peak** amplitude, measured from the DC offset</source>
        <translation>Amplitud **de pico**, medida desde el desfase DC</translation>
    </message>
    <message>
        <source>**RMS** value of the sine source; peak = RMS x 1.414</source>
        <translation>Valor **eficaz** de la fuente senoidal; pico = RMS × 1,414</translation>
    </message>
    <message>
        <source>. Check for shorted voltage sources or parallel ideal sources, or for floating nodes that are not connected.</source>
        <translation>. Compruebe si hay fuentes de tensión en cortocircuito, fuentes ideales en paralelo o nodos flotantes sin conectar.</translation>
    </message>
    <message>
        <source>0–100 %</source>
        <translation>0–100 %</translation>
    </message>
    <message>
        <source>1 NC contact</source>
        <translation>1 contacto NC</translation>
    </message>
    <message>
        <source>1 NO + 1 NC pair</source>
        <translation>1 par NO + NC</translation>
    </message>
    <message>
        <source>1 NO contact</source>
        <translation>1 contacto NO</translation>
    </message>
    <message>
        <source>2 NC contacts</source>
        <translation>2 contactos NC</translation>
    </message>
    <message>
        <source>2 NO + 2 NC pairs</source>
        <translation>2 pares NO + NC</translation>
    </message>
    <message>
        <source>2 NO contacts</source>
        <translation>2 contactos NO</translation>
    </message>
    <message>
        <source>&lt;b&gt;Three steps to a simulation&lt;/b&gt;&lt;ol&gt;&lt;li&gt;Drag parts from the &lt;b&gt;library&lt;/b&gt; on the left onto the canvas; select one and press &lt;b&gt;%1&lt;/b&gt; to rotate.&lt;/li&gt;&lt;li&gt;Click a &lt;b&gt;pin&lt;/b&gt; to start wiring (or press &lt;b&gt;Wire&lt;/b&gt;, %2), click to add corners and double-click to finish.&lt;br&gt;Wire ends snap to pins and a junction dot appears automatically.&lt;/li&gt;&lt;li&gt;Double-click a part to change its value (you can type 10kΩ, 4.7µF or 1mH; the default unit applies if omitted), then press &lt;b&gt;%3&lt;/b&gt; to run and see the waveforms.&lt;/li&gt;&lt;/ol&gt;&lt;b&gt;Note&lt;/b&gt;: the circuit must contain a GND symbol, otherwise the reference potential is undefined.&lt;br&gt;&lt;br&gt;&lt;span style='color:%4'&gt;Tip: Simulate → Example Circuits has several runnable examples.&lt;/span&gt;</source>
        <translation>&lt;b&gt;Tres pasos para simular&lt;/b&gt;&lt;ol&gt;&lt;li&gt;Arrastre componentes desde la &lt;b&gt;biblioteca&lt;/b&gt; de la izquierda al lienzo; seleccione uno y pulse &lt;b&gt;%1&lt;/b&gt; para girarlo.&lt;/li&gt;&lt;li&gt;Haga clic en un &lt;b&gt;pin&lt;/b&gt; para empezar un cable (o en &lt;b&gt;Cable&lt;/b&gt;, %2); haga clic para añadir esquinas y doble clic para terminar.&lt;br&gt;Los extremos se ajustan a los pines y aparece un punto de conexión automáticamente.&lt;/li&gt;&lt;li&gt;Haga doble clic en un componente para cambiar su valor (puede escribir 10kΩ, 4,7µF o 1mH; si omite la unidad se usa la predeterminada) y pulse &lt;b&gt;%3&lt;/b&gt; para ejecutar y ver las formas de onda.&lt;/li&gt;&lt;/ol&gt;&lt;b&gt;Nota&lt;/b&gt;: el circuito debe contener un símbolo GND, de lo contrario el potencial de referencia no está definido.&lt;br&gt;&lt;br&gt;&lt;span style='color:%4'&gt;Consejo: en Simulación → Circuitos de ejemplo hay varios ejemplos ejecutables.&lt;/span&gt;</translation>
    </message>
    <message>
        <source>&lt;p style='color:%1'&gt;This build has no bundled changelog.&lt;/p&gt;</source>
        <translation>&lt;p style='color:%1'&gt;Esta compilación no incluye el registro de cambios.&lt;/p&gt;</translation>
    </message>
    <message>
        <source>A DC operating point has no time series
See the report on this page; switch to Live Scope for waveforms</source>
        <translation>Un punto de operación DC no tiene serie temporal
Vea el informe en esta página; cambie al osciloscopio en vivo para las formas de onda</translation>
    </message>
    <message>
        <source>AC Sweep</source>
        <translation>Barrido AC</translation>
    </message>
    <message>
        <source>AC amps</source>
        <translation>Corriente AC</translation>
    </message>
    <message>
        <source>AC analysis done: %1 points (%2 ~ %3)</source>
        <translation>Análisis AC completado: %1 puntos (%2 ~ %3)</translation>
    </message>
    <message>
        <source>AC analysis failed at %1: %2</source>
        <translation>El análisis AC falló en %1: %2</translation>
    </message>
    <message>
        <source>AC current source</source>
        <translation>Fuente de corriente alterna</translation>
    </message>
    <message>
        <source>AC frequency</source>
        <translation>Frecuencia AC</translation>
    </message>
    <message>
        <source>AC frequency must be between %1 and %2 Hz</source>
        <translation>La frecuencia AC debe estar entre %1 y %2 Hz</translation>
    </message>
    <message>
        <source>AC mode averages one full period: window = 1 / this frequency (%1-%2 Hz).
Set it to the measured signal's frequency, otherwise the window does not line up with the waveform and the reading drifts.</source>
        <translation>El modo AC promedia un periodo completo: ventana = 1 / esta frecuencia (%1-%2 Hz).
Ajuste la frecuencia de la señal medida; de lo contrario la ventana no se alinea con la forma de onda y la lectura se desplaza.</translation>
    </message>
    <message>
        <source>AC voltage source</source>
        <translation>Fuente de tensión alterna</translation>
    </message>
    <message>
        <source>AC volts</source>
        <translation>Tensión AC</translation>
    </message>
    <message>
        <source>AGND (analog)</source>
        <translation>AGND (analógica)</translation>
    </message>
    <message>
        <source>AND gate</source>
        <translation>Puerta AND</translation>
    </message>
    <message>
        <source>About Circuit Master</source>
        <translation>Acerca de Maestro de Circuitos</translation>
    </message>
    <message>
        <source>Actual size (1:1)</source>
        <translation>Tamaño real (1:1)</translation>
    </message>
    <message>
        <source>Add junction here</source>
        <translation>Añadir punto de conexión aquí</translation>
    </message>
    <message>
        <source>Adds V+ (pin 4) and V- (pin 5).
With them wired, the output swing follows the real supply rails (minus %1 V) instead of the two swing fields below.</source>
        <translation>Añade V+ (pin 4) y V- (pin 5).
Con ellos conectados, la excursión de salida sigue los raíles reales de alimentación (menos %1 V) en lugar de los dos campos de abajo.</translation>
    </message>
    <message>
        <source>Align and Distribute</source>
        <translation>Alinear y distribuir</translation>
    </message>
    <message>
        <source>Align bottom</source>
        <translation>Alinear abajo</translation>
    </message>
    <message>
        <source>Align left</source>
        <translation>Alinear a la izquierda</translation>
    </message>
    <message>
        <source>Align top</source>
        <translation>Alinear arriba</translation>
    </message>
    <message>
        <source>All</source>
        <translation>Todos</translation>
    </message>
    <message>
        <source>All download mirrors failed</source>
        <translation>Todos los servidores de descarga fallaron</translation>
    </message>
    <message>
        <source>Already up to date (v%1).</source>
        <translation>Ya está actualizado (v%1).</translation>
    </message>
    <message>
        <source>Amp/div</source>
        <translation>A/div</translation>
    </message>
    <message>
        <source>Amplitude (peak)</source>
        <translation>Amplitud (pico)</translation>
    </message>
    <message>
        <source>Analog ICs</source>
        <translation>Circuitos integrados analógicos</translation>
    </message>
    <message>
        <source>Analysis</source>
        <translation>Análisis</translation>
    </message>
    <message>
        <source>Analysis: AC %1 ~ %2</source>
        <translation>Análisis: AC %1 ~ %2</translation>
    </message>
    <message>
        <source>Analysis: DC operating point</source>
        <translation>Análisis: punto de operación DC</translation>
    </message>
    <message>
        <source>Analysis: Fourier %1 / step %2</source>
        <translation>Análisis: Fourier %1 / paso %2</translation>
    </message>
    <message>
        <source>Analysis: transient %1 / step %2</source>
        <translation>Análisis: transitorio %1 / paso %2</translation>
    </message>
    <message>
        <source>Appearance</source>
        <translation>Apariencia</translation>
    </message>
    <message>
        <source>Auto</source>
        <translation>Auto</translation>
    </message>
    <message>
        <source>Auto Scale</source>
        <translation>Escala automática</translation>
    </message>
    <message>
        <source>Auto save failed: %1</source>
        <translation>Error al guardar automáticamente: %1</translation>
    </message>
    <message>
        <source>Auto saved %1 circuit(s).</source>
        <translation>Se guardaron %1 circuito(s) automáticamente.</translation>
    </message>
    <message>
        <source>Autosave</source>
        <translation>Guardado automático</translation>
    </message>
    <message>
        <source>Basic</source>
        <translation>Básicos</translation>
    </message>
    <message>
        <source>Bias current flowing into each input terminal.</source>
        <translation>Corriente de polarización que entra en cada terminal de entrada.</translation>
    </message>
    <message>
        <source>Black and white</source>
        <translation>Blanco y negro</translation>
    </message>
    <message>
        <source>Blackman</source>
        <translation>Ventana de Blackman</translation>
    </message>
    <message>
        <source>Both pins of %1 are shorted together.</source>
        <translation>Ambos pines de %1 están en cortocircuito.</translation>
    </message>
    <message>
        <source>Breakdown Vz</source>
        <translation>Tensión de ruptura Vz</translation>
    </message>
    <message>
        <source>Built with Qt %1 / C++17 / CMake　·　GPL-3.0 free software, a replacement for Multisim on Linux</source>
        <translation>Creado con Qt %1 / C++17 / CMake　·　software libre GPL-3.0, un sustituto de Multisim en Linux</translation>
    </message>
    <message>
        <source>Button %1 pressed (%2)</source>
        <translation>Botón %1 pulsado (%2)</translation>
    </message>
    <message>
        <source>CSV files (*.csv)</source>
        <translation>Archivos CSV (*.csv)</translation>
    </message>
    <message>
        <source>CTR</source>
        <translation>CTR</translation>
    </message>
    <message>
        <source>Cancel</source>
        <translation>Cancelar</translation>
    </message>
    <message>
        <source>Cancel / Clear Selection</source>
        <translation>Cancelar / anular selección</translation>
    </message>
    <message>
        <source>Cannot check for updates:
%1</source>
        <translation>No se pueden buscar actualizaciones:
%1</translation>
    </message>
    <message>
        <source>Cannot open the example</source>
        <translation>No se puede abrir el ejemplo</translation>
    </message>
    <message>
        <source>Cannot parse the update manifest: %1</source>
        <translation>No se puede analizar el manifiesto de actualización: %1</translation>
    </message>
    <message>
        <source>Cannot read that value, e.g. 10kΩ, 4.7µF, 1meg</source>
        <translation>No se puede leer ese valor, p. ej. 10kΩ, 4,7µF, 1meg</translation>
    </message>
    <message>
        <source>Cannot read that value, e.g. 2 or 0.001</source>
        <translation>No se puede leer ese valor, p. ej. 2 o 0,001</translation>
    </message>
    <message>
        <source>Cannot simulate</source>
        <translation>No se puede simular</translation>
    </message>
    <message>
        <source>Cannot start the installer: %1</source>
        <translation>No se puede iniciar el instalador: %1</translation>
    </message>
    <message>
        <source>Cannot start the live scope</source>
        <translation>No se puede iniciar el osciloscopio en vivo</translation>
    </message>
    <message>
        <source>Cannot start the live simulation: %1</source>
        <translation>No se puede iniciar la simulación en vivo: %1</translation>
    </message>
    <message>
        <source>Cannot write the PDF file.</source>
        <translation>No se puede escribir el archivo PDF.</translation>
    </message>
    <message>
        <source>Cannot write the file.</source>
        <translation>No se puede escribir el archivo.</translation>
    </message>
    <message>
        <source>Cannot write the image file.</source>
        <translation>No se puede escribir el archivo de imagen.</translation>
    </message>
    <message>
        <source>Capacitor</source>
        <translation>Condensador</translation>
    </message>
    <message>
        <source>Carrier frequency</source>
        <translation>Frecuencia de portadora</translation>
    </message>
    <message>
        <source>Center horizontally</source>
        <translation>Centrar horizontalmente</translation>
    </message>
    <message>
        <source>Center vertically</source>
        <translation>Centrar verticalmente</translation>
    </message>
    <message>
        <source>Changelog</source>
        <translation>Registro de cambios</translation>
    </message>
    <message>
        <source>Check for Updates</source>
        <translation>Buscar actualizaciones</translation>
    </message>
    <message>
        <source>Check for Updates…</source>
        <translation>Buscar actualizaciones…</translation>
    </message>
    <message>
        <source>Checking for updates…</source>
        <translation>Buscando actualizaciones…</translation>
    </message>
    <message>
        <source>Checksum mismatch: expected %1, got %2</source>
        <translation>La suma de comprobación no coincide: se esperaba %1, se obtuvo %2</translation>
    </message>
    <message>
        <source>Checksum verified. Installing, confirm in the authorization window…</source>
        <translation>Suma de comprobación verificada. Instalando, confirme en la ventana de autorización…</translation>
    </message>
    <message>
        <source>Circle</source>
        <translation>Círculo</translation>
    </message>
    <message>
        <source>Circle: click to set the first corner, click again to finish, hold Shift for a perfect circle, right-click to cancel</source>
        <translation>Círculo: haga clic para la primera esquina, otra vez para terminar, Shift para un círculo perfecto, clic derecho para cancelar</translation>
    </message>
    <message>
        <source>Circuit Master</source>
        <translation>Maestro de Circuitos</translation>
    </message>
    <message>
        <source>Circuit Master %1  —  Qt6 / MNA solver</source>
        <translation>Maestro de Circuitos %1  —  solucionador Qt6 / MNA</translation>
    </message>
    <message>
        <source>Circuit Master circuit (*.csm)</source>
        <translation>Circuito de Maestro de Circuitos (*.csm)</translation>
    </message>
    <message>
        <source>Circuit Master circuit (*.csm);;All files (*)</source>
        <translation>Circuito de Maestro de Circuitos (*.csm);;Todos los archivos (*)</translation>
    </message>
    <message>
        <source>Circuit check failed</source>
        <translation>La comprobación del circuito falló</translation>
    </message>
    <message>
        <source>Circuit update failed: %1</source>
        <translation>Error al actualizar el circuito: %1</translation>
    </message>
    <message>
        <source>Circuit updated, simulation continues</source>
        <translation>Circuito actualizado, la simulación continúa</translation>
    </message>
    <message>
        <source>Clear</source>
        <translation>Borrar</translation>
    </message>
    <message>
        <source>Clear this shortcut, leaving the command unbound</source>
        <translation>Borrar este atajo y dejar el comando sin asignar</translation>
    </message>
    <message>
        <source>Click a shortcut and press the new keys. The × at the end of a row clears it, leaving that command without a shortcut.</source>
        <translation>Haga clic en un atajo y pulse las teclas nuevas. La × al final de la fila lo borra y ese comando queda sin atajo.</translation>
    </message>
    <message>
        <source>Close</source>
        <translation>Cerrar</translation>
    </message>
    <message>
        <source>Close &amp;Tab</source>
        <translation>Cerrar pestaña</translation>
    </message>
    <message>
        <source>Close the current tab; unsaved changes are confirmed first</source>
        <translation>Cierra la pestaña actual; antes se confirman los cambios sin guardar</translation>
    </message>
    <message>
        <source>Closed</source>
        <translation>Cerrado</translation>
    </message>
    <message>
        <source>Coil inductance</source>
        <translation>Inductancia de la bobina</translation>
    </message>
    <message>
        <source>Coil rated voltage</source>
        <translation>Tensión nominal de la bobina</translation>
    </message>
    <message>
        <source>Coil resistance</source>
        <translation>Resistencia de la bobina</translation>
    </message>
    <message>
        <source>Collapse</source>
        <translation>Contraer</translation>
    </message>
    <message>
        <source>Color</source>
        <translation>Color</translation>
    </message>
    <message>
        <source>Color:</source>
        <translation>Color:</translation>
    </message>
    <message>
        <source>Colour</source>
        <translation>Color</translation>
    </message>
    <message>
        <source>Command</source>
        <translation>Comando</translation>
    </message>
    <message>
        <source>Console</source>
        <translation>Consola</translation>
    </message>
    <message>
        <source>Copy</source>
        <translation>Copiar</translation>
    </message>
    <message>
        <source>Crash recovery</source>
        <translation>Recuperación tras fallo</translation>
    </message>
    <message>
        <source>Crash recovery copy could not be written: %1</source>
        <translation>No se pudo escribir la copia de recuperación: %1</translation>
    </message>
    <message>
        <source>Cross-platform schematic capture and circuit simulation.&lt;br&gt;&lt;br&gt;&lt;b&gt;Solver&lt;/b&gt;　modified nodal analysis (MNA) with Newton-Raphson iteration,&lt;br&gt;　　　　　supporting DC operating point, transient and AC small-signal sweep.&lt;br&gt;&lt;b&gt;Parts&lt;/b&gt;　resistors, capacitors, inductors, transformers, diodes, transistors,&lt;br&gt;　　　　　MOSFETs, op-amps, logic gates, switches, sources, multimeters, probes, grounds.</source>
        <translation>Captura de esquemas y simulación de circuitos multiplataforma.&lt;br&gt;&lt;br&gt;&lt;b&gt;Solucionador&lt;/b&gt;　análisis nodal modificado (MNA) con iteración de Newton-Raphson,&lt;br&gt;　　　　　compatible con punto de operación DC, transitorio y barrido AC de pequeña señal.&lt;br&gt;&lt;b&gt;Componentes&lt;/b&gt;　resistencias, condensadores, bobinas, transformadores, diodos, transistores,&lt;br&gt;　　　　　MOSFET, amplificadores operacionales, puertas lógicas, interruptores, fuentes, multímetros, sondas, masas.</translation>
    </message>
    <message>
        <source>Current (%1A)</source>
        <translation>Corriente (%1A)</translation>
    </message>
    <message>
        <source>Current (A)</source>
        <translation>Corriente (A)</translation>
    </message>
    <message>
        <source>Current gain β</source>
        <translation>Ganancia de corriente β</translation>
    </message>
    <message>
        <source>Current probe</source>
        <translation>Sonda de corriente</translation>
    </message>
    <message>
        <source>Current ratio K (I1/I2)</source>
        <translation>Relación de corriente K (I1/I2)</translation>
    </message>
    <message>
        <source>Current source</source>
        <translation>Fuente de corriente</translation>
    </message>
    <message>
        <source>Current transformer</source>
        <translation>Transformador de corriente</translation>
    </message>
    <message>
        <source>Current version v%1. The download is your call; the application never replaces itself.</source>
        <translation>Versión actual v%1. Descargar o no es decisión suya; la aplicación nunca se reemplaza a sí misma.</translation>
    </message>
    <message>
        <source>Current-controlled current source</source>
        <translation>Fuente de corriente controlada por corriente</translation>
    </message>
    <message>
        <source>Current-controlled voltage source</source>
        <translation>Fuente de tensión controlada por corriente</translation>
    </message>
    <message>
        <source>Custom</source>
        <translation>Personalizado</translation>
    </message>
    <message>
        <source>Custom size</source>
        <translation>Tamaño personalizado</translation>
    </message>
    <message>
        <source>Cut</source>
        <translation>Cortar</translation>
    </message>
    <message>
        <source>DC amps</source>
        <translation>Corriente DC</translation>
    </message>
    <message>
        <source>DC current source</source>
        <translation>Fuente de corriente continua</translation>
    </message>
    <message>
        <source>DC operating point computed; the report is in Waveform Monitor → Static Waveforms; switch to Live Scope to see continuous waveforms.</source>
        <translation>Punto de operación DC calculado; el informe está en Monitor de formas de onda → Formas de onda estáticas; cambie al osciloscopio en vivo para ver formas continuas.</translation>
    </message>
    <message>
        <source>DC operating point failed: </source>
        <translation>El punto de operación DC falló: </translation>
    </message>
    <message>
        <source>DC operating point result</source>
        <translation>Resultado del punto de operación DC</translation>
    </message>
    <message>
        <source>DC value</source>
        <translation>Valor DC</translation>
    </message>
    <message>
        <source>DC voltage source</source>
        <translation>Fuente de tensión continua</translation>
    </message>
    <message>
        <source>DC volts</source>
        <translation>Tensión DC</translation>
    </message>
    <message>
        <source>DGND (digital)</source>
        <translation>DGND (digital)</translation>
    </message>
    <message>
        <source>DPDT switch</source>
        <translation>Interruptor DPDT</translation>
    </message>
    <message>
        <source>Dark</source>
        <translation>Oscuro</translation>
    </message>
    <message>
        <source>Delay</source>
        <translation>Retardo</translation>
    </message>
    <message>
        <source>Delete</source>
        <translation>Eliminar</translation>
    </message>
    <message>
        <source>Designator</source>
        <translation>Designador</translation>
    </message>
    <message>
        <source>Detected a %1 build; will download: %2%3</source>
        <translation>Se detectó una compilación %1; se descargará: %2%3</translation>
    </message>
    <message>
        <source>Differential resistance between the + and − inputs.</source>
        <translation>Resistencia diferencial entre las entradas + y −.</translation>
    </message>
    <message>
        <source>Differential voltage probe</source>
        <translation>Sonda de tensión diferencial</translation>
    </message>
    <message>
        <source>Digital logic</source>
        <translation>Lógica digital</translation>
    </message>
    <message>
        <source>Digits</source>
        <translation>Dígitos</translation>
    </message>
    <message>
        <source>Diode</source>
        <translation>Diodo</translation>
    </message>
    <message>
        <source>Discard</source>
        <translation>Descartar</translation>
    </message>
    <message>
        <source>Distribute horizontally</source>
        <translation>Distribuir horizontalmente</translation>
    </message>
    <message>
        <source>Distribute vertically</source>
        <translation>Distribuir verticalmente</translation>
    </message>
    <message>
        <source>Dot polarity</source>
        <translation>Polaridad del punto</translation>
    </message>
    <message>
        <source>Dots on top (in phase)</source>
        <translation>Puntos arriba (en fase)</translation>
    </message>
    <message>
        <source>Download and Install</source>
        <translation>Descargar e instalar</translation>
    </message>
    <message>
        <source>Download and Install Again</source>
        <translation>Descargar e instalar de nuevo</translation>
    </message>
    <message>
        <source>Download failed: %1</source>
        <translation>Error de descarga: %1</translation>
    </message>
    <message>
        <source>Downloaded %1</source>
        <translation>Descargado %1</translation>
    </message>
    <message>
        <source>Downloaded %1 / %2</source>
        <translation>Descargado %1 / %2</translation>
    </message>
    <message>
        <source>Downloaded, starting the installer…</source>
        <translation>Descargado, iniciando el instalador…</translation>
    </message>
    <message>
        <source>Downloading %1; it installs automatically when done…</source>
        <translation>Descargando %1; se instalará automáticamente al terminar…</translation>
    </message>
    <message>
        <source>Downloading %2 from %1 …</source>
        <translation>Descargando %2 desde %1 …</translation>
    </message>
    <message>
        <source>Downloading, please wait…</source>
        <translation>Descargando, espere…</translation>
    </message>
    <message>
        <source>Drag on the plot to zoom, right-click to reset</source>
        <translation>Arrastre sobre el gráfico para ampliar, clic derecho para restablecer</translation>
    </message>
    <message>
        <source>Draw a circle on the sheet (%1)</source>
        <translation>Dibujar un círculo en la hoja (%1)</translation>
    </message>
    <message>
        <source>Draw a rectangle on the sheet (%1)</source>
        <translation>Dibujar un rectángulo en la hoja (%1)</translation>
    </message>
    <message>
        <source>Draw a straight line on the sheet (%1)</source>
        <translation>Dibujar una línea recta en la hoja (%1)</translation>
    </message>
    <message>
        <source>Draw wire (%1)</source>
        <translation>Dibujar cable (%1)</translation>
    </message>
    <message>
        <source>Drawing and view tools</source>
        <translation>Herramientas de dibujo y vista</translation>
    </message>
    <message>
        <source>Duplicate component id %1, renumbered to %2.</source>
        <translation>Id. de componente %1 duplicado, renumerado a %2.</translation>
    </message>
    <message>
        <source>Duty %</source>
        <translation>Ciclo de trabajo %</translation>
    </message>
    <message>
        <source>Duty cycle of the square wave, 0-100 %</source>
        <translation>Ciclo de trabajo de la onda cuadrada, 0-100 %</translation>
    </message>
    <message>
        <source>EARTH (protective)</source>
        <translation>EARTH (tierra de protección)</translation>
    </message>
    <message>
        <source>Edit parameters…</source>
        <translation>Editar parámetros…</translation>
    </message>
    <message>
        <source>Element currents:</source>
        <translation>Corrientes de elemento:</translation>
    </message>
    <message>
        <source>Enter N1:N2 or N1:N2:N3</source>
        <translation>Introduzca N1:N2 o N1:N2:N3</translation>
    </message>
    <message>
        <source>Enter a value</source>
        <translation>Introduzca un valor</translation>
    </message>
    <message>
        <source>Every</source>
        <translation>Intervalo</translation>
    </message>
    <message>
        <source>Example "%1" loaded. Press %2 to run the simulation.</source>
        <translation>Ejemplo «%1» cargado. Pulse %2 para ejecutar la simulación.</translation>
    </message>
    <message>
        <source>Example Circuits</source>
        <translation>Circuitos de ejemplo</translation>
    </message>
    <message>
        <source>Example is damaged</source>
        <translation>El ejemplo está dañado</translation>
    </message>
    <message>
        <source>Expand</source>
        <translation>Expandir</translation>
    </message>
    <message>
        <source>Export CSV</source>
        <translation>Exportar CSV</translation>
    </message>
    <message>
        <source>Export Image</source>
        <translation>Exportar imagen</translation>
    </message>
    <message>
        <source>Export failed</source>
        <translation>Error de exportación</translation>
    </message>
    <message>
        <source>Export waveform data</source>
        <translation>Exportar datos de forma de onda</translation>
    </message>
    <message>
        <source>Exported: %1</source>
        <translation>Exportado: %1</translation>
    </message>
    <message>
        <source>Fall time</source>
        <translation>Tiempo de bajada</translation>
    </message>
    <message>
        <source>Fill</source>
        <translation>Relleno</translation>
    </message>
    <message>
        <source>Fill colour</source>
        <translation>Color de relleno</translation>
    </message>
    <message>
        <source>Filled</source>
        <translation>Relleno</translation>
    </message>
    <message>
        <source>Filter parts by category</source>
        <translation>Filtrar componentes por categoría</translation>
    </message>
    <message>
        <source>Finished: HTTP %1, %2 bytes received, error %3 (%4)</source>
        <translation>Terminado: HTTP %1, %2 bytes recibidos, error %3 (%4)</translation>
    </message>
    <message>
        <source>Fit to Sheet</source>
        <translation>Ajustar a la hoja</translation>
    </message>
    <message>
        <source>Fit to Sheet (%1)</source>
        <translation>Ajustar a la hoja (%1)</translation>
    </message>
    <message>
        <source>Fit to Window</source>
        <translation>Ajustar a la ventana</translation>
    </message>
    <message>
        <source>Fit to Window (%1)</source>
        <translation>Ajustar a la ventana (%1)</translation>
    </message>
    <message>
        <source>Fit to sheet</source>
        <translation>Ajustar a la hoja</translation>
    </message>
    <message>
        <source>Flip horizontally</source>
        <translation>Voltear horizontalmente</translation>
    </message>
    <message>
        <source>Flip vertically</source>
        <translation>Voltear verticalmente</translation>
    </message>
    <message>
        <source>Follow System</source>
        <translation>Seguir al sistema</translation>
    </message>
    <message>
        <source>Font</source>
        <translation>Fuente</translation>
    </message>
    <message>
        <source>Forward drop Vf</source>
        <translation>Caída directa Vf</translation>
    </message>
    <message>
        <source>Fourier</source>
        <translation>Fourier</translation>
    </message>
    <message>
        <source>Fourier analysis</source>
        <translation>Análisis de Fourier</translation>
    </message>
    <message>
        <source>Fourier analysis done: %1 samples, %2 segment(s), step %3, resolution %4 (%5 window, DC removed)</source>
        <translation>Análisis de Fourier completado: %1 muestras, %2 segmento(s), paso %3, resolución %4 (ventana %5, componente continua eliminada)</translation>
    </message>
    <message>
        <source>Fourier analysis produced no spectrum; check the stop time and step.</source>
        <translation>El análisis de Fourier no produjo espectro; comprueba el tiempo de parada y el paso.</translation>
    </message>
    <message>
        <source>Frequency</source>
        <translation>Frecuencia</translation>
    </message>
    <message>
        <source>Frequency (%1)</source>
        <translation>Frecuencia (%1)</translation>
    </message>
    <message>
        <source>Frequency (Hz)</source>
        <translation>Frecuencia (Hz)</translation>
    </message>
    <message>
        <source>GND (main)</source>
        <translation>GND (principal)</translation>
    </message>
    <message>
        <source>Gain</source>
        <translation>Ganancia</translation>
    </message>
    <message>
        <source>Gain-bandwidth (Hz)</source>
        <translation>Producto ganancia-ancho de banda (Hz)</translation>
    </message>
    <message>
        <source>Gain-bandwidth product. The dominant pole sits at GBW / A0;
0 means no bandwidth limit (ideal).</source>
        <translation>Producto ganancia-ancho de banda. El polo dominante está en GBW / A0;
0 significa sin límite de ancho de banda (ideal).</translation>
    </message>
    <message>
        <source>Giving up on %1: received %2 bytes in %3 ms</source>
        <translation>Se abandona %1: %2 bytes recibidos en %3 ms</translation>
    </message>
    <message>
        <source>Got it</source>
        <translation>Entendido</translation>
    </message>
    <message>
        <source>Grid size</source>
        <translation>Tamaño de rejilla</translation>
    </message>
    <message>
        <source>Ground</source>
        <translation>Masa</translation>
    </message>
    <message>
        <source>Ground type</source>
        <translation>Tipo de masa</translation>
    </message>
    <message>
        <source>Ground: left-click to place, right-click to cancel</source>
        <translation>Masa: clic izquierdo para colocar, clic derecho para cancelar</translation>
    </message>
    <message>
        <source>Hamming</source>
        <translation>Ventana de Hamming</translation>
    </message>
    <message>
        <source>Hann</source>
        <translation>Ventana de Hann</translation>
    </message>
    <message>
        <source>Hex</source>
        <translation>Hex</translation>
    </message>
    <message>
        <source>Hide panel</source>
        <translation>Ocultar panel</translation>
    </message>
    <message>
        <source>High level (V)</source>
        <translation>Nivel alto (V)</translation>
    </message>
    <message>
        <source>High level must be greater than 0</source>
        <translation>El nivel alto debe ser mayor que 0</translation>
    </message>
    <message>
        <source>IGBT</source>
        <translation>IGBT</translation>
    </message>
    <message>
        <source>Inductance must not be negative</source>
        <translation>La inductancia no puede ser negativa</translation>
    </message>
    <message>
        <source>Inductor</source>
        <translation>Bobina</translation>
    </message>
    <message>
        <source>Initial value</source>
        <translation>Valor inicial</translation>
    </message>
    <message>
        <source>Input bias current (A)</source>
        <translation>Corriente de polarización de entrada (A)</translation>
    </message>
    <message>
        <source>Input offset (V)</source>
        <translation>Offset de entrada (V)</translation>
    </message>
    <message>
        <source>Input offset voltage: shifts the +/− input difference.</source>
        <translation>Tensión de offset de entrada: desplaza la diferencia entre las entradas + y −.</translation>
    </message>
    <message>
        <source>Input resistance (Ω)</source>
        <translation>Resistencia de entrada (Ω)</translation>
    </message>
    <message>
        <source>Insert a text box on the sheet (%1)</source>
        <translation>Insertar un cuadro de texto en la hoja (%1)</translation>
    </message>
    <message>
        <source>Install did not finish (exit code %1). Installer kept at: %2%3</source>
        <translation>La instalación no terminó (código de salida %1). Instalador conservado en: %2%3</translation>
    </message>
    <message>
        <source>Install finished and the installer was removed. Restart the application to use the new version.</source>
        <translation>Instalación terminada y el instalador se eliminó. Reinicie la aplicación para usar la nueva versión.</translation>
    </message>
    <message>
        <source>Installed</source>
        <translation>Instalado</translation>
    </message>
    <message>
        <source>Installer downloaded: %1</source>
        <translation>Instalador descargado: %1</translation>
    </message>
    <message>
        <source>Installing, confirm in the authorization window…</source>
        <translation>Instalando, confirme en la ventana de autorización…</translation>
    </message>
    <message>
        <source>JSON parse error: %1</source>
        <translation>Error de análisis JSON: %1</translation>
    </message>
    <message>
        <source>LED</source>
        <translation>LED</translation>
    </message>
    <message>
        <source>Landscape</source>
        <translation>Horizontal</translation>
    </message>
    <message>
        <source>Language</source>
        <translation>Idioma</translation>
    </message>
    <message>
        <source>Later</source>
        <translation>Más tarde</translation>
    </message>
    <message>
        <source>Library</source>
        <translation>Biblioteca</translation>
    </message>
    <message>
        <source>Light</source>
        <translation>Claro</translation>
    </message>
    <message>
        <source>Line</source>
        <translation>Línea</translation>
    </message>
    <message>
        <source>Line: click to set the start, click again to finish, hold Shift for horizontal or vertical, right-click to cancel</source>
        <translation>Línea: haga clic para el inicio, otra vez para terminar, Shift para horizontal o vertical, clic derecho para cancelar</translation>
    </message>
    <message>
        <source>Live Scope</source>
        <translation>Osciloscopio en vivo</translation>
    </message>
    <message>
        <source>Live Scope — Circuit Master</source>
        <translation>Osciloscopio en vivo — Maestro de Circuitos</translation>
    </message>
    <message>
        <source>Live scope started: it keeps simulating; switch back to Static Waveforms or close the panel to stop.</source>
        <translation>Osciloscopio en vivo iniciado: la simulación continúa; vuelva a Formas de onda estáticas o cierre el panel para detenerla.</translation>
    </message>
    <message>
        <source>Live simulation starting…</source>
        <translation>Iniciando la simulación en vivo…</translation>
    </message>
    <message>
        <source>Live simulation stopped: %1</source>
        <translation>Simulación en vivo detenida: %1</translation>
    </message>
    <message>
        <source>Location:</source>
        <translation>Ubicación:</translation>
    </message>
    <message>
        <source>Logic gate</source>
        <translation>Puerta lógica</translation>
    </message>
    <message>
        <source>Magnitude (dB)</source>
        <translation>Magnitud (dB)</translation>
    </message>
    <message>
        <source>Main toolbar</source>
        <translation>Barra de herramientas principal</translation>
    </message>
    <message>
        <source>Max Step</source>
        <translation>Paso máx.</translation>
    </message>
    <message>
        <source>Maximize</source>
        <translation>Maximizar</translation>
    </message>
    <message>
        <source>Measurement</source>
        <translation>Medición</translation>
    </message>
    <message>
        <source>Measurement probe</source>
        <translation>Sonda de medición</translation>
    </message>
    <message>
        <source>Minimize</source>
        <translation>Minimizar</translation>
    </message>
    <message>
        <source>Mirror %1</source>
        <translation>Reflejar %1</translation>
    </message>
    <message>
        <source>Modulation index</source>
        <translation>Índice de modulación</translation>
    </message>
    <message>
        <source>Multimeter</source>
        <translation>Multímetro</translation>
    </message>
    <message>
        <source>Multimeter readings:</source>
        <translation>Lecturas del multímetro:</translation>
    </message>
    <message>
        <source>N-MOSFET</source>
        <translation>MOSFET N</translation>
    </message>
    <message>
        <source>N-channel MOSFET</source>
        <translation>MOSFET de canal N</translation>
    </message>
    <message>
        <source>NOT gate</source>
        <translation>Puerta NOT</translation>
    </message>
    <message>
        <source>NPN transistor</source>
        <translation>Transistor NPN</translation>
    </message>
    <message>
        <source>Name:</source>
        <translation>Nombre:</translation>
    </message>
    <message>
        <source>Net label</source>
        <translation>Etiqueta de red</translation>
    </message>
    <message>
        <source>Net label: left-click to place, right-click to cancel</source>
        <translation>Etiqueta de red: clic izquierdo para colocar, clic derecho para cancelar</translation>
    </message>
    <message>
        <source>Net labels with the same name are merged into one net, so no wire is needed.</source>
        <translation>Las etiquetas de red con el mismo nombre se fusionan en una sola red, así que no hace falta cable.</translation>
    </message>
    <message>
        <source>Net name</source>
        <translation>Nombre de red</translation>
    </message>
    <message>
        <source>New Tab</source>
        <translation>Nueva pestaña</translation>
    </message>
    <message>
        <source>New blank circuit (new tab).</source>
        <translation>Circuito vacío nuevo (pestaña nueva).</translation>
    </message>
    <message>
        <source>New blank circuit: drop parts from the library on the left, or load an example from Simulate → Example Circuits.</source>
        <translation>Circuito vacío nuevo: suelte componentes desde la biblioteca de la izquierda, o cargue un ejemplo en Simulación → Circuitos de ejemplo.</translation>
    </message>
    <message>
        <source>New version available</source>
        <translation>Nueva versión disponible</translation>
    </message>
    <message>
        <source>Newton iteration did not converge in 500 steps; check the loops with diodes or switches.</source>
        <translation>La iteración de Newton no convergió en 500 pasos; revise los lazos con diodos o interruptores.</translation>
    </message>
    <message>
        <source>Next Tab</source>
        <translation>Pestaña siguiente</translation>
    </message>
    <message>
        <source>Next page</source>
        <translation>Página siguiente</translation>
    </message>
    <message>
        <source>No GND in the circuit; %1 is used as the reference node (0 V).</source>
        <translation>No hay GND en el circuito; se usa %1 como nodo de referencia (0 V).</translation>
    </message>
    <message>
        <source>No GND in the circuit; the negative terminal of multimeter %1 is used as the reference (0 V).</source>
        <translation>No hay GND en el circuito; se usa el terminal negativo del multímetro %1 como referencia (0 V).</translation>
    </message>
    <message>
        <source>No package matches this system; download it manually from the release page: %1</source>
        <translation>Ningún paquete coincide con este sistema; descárguelo manualmente desde la página de la versión: %1</translation>
    </message>
    <message>
        <source>No test points in the circuit, the waveform is empty.
Add a voltage (TP) or current (IP) test point and run again.</source>
        <translation>No hay puntos de prueba en el circuito, la forma de onda está vacía.
Añada un punto de prueba de tensión (TP) o de corriente (IP) y vuelva a ejecutar.</translation>
    </message>
    <message>
        <source>No test points, the waveform is empty.</source>
        <translation>Sin puntos de prueba, la forma de onda está vacía.</translation>
    </message>
    <message>
        <source>No update manifest URL available</source>
        <translation>No hay URL de manifiesto de actualización</translation>
    </message>
    <message>
        <source>Node %1</source>
        <translation>Nodo %1</translation>
    </message>
    <message>
        <source>Node %1 (%2)</source>
        <translation>Nodo %1 (%2)</translation>
    </message>
    <message>
        <source>Node voltages exceed a sane range (&gt;1 GV); check the circuit wiring.</source>
        <translation>Las tensiones de nodo superan un rango razonable (&gt;1 GV); revise el cableado del circuito.</translation>
    </message>
    <message>
        <source>Node voltages:</source>
        <translation>Tensiones de nodo:</translation>
    </message>
    <message>
        <source>Nodes %1, branch unknowns %2, components %3</source>
        <translation>Nodos %1, incógnitas de rama %2, componentes %3</translation>
    </message>
    <message>
        <source>Noise</source>
        <translation>Ruido</translation>
    </message>
    <message>
        <source>Non-polarized capacitor</source>
        <translation>Condensador no polarizado</translation>
    </message>
    <message>
        <source>Normally closed</source>
        <translation>Normalmente cerrado</translation>
    </message>
    <message>
        <source>Normally closed (conducts while released)</source>
        <translation>Normalmente cerrado (conduce en reposo)</translation>
    </message>
    <message>
        <source>Normally open</source>
        <translation>Normalmente abierto</translation>
    </message>
    <message>
        <source>Not a Circuit Master circuit file.</source>
        <translation>No es un archivo de circuito de Maestro de Circuitos.</translation>
    </message>
    <message>
        <source>Not saved to a file yet</source>
        <translation>Aún no guardado en un archivo</translation>
    </message>
    <message>
        <source>Note: limited by the point cap, the step is still coarser than the circuit dynamics, so switching waveforms will be distorted. Consider a stop time below %1.</source>
        <translation>Nota: limitado por el tope de puntos, el paso sigue siendo más grueso que la dinámica del circuito, así que las formas de onda de conmutación se distorsionarán. Considere un tiempo de parada inferior a %1.</translation>
    </message>
    <message>
        <source>Nothing to plot
Place a voltage (TP) or current (IP) test point and run again</source>
        <translation>Nada que trazar
Coloque un punto de prueba de tensión (TP) o de corriente (IP) y vuelva a ejecutar</translation>
    </message>
    <message>
        <source>OB2362 controller</source>
        <translation>Controlador OB2362</translation>
    </message>
    <message>
        <source>OK</source>
        <translation>Aceptar</translation>
    </message>
    <message>
        <source>OR gate</source>
        <translation>Puerta OR</translation>
    </message>
    <message>
        <source>Off resistance (Ω)</source>
        <translation>Resistencia en estado abierto (Ω)</translation>
    </message>
    <message>
        <source>Off resistance must be greater than the on resistance</source>
        <translation>La resistencia en estado abierto debe ser mayor que la resistencia en estado cerrado</translation>
    </message>
    <message>
        <source>Offset</source>
        <translation>Offset</translation>
    </message>
    <message>
        <source>On resistance (Ω)</source>
        <translation>Resistencia en estado cerrado (Ω)</translation>
    </message>
    <message>
        <source>On-state drop Vf</source>
        <translation>Caída en conducción Vf</translation>
    </message>
    <message>
        <source>Op-amp</source>
        <translation>Amplificador operacional</translation>
    </message>
    <message>
        <source>Open</source>
        <translation>Abrir</translation>
    </message>
    <message>
        <source>Open Circuit</source>
        <translation>Abrir circuito</translation>
    </message>
    <message>
        <source>Open Containing Folder</source>
        <translation>Abrir carpeta contenedora</translation>
    </message>
    <message>
        <source>Open File</source>
        <translation>Abrir archivo</translation>
    </message>
    <message>
        <source>Open failed</source>
        <translation>Error al abrir</translation>
    </message>
    <message>
        <source>Open-loop gain</source>
        <translation>Ganancia en lazo abierto</translation>
    </message>
    <message>
        <source>Opened: %1 (%2 components)</source>
        <translation>Abierto: %1 (%2 componentes)</translation>
    </message>
    <message>
        <source>Operating point</source>
        <translation>Punto de operación</translation>
    </message>
    <message>
        <source>Operating point analysis: steady-state values.</source>
        <translation>Análisis del punto de operación: valores en régimen permanente.</translation>
    </message>
    <message>
        <source>Optocoupler</source>
        <translation>Optoacoplador</translation>
    </message>
    <message>
        <source>Orientation</source>
        <translation>Orientación</translation>
    </message>
    <message>
        <source>Orientation:</source>
        <translation>Orientación:</translation>
    </message>
    <message>
        <source>Output file:</source>
        <translation>Archivo de salida:</translation>
    </message>
    <message>
        <source>Output high level. Low level is fixed at 0 V; input threshold is half of it (5% hysteresis).</source>
        <translation>Nivel alto de salida. El nivel bajo está fijado en 0 V; el umbral de entrada es la mitad (5 % de histéresis).</translation>
    </message>
    <message>
        <source>Output resistance (Ω)</source>
        <translation>Resistencia de salida (Ω)</translation>
    </message>
    <message>
        <source>Output swing high (V)</source>
        <translation>Excursión alta (V)</translation>
    </message>
    <message>
        <source>Output swing low (V)</source>
        <translation>Excursión baja (V)</translation>
    </message>
    <message>
        <source>P-MOSFET</source>
        <translation>MOSFET P</translation>
    </message>
    <message>
        <source>P-channel MOSFET</source>
        <translation>MOSFET de canal P</translation>
    </message>
    <message>
        <source>PDF document</source>
        <translation>Documento PDF</translation>
    </message>
    <message>
        <source>PDF document (*.pdf)</source>
        <translation>Documento PDF (*.pdf)</translation>
    </message>
    <message>
        <source>PGND (power)</source>
        <translation>PGND (potencia)</translation>
    </message>
    <message>
        <source>PNG image (*.png)</source>
        <translation>Imagen PNG (*.png)</translation>
    </message>
    <message>
        <source>PNG images (*.png)</source>
        <translation>Imágenes PNG (*.png)</translation>
    </message>
    <message>
        <source>PNP transistor</source>
        <translation>Transistor PNP</translation>
    </message>
    <message>
        <source>Page %1 / %2</source>
        <translation>Página %1 / %2</translation>
    </message>
    <message>
        <source>Page Set&amp;up…</source>
        <translation>Configuración de &amp;página…</translation>
    </message>
    <message>
        <source>Page Setup</source>
        <translation>Configuración de página</translation>
    </message>
    <message>
        <source>Page Setup…</source>
        <translation>Configuración de página…</translation>
    </message>
    <message>
        <source>Page: %1</source>
        <translation>Página: %1</translation>
    </message>
    <message>
        <source>Paper size</source>
        <translation>Tamaño de papel</translation>
    </message>
    <message>
        <source>Paper size and orientation for this sheet</source>
        <translation>Tamaño y orientación del papel para esta hoja</translation>
    </message>
    <message>
        <source>Paper:</source>
        <translation>Papel:</translation>
    </message>
    <message>
        <source>Paste</source>
        <translation>Pegar</translation>
    </message>
    <message>
        <source>Pause</source>
        <translation>Pausa</translation>
    </message>
    <message>
        <source>Period</source>
        <translation>Periodo</translation>
    </message>
    <message>
        <source>Phase °</source>
        <translation>Fase °</translation>
    </message>
    <message>
        <source>Pin %2 of %1 is floating, not connected to anything.</source>
        <translation>El pin %2 de %1 está flotando, sin conectar a nada.</translation>
    </message>
    <message>
        <source>Place a ground (%1)</source>
        <translation>Colocar una masa (%1)</translation>
    </message>
    <message>
        <source>Place a net label (%1)</source>
        <translation>Colocar una etiqueta de red (%1)</translation>
    </message>
    <message>
        <source>Place some parts and wire them up first.</source>
        <translation>Coloque primero algunos componentes y conéctelos.</translation>
    </message>
    <message>
        <source>Point size (4 to 200)</source>
        <translation>Tamaño de punto (4 a 200)</translation>
    </message>
    <message>
        <source>Points</source>
        <translation>Puntos</translation>
    </message>
    <message>
        <source>Polarized capacitor</source>
        <translation>Condensador polarizado</translation>
    </message>
    <message>
        <source>Portable</source>
        <translation>Portátil</translation>
    </message>
    <message>
        <source>Portable package downloaded to %1; unzip it over the original folder</source>
        <translation>Paquete portátil descargado en %1; descomprímalo sobre la carpeta original</translation>
    </message>
    <message>
        <source>Portrait</source>
        <translation>Vertical</translation>
    </message>
    <message>
        <source>Potentiometer</source>
        <translation>Potenciómetro</translation>
    </message>
    <message>
        <source>Power pins</source>
        <translation>Pines de alimentación</translation>
    </message>
    <message>
        <source>Previous Tab</source>
        <translation>Pestaña anterior</translation>
    </message>
    <message>
        <source>Previous page</source>
        <translation>Página anterior</translation>
    </message>
    <message>
        <source>Primary + auxiliary + secondary</source>
        <translation>Primario + auxiliar + secundario</translation>
    </message>
    <message>
        <source>Primary inductance L1</source>
        <translation>Inductancia primaria L1</translation>
    </message>
    <message>
        <source>Print</source>
        <translation>Imprimir</translation>
    </message>
    <message>
        <source>Print this sheet</source>
        <translation>Imprimir esta hoja</translation>
    </message>
    <message>
        <source>Print to file</source>
        <translation>Imprimir a archivo</translation>
    </message>
    <message>
        <source>Print to file (PDF)</source>
        <translation>Imprimir a archivo (PDF)</translation>
    </message>
    <message>
        <source>Printed to: %1</source>
        <translation>Impreso en: %1</translation>
    </message>
    <message>
        <source>Printer</source>
        <translation>Impresora</translation>
    </message>
    <message>
        <source>Probe I(dc): %1</source>
        <translation>Sonda I(dc): %1</translation>
    </message>
    <message>
        <source>Probe I(pp): %1</source>
        <translation>Sonda I(pp): %1</translation>
    </message>
    <message>
        <source>Probe I(rms): %1</source>
        <translation>Sonda I(rms): %1</translation>
    </message>
    <message>
        <source>Probe V(dc): %1</source>
        <translation>Sonda V(dc): %1</translation>
    </message>
    <message>
        <source>Probe V(pp): %1</source>
        <translation>Sonda V(pp): %1</translation>
    </message>
    <message>
        <source>Probe V(rms): %1</source>
        <translation>Sonda V(rms): %1</translation>
    </message>
    <message>
        <source>Probe f: %1</source>
        <translation>Sonda f: %1</translation>
    </message>
    <message>
        <source>Properties</source>
        <translation>Propiedades</translation>
    </message>
    <message>
        <source>Published %1. %2</source>
        <translation>Publicado el %1. %2</translation>
    </message>
    <message>
        <source>Pulse current source</source>
        <translation>Fuente de corriente de impulsos</translation>
    </message>
    <message>
        <source>Pulse value</source>
        <translation>Valor del pulso</translation>
    </message>
    <message>
        <source>Pulse voltage source</source>
        <translation>Fuente de tensión de impulsos</translation>
    </message>
    <message>
        <source>Pulse width</source>
        <translation>Ancho de pulso</translation>
    </message>
    <message>
        <source>Push button</source>
        <translation>Pulsador</translation>
    </message>
    <message>
        <source>Quick Start</source>
        <translation>Inicio rápido</translation>
    </message>
    <message>
        <source>RMS</source>
        <translation>RMS</translation>
    </message>
    <message>
        <source>Range</source>
        <translation>Rango</translation>
    </message>
    <message>
        <source>Rated voltage (V)</source>
        <translation>Tensión nominal (V)</translation>
    </message>
    <message>
        <source>Rated voltage must be greater than 0</source>
        <translation>La tensión nominal debe ser mayor que 0</translation>
    </message>
    <message>
        <source>Rated voltage: the capacitor breaks down when the voltage across it exceeds this</source>
        <translation>Tensión nominal: el condensador se destruye cuando la tensión entre sus terminales la supera</translation>
    </message>
    <message>
        <source>Re-pick the scale from the current waveform (use after setting Volt/div manually)</source>
        <translation>Recalcula la escala desde la forma de onda actual (úselo tras ajustar V/div manualmente)</translation>
    </message>
    <message>
        <source>Recover unsaved work?</source>
        <translation>¿Recuperar el trabajo sin guardar?</translation>
    </message>
    <message>
        <source>Recovered %1 circuit(s).</source>
        <translation>Se recuperaron %1 circuito(s).</translation>
    </message>
    <message>
        <source>Recovered circuit</source>
        <translation>Circuito recuperado</translation>
    </message>
    <message>
        <source>Recovered files discarded.</source>
        <translation>Archivos recuperados descartados.</translation>
    </message>
    <message>
        <source>Rectangle</source>
        <translation>Rectángulo</translation>
    </message>
    <message>
        <source>Rectangle: click to set the first corner, click again to finish, hold Shift for a square, right-click to cancel</source>
        <translation>Rectángulo: haga clic para la primera esquina, otra vez para terminar, Shift para un cuadrado, clic derecho para cancelar</translation>
    </message>
    <message>
        <source>Rectangular</source>
        <translation>Ventana rectangular</translation>
    </message>
    <message>
        <source>Redo</source>
        <translation>Rehacer</translation>
    </message>
    <message>
        <source>Reference Vref</source>
        <translation>Referencia Vref</translation>
    </message>
    <message>
        <source>Relay</source>
        <translation>Relé</translation>
    </message>
    <message>
        <source>Relay 1 NC</source>
        <translation>Relé (1 NC)</translation>
    </message>
    <message>
        <source>Relay 1 NO</source>
        <translation>Relé (1 NO)</translation>
    </message>
    <message>
        <source>Relay 1 NO + 1 NC</source>
        <translation>Relé (1 NO + 1 NC)</translation>
    </message>
    <message>
        <source>Relay 2 NC</source>
        <translation>Relé (2 NC)</translation>
    </message>
    <message>
        <source>Relay 2 NO</source>
        <translation>Relé (2 NO)</translation>
    </message>
    <message>
        <source>Relay 2 NO + 2 NC</source>
        <translation>Relé (2 NO + 2 NC)</translation>
    </message>
    <message>
        <source>Request timed out</source>
        <translation>La solicitud agotó el tiempo de espera</translation>
    </message>
    <message>
        <source>Reset label positions</source>
        <translation>Restablecer posición de las etiquetas</translation>
    </message>
    <message>
        <source>Resistance</source>
        <translation>Resistencia</translation>
    </message>
    <message>
        <source>Resistance between the switch terminals when it is closed</source>
        <translation>Resistencia entre los terminales del interruptor cuando está cerrado</translation>
    </message>
    <message>
        <source>Resistance between the switch terminals when it is open</source>
        <translation>Resistencia entre los terminales del interruptor cuando está abierto</translation>
    </message>
    <message>
        <source>Resistance must be greater than 0</source>
        <translation>La resistencia debe ser mayor que 0</translation>
    </message>
    <message>
        <source>Resistor</source>
        <translation>Resistencia</translation>
    </message>
    <message>
        <source>Restore</source>
        <translation>Restaurar</translation>
    </message>
    <message>
        <source>Restore Defaults</source>
        <translation>Restablecer valores predeterminados</translation>
    </message>
    <message>
        <source>Resume</source>
        <translation>Reanudar</translation>
    </message>
    <message>
        <source>Retrying with another mirror (%1/%2)…</source>
        <translation>Reintentando con otro servidor (%1/%2)…</translation>
    </message>
    <message>
        <source>Right align</source>
        <translation>Alinear a la derecha</translation>
    </message>
    <message>
        <source>Rise time</source>
        <translation>Tiempo de subida</translation>
    </message>
    <message>
        <source>Rotate 90°</source>
        <translation>Girar 90°</translation>
    </message>
    <message>
        <source>Run Again</source>
        <translation>Ejecutar de nuevo</translation>
    </message>
    <message>
        <source>Run Simulation</source>
        <translation>Ejecutar simulación</translation>
    </message>
    <message>
        <source>Run Simulation (%1)</source>
        <translation>Ejecutar simulación (%1)</translation>
    </message>
    <message>
        <source>Run Simulation (F5)</source>
        <translation>Ejecutar simulación (F5)</translation>
    </message>
    <message>
        <source>SPDT switch</source>
        <translation>Interruptor SPDT</translation>
    </message>
    <message>
        <source>Saturation Vce(sat)</source>
        <translation>Saturación Vce(sat)</translation>
    </message>
    <message>
        <source>Save</source>
        <translation>Guardar</translation>
    </message>
    <message>
        <source>Save &amp;As…</source>
        <translation>Guardar &amp;como…</translation>
    </message>
    <message>
        <source>Save Changes</source>
        <translation>Guardar cambios</translation>
    </message>
    <message>
        <source>Save Circuit</source>
        <translation>Guardar circuito</translation>
    </message>
    <message>
        <source>Save failed</source>
        <translation>Error al guardar</translation>
    </message>
    <message>
        <source>Saved to %1</source>
        <translation>Guardado en %1</translation>
    </message>
    <message>
        <source>Saved: %1</source>
        <translation>Guardado: %1</translation>
    </message>
    <message>
        <source>Saving</source>
        <translation>Guardando</translation>
    </message>
    <message>
        <source>Sawtooth</source>
        <translation>Diente de sierra</translation>
    </message>
    <message>
        <source>Scale:</source>
        <translation>Escala:</translation>
    </message>
    <message>
        <source>Search parts…</source>
        <translation>Buscar componentes…</translation>
    </message>
    <message>
        <source>Secondary dot at bottom (inverted)</source>
        <translation>Punto abajo en el secundario (invertido)</translation>
    </message>
    <message>
        <source>Segments</source>
        <translation>Segmentos</translation>
    </message>
    <message>
        <source>Select</source>
        <translation>Seleccionar</translation>
    </message>
    <message>
        <source>Select All</source>
        <translation>Seleccionar todo</translation>
    </message>
    <message>
        <source>Select a part on the schematic
to edit its parameters</source>
        <translation>Seleccione un componente del esquema
para editar sus parámetros</translation>
    </message>
    <message>
        <source>Select mode: drag to move, double-click to edit, click a pin to draw a wire, %1 to rotate</source>
        <translation>Modo selección: arrastrar para mover, doble clic para editar, clic en un pin para dibujar un cable, %1 para girar</translation>
    </message>
    <message>
        <source>Select mode: drag to move, double-click to edit, click a pin to draw a wire, Space to rotate</source>
        <translation>Modo selección: arrastrar para mover, doble clic para editar, clic en un pin para dibujar un cable, Espacio para girar</translation>
    </message>
    <message>
        <source>Select/move parts (%1)</source>
        <translation>Seleccionar/mover componentes (%1)</translation>
    </message>
    <message>
        <source>Semiconductors</source>
        <translation>Semiconductores</translation>
    </message>
    <message>
        <source>Sent to printer: %1</source>
        <translation>Enviado a la impresora: %1</translation>
    </message>
    <message>
        <source>Series resistance at the output; the output sags under load.</source>
        <translation>Resistencia serie en la salida; la salida cae bajo carga.</translation>
    </message>
    <message>
        <source>Settings</source>
        <translation>Ajustes</translation>
    </message>
    <message>
        <source>Settings…</source>
        <translation>Ajustes…</translation>
    </message>
    <message>
        <source>Shape</source>
        <translation>Forma</translation>
    </message>
    <message>
        <source>Shortcut</source>
        <translation>Atajo</translation>
    </message>
    <message>
        <source>Shortcuts</source>
        <translation>Atajos</translation>
    </message>
    <message>
        <source>Show Grid</source>
        <translation>Mostrar rejilla</translation>
    </message>
    <message>
        <source>Signal frequency; for noise it is the sample update rate</source>
        <translation>Frecuencia de la señal; para ruido es la velocidad de actualización</translation>
    </message>
    <message>
        <source>Signal generator</source>
        <translation>Generador de señales</translation>
    </message>
    <message>
        <source>Signals</source>
        <translation>Señales</translation>
    </message>
    <message>
        <source>Simulation failed</source>
        <translation>La simulación falló</translation>
    </message>
    <message>
        <source>Simulation is running, but the circuit has no test points so the waveform is empty. Place a TP / IP to see curves.</source>
        <translation>La simulación está en marcha, pero el circuito no tiene puntos de prueba, así que la forma de onda está vacía. Coloque un TP / IP para ver curvas.</translation>
    </message>
    <message>
        <source>Simulation running: click Waveform Monitor to see the traces, Stop Simulation to end.</source>
        <translation>Simulación en curso: pulse Monitor de formas de onda para ver las trazas y Detener simulación para terminar.</translation>
    </message>
    <message>
        <source>Sine</source>
        <translation>Senoidal</translation>
    </message>
    <message>
        <source>Single winding</source>
        <translation>Devanado único</translation>
    </message>
    <message>
        <source>Singular linear system (tiny pivot at row %1)</source>
        <translation>Sistema lineal singular (pivote diminuto en la fila %1)</translation>
    </message>
    <message>
        <source>Size</source>
        <translation>Tamaño</translation>
    </message>
    <message>
        <source>Size must be between 4 and 200</source>
        <translation>El tamaño debe estar entre 4 y 200</translation>
    </message>
    <message>
        <source>Slew rate (V/µs)</source>
        <translation>Velocidad de respuesta (V/µs)</translation>
    </message>
    <message>
        <source>Snap Wires to Grid</source>
        <translation>Ajustar cables a la rejilla</translation>
    </message>
    <message>
        <source>Snap wire corners to the grid, fixing offsets left by older paste</source>
        <translation>Ajusta las esquinas de los cables a la rejilla y corrige los desfases que dejaron pegados antiguos</translation>
    </message>
    <message>
        <source>Sources</source>
        <translation>Fuentes</translation>
    </message>
    <message>
        <source>Space</source>
        <translation>Espacio</translation>
    </message>
    <message>
        <source>Square</source>
        <translation>Cuadrada</translation>
    </message>
    <message>
        <source>Start</source>
        <translation>Inicio</translation>
    </message>
    <message>
        <source>Static Waveforms</source>
        <translation>Formas de onda estáticas</translation>
    </message>
    <message>
        <source>Stop</source>
        <translation>Detener</translation>
    </message>
    <message>
        <source>Stop Simulation</source>
        <translation>Detener simulación</translation>
    </message>
    <message>
        <source>Stop Time</source>
        <translation>Tiempo de parada</translation>
    </message>
    <message>
        <source>Stop the running live scope</source>
        <translation>Detener el osciloscopio en vivo en marcha</translation>
    </message>
    <message>
        <source>Stroke colour</source>
        <translation>Color del trazo</translation>
    </message>
    <message>
        <source>Stroke width, in canvas units (0.5 to 20)</source>
        <translation>Grosor del trazo, en unidades del lienzo (0,5 a 20)</translation>
    </message>
    <message>
        <source>Switch</source>
        <translation>Interruptor</translation>
    </message>
    <message>
        <source>Switch %1 %2</source>
        <translation>Interruptor %1 %2</translation>
    </message>
    <message>
        <source>Switch %1 position %2</source>
        <translation>Interruptor %1 posición %2</translation>
    </message>
    <message>
        <source>Switch closed</source>
        <translation>Interruptor cerrado</translation>
    </message>
    <message>
        <source>Switch in position 1</source>
        <translation>Interruptor en posición 1</translation>
    </message>
    <message>
        <source>Switches</source>
        <translation>Interruptores</translation>
    </message>
    <message>
        <source>TL431 reference</source>
        <translation>Referencia TL431</translation>
    </message>
    <message>
        <source>Text</source>
        <translation>Texto</translation>
    </message>
    <message>
        <source>Text Box</source>
        <translation>Cuadro de texto</translation>
    </message>
    <message>
        <source>Text box</source>
        <translation>Cuadro de texto</translation>
    </message>
    <message>
        <source>Text box: move the mouse to position it, left-click to place, right-click to cancel</source>
        <translation>Cuadro de texto: mueva el ratón para colocarlo, clic izquierdo para situarlo, clic derecho para cancelar</translation>
    </message>
    <message>
        <source>Text colour</source>
        <translation>Color del texto</translation>
    </message>
    <message>
        <source>That file is already open in a tab: %1</source>
        <translation>Ese archivo ya está abierto en una pestaña: %1</translation>
    </message>
    <message>
        <source>The application did not exit cleanly last time; %1 unsaved circuit(s) were recovered.

%2

Restore them?</source>
        <translation>La aplicación no se cerró correctamente la última vez; se recuperaron %1 circuito(s) sin guardar.

%2

¿Restaurarlos?</translation>
    </message>
    <message>
        <source>The circuit has no main ground symbol (GND). Place a GND and connect it, otherwise the reference node is undefined (AGND/DGND/PGND/EARTH do not count; a multimeter's negative terminal works as a reference too).</source>
        <translation>El circuito no tiene símbolo de masa principal (GND). Coloque un GND y conéctelo, de lo contrario el nodo de referencia no está definido (AGND/DGND/PGND/EARTH no cuentan; el terminal negativo de un multímetro también sirve de referencia).</translation>
    </message>
    <message>
        <source>The circuit has no solvable nodes.</source>
        <translation>El circuito no tiene nodos resolubles.</translation>
    </message>
    <message>
        <source>The circuit has no solvable nodes. Place parts and wire them together.</source>
        <translation>El circuito no tiene nodos resolubles. Coloque componentes y conéctelos.</translation>
    </message>
    <message>
        <source>The downloaded file did not match its checksum, trying another mirror (%1/%2)…</source>
        <translation>El archivo descargado no coincide con su suma de comprobación; probando otro servidor (%1/%2)…</translation>
    </message>
    <message>
        <source>The example has no components.</source>
        <translation>El ejemplo no tiene componentes.</translation>
    </message>
    <message>
        <source>The installer has started; the package is cleaned up automatically once you finish</source>
        <translation>El instalador se ha iniciado; el paquete se elimina automáticamente al terminar</translation>
    </message>
    <message>
        <source>The interface language applies after a restart.</source>
        <translation>El idioma de la interfaz se aplica tras reiniciar.</translation>
    </message>
    <message>
        <source>The interface language has been changed. Restart the application to apply it.</source>
        <translation>Se ha cambiado el idioma de la interfaz. Reinicie la aplicación para aplicarlo.</translation>
    </message>
    <message>
        <source>The manifest has no download URL</source>
        <translation>El manifiesto no tiene URL de descarga</translation>
    </message>
    <message>
        <source>The manifest has no usable version field</source>
        <translation>El manifiesto no tiene un campo de versión utilizable</translation>
    </message>
    <message>
        <source>The net name cannot be empty</source>
        <translation>El nombre de red no puede estar vacío</translation>
    </message>
    <message>
        <source>The recovery record has no id.</source>
        <translation>El registro de recuperación no tiene id.</translation>
    </message>
    <message>
        <source>The solution contains non-finite values; the circuit may be diverging.</source>
        <translation>La solución contiene valores no finitos; puede que el circuito diverja.</translation>
    </message>
    <message>
        <source>The turns ratio must be positive</source>
        <translation>La relación de vueltas debe ser positiva</translation>
    </message>
    <message>
        <source>The waveform monitor needs a GND symbol. This circuit has none, so only multimeter readings are available.</source>
        <translation>El monitor de formas de onda necesita un símbolo GND. Este circuito no tiene, así que solo hay lecturas del multímetro.</translation>
    </message>
    <message>
        <source>Theme</source>
        <translation>Tema</translation>
    </message>
    <message>
        <source>There is nothing on the schematic to export.</source>
        <translation>No hay nada que exportar en el esquema.</translation>
    </message>
    <message>
        <source>This mirror is too slow, switching</source>
        <translation>Este servidor es demasiado lento, cambiando</translation>
    </message>
    <message>
        <source>This mirror sent no data, switching</source>
        <translation>Este servidor no envió datos, cambiando</translation>
    </message>
    <message>
        <source>This parameter is unitless; enter a plain number</source>
        <translation>Este parámetro no tiene unidades; introduzca un número simple</translation>
    </message>
    <message>
        <source>This release has no manifest</source>
        <translation>Esta versión no tiene manifiesto</translation>
    </message>
    <message>
        <source>Threshold Vth</source>
        <translation>Umbral Vth</translation>
    </message>
    <message>
        <source>Time (%1)</source>
        <translation>Tiempo (%1)</translation>
    </message>
    <message>
        <source>Time/div</source>
        <translation>Tiempo/div</translation>
    </message>
    <message>
        <source>Tip: %1 is an AC range and needs one full period (%2 Hz → %3) before it reads; the current stop time %4 is too short, readings will show dashes.</source>
        <translation>Consejo: %1 es un rango AC y necesita un periodo completo (%2 Hz → %3) antes de leer; el tiempo de parada actual %4 es demasiado corto y las lecturas mostrarán guiones.</translation>
    </message>
    <message>
        <source>Tip: a capacitor breaks down when the voltage across it exceeds its rated voltage.</source>
        <translation>Consejo: un condensador se destruye cuando la tensión entre sus terminales supera su tensión nominal.</translation>
    </message>
    <message>
        <source>Tip: left-drag to select and move, double-click to edit, %1 to rotate; %2 runs the simulation.</source>
        <translation>Consejo: arrastre con el botón izquierdo para seleccionar y mover, doble clic para editar, %1 para girar; %2 ejecuta la simulación.</translation>
    </message>
    <message>
        <source>Tip: the max step %1 is coarser than the switching dynamics (suggest ≤ %2), the waveforms will be distorted and the output may not resolve.</source>
        <translation>Consejo: el paso máximo %1 es más grueso que la dinámica de conmutación (se sugiere ≤ %2); las formas de onda se distorsionarán y la salida podría no resolverse.</translation>
    </message>
    <message>
        <source>Tip: the multimeter window opens only while the live simulation runs. Press %1, then click it.</source>
        <translation>Consejo: la ventana del multímetro solo se abre mientras corre la simulación en vivo. Pulse %1 y luego haga clic en ella.</translation>
    </message>
    <message>
        <source>Tip: the positive terminal of an electrolytic capacitor is on pin 1; reversing it will break it down.</source>
        <translation>Consejo: el terminal positivo de un condensador electrolítico está en el pin 1; invertirlo lo destruirá.</translation>
    </message>
    <message>
        <source>Tip: values may carry units (10kΩ, 4.7µF, 10mH, 5V, 1mA); without a unit the component default applies.</source>
        <translation>Consejo: los valores pueden llevar unidades (10kΩ, 4,7µF, 10mH, 5V, 1mA); sin unidad se aplica la predeterminada del componente.</translation>
    </message>
    <message>
        <source>Too many steps; adjusted to %1 steps (step %2).</source>
        <translation>Demasiados pasos; ajustado a %1 pasos (paso %2).</translation>
    </message>
    <message>
        <source>Transformer</source>
        <translation>Transformador</translation>
    </message>
    <message>
        <source>Transient</source>
        <translation>Transitorio</translation>
    </message>
    <message>
        <source>Transient analysis</source>
        <translation>Análisis transitorio</translation>
    </message>
    <message>
        <source>Transient analysis done: %1 steps, step %2, ended at %3</source>
        <translation>Análisis transitorio completado: %1 pasos, paso %2, terminó en %3</translation>
    </message>
    <message>
        <source>Transient failed at t = %1: %2</source>
        <translation>El transitorio falló en t = %1: %2</translation>
    </message>
    <message>
        <source>Triangle</source>
        <translation>Triangular</translation>
    </message>
    <message>
        <source>Try %1/%2  %3</source>
        <translation>Intento %1/%2  %3</translation>
    </message>
    <message>
        <source>Turns ratio N1:N2</source>
        <translation>Relación de vueltas N1:N2</translation>
    </message>
    <message>
        <source>Turns ratio N1:N2:N3</source>
        <translation>Relación de vueltas N1:N2:N3</translation>
    </message>
    <message>
        <source>Type:</source>
        <translation>Tipo:</translation>
    </message>
    <message>
        <source>Unchecked: normally open, conducts while held during simulation.
Checked: normally closed, opens while held.</source>
        <translation>Sin marcar: normalmente abierto, conduce solo mientras se mantiene pulsado durante la simulación.
Marcado: normalmente cerrado, se abre mientras se mantiene pulsado.</translation>
    </message>
    <message>
        <source>Undo</source>
        <translation>Deshacer</translation>
    </message>
    <message>
        <source>Unit mismatch, expected %1</source>
        <translation>Unidad incompatible, se esperaba %1</translation>
    </message>
    <message>
        <source>Unknown component type "%1" (skipped).</source>
        <translation>Tipo de componente desconocido «%1» (omitido).</translation>
    </message>
    <message>
        <source>Unknown error</source>
        <translation>Error desconocido</translation>
    </message>
    <message>
        <source>Unknown unit: %1</source>
        <translation>Unidad desconocida: %1</translation>
    </message>
    <message>
        <source>Unknown value: %1</source>
        <translation>Valor desconocido: %1</translation>
    </message>
    <message>
        <source>Unsaved</source>
        <translation>Sin guardar</translation>
    </message>
    <message>
        <source>Untitled</source>
        <translation>Sin título</translation>
    </message>
    <message>
        <source>Update check failed: %1</source>
        <translation>Error al buscar actualizaciones: %1</translation>
    </message>
    <message>
        <source>V+ / V- power pins</source>
        <translation>Pines de alimentación V+ / V-</translation>
    </message>
    <message>
        <source>Value</source>
        <translation>Valor</translation>
    </message>
    <message>
        <source>Value (F)</source>
        <translation>Valor (F)</translation>
    </message>
    <message>
        <source>Value (H)</source>
        <translation>Valor (H)</translation>
    </message>
    <message>
        <source>Value (Ω)</source>
        <translation>Valor (Ω)</translation>
    </message>
    <message>
        <source>Version %1 available (%2 packages)</source>
        <translation>Versión %1 disponible (%2 paquetes)</translation>
    </message>
    <message>
        <source>Version %1 has been released</source>
        <translation>Se ha publicado la versión %1</translation>
    </message>
    <message>
        <source>Volt/div</source>
        <translation>V/div</translation>
    </message>
    <message>
        <source>Voltage (%1V)</source>
        <translation>Tensión (%1V)</translation>
    </message>
    <message>
        <source>Voltage (V)</source>
        <translation>Tensión (V)</translation>
    </message>
    <message>
        <source>Voltage must be greater than 0</source>
        <translation>La tensión debe ser mayor que 0</translation>
    </message>
    <message>
        <source>Voltage probe</source>
        <translation>Sonda de tensión</translation>
    </message>
    <message>
        <source>Voltage source</source>
        <translation>Fuente de tensión</translation>
    </message>
    <message>
        <source>Voltage-controlled current source</source>
        <translation>Fuente de corriente controlada por tensión</translation>
    </message>
    <message>
        <source>Voltage-controlled voltage source</source>
        <translation>Fuente de tensión controlada por tensión</translation>
    </message>
    <message>
        <source>Volts per microsecond. 0 means unlimited.</source>
        <translation>Voltios por microsegundo. 0 significa ilimitado.</translation>
    </message>
    <message>
        <source>Warning: %1</source>
        <translation>Aviso: %1</translation>
    </message>
    <message>
        <source>Waveform</source>
        <translation>Forma de onda</translation>
    </message>
    <message>
        <source>Waveform Monitor</source>
        <translation>Monitor de formas de onda</translation>
    </message>
    <message>
        <source>Waveform Monitor — Circuit Master</source>
        <translation>Monitor de formas de onda — Maestro de Circuitos</translation>
    </message>
    <message>
        <source>Waveform Viewer — %1 — Circuit Master</source>
        <translation>Visor de formas de onda — %1 — Maestro de Circuitos</translation>
    </message>
    <message>
        <source>Waveform monitor (%1): Static Waveforms / Live Scope tabs (available while simulating)</source>
        <translation>Monitor de formas de onda (%1): pestañas Formas de onda estáticas / Osciloscopio en vivo (disponibles durante la simulación)</translation>
    </message>
    <message>
        <source>Width</source>
        <translation>Ancho</translation>
    </message>
    <message>
        <source>Width must be between 0.5 and 20</source>
        <translation>El ancho debe estar entre 0,5 y 20</translation>
    </message>
    <message>
        <source>Windings</source>
        <translation>Devanados</translation>
    </message>
    <message>
        <source>Window</source>
        <translation>Ventana</translation>
    </message>
    <message>
        <source>Wiper</source>
        <translation>Cursor</translation>
    </message>
    <message>
        <source>Wiper position must be between 0 and 100 %</source>
        <translation>La posición del cursor debe estar entre 0 y 100 %</translation>
    </message>
    <message>
        <source>Wiper position: 0 % = left end, 100 % = right end</source>
        <translation>Posición del cursor: 0 % = extremo izquierdo, 100 % = extremo derecho</translation>
    </message>
    <message>
        <source>Wire</source>
        <translation>Cable</translation>
    </message>
    <message>
        <source>Wire mode: click to add a corner, double-click or right-click to finish, Esc to cancel</source>
        <translation>Modo cable: clic para añadir un vértice, doble clic o clic derecho para terminar, Esc para cancelar</translation>
    </message>
    <message>
        <source>XNOR gate</source>
        <translation>Puerta XNOR</translation>
    </message>
    <message>
        <source>XOR gate</source>
        <translation>Puerta XOR</translation>
    </message>
    <message>
        <source>Zener diode</source>
        <translation>Diodo Zener</translation>
    </message>
    <message>
        <source>Zoom In</source>
        <translation>Acercar</translation>
    </message>
    <message>
        <source>Zoom In (%1)</source>
        <translation>Acercar (%1)</translation>
    </message>
    <message>
        <source>Zoom Out</source>
        <translation>Alejar</translation>
    </message>
    <message>
        <source>Zoom Out (%1)</source>
        <translation>Alejar (%1)</translation>
    </message>
    <message>
        <source>Zoom level (click to type a percentage)</source>
        <translation>Nivel de zoom (haga clic para escribir un porcentaje)</translation>
    </message>
    <message>
        <source>e.g. -15</source>
        <translation>p. ej. -15</translation>
    </message>
    <message>
        <source>e.g. 0%1</source>
        <translation>p. ej. 0%1</translation>
    </message>
    <message>
        <source>e.g. 0.2</source>
        <translation>p. ej. 0,2</translation>
    </message>
    <message>
        <source>e.g. 0.5</source>
        <translation>p. ej. 0,5</translation>
    </message>
    <message>
        <source>e.g. 0.7</source>
        <translation>p. ej. 0,7</translation>
    </message>
    <message>
        <source>e.g. 1</source>
        <translation>p. ej. 1</translation>
    </message>
    <message>
        <source>e.g. 1.2</source>
        <translation>p. ej. 1,2</translation>
    </message>
    <message>
        <source>e.g. 100</source>
        <translation>p. ej. 100</translation>
    </message>
    <message>
        <source>e.g. 100:1</source>
        <translation>p. ej. 100:1</translation>
    </message>
    <message>
        <source>e.g. 100k</source>
        <translation>p. ej. 100k</translation>
    </message>
    <message>
        <source>e.g. 100n</source>
        <translation>p. ej. 100n</translation>
    </message>
    <message>
        <source>e.g. 100nF / 1µF</source>
        <translation>p. ej. 100nF / 1µF</translation>
    </message>
    <message>
        <source>e.g. 10k / 4.7u</source>
        <translation>p. ej. 10k / 4,7u</translation>
    </message>
    <message>
        <source>e.g. 10kΩ / 4.7k</source>
        <translation>p. ej. 10kΩ / 4,7k</translation>
    </message>
    <message>
        <source>e.g. 10mH</source>
        <translation>p. ej. 10mH</translation>
    </message>
    <message>
        <source>e.g. 15</source>
        <translation>p. ej. 15</translation>
    </message>
    <message>
        <source>e.g. 16</source>
        <translation>p. ej. 16</translation>
    </message>
    <message>
        <source>e.g. 1G</source>
        <translation>p. ej. 1G</translation>
    </message>
    <message>
        <source>e.g. 1M</source>
        <translation>p. ej. 1M</translation>
    </message>
    <message>
        <source>e.g. 1kHz</source>
        <translation>p. ej. 1kHz</translation>
    </message>
    <message>
        <source>e.g. 1m</source>
        <translation>p. ej. 1m</translation>
    </message>
    <message>
        <source>e.g. 1ms</source>
        <translation>p. ej. 1ms</translation>
    </message>
    <message>
        <source>e.g. 2</source>
        <translation>p. ej. 2</translation>
    </message>
    <message>
        <source>e.g. 2 or 0.001</source>
        <translation>p. ej. 2 o 0,001</translation>
    </message>
    <message>
        <source>e.g. 2.5</source>
        <translation>p. ej. 2,5</translation>
    </message>
    <message>
        <source>e.g. 220%1</source>
        <translation>p. ej. 220%1</translation>
    </message>
    <message>
        <source>e.g. 2M</source>
        <translation>p. ej. 2M</translation>
    </message>
    <message>
        <source>e.g. 2m</source>
        <translation>p. ej. 2m</translation>
    </message>
    <message>
        <source>e.g. 3</source>
        <translation>p. ej. 3</translation>
    </message>
    <message>
        <source>e.g. 3.3</source>
        <translation>p. ej. 3,3</translation>
    </message>
    <message>
        <source>e.g. 5%1</source>
        <translation>p. ej. 5%1</translation>
    </message>
    <message>
        <source>e.g. 5.1</source>
        <translation>p. ej. 5,1</translation>
    </message>
    <message>
        <source>e.g. 50</source>
        <translation>p. ej. 50</translation>
    </message>
    <message>
        <source>e.g. 50Hz</source>
        <translation>p. ej. 50Hz</translation>
    </message>
    <message>
        <source>e.g. VCC / GND_D / OUT</source>
        <translation>p. ej. VCC / GND_D / OUT</translation>
    </message>
    <message>
        <source>landscape</source>
        <translation>horizontal</translation>
    </message>
    <message>
        <source>pkexec not found, cannot install automatically: %1</source>
        <translation>no se encontró pkexec, no se puede instalar automáticamente: %1</translation>
    </message>
    <message>
        <source>portrait</source>
        <translation>vertical</translation>
    </message>
    <message>
        <source>t = %1  ·  %2/div  ·  step %3</source>
        <translation>t = %1  ·  %2/div  ·  paso %3</translation>
    </message>
    <message>
        <source>unknown error</source>
        <translation>error desconocido</translation>
    </message>
    <message>
        <source>──────── Simulation ────────</source>
        <translation>──────── Simulación ────────</translation>
    </message>
    <message>
        <source>⚠ Could not restore the previous state: %1</source>
        <translation>⚠ No se pudo restaurar el estado anterior: %1</translation>
    </message>
    <message>
        <source>⚠ No test points in the circuit, the waveform is empty. Place a voltage (TP) or current (IP) test point.</source>
        <translation>⚠ No hay puntos de prueba en el circuito, la forma de onda está vacía. Coloque un punto de prueba de tensión (TP) o de corriente (IP).</translation>
    </message>
    <message>
        <source>⚠ The circuit cannot be solved: %1</source>
        <translation>⚠ El circuito no se puede resolver: %1</translation>
    </message>
    <message>
        <source>⚠ The circuit changed a lot; the simulation restarts when you switch back</source>
        <translation>⚠ El circuito ha cambiado mucho; la simulación se reinicia al volver</translation>
    </message>
    <message>
        <source>✔ Done in %1 ms</source>
        <translation>✔ Hecho en %1 ms</translation>
    </message>
    <message>
        <source>✘ Simulation failed: </source>
        <translation>✘ La simulación falló: </translation>
    </message>
    <message>
        <source>💥 %1 capacitor broke down: %2 exceeds its rated voltage %3</source>
        <translation>💥 %1 condensador destruido: %2 supera su tensión nominal %3</translation>
    </message>
    <message>
        <source>💥 %1 electrolytic capacitor broke down: reverse voltage %2</source>
        <translation>💥 El condensador electrolítico %1 se ha perforado: tensión inversa %2</translation>
    </message>
</context>
</TS>
