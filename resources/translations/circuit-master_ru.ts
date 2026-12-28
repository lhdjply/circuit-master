<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<!--
  Русский 翻译表。源码里的文案是英文（CSM_TR("Open File")），这里是 Русский 的译文。

  改完不用手动编译：构建时 lrelease 会把它编成 .qm 嵌进资源。
  源码里新增文案后跑一次：
      python3 scripts/update-translations.py
  （或构建 update_translations 目标）
  新条目会以空译文加入，界面在这些地方退回英文。
-->
<TS version="2.1" language="ru" sourcelanguage="en">
<context>
    <name>csm</name>
    <message>
        <source>
Waveform exceeds the range (scale locked), click Auto Scale to restore</source>
        <translation>
Сигнал выходит за пределы диапазона (масштаб закреплён), нажмите «Автомасштаб», чтобы вернуть его</translation>
    </message>
    <message>
        <source> (This release has no changelog; open the release page.)</source>
        <translation> (В этой версии нет списка изменений; откройте страницу релиза.)</translation>
    </message>
    <message>
        <source> (local)</source>
        <translation> (локально)</translation>
    </message>
    <message>
        <source> comes before </source>
        <translation> идёт перед </translation>
    </message>
    <message>
        <source> is formatted as </source>
        <translation> форматируется как </translation>
    </message>
    <message>
        <source> minutes</source>
        <translation> мин</translation>
    </message>
    <message>
        <source> mm</source>
        <translation> мм</translation>
    </message>
    <message>
        <source>"%1" has unsaved changes. Save them?</source>
        <translation>В «%1» есть несохранённые изменения. Сохранить их?</translation>
    </message>
    <message>
        <source>"%1" is not a finite number, using %2.</source>
        <translation>«%1» — не конечное число, используется %2.</translation>
    </message>
    <message>
        <source>%1 %2 (%3 × %4 mm)</source>
        <translation>%1 %2 (%3 × %4 мм)</translation>
    </message>
    <message>
        <source>%1 (%2): both control pins sit on the same net, so the control quantity is always zero. Wire the control pair to the sensing points.</source>
        <translation>%1 (%2): оба управляющих вывода находятся в одной цепи, поэтому управляющая величина всегда равна нулю. Подключите управляющую пару к точкам измерения.</translation>
    </message>
    <message>
        <source>%1 is already used by %2; pick another shortcut.</source>
        <translation>%1 уже занято в %2; выберите другое сочетание клавиш.</translation>
    </message>
    <message>
        <source>%1 s left</source>
        <translation>Осталось %1 с</translation>
    </message>
    <message>
        <source>%1 signals, %2 selected
%3 data points</source>
        <translation>%1 сигналов, выбрано %2
%3 точек данных</translation>
    </message>
    <message>
        <source>%1 × %2 mm · %3 × %4 units on the canvas</source>
        <translation>%1 × %2 мм · %3 × %4 единиц на холсте</translation>
    </message>
    <message>
        <source>%1 — Multimeter</source>
        <translation>%1 — Мультиметр</translation>
    </message>
    <message>
        <source>%1%2 — Circuit Master</source>
        <translation>%1%2 — Мастер Схем</translation>
    </message>
    <message>
        <source>%1/s</source>
        <translation>%1/с</translation>
    </message>
    <message>
        <source>%1: both ends sit on the same net, so the reading is 0 V.</source>
        <translation>%1: оба конца в одной цепи, поэтому показание равно 0 В.</translation>
    </message>
    <message>
        <source>%1: output pins are shorted.</source>
        <translation>%1: выходные выводы замкнуты.</translation>
    </message>
    <message>
        <source>&amp;Edit</source>
        <translation>&amp;Правка</translation>
    </message>
    <message>
        <source>&amp;File</source>
        <translation>&amp;Файл</translation>
    </message>
    <message>
        <source>&amp;Help</source>
        <translation>&amp;Справка</translation>
    </message>
    <message>
        <source>&amp;New</source>
        <translation>&amp;Создать</translation>
    </message>
    <message>
        <source>&amp;Open…</source>
        <translation>&amp;Открыть…</translation>
    </message>
    <message>
        <source>&amp;Print…</source>
        <translation>&amp;Печать…</translation>
    </message>
    <message>
        <source>&amp;Quit</source>
        <translation>В&amp;ыход</translation>
    </message>
    <message>
        <source>&amp;Save</source>
        <translation>&amp;Сохранить</translation>
    </message>
    <message>
        <source>&amp;Simulate</source>
        <translation>&amp;Моделирование</translation>
    </message>
    <message>
        <source>&amp;View</source>
        <translation>&amp;Вид</translation>
    </message>
    <message>
        <source>(unbound)</source>
        <translation>(не назначено)</translation>
    </message>
    <message>
        <source>**Peak** amplitude, measured from the DC offset</source>
        <translation>**Амплитуда** (пиковая), отсчитываемая от смещения постоянного тока</translation>
    </message>
    <message>
        <source>**RMS** value of the sine source; peak = RMS x 1.414</source>
        <translation>**Действующее** значение синусоидального источника; пик = RMS × 1,414</translation>
    </message>
    <message>
        <source>. Check for shorted voltage sources or parallel ideal sources, or for floating nodes that are not connected.</source>
        <translation>. Проверьте замкнутые источники напряжения, параллельные идеальные источники и неподключённые «висящие» узлы.</translation>
    </message>
    <message>
        <source>0–100 %</source>
        <translation>0–100 %</translation>
    </message>
    <message>
        <source>1 NC contact</source>
        <translation>1 контакт НЗ</translation>
    </message>
    <message>
        <source>1 NO + 1 NC pair</source>
        <translation>1 пара НО + НЗ</translation>
    </message>
    <message>
        <source>1 NO contact</source>
        <translation>1 контакт НО</translation>
    </message>
    <message>
        <source>2 NC contacts</source>
        <translation>2 контакта НЗ</translation>
    </message>
    <message>
        <source>2 NO + 2 NC pairs</source>
        <translation>2 пары НО + НЗ</translation>
    </message>
    <message>
        <source>2 NO contacts</source>
        <translation>2 контакта НО</translation>
    </message>
    <message>
        <source>&lt;b&gt;Three steps to a simulation&lt;/b&gt;&lt;ol&gt;&lt;li&gt;Drag parts from the &lt;b&gt;library&lt;/b&gt; on the left onto the canvas; select one and press &lt;b&gt;%1&lt;/b&gt; to rotate.&lt;/li&gt;&lt;li&gt;Click a &lt;b&gt;pin&lt;/b&gt; to start wiring (or press &lt;b&gt;Wire&lt;/b&gt;, %2), click to add corners and double-click to finish.&lt;br&gt;Wire ends snap to pins and a junction dot appears automatically.&lt;/li&gt;&lt;li&gt;Double-click a part to change its value (you can type 10kΩ, 4.7µF or 1mH; the default unit applies if omitted), then press &lt;b&gt;%3&lt;/b&gt; to run and see the waveforms.&lt;/li&gt;&lt;/ol&gt;&lt;b&gt;Note&lt;/b&gt;: the circuit must contain a GND symbol, otherwise the reference potential is undefined.&lt;br&gt;&lt;br&gt;&lt;span style='color:%4'&gt;Tip: Simulate → Example Circuits has several runnable examples.&lt;/span&gt;</source>
        <translation>&lt;b&gt;Три шага до моделирования&lt;/b&gt;&lt;ol&gt;&lt;li&gt;Перетащите компоненты из &lt;b&gt;библиотеки&lt;/b&gt; слева на холст; выберите один и нажмите &lt;b&gt;%1&lt;/b&gt;, чтобы повернуть.&lt;/li&gt;&lt;li&gt;Щёлкните по &lt;b&gt;выводу&lt;/b&gt;, чтобы начать провод (или нажмите &lt;b&gt;Провод&lt;/b&gt;, %2); щелчки добавляют изломы, двойной щелчок завершает.&lt;br&gt;Концы провода притягиваются к выводам, точка соединения появляется автоматически.&lt;/li&gt;&lt;li&gt;Дважды щёлкните по компоненту, чтобы изменить значение (можно вводить 10kΩ, 4,7µF или 1mH; без единицы применяется единица по умолчанию), затем нажмите &lt;b&gt;%3&lt;/b&gt;, чтобы запустить расчёт и увидеть сигналы.&lt;/li&gt;&lt;/ol&gt;&lt;b&gt;Примечание&lt;/b&gt;: в схеме должен быть символ GND, иначе опорный потенциал не определён.&lt;br&gt;&lt;br&gt;&lt;span style='color:%4'&gt;Совет: в разделе «Моделирование → Примеры схем» есть несколько готовых примеров.&lt;/span&gt;</translation>
    </message>
    <message>
        <source>&lt;p style='color:%1'&gt;This build has no bundled changelog.&lt;/p&gt;</source>
        <translation>&lt;p style='color:%1'&gt;В этой сборке нет списка изменений.&lt;/p&gt;</translation>
    </message>
    <message>
        <source>A DC operating point has no time series
See the report on this page; switch to Live Scope for waveforms</source>
        <translation>У рабочей точки по постоянному току нет временного ряда
Смотрите отчёт на этой странице; для сигналов перейдите в «Живой осциллограф»</translation>
    </message>
    <message>
        <source>AC Sweep</source>
        <translation>Развёртка AC</translation>
    </message>
    <message>
        <source>AC amps</source>
        <translation>Переменный ток</translation>
    </message>
    <message>
        <source>AC analysis done: %1 points (%2 ~ %3)</source>
        <translation>Анализ AC завершён: %1 точек (%2 ~ %3)</translation>
    </message>
    <message>
        <source>AC analysis failed at %1: %2</source>
        <translation>Анализ AC не удался на %1: %2</translation>
    </message>
    <message>
        <source>AC current source</source>
        <translation>Источник переменного тока</translation>
    </message>
    <message>
        <source>AC frequency</source>
        <translation>Частота AC</translation>
    </message>
    <message>
        <source>AC frequency must be between %1 and %2 Hz</source>
        <translation>Частота AC должна быть от %1 до %2 Гц</translation>
    </message>
    <message>
        <source>AC mode averages one full period: window = 1 / this frequency (%1-%2 Hz).
Set it to the measured signal's frequency, otherwise the window does not line up with the waveform and the reading drifts.</source>
        <translation>Режим AC усредняет за один полный период: окно = 1 / эта частота (%1-%2 Гц).
Задайте частоту измеряемого сигнала, иначе окно не совпадёт с формой сигнала и показания будут уплывать.</translation>
    </message>
    <message>
        <source>AC voltage source</source>
        <translation>Источник переменного напряжения</translation>
    </message>
    <message>
        <source>AC volts</source>
        <translation>Переменное напряжение</translation>
    </message>
    <message>
        <source>AGND (analog)</source>
        <translation>AGND (аналоговая)</translation>
    </message>
    <message>
        <source>AND gate</source>
        <translation>Элемент И</translation>
    </message>
    <message>
        <source>About Circuit Master</source>
        <translation>О программе Мастер Схем</translation>
    </message>
    <message>
        <source>Actual size (1:1)</source>
        <translation>Реальный размер (1:1)</translation>
    </message>
    <message>
        <source>Add junction here</source>
        <translation>Добавить точку соединения здесь</translation>
    </message>
    <message>
        <source>Adds V+ (pin 4) and V- (pin 5).
With them wired, the output swing follows the real supply rails (minus %1 V) instead of the two swing fields below.</source>
        <translation>Добавляет V+ (вывод 4) и V- (вывод 5).
Если их подключить, размах выхода следует реальным шинам питания (минус %1 В) вместо двух полей ниже.</translation>
    </message>
    <message>
        <source>Align and Distribute</source>
        <translation>Выровнять и распределить</translation>
    </message>
    <message>
        <source>Align bottom</source>
        <translation>Выровнять по низу</translation>
    </message>
    <message>
        <source>Align left</source>
        <translation>Выровнять по левому краю</translation>
    </message>
    <message>
        <source>Align top</source>
        <translation>Выровнять по верху</translation>
    </message>
    <message>
        <source>All</source>
        <translation>Все</translation>
    </message>
    <message>
        <source>All download mirrors failed</source>
        <translation>Все зеркала загрузки недоступны</translation>
    </message>
    <message>
        <source>Already up to date (v%1).</source>
        <translation>Уже последняя версия (v%1).</translation>
    </message>
    <message>
        <source>Amp/div</source>
        <translation>А/дел</translation>
    </message>
    <message>
        <source>Amplitude (peak)</source>
        <translation>Амплитуда (пиковая)</translation>
    </message>
    <message>
        <source>Analog ICs</source>
        <translation>Аналоговые ИС</translation>
    </message>
    <message>
        <source>Analysis</source>
        <translation>Анализ</translation>
    </message>
    <message>
        <source>Analysis: AC %1 ~ %2</source>
        <translation>Анализ: AC %1 ~ %2</translation>
    </message>
    <message>
        <source>Analysis: DC operating point</source>
        <translation>Анализ: рабочая точка по постоянному току</translation>
    </message>
    <message>
        <source>Analysis: Fourier %1 / step %2</source>
        <translation>Анализ: Фурье %1 / шаг %2</translation>
    </message>
    <message>
        <source>Analysis: transient %1 / step %2</source>
        <translation>Анализ: переходный процесс %1 / шаг %2</translation>
    </message>
    <message>
        <source>Appearance</source>
        <translation>Оформление</translation>
    </message>
    <message>
        <source>Auto</source>
        <translation>Авто</translation>
    </message>
    <message>
        <source>Auto Scale</source>
        <translation>Автомасштаб</translation>
    </message>
    <message>
        <source>Auto save failed: %1</source>
        <translation>Автосохранение не удалось: %1</translation>
    </message>
    <message>
        <source>Auto saved %1 circuit(s).</source>
        <translation>Автоматически сохранено схем: %1.</translation>
    </message>
    <message>
        <source>Autosave</source>
        <translation>Автосохранение</translation>
    </message>
    <message>
        <source>Basic</source>
        <translation>Основные</translation>
    </message>
    <message>
        <source>Bias current flowing into each input terminal.</source>
        <translation>Ток смещения, втекающий в каждый входной вывод.</translation>
    </message>
    <message>
        <source>Black and white</source>
        <translation>Чёрно-белый</translation>
    </message>
    <message>
        <source>Blackman</source>
        <translation>Окно Блэкмана</translation>
    </message>
    <message>
        <source>Both pins of %1 are shorted together.</source>
        <translation>Оба вывода %1 замкнуты между собой.</translation>
    </message>
    <message>
        <source>Breakdown Vz</source>
        <translation>Напряжение пробоя Vz</translation>
    </message>
    <message>
        <source>Built with Qt %1 / C++17 / CMake　·　GPL-3.0 free software, a replacement for Multisim on Linux</source>
        <translation>Собрано на Qt %1 / C++17 / CMake　·　свободное ПО GPL-3.0, замена Multisim под Linux</translation>
    </message>
    <message>
        <source>Button %1 pressed (%2)</source>
        <translation>Нажата кнопка %1 (%2)</translation>
    </message>
    <message>
        <source>CSV files (*.csv)</source>
        <translation>Файлы CSV (*.csv)</translation>
    </message>
    <message>
        <source>CTR</source>
        <translation>CTR</translation>
    </message>
    <message>
        <source>Cancel</source>
        <translation>Отмена</translation>
    </message>
    <message>
        <source>Cancel / Clear Selection</source>
        <translation>Отмена / снять выделение</translation>
    </message>
    <message>
        <source>Cannot check for updates:
%1</source>
        <translation>Не удаётся проверить обновления:
%1</translation>
    </message>
    <message>
        <source>Cannot open the example</source>
        <translation>Не удаётся открыть пример</translation>
    </message>
    <message>
        <source>Cannot parse the update manifest: %1</source>
        <translation>Не удаётся разобрать манифест обновления: %1</translation>
    </message>
    <message>
        <source>Cannot read that value, e.g. 10kΩ, 4.7µF, 1meg</source>
        <translation>Не удаётся прочитать значение, например 10kΩ, 4,7µF, 1meg</translation>
    </message>
    <message>
        <source>Cannot read that value, e.g. 2 or 0.001</source>
        <translation>Не удаётся прочитать значение, например 2 или 0,001</translation>
    </message>
    <message>
        <source>Cannot simulate</source>
        <translation>Моделирование невозможно</translation>
    </message>
    <message>
        <source>Cannot start the installer: %1</source>
        <translation>Не удаётся запустить установщик: %1</translation>
    </message>
    <message>
        <source>Cannot start the live scope</source>
        <translation>Не удаётся запустить живой осциллограф</translation>
    </message>
    <message>
        <source>Cannot start the live simulation: %1</source>
        <translation>Не удаётся запустить моделирование в реальном времени: %1</translation>
    </message>
    <message>
        <source>Cannot write the PDF file.</source>
        <translation>Не удаётся записать файл PDF.</translation>
    </message>
    <message>
        <source>Cannot write the file.</source>
        <translation>Не удаётся записать файл.</translation>
    </message>
    <message>
        <source>Cannot write the image file.</source>
        <translation>Не удаётся записать файл изображения.</translation>
    </message>
    <message>
        <source>Capacitor</source>
        <translation>Конденсатор</translation>
    </message>
    <message>
        <source>Carrier frequency</source>
        <translation>Несущая частота</translation>
    </message>
    <message>
        <source>Center horizontally</source>
        <translation>Выровнять по центру по горизонтали</translation>
    </message>
    <message>
        <source>Center vertically</source>
        <translation>Выровнять по центру по вертикали</translation>
    </message>
    <message>
        <source>Changelog</source>
        <translation>Список изменений</translation>
    </message>
    <message>
        <source>Check for Updates</source>
        <translation>Проверить обновления</translation>
    </message>
    <message>
        <source>Check for Updates…</source>
        <translation>Проверить обновления…</translation>
    </message>
    <message>
        <source>Checking for updates…</source>
        <translation>Проверка обновлений…</translation>
    </message>
    <message>
        <source>Checksum mismatch: expected %1, got %2</source>
        <translation>Контрольная сумма не совпадает: ожидалась %1, получена %2</translation>
    </message>
    <message>
        <source>Checksum verified. Installing, confirm in the authorization window…</source>
        <translation>Контрольная сумма подтверждена. Установка, подтвердите в окне авторизации…</translation>
    </message>
    <message>
        <source>Circle</source>
        <translation>Окружность</translation>
    </message>
    <message>
        <source>Circle: click to set the first corner, click again to finish, hold Shift for a perfect circle, right-click to cancel</source>
        <translation>Окружность: щёлкните, чтобы задать первый угол, ещё раз — чтобы завершить, Shift — ровная окружность, правый щелчок — отмена</translation>
    </message>
    <message>
        <source>Circuit Master</source>
        <translation>Мастер Схем</translation>
    </message>
    <message>
        <source>Circuit Master %1  —  Qt6 / MNA solver</source>
        <translation>Мастер Схем %1  —  решатель Qt6 / MNA</translation>
    </message>
    <message>
        <source>Circuit Master circuit (*.csm)</source>
        <translation>Схема Мастер Схем (*.csm)</translation>
    </message>
    <message>
        <source>Circuit Master circuit (*.csm);;All files (*)</source>
        <translation>Схема Мастер Схем (*.csm);;Все файлы (*)</translation>
    </message>
    <message>
        <source>Circuit check failed</source>
        <translation>Проверка схемы не удалась</translation>
    </message>
    <message>
        <source>Circuit update failed: %1</source>
        <translation>Не удалось обновить схему: %1</translation>
    </message>
    <message>
        <source>Circuit updated, simulation continues</source>
        <translation>Схема обновлена, моделирование продолжается</translation>
    </message>
    <message>
        <source>Clear</source>
        <translation>Очистить</translation>
    </message>
    <message>
        <source>Clear this shortcut, leaving the command unbound</source>
        <translation>Удалить это сочетание и оставить команду без клавиш</translation>
    </message>
    <message>
        <source>Click a shortcut and press the new keys. The × at the end of a row clears it, leaving that command without a shortcut.</source>
        <translation>Щёлкните сочетание и нажмите новые клавиши. × в конце строки удаляет его, и команда остаётся без сочетания.</translation>
    </message>
    <message>
        <source>Close</source>
        <translation>Закрыть</translation>
    </message>
    <message>
        <source>Close &amp;Tab</source>
        <translation>Закрыть &amp;вкладку</translation>
    </message>
    <message>
        <source>Close the current tab; unsaved changes are confirmed first</source>
        <translation>Закрывает текущую вкладку; несохранённые изменения сначала подтверждаются</translation>
    </message>
    <message>
        <source>Closed</source>
        <translation>Замкнут</translation>
    </message>
    <message>
        <source>Coil inductance</source>
        <translation>Индуктивность катушки</translation>
    </message>
    <message>
        <source>Coil rated voltage</source>
        <translation>Номинальное напряжение катушки</translation>
    </message>
    <message>
        <source>Coil resistance</source>
        <translation>Сопротивление катушки</translation>
    </message>
    <message>
        <source>Collapse</source>
        <translation>Свернуть</translation>
    </message>
    <message>
        <source>Color</source>
        <translation>Цвет</translation>
    </message>
    <message>
        <source>Color:</source>
        <translation>Цвет:</translation>
    </message>
    <message>
        <source>Colour</source>
        <translation>Цвет</translation>
    </message>
    <message>
        <source>Command</source>
        <translation>Команда</translation>
    </message>
    <message>
        <source>Console</source>
        <translation>Консоль</translation>
    </message>
    <message>
        <source>Copy</source>
        <translation>Копировать</translation>
    </message>
    <message>
        <source>Crash recovery</source>
        <translation>Восстановление после сбоя</translation>
    </message>
    <message>
        <source>Crash recovery copy could not be written: %1</source>
        <translation>Не удалось записать копию для восстановления: %1</translation>
    </message>
    <message>
        <source>Cross-platform schematic capture and circuit simulation.&lt;br&gt;&lt;br&gt;&lt;b&gt;Solver&lt;/b&gt;　modified nodal analysis (MNA) with Newton-Raphson iteration,&lt;br&gt;　　　　　supporting DC operating point, transient and AC small-signal sweep.&lt;br&gt;&lt;b&gt;Parts&lt;/b&gt;　resistors, capacitors, inductors, transformers, diodes, transistors,&lt;br&gt;　　　　　MOSFETs, op-amps, logic gates, switches, sources, multimeters, probes, grounds.</source>
        <translation>Кроссплатформенный ввод схем и моделирование электрических цепей.&lt;br&gt;&lt;br&gt;&lt;b&gt;Решатель&lt;/b&gt;　модифицированный узловой анализ (MNA) с итерациями Ньютона — Рафсона,&lt;br&gt;　　　　　поддерживает рабочую точку по постоянному току, переходные процессы и развёртку AC малого сигнала.&lt;br&gt;&lt;b&gt;Компоненты&lt;/b&gt;　резисторы, конденсаторы, катушки, трансформаторы, диоды, транзисторы,&lt;br&gt;　　　　　MOSFET, операционные усилители, логические элементы, переключатели, источники, мультиметры, щупы, земли.</translation>
    </message>
    <message>
        <source>Current (%1A)</source>
        <translation>Ток (%1A)</translation>
    </message>
    <message>
        <source>Current (A)</source>
        <translation>Ток (A)</translation>
    </message>
    <message>
        <source>Current gain β</source>
        <translation>Коэффициент усиления по току β</translation>
    </message>
    <message>
        <source>Current probe</source>
        <translation>Щуп тока</translation>
    </message>
    <message>
        <source>Current ratio K (I1/I2)</source>
        <translation>Коэффициент трансформации K (I1/I2)</translation>
    </message>
    <message>
        <source>Current source</source>
        <translation>Источник тока</translation>
    </message>
    <message>
        <source>Current transformer</source>
        <translation>Трансформатор тока</translation>
    </message>
    <message>
        <source>Current version v%1. The download is your call; the application never replaces itself.</source>
        <translation>Текущая версия v%1. Загружать или нет — решаете вы; приложение никогда не заменяет себя само.</translation>
    </message>
    <message>
        <source>Current-controlled current source</source>
        <translation>Источник тока, управляемый током</translation>
    </message>
    <message>
        <source>Current-controlled voltage source</source>
        <translation>Источник напряжения, управляемый током</translation>
    </message>
    <message>
        <source>Custom</source>
        <translation>Другой</translation>
    </message>
    <message>
        <source>Custom size</source>
        <translation>Свой размер</translation>
    </message>
    <message>
        <source>Cut</source>
        <translation>Вырезать</translation>
    </message>
    <message>
        <source>DC amps</source>
        <translation>Постоянный ток</translation>
    </message>
    <message>
        <source>DC current source</source>
        <translation>Источник постоянного тока</translation>
    </message>
    <message>
        <source>DC operating point computed; the report is in Waveform Monitor → Static Waveforms; switch to Live Scope to see continuous waveforms.</source>
        <translation>Рабочая точка по постоянному току рассчитана; отчёт в «Монитор сигналов → Статические сигналы»; для непрерывных сигналов перейдите в «Живой осциллограф».</translation>
    </message>
    <message>
        <source>DC operating point failed: </source>
        <translation>Рабочая точка по постоянному току не рассчитана: </translation>
    </message>
    <message>
        <source>DC operating point result</source>
        <translation>Результат рабочей точки по постоянному току</translation>
    </message>
    <message>
        <source>DC value</source>
        <translation>Значение DC</translation>
    </message>
    <message>
        <source>DC voltage source</source>
        <translation>Источник постоянного напряжения</translation>
    </message>
    <message>
        <source>DC volts</source>
        <translation>Постоянное напряжение</translation>
    </message>
    <message>
        <source>DGND (digital)</source>
        <translation>DGND (цифровая)</translation>
    </message>
    <message>
        <source>DPDT switch</source>
        <translation>Переключатель DPDT</translation>
    </message>
    <message>
        <source>Dark</source>
        <translation>Тёмная</translation>
    </message>
    <message>
        <source>Delay</source>
        <translation>Задержка</translation>
    </message>
    <message>
        <source>Delete</source>
        <translation>Удалить</translation>
    </message>
    <message>
        <source>Designator</source>
        <translation>Позиционное обозначение</translation>
    </message>
    <message>
        <source>Detected a %1 build; will download: %2%3</source>
        <translation>Обнаружена сборка %1; будет загружено: %2%3</translation>
    </message>
    <message>
        <source>Differential resistance between the + and − inputs.</source>
        <translation>Дифференциальное сопротивление между входами + и −.</translation>
    </message>
    <message>
        <source>Differential voltage probe</source>
        <translation>Дифференциальный щуп напряжения</translation>
    </message>
    <message>
        <source>Digital logic</source>
        <translation>Цифровая логика</translation>
    </message>
    <message>
        <source>Digits</source>
        <translation>Знаков</translation>
    </message>
    <message>
        <source>Diode</source>
        <translation>Диод</translation>
    </message>
    <message>
        <source>Discard</source>
        <translation>Отбросить</translation>
    </message>
    <message>
        <source>Distribute horizontally</source>
        <translation>Распределить по горизонтали</translation>
    </message>
    <message>
        <source>Distribute vertically</source>
        <translation>Распределить по вертикали</translation>
    </message>
    <message>
        <source>Dot polarity</source>
        <translation>Полярность точки</translation>
    </message>
    <message>
        <source>Dots on top (in phase)</source>
        <translation>Точки сверху (синфазно)</translation>
    </message>
    <message>
        <source>Download and Install</source>
        <translation>Загрузить и установить</translation>
    </message>
    <message>
        <source>Download and Install Again</source>
        <translation>Загрузить и установить снова</translation>
    </message>
    <message>
        <source>Download failed: %1</source>
        <translation>Загрузка не удалась: %1</translation>
    </message>
    <message>
        <source>Downloaded %1</source>
        <translation>Загружено %1</translation>
    </message>
    <message>
        <source>Downloaded %1 / %2</source>
        <translation>Загружено %1 / %2</translation>
    </message>
    <message>
        <source>Downloaded, starting the installer…</source>
        <translation>Загружено, запускается установщик…</translation>
    </message>
    <message>
        <source>Downloading %1; it installs automatically when done…</source>
        <translation>Загружается %1; по завершении установка запустится автоматически…</translation>
    </message>
    <message>
        <source>Downloading %2 from %1 …</source>
        <translation>Загружается %2 с %1 …</translation>
    </message>
    <message>
        <source>Downloading, please wait…</source>
        <translation>Идёт загрузка, подождите…</translation>
    </message>
    <message>
        <source>Drag on the plot to zoom, right-click to reset</source>
        <translation>Потяните по графику для масштабирования, правый щелчок — сброс</translation>
    </message>
    <message>
        <source>Draw a circle on the sheet (%1)</source>
        <translation>Нарисовать окружность на листе (%1)</translation>
    </message>
    <message>
        <source>Draw a rectangle on the sheet (%1)</source>
        <translation>Нарисовать прямоугольник на листе (%1)</translation>
    </message>
    <message>
        <source>Draw a straight line on the sheet (%1)</source>
        <translation>Нарисовать прямую линию на листе (%1)</translation>
    </message>
    <message>
        <source>Draw wire (%1)</source>
        <translation>Нарисовать провод (%1)</translation>
    </message>
    <message>
        <source>Drawing and view tools</source>
        <translation>Инструменты рисования и просмотра</translation>
    </message>
    <message>
        <source>Duplicate component id %1, renumbered to %2.</source>
        <translation>Повторяющийся идентификатор компонента %1, перенумерован в %2.</translation>
    </message>
    <message>
        <source>Duty %</source>
        <translation>Заполнение %</translation>
    </message>
    <message>
        <source>Duty cycle of the square wave, 0-100 %</source>
        <translation>Коэффициент заполнения прямоугольного сигнала, 0-100 %</translation>
    </message>
    <message>
        <source>EARTH (protective)</source>
        <translation>EARTH (защитное заземление)</translation>
    </message>
    <message>
        <source>Edit parameters…</source>
        <translation>Изменить параметры…</translation>
    </message>
    <message>
        <source>Element currents:</source>
        <translation>Токи элементов:</translation>
    </message>
    <message>
        <source>Enter N1:N2 or N1:N2:N3</source>
        <translation>Введите N1:N2 или N1:N2:N3</translation>
    </message>
    <message>
        <source>Enter a value</source>
        <translation>Введите значение</translation>
    </message>
    <message>
        <source>Every</source>
        <translation>Интервал</translation>
    </message>
    <message>
        <source>Example "%1" loaded. Press %2 to run the simulation.</source>
        <translation>Пример «%1» загружен. Нажмите %2, чтобы запустить моделирование.</translation>
    </message>
    <message>
        <source>Example Circuits</source>
        <translation>Примеры схем</translation>
    </message>
    <message>
        <source>Example is damaged</source>
        <translation>Пример повреждён</translation>
    </message>
    <message>
        <source>Expand</source>
        <translation>Развернуть</translation>
    </message>
    <message>
        <source>Export CSV</source>
        <translation>Экспорт в CSV</translation>
    </message>
    <message>
        <source>Export Image</source>
        <translation>Экспорт изображения</translation>
    </message>
    <message>
        <source>Export failed</source>
        <translation>Экспорт не удался</translation>
    </message>
    <message>
        <source>Export waveform data</source>
        <translation>Экспорт данных сигнала</translation>
    </message>
    <message>
        <source>Exported: %1</source>
        <translation>Экспортировано: %1</translation>
    </message>
    <message>
        <source>Fall time</source>
        <translation>Время спада</translation>
    </message>
    <message>
        <source>Fill</source>
        <translation>Заливка</translation>
    </message>
    <message>
        <source>Fill colour</source>
        <translation>Цвет заливки</translation>
    </message>
    <message>
        <source>Filled</source>
        <translation>С заливкой</translation>
    </message>
    <message>
        <source>Filter parts by category</source>
        <translation>Фильтр компонентов по категории</translation>
    </message>
    <message>
        <source>Finished: HTTP %1, %2 bytes received, error %3 (%4)</source>
        <translation>Готово: HTTP %1, получено %2 байт, ошибка %3 (%4)</translation>
    </message>
    <message>
        <source>Fit to Sheet</source>
        <translation>По размеру листа</translation>
    </message>
    <message>
        <source>Fit to Sheet (%1)</source>
        <translation>По размеру листа (%1)</translation>
    </message>
    <message>
        <source>Fit to Window</source>
        <translation>По размеру окна</translation>
    </message>
    <message>
        <source>Fit to Window (%1)</source>
        <translation>По размеру окна (%1)</translation>
    </message>
    <message>
        <source>Fit to sheet</source>
        <translation>По размеру листа</translation>
    </message>
    <message>
        <source>Flip horizontally</source>
        <translation>Отразить по горизонтали</translation>
    </message>
    <message>
        <source>Flip vertically</source>
        <translation>Отразить по вертикали</translation>
    </message>
    <message>
        <source>Follow System</source>
        <translation>Как в системе</translation>
    </message>
    <message>
        <source>Font</source>
        <translation>Шрифт</translation>
    </message>
    <message>
        <source>Forward drop Vf</source>
        <translation>Прямое падение Vf</translation>
    </message>
    <message>
        <source>Fourier</source>
        <translation>Фурье</translation>
    </message>
    <message>
        <source>Fourier analysis</source>
        <translation>Анализ Фурье</translation>
    </message>
    <message>
        <source>Fourier analysis done: %1 samples, %2 segment(s), step %3, resolution %4 (%5 window, DC removed)</source>
        <translation>Анализ Фурье завершён: %1 отсчетов, %2 сегмент(ов), шаг %3, разрешение %4 (окно %5, постоянная составляющая удалена)</translation>
    </message>
    <message>
        <source>Fourier analysis produced no spectrum; check the stop time and step.</source>
        <translation>Анализ Фурье не дал спектра; проверьте время остановки и шаг.</translation>
    </message>
    <message>
        <source>Frequency</source>
        <translation>Частота</translation>
    </message>
    <message>
        <source>Frequency (%1)</source>
        <translation>Частота (%1)</translation>
    </message>
    <message>
        <source>Frequency (Hz)</source>
        <translation>Частота (Гц)</translation>
    </message>
    <message>
        <source>GND (main)</source>
        <translation>GND (основная)</translation>
    </message>
    <message>
        <source>Gain</source>
        <translation>Усиление</translation>
    </message>
    <message>
        <source>Gain-bandwidth (Hz)</source>
        <translation>Произведение усиления на полосу (Гц)</translation>
    </message>
    <message>
        <source>Gain-bandwidth product. The dominant pole sits at GBW / A0;
0 means no bandwidth limit (ideal).</source>
        <translation>Произведение усиления на полосу. Доминирующий полюс находится на GBW / A0;
0 означает отсутствие ограничения полосы (идеальный случай).</translation>
    </message>
    <message>
        <source>Giving up on %1: received %2 bytes in %3 ms</source>
        <translation>Отказ от %1: получено %2 байт за %3 мс</translation>
    </message>
    <message>
        <source>Got it</source>
        <translation>Понятно</translation>
    </message>
    <message>
        <source>Grid size</source>
        <translation>Шаг сетки</translation>
    </message>
    <message>
        <source>Ground</source>
        <translation>Земля</translation>
    </message>
    <message>
        <source>Ground type</source>
        <translation>Тип земли</translation>
    </message>
    <message>
        <source>Ground: left-click to place, right-click to cancel</source>
        <translation>Земля: левый клик — разместить, правый клик — отменить</translation>
    </message>
    <message>
        <source>Hamming</source>
        <translation>Окно Хэмминга</translation>
    </message>
    <message>
        <source>Hann</source>
        <translation>Окно Ханна</translation>
    </message>
    <message>
        <source>Hex</source>
        <translation>Hex</translation>
    </message>
    <message>
        <source>Hide panel</source>
        <translation>Скрыть панель</translation>
    </message>
    <message>
        <source>High level (V)</source>
        <translation>Высокий уровень (В)</translation>
    </message>
    <message>
        <source>High level must be greater than 0</source>
        <translation>Высокий уровень должен быть больше 0</translation>
    </message>
    <message>
        <source>IGBT</source>
        <translation>IGBT</translation>
    </message>
    <message>
        <source>Inductance must not be negative</source>
        <translation>Индуктивность не может быть отрицательной</translation>
    </message>
    <message>
        <source>Inductor</source>
        <translation>Катушка индуктивности</translation>
    </message>
    <message>
        <source>Initial value</source>
        <translation>Начальное значение</translation>
    </message>
    <message>
        <source>Input bias current (A)</source>
        <translation>Входной ток смещения (А)</translation>
    </message>
    <message>
        <source>Input offset (V)</source>
        <translation>Смещение входа (В)</translation>
    </message>
    <message>
        <source>Input offset voltage: shifts the +/− input difference.</source>
        <translation>Напряжение смещения входа: сдвигает разность входов + и −.</translation>
    </message>
    <message>
        <source>Input resistance (Ω)</source>
        <translation>Входное сопротивление (Ом)</translation>
    </message>
    <message>
        <source>Insert a text box on the sheet (%1)</source>
        <translation>Вставить текстовое поле на лист (%1)</translation>
    </message>
    <message>
        <source>Install did not finish (exit code %1). Installer kept at: %2%3</source>
        <translation>Установка не завершена (код выхода %1). Установщик сохранён в: %2%3</translation>
    </message>
    <message>
        <source>Install finished and the installer was removed. Restart the application to use the new version.</source>
        <translation>Установка завершена, установщик удалён. Перезапустите приложение, чтобы использовать новую версию.</translation>
    </message>
    <message>
        <source>Installed</source>
        <translation>Установлено</translation>
    </message>
    <message>
        <source>Installer downloaded: %1</source>
        <translation>Установщик загружен: %1</translation>
    </message>
    <message>
        <source>Installing, confirm in the authorization window…</source>
        <translation>Установка, подтвердите в окне авторизации…</translation>
    </message>
    <message>
        <source>JSON parse error: %1</source>
        <translation>Ошибка разбора JSON: %1</translation>
    </message>
    <message>
        <source>LED</source>
        <translation>Светодиод</translation>
    </message>
    <message>
        <source>Landscape</source>
        <translation>Альбомная</translation>
    </message>
    <message>
        <source>Language</source>
        <translation>Язык</translation>
    </message>
    <message>
        <source>Later</source>
        <translation>Позже</translation>
    </message>
    <message>
        <source>Library</source>
        <translation>Библиотека</translation>
    </message>
    <message>
        <source>Light</source>
        <translation>Светлая</translation>
    </message>
    <message>
        <source>Line</source>
        <translation>Линия</translation>
    </message>
    <message>
        <source>Line: click to set the start, click again to finish, hold Shift for horizontal or vertical, right-click to cancel</source>
        <translation>Линия: щёлкните, чтобы задать начало, ещё раз — чтобы завершить, Shift — горизонтально или вертикально, правый щелчок — отмена</translation>
    </message>
    <message>
        <source>Live Scope</source>
        <translation>Живой осциллограф</translation>
    </message>
    <message>
        <source>Live Scope — Circuit Master</source>
        <translation>Живой осциллограф — Мастер Схем</translation>
    </message>
    <message>
        <source>Live scope started: it keeps simulating; switch back to Static Waveforms or close the panel to stop.</source>
        <translation>Живой осциллограф запущен: моделирование продолжается; вернитесь в «Статические сигналы» или закройте панель, чтобы остановить.</translation>
    </message>
    <message>
        <source>Live simulation starting…</source>
        <translation>Запуск моделирования в реальном времени…</translation>
    </message>
    <message>
        <source>Live simulation stopped: %1</source>
        <translation>Моделирование в реальном времени остановлено: %1</translation>
    </message>
    <message>
        <source>Location:</source>
        <translation>Расположение:</translation>
    </message>
    <message>
        <source>Logic gate</source>
        <translation>Логический элемент</translation>
    </message>
    <message>
        <source>Magnitude (dB)</source>
        <translation>Амплитуда (дБ)</translation>
    </message>
    <message>
        <source>Main toolbar</source>
        <translation>Основная панель инструментов</translation>
    </message>
    <message>
        <source>Max Step</source>
        <translation>Макс. шаг</translation>
    </message>
    <message>
        <source>Maximize</source>
        <translation>Развернуть</translation>
    </message>
    <message>
        <source>Measurement</source>
        <translation>Измерение</translation>
    </message>
    <message>
        <source>Measurement probe</source>
        <translation>Измерительный щуп</translation>
    </message>
    <message>
        <source>Minimize</source>
        <translation>Свернуть</translation>
    </message>
    <message>
        <source>Mirror %1</source>
        <translation>Отразить %1</translation>
    </message>
    <message>
        <source>Modulation index</source>
        <translation>Индекс модуляции</translation>
    </message>
    <message>
        <source>Multimeter</source>
        <translation>Мультиметр</translation>
    </message>
    <message>
        <source>Multimeter readings:</source>
        <translation>Показания мультиметра:</translation>
    </message>
    <message>
        <source>N-MOSFET</source>
        <translation>N-МОП</translation>
    </message>
    <message>
        <source>N-channel MOSFET</source>
        <translation>N-канальный MOSFET</translation>
    </message>
    <message>
        <source>NOT gate</source>
        <translation>Элемент НЕ</translation>
    </message>
    <message>
        <source>NPN transistor</source>
        <translation>Транзистор NPN</translation>
    </message>
    <message>
        <source>Name:</source>
        <translation>Имя:</translation>
    </message>
    <message>
        <source>Net label</source>
        <translation>Метка цепи</translation>
    </message>
    <message>
        <source>Net label: left-click to place, right-click to cancel</source>
        <translation>Метка цепи: левый клик — разместить, правый клик — отменить</translation>
    </message>
    <message>
        <source>Net labels with the same name are merged into one net, so no wire is needed.</source>
        <translation>Метки цепей с одинаковым именем объединяются в одну цепь, провод не нужен.</translation>
    </message>
    <message>
        <source>Net name</source>
        <translation>Имя цепи</translation>
    </message>
    <message>
        <source>New Tab</source>
        <translation>Новая вкладка</translation>
    </message>
    <message>
        <source>New blank circuit (new tab).</source>
        <translation>Новая пустая схема (новая вкладка).</translation>
    </message>
    <message>
        <source>New blank circuit: drop parts from the library on the left, or load an example from Simulate → Example Circuits.</source>
        <translation>Новая пустая схема: перетащите компоненты из библиотеки слева или загрузите пример через «Моделирование → Примеры схем».</translation>
    </message>
    <message>
        <source>New version available</source>
        <translation>Доступна новая версия</translation>
    </message>
    <message>
        <source>Newton iteration did not converge in 500 steps; check the loops with diodes or switches.</source>
        <translation>Итерации Ньютона не сошлись за 500 шагов; проверьте контуры с диодами или переключателями.</translation>
    </message>
    <message>
        <source>Next Tab</source>
        <translation>Следующая вкладка</translation>
    </message>
    <message>
        <source>Next page</source>
        <translation>Следующая страница</translation>
    </message>
    <message>
        <source>No GND in the circuit; %1 is used as the reference node (0 V).</source>
        <translation>В схеме нет GND; %1 используется как опорный узел (0 В).</translation>
    </message>
    <message>
        <source>No GND in the circuit; the negative terminal of multimeter %1 is used as the reference (0 V).</source>
        <translation>В схеме нет GND; отрицательный вывод мультиметра %1 используется как опора (0 В).</translation>
    </message>
    <message>
        <source>No package matches this system; download it manually from the release page: %1</source>
        <translation>Нет пакета для этой системы; загрузите его вручную со страницы релиза: %1</translation>
    </message>
    <message>
        <source>No test points in the circuit, the waveform is empty.
Add a voltage (TP) or current (IP) test point and run again.</source>
        <translation>В схеме нет контрольных точек, сигнал пуст.
Добавьте контрольную точку напряжения (TP) или тока (IP) и запустите снова.</translation>
    </message>
    <message>
        <source>No test points, the waveform is empty.</source>
        <translation>Контрольных точек нет, сигнал пуст.</translation>
    </message>
    <message>
        <source>No update manifest URL available</source>
        <translation>Нет URL манифеста обновления</translation>
    </message>
    <message>
        <source>Node %1</source>
        <translation>Узел %1</translation>
    </message>
    <message>
        <source>Node %1 (%2)</source>
        <translation>Узел %1 (%2)</translation>
    </message>
    <message>
        <source>Node voltages exceed a sane range (&gt;1 GV); check the circuit wiring.</source>
        <translation>Напряжения узлов выходят за разумные пределы (&gt;1 ГВ); проверьте монтаж схемы.</translation>
    </message>
    <message>
        <source>Node voltages:</source>
        <translation>Напряжения узлов:</translation>
    </message>
    <message>
        <source>Nodes %1, branch unknowns %2, components %3</source>
        <translation>Узлов %1, неизвестных ветвей %2, компонентов %3</translation>
    </message>
    <message>
        <source>Noise</source>
        <translation>Шум</translation>
    </message>
    <message>
        <source>Non-polarized capacitor</source>
        <translation>Неполярный конденсатор</translation>
    </message>
    <message>
        <source>Normally closed</source>
        <translation>Нормально замкнутый</translation>
    </message>
    <message>
        <source>Normally closed (conducts while released)</source>
        <translation>Нормально замкнутый (проводит в отпущенном состоянии)</translation>
    </message>
    <message>
        <source>Normally open</source>
        <translation>Нормально разомкнутый</translation>
    </message>
    <message>
        <source>Not a Circuit Master circuit file.</source>
        <translation>Это не файл схемы Мастер Схем.</translation>
    </message>
    <message>
        <source>Not saved to a file yet</source>
        <translation>Ещё не сохранено в файл</translation>
    </message>
    <message>
        <source>Note: limited by the point cap, the step is still coarser than the circuit dynamics, so switching waveforms will be distorted. Consider a stop time below %1.</source>
        <translation>Примечание: из-за ограничения по числу точек шаг всё ещё грубее динамики схемы, поэтому коммутационные сигналы будут искажены. Рассмотрите время окончания меньше %1.</translation>
    </message>
    <message>
        <source>Nothing to plot
Place a voltage (TP) or current (IP) test point and run again</source>
        <translation>Нечего строить
Поставьте контрольную точку напряжения (TP) или тока (IP) и запустите снова</translation>
    </message>
    <message>
        <source>OB2362 controller</source>
        <translation>Контроллер OB2362</translation>
    </message>
    <message>
        <source>OK</source>
        <translation>ОК</translation>
    </message>
    <message>
        <source>OR gate</source>
        <translation>Элемент ИЛИ</translation>
    </message>
    <message>
        <source>Off resistance (Ω)</source>
        <translation>Сопротивление в разомкнутом состоянии (Ом)</translation>
    </message>
    <message>
        <source>Off resistance must be greater than the on resistance</source>
        <translation>Сопротивление в разомкнутом состоянии должно быть больше сопротивления в замкнутом состоянии</translation>
    </message>
    <message>
        <source>Offset</source>
        <translation>Смещение</translation>
    </message>
    <message>
        <source>On resistance (Ω)</source>
        <translation>Сопротивление в замкнутом состоянии (Ом)</translation>
    </message>
    <message>
        <source>On-state drop Vf</source>
        <translation>Падение в открытом состоянии Vf</translation>
    </message>
    <message>
        <source>Op-amp</source>
        <translation>Операционный усилитель</translation>
    </message>
    <message>
        <source>Open</source>
        <translation>Открыть</translation>
    </message>
    <message>
        <source>Open Circuit</source>
        <translation>Открыть схему</translation>
    </message>
    <message>
        <source>Open Containing Folder</source>
        <translation>Открыть содержащую папку</translation>
    </message>
    <message>
        <source>Open File</source>
        <translation>Открыть файл</translation>
    </message>
    <message>
        <source>Open failed</source>
        <translation>Открытие не удалось</translation>
    </message>
    <message>
        <source>Open-loop gain</source>
        <translation>Усиление в разомкнутой петле</translation>
    </message>
    <message>
        <source>Opened: %1 (%2 components)</source>
        <translation>Открыто: %1 (%2 компонентов)</translation>
    </message>
    <message>
        <source>Operating point</source>
        <translation>Рабочая точка</translation>
    </message>
    <message>
        <source>Operating point analysis: steady-state values.</source>
        <translation>Анализ рабочей точки: установившиеся значения.</translation>
    </message>
    <message>
        <source>Optocoupler</source>
        <translation>Оптрон</translation>
    </message>
    <message>
        <source>Orientation</source>
        <translation>Ориентация</translation>
    </message>
    <message>
        <source>Orientation:</source>
        <translation>Ориентация:</translation>
    </message>
    <message>
        <source>Output file:</source>
        <translation>Выходной файл:</translation>
    </message>
    <message>
        <source>Output high level. Low level is fixed at 0 V; input threshold is half of it (5% hysteresis).</source>
        <translation>Высокий уровень выхода. Низкий уровень фиксирован на 0 В; входной порог равен половине (гистерезис 5 %).</translation>
    </message>
    <message>
        <source>Output resistance (Ω)</source>
        <translation>Выходное сопротивление (Ом)</translation>
    </message>
    <message>
        <source>Output swing high (V)</source>
        <translation>Верхний размах выхода (В)</translation>
    </message>
    <message>
        <source>Output swing low (V)</source>
        <translation>Нижний размах выхода (В)</translation>
    </message>
    <message>
        <source>P-MOSFET</source>
        <translation>P-МОП</translation>
    </message>
    <message>
        <source>P-channel MOSFET</source>
        <translation>P-канальный MOSFET</translation>
    </message>
    <message>
        <source>PDF document</source>
        <translation>Документ PDF</translation>
    </message>
    <message>
        <source>PDF document (*.pdf)</source>
        <translation>Документ PDF (*.pdf)</translation>
    </message>
    <message>
        <source>PGND (power)</source>
        <translation>PGND (силовая)</translation>
    </message>
    <message>
        <source>PNG image (*.png)</source>
        <translation>Изображение PNG (*.png)</translation>
    </message>
    <message>
        <source>PNG images (*.png)</source>
        <translation>Изображения PNG (*.png)</translation>
    </message>
    <message>
        <source>PNP transistor</source>
        <translation>Транзистор PNP</translation>
    </message>
    <message>
        <source>Page %1 / %2</source>
        <translation>Страница %1 / %2</translation>
    </message>
    <message>
        <source>Page Set&amp;up…</source>
        <translation>&amp;Параметры страницы…</translation>
    </message>
    <message>
        <source>Page Setup</source>
        <translation>Параметры страницы</translation>
    </message>
    <message>
        <source>Page Setup…</source>
        <translation>Параметры страницы…</translation>
    </message>
    <message>
        <source>Page: %1</source>
        <translation>Страница: %1</translation>
    </message>
    <message>
        <source>Paper size</source>
        <translation>Формат бумаги</translation>
    </message>
    <message>
        <source>Paper size and orientation for this sheet</source>
        <translation>Формат и ориентация бумаги для этого листа</translation>
    </message>
    <message>
        <source>Paper:</source>
        <translation>Бумага:</translation>
    </message>
    <message>
        <source>Paste</source>
        <translation>Вставить</translation>
    </message>
    <message>
        <source>Pause</source>
        <translation>Пауза</translation>
    </message>
    <message>
        <source>Period</source>
        <translation>Период</translation>
    </message>
    <message>
        <source>Phase °</source>
        <translation>Фаза °</translation>
    </message>
    <message>
        <source>Pin %2 of %1 is floating, not connected to anything.</source>
        <translation>Вывод %2 компонента %1 «висит» и ни к чему не подключён.</translation>
    </message>
    <message>
        <source>Place a ground (%1)</source>
        <translation>Разместить землю (%1)</translation>
    </message>
    <message>
        <source>Place a net label (%1)</source>
        <translation>Разместить метку цепи (%1)</translation>
    </message>
    <message>
        <source>Place some parts and wire them up first.</source>
        <translation>Сначала поставьте компоненты и соедините их.</translation>
    </message>
    <message>
        <source>Point size (4 to 200)</source>
        <translation>Размер шрифта (4–200)</translation>
    </message>
    <message>
        <source>Points</source>
        <translation>Точки</translation>
    </message>
    <message>
        <source>Polarized capacitor</source>
        <translation>Полярный конденсатор</translation>
    </message>
    <message>
        <source>Portable</source>
        <translation>Портативная версия</translation>
    </message>
    <message>
        <source>Portable package downloaded to %1; unzip it over the original folder</source>
        <translation>Портативный пакет загружен в %1; распакуйте его поверх исходной папки</translation>
    </message>
    <message>
        <source>Portrait</source>
        <translation>Книжная</translation>
    </message>
    <message>
        <source>Potentiometer</source>
        <translation>Переменный резистор</translation>
    </message>
    <message>
        <source>Power pins</source>
        <translation>Выводы питания</translation>
    </message>
    <message>
        <source>Previous Tab</source>
        <translation>Предыдущая вкладка</translation>
    </message>
    <message>
        <source>Previous page</source>
        <translation>Предыдущая страница</translation>
    </message>
    <message>
        <source>Primary + auxiliary + secondary</source>
        <translation>Первичная + вспомогательная + вторичная</translation>
    </message>
    <message>
        <source>Primary inductance L1</source>
        <translation>Индуктивность первичной обмотки L1</translation>
    </message>
    <message>
        <source>Print</source>
        <translation>Печать</translation>
    </message>
    <message>
        <source>Print this sheet</source>
        <translation>Напечатать этот лист</translation>
    </message>
    <message>
        <source>Print to file</source>
        <translation>Печать в файл</translation>
    </message>
    <message>
        <source>Print to file (PDF)</source>
        <translation>Печать в файл (PDF)</translation>
    </message>
    <message>
        <source>Printed to: %1</source>
        <translation>Напечатано в: %1</translation>
    </message>
    <message>
        <source>Printer</source>
        <translation>Принтер</translation>
    </message>
    <message>
        <source>Probe I(dc): %1</source>
        <translation>Щуп I(dc): %1</translation>
    </message>
    <message>
        <source>Probe I(pp): %1</source>
        <translation>Щуп I(pp): %1</translation>
    </message>
    <message>
        <source>Probe I(rms): %1</source>
        <translation>Щуп I(rms): %1</translation>
    </message>
    <message>
        <source>Probe V(dc): %1</source>
        <translation>Щуп V(dc): %1</translation>
    </message>
    <message>
        <source>Probe V(pp): %1</source>
        <translation>Щуп V(pp): %1</translation>
    </message>
    <message>
        <source>Probe V(rms): %1</source>
        <translation>Щуп V(rms): %1</translation>
    </message>
    <message>
        <source>Probe f: %1</source>
        <translation>Щуп f: %1</translation>
    </message>
    <message>
        <source>Properties</source>
        <translation>Свойства</translation>
    </message>
    <message>
        <source>Published %1. %2</source>
        <translation>Опубликовано %1. %2</translation>
    </message>
    <message>
        <source>Pulse current source</source>
        <translation>Импульсный источник тока</translation>
    </message>
    <message>
        <source>Pulse value</source>
        <translation>Значение импульса</translation>
    </message>
    <message>
        <source>Pulse voltage source</source>
        <translation>Импульсный источник напряжения</translation>
    </message>
    <message>
        <source>Pulse width</source>
        <translation>Длительность импульса</translation>
    </message>
    <message>
        <source>Push button</source>
        <translation>Кнопка</translation>
    </message>
    <message>
        <source>Quick Start</source>
        <translation>Быстрый старт</translation>
    </message>
    <message>
        <source>RMS</source>
        <translation>RMS</translation>
    </message>
    <message>
        <source>Range</source>
        <translation>Диапазон</translation>
    </message>
    <message>
        <source>Rated voltage (V)</source>
        <translation>Номинальное напряжение (В)</translation>
    </message>
    <message>
        <source>Rated voltage must be greater than 0</source>
        <translation>Номинальное напряжение должно быть больше 0</translation>
    </message>
    <message>
        <source>Rated voltage: the capacitor breaks down when the voltage across it exceeds this</source>
        <translation>Номинальное напряжение: конденсатор пробивается, когда напряжение на нём превышает это значение</translation>
    </message>
    <message>
        <source>Re-pick the scale from the current waveform (use after setting Volt/div manually)</source>
        <translation>Заново подобрать масштаб по текущему сигналу (используйте после ручной установки В/дел)</translation>
    </message>
    <message>
        <source>Recover unsaved work?</source>
        <translation>Восстановить несохранённую работу?</translation>
    </message>
    <message>
        <source>Recovered %1 circuit(s).</source>
        <translation>Восстановлено схем: %1.</translation>
    </message>
    <message>
        <source>Recovered circuit</source>
        <translation>Восстановленная схема</translation>
    </message>
    <message>
        <source>Recovered files discarded.</source>
        <translation>Восстановленные файлы отброшены.</translation>
    </message>
    <message>
        <source>Rectangle</source>
        <translation>Прямоугольник</translation>
    </message>
    <message>
        <source>Rectangle: click to set the first corner, click again to finish, hold Shift for a square, right-click to cancel</source>
        <translation>Прямоугольник: щёлкните, чтобы задать первый угол, ещё раз — чтобы завершить, Shift — квадрат, правый щелчок — отмена</translation>
    </message>
    <message>
        <source>Rectangular</source>
        <translation>Прямоугольное окно</translation>
    </message>
    <message>
        <source>Redo</source>
        <translation>Повторить</translation>
    </message>
    <message>
        <source>Reference Vref</source>
        <translation>Опорное напряжение Vref</translation>
    </message>
    <message>
        <source>Relay</source>
        <translation>Реле</translation>
    </message>
    <message>
        <source>Relay 1 NC</source>
        <translation>Реле (1 НЗ)</translation>
    </message>
    <message>
        <source>Relay 1 NO</source>
        <translation>Реле (1 НО)</translation>
    </message>
    <message>
        <source>Relay 1 NO + 1 NC</source>
        <translation>Реле (1 НО + 1 НЗ)</translation>
    </message>
    <message>
        <source>Relay 2 NC</source>
        <translation>Реле (2 НЗ)</translation>
    </message>
    <message>
        <source>Relay 2 NO</source>
        <translation>Реле (2 НО)</translation>
    </message>
    <message>
        <source>Relay 2 NO + 2 NC</source>
        <translation>Реле (2 НО + 2 НЗ)</translation>
    </message>
    <message>
        <source>Request timed out</source>
        <translation>Время ожидания запроса истекло</translation>
    </message>
    <message>
        <source>Reset label positions</source>
        <translation>Сбросить положение подписей</translation>
    </message>
    <message>
        <source>Resistance</source>
        <translation>Сопротивление</translation>
    </message>
    <message>
        <source>Resistance between the switch terminals when it is closed</source>
        <translation>Сопротивление между выводами переключателя в замкнутом состоянии</translation>
    </message>
    <message>
        <source>Resistance between the switch terminals when it is open</source>
        <translation>Сопротивление между выводами переключателя в разомкнутом состоянии</translation>
    </message>
    <message>
        <source>Resistance must be greater than 0</source>
        <translation>Сопротивление должно быть больше 0</translation>
    </message>
    <message>
        <source>Resistor</source>
        <translation>Резистор</translation>
    </message>
    <message>
        <source>Restore</source>
        <translation>Восстановить</translation>
    </message>
    <message>
        <source>Restore Defaults</source>
        <translation>Вернуть значения по умолчанию</translation>
    </message>
    <message>
        <source>Resume</source>
        <translation>Продолжить</translation>
    </message>
    <message>
        <source>Retrying with another mirror (%1/%2)…</source>
        <translation>Повтор с другим зеркалом (%1/%2)…</translation>
    </message>
    <message>
        <source>Right align</source>
        <translation>Выровнять по правому краю</translation>
    </message>
    <message>
        <source>Rise time</source>
        <translation>Время нарастания</translation>
    </message>
    <message>
        <source>Rotate 90°</source>
        <translation>Повернуть на 90°</translation>
    </message>
    <message>
        <source>Run Again</source>
        <translation>Запустить снова</translation>
    </message>
    <message>
        <source>Run Simulation</source>
        <translation>Запустить моделирование</translation>
    </message>
    <message>
        <source>Run Simulation (%1)</source>
        <translation>Запустить моделирование (%1)</translation>
    </message>
    <message>
        <source>Run Simulation (F5)</source>
        <translation>Запустить моделирование (F5)</translation>
    </message>
    <message>
        <source>SPDT switch</source>
        <translation>Переключатель SPDT</translation>
    </message>
    <message>
        <source>Saturation Vce(sat)</source>
        <translation>Насыщение Vce(sat)</translation>
    </message>
    <message>
        <source>Save</source>
        <translation>Сохранить</translation>
    </message>
    <message>
        <source>Save &amp;As…</source>
        <translation>Сохранить &amp;как…</translation>
    </message>
    <message>
        <source>Save Changes</source>
        <translation>Сохранить изменения</translation>
    </message>
    <message>
        <source>Save Circuit</source>
        <translation>Сохранить схему</translation>
    </message>
    <message>
        <source>Save failed</source>
        <translation>Сохранение не удалось</translation>
    </message>
    <message>
        <source>Saved to %1</source>
        <translation>Сохранено в %1</translation>
    </message>
    <message>
        <source>Saved: %1</source>
        <translation>Сохранено: %1</translation>
    </message>
    <message>
        <source>Saving</source>
        <translation>Сохранение</translation>
    </message>
    <message>
        <source>Sawtooth</source>
        <translation>Пилообразный</translation>
    </message>
    <message>
        <source>Scale:</source>
        <translation>Масштаб:</translation>
    </message>
    <message>
        <source>Search parts…</source>
        <translation>Поиск компонентов…</translation>
    </message>
    <message>
        <source>Secondary dot at bottom (inverted)</source>
        <translation>Точка внизу вторичной обмотки (инвертировано)</translation>
    </message>
    <message>
        <source>Segments</source>
        <translation>Сегменты</translation>
    </message>
    <message>
        <source>Select</source>
        <translation>Выбор</translation>
    </message>
    <message>
        <source>Select All</source>
        <translation>Выбрать всё</translation>
    </message>
    <message>
        <source>Select a part on the schematic
to edit its parameters</source>
        <translation>Выберите компонент на схеме,
чтобы изменить его параметры</translation>
    </message>
    <message>
        <source>Select mode: drag to move, double-click to edit, click a pin to draw a wire, %1 to rotate</source>
        <translation>Режим выбора: перетаскивание — перемещение, двойной щелчок — правка, щёлкните по выводу, чтобы провести провод, %1 — поворот</translation>
    </message>
    <message>
        <source>Select mode: drag to move, double-click to edit, click a pin to draw a wire, Space to rotate</source>
        <translation>Режим выбора: перетаскивание — перемещение, двойной щелчок — правка, щёлкните по выводу, чтобы провести провод, Пробел — поворот</translation>
    </message>
    <message>
        <source>Select/move parts (%1)</source>
        <translation>Выбор и перемещение компонентов (%1)</translation>
    </message>
    <message>
        <source>Semiconductors</source>
        <translation>Полупроводники</translation>
    </message>
    <message>
        <source>Sent to printer: %1</source>
        <translation>Отправлено на принтер: %1</translation>
    </message>
    <message>
        <source>Series resistance at the output; the output sags under load.</source>
        <translation>Последовательное сопротивление на выходе; под нагрузкой выход проседает.</translation>
    </message>
    <message>
        <source>Settings</source>
        <translation>Настройки</translation>
    </message>
    <message>
        <source>Settings…</source>
        <translation>Настройки…</translation>
    </message>
    <message>
        <source>Shape</source>
        <translation>Фигура</translation>
    </message>
    <message>
        <source>Shortcut</source>
        <translation>Сочетание клавиш</translation>
    </message>
    <message>
        <source>Shortcuts</source>
        <translation>Сочетания клавиш</translation>
    </message>
    <message>
        <source>Show Grid</source>
        <translation>Показывать сетку</translation>
    </message>
    <message>
        <source>Signal frequency; for noise it is the sample update rate</source>
        <translation>Частота сигнала; для шума — частота дискретизации</translation>
    </message>
    <message>
        <source>Signal generator</source>
        <translation>Генератор сигналов</translation>
    </message>
    <message>
        <source>Signals</source>
        <translation>Сигналы</translation>
    </message>
    <message>
        <source>Simulation failed</source>
        <translation>Моделирование не удалось</translation>
    </message>
    <message>
        <source>Simulation is running, but the circuit has no test points so the waveform is empty. Place a TP / IP to see curves.</source>
        <translation>Моделирование идёт, но в схеме нет контрольных точек, поэтому сигнал пуст. Поставьте TP / IP, чтобы увидеть кривые.</translation>
    </message>
    <message>
        <source>Simulation running: click Waveform Monitor to see the traces, Stop Simulation to end.</source>
        <translation>Моделирование выполняется: нажмите «Монитор сигналов», чтобы увидеть графики, и «Остановить моделирование», чтобы завершить.</translation>
    </message>
    <message>
        <source>Sine</source>
        <translation>Синусоидальный</translation>
    </message>
    <message>
        <source>Single winding</source>
        <translation>Одна обмотка</translation>
    </message>
    <message>
        <source>Singular linear system (tiny pivot at row %1)</source>
        <translation>Вырожденная линейная система (крошечный ведущий элемент в строке %1)</translation>
    </message>
    <message>
        <source>Size</source>
        <translation>Размер</translation>
    </message>
    <message>
        <source>Size must be between 4 and 200</source>
        <translation>Размер должен быть от 4 до 200</translation>
    </message>
    <message>
        <source>Slew rate (V/µs)</source>
        <translation>Скорость нарастания (В/мкс)</translation>
    </message>
    <message>
        <source>Snap Wires to Grid</source>
        <translation>Привязать провода к сетке</translation>
    </message>
    <message>
        <source>Snap wire corners to the grid, fixing offsets left by older paste</source>
        <translation>Привязывает изломы проводов к сетке и исправляет смещения, оставшиеся от старых вставок</translation>
    </message>
    <message>
        <source>Sources</source>
        <translation>Источники</translation>
    </message>
    <message>
        <source>Space</source>
        <translation>Пробел</translation>
    </message>
    <message>
        <source>Square</source>
        <translation>Прямоугольный</translation>
    </message>
    <message>
        <source>Start</source>
        <translation>Начало</translation>
    </message>
    <message>
        <source>Static Waveforms</source>
        <translation>Статические сигналы</translation>
    </message>
    <message>
        <source>Stop</source>
        <translation>Остановить</translation>
    </message>
    <message>
        <source>Stop Simulation</source>
        <translation>Остановить моделирование</translation>
    </message>
    <message>
        <source>Stop Time</source>
        <translation>Время окончания</translation>
    </message>
    <message>
        <source>Stop the running live scope</source>
        <translation>Остановить работающий живой осциллограф</translation>
    </message>
    <message>
        <source>Stroke colour</source>
        <translation>Цвет линии</translation>
    </message>
    <message>
        <source>Stroke width, in canvas units (0.5 to 20)</source>
        <translation>Толщина линии в единицах холста (0,5–20)</translation>
    </message>
    <message>
        <source>Switch</source>
        <translation>Переключатель</translation>
    </message>
    <message>
        <source>Switch %1 %2</source>
        <translation>Переключатель %1 %2</translation>
    </message>
    <message>
        <source>Switch %1 position %2</source>
        <translation>Переключатель %1 положение %2</translation>
    </message>
    <message>
        <source>Switch closed</source>
        <translation>Переключатель замкнут</translation>
    </message>
    <message>
        <source>Switch in position 1</source>
        <translation>Переключатель в положении 1</translation>
    </message>
    <message>
        <source>Switches</source>
        <translation>Переключатели</translation>
    </message>
    <message>
        <source>TL431 reference</source>
        <translation>Опорный источник TL431</translation>
    </message>
    <message>
        <source>Text</source>
        <translation>Текст</translation>
    </message>
    <message>
        <source>Text Box</source>
        <translation>Текстовое поле</translation>
    </message>
    <message>
        <source>Text box</source>
        <translation>Текстовое поле</translation>
    </message>
    <message>
        <source>Text box: move the mouse to position it, left-click to place, right-click to cancel</source>
        <translation>Текстовое поле: двигайте мышь, чтобы расположить, левый щелчок — поставить, правый щелчок — отмена</translation>
    </message>
    <message>
        <source>Text colour</source>
        <translation>Цвет текста</translation>
    </message>
    <message>
        <source>That file is already open in a tab: %1</source>
        <translation>Этот файл уже открыт во вкладке: %1</translation>
    </message>
    <message>
        <source>The application did not exit cleanly last time; %1 unsaved circuit(s) were recovered.

%2

Restore them?</source>
        <translation>В прошлый раз приложение завершилось некорректно; восстановлено несохранённых схем: %1.

%2

Восстановить их?</translation>
    </message>
    <message>
        <source>The circuit has no main ground symbol (GND). Place a GND and connect it, otherwise the reference node is undefined (AGND/DGND/PGND/EARTH do not count; a multimeter's negative terminal works as a reference too).</source>
        <translation>В схеме нет символа основной земли (GND). Поставьте GND и подключите его, иначе опорный узел не определён (AGND/DGND/PGND/EARTH не считаются; отрицательный вывод мультиметра тоже может служить опорой).</translation>
    </message>
    <message>
        <source>The circuit has no solvable nodes.</source>
        <translation>В схеме нет разрешимых узлов.</translation>
    </message>
    <message>
        <source>The circuit has no solvable nodes. Place parts and wire them together.</source>
        <translation>В схеме нет разрешимых узлов. Поставьте компоненты и соедините их.</translation>
    </message>
    <message>
        <source>The downloaded file did not match its checksum, trying another mirror (%1/%2)…</source>
        <translation>Загруженный файл не совпал по контрольной сумме, пробуем другое зеркало (%1/%2)…</translation>
    </message>
    <message>
        <source>The example has no components.</source>
        <translation>В примере нет компонентов.</translation>
    </message>
    <message>
        <source>The installer has started; the package is cleaned up automatically once you finish</source>
        <translation>Установщик запущен; пакет будет автоматически удалён после завершения</translation>
    </message>
    <message>
        <source>The interface language applies after a restart.</source>
        <translation>Язык интерфейса применяется после перезапуска.</translation>
    </message>
    <message>
        <source>The interface language has been changed. Restart the application to apply it.</source>
        <translation>Язык интерфейса изменён. Перезапустите приложение, чтобы применить его.</translation>
    </message>
    <message>
        <source>The manifest has no download URL</source>
        <translation>В манифесте нет URL для загрузки</translation>
    </message>
    <message>
        <source>The manifest has no usable version field</source>
        <translation>В манифесте нет пригодного поля версии</translation>
    </message>
    <message>
        <source>The net name cannot be empty</source>
        <translation>Имя цепи не может быть пустым</translation>
    </message>
    <message>
        <source>The recovery record has no id.</source>
        <translation>В записи восстановления нет идентификатора.</translation>
    </message>
    <message>
        <source>The solution contains non-finite values; the circuit may be diverging.</source>
        <translation>Решение содержит неконечные значения; возможно, схема расходится.</translation>
    </message>
    <message>
        <source>The turns ratio must be positive</source>
        <translation>Коэффициент трансформации должен быть положительным</translation>
    </message>
    <message>
        <source>The waveform monitor needs a GND symbol. This circuit has none, so only multimeter readings are available.</source>
        <translation>Монитору сигналов нужен символ GND. В этой схеме его нет, поэтому доступны только показания мультиметра.</translation>
    </message>
    <message>
        <source>Theme</source>
        <translation>Тема</translation>
    </message>
    <message>
        <source>There is nothing on the schematic to export.</source>
        <translation>На схеме нечего экспортировать.</translation>
    </message>
    <message>
        <source>This mirror is too slow, switching</source>
        <translation>Это зеркало слишком медленное, переключаемся</translation>
    </message>
    <message>
        <source>This mirror sent no data, switching</source>
        <translation>Это зеркало не передало данных, переключаемся</translation>
    </message>
    <message>
        <source>This parameter is unitless; enter a plain number</source>
        <translation>Этот параметр безразмерный; введите обычное число</translation>
    </message>
    <message>
        <source>This release has no manifest</source>
        <translation>В этой версии нет манифеста</translation>
    </message>
    <message>
        <source>Threshold Vth</source>
        <translation>Пороговое напряжение Vth</translation>
    </message>
    <message>
        <source>Time (%1)</source>
        <translation>Время (%1)</translation>
    </message>
    <message>
        <source>Time/div</source>
        <translation>Время/дел</translation>
    </message>
    <message>
        <source>Tip: %1 is an AC range and needs one full period (%2 Hz → %3) before it reads; the current stop time %4 is too short, readings will show dashes.</source>
        <translation>Совет: %1 — диапазон переменного тока, ему нужен один полный период (%2 Гц → %3) до показаний; текущее время окончания %4 слишком мало, вместо значений будут прочерки.</translation>
    </message>
    <message>
        <source>Tip: a capacitor breaks down when the voltage across it exceeds its rated voltage.</source>
        <translation>Совет: конденсатор пробивается, когда напряжение на нём превышает его номинальное напряжение.</translation>
    </message>
    <message>
        <source>Tip: left-drag to select and move, double-click to edit, %1 to rotate; %2 runs the simulation.</source>
        <translation>Совет: тяните левой кнопкой для выбора и перемещения, двойной щелчок — правка, %1 — поворот; %2 запускает моделирование.</translation>
    </message>
    <message>
        <source>Tip: the max step %1 is coarser than the switching dynamics (suggest ≤ %2), the waveforms will be distorted and the output may not resolve.</source>
        <translation>Совет: максимальный шаг %1 грубее динамики переключения (рекомендуется ≤ %2), сигналы будут искажены, и выход может не разрешиться.</translation>
    </message>
    <message>
        <source>Tip: the multimeter window opens only while the live simulation runs. Press %1, then click it.</source>
        <translation>Совет: окно мультиметра открывается только во время моделирования в реальном времени. Нажмите %1, затем щёлкните по нему.</translation>
    </message>
    <message>
        <source>Tip: the positive terminal of an electrolytic capacitor is on pin 1; reversing it will break it down.</source>
        <translation>Совет: положительный вывод электролитического конденсатора — это вывод 1; при обратной полярности он пробьётся.</translation>
    </message>
    <message>
        <source>Tip: values may carry units (10kΩ, 4.7µF, 10mH, 5V, 1mA); without a unit the component default applies.</source>
        <translation>Совет: значения могут содержать единицы (10kΩ, 4,7µF, 10mH, 5V, 1mA); без единицы применяется единица компонента по умолчанию.</translation>
    </message>
    <message>
        <source>Too many steps; adjusted to %1 steps (step %2).</source>
        <translation>Слишком много шагов; скорректировано до %1 шагов (шаг %2).</translation>
    </message>
    <message>
        <source>Transformer</source>
        <translation>Трансформатор</translation>
    </message>
    <message>
        <source>Transient</source>
        <translation>Переходный процесс</translation>
    </message>
    <message>
        <source>Transient analysis</source>
        <translation>Анализ переходных процессов</translation>
    </message>
    <message>
        <source>Transient analysis done: %1 steps, step %2, ended at %3</source>
        <translation>Анализ переходных процессов завершён: %1 шагов, шаг %2, окончание на %3</translation>
    </message>
    <message>
        <source>Transient failed at t = %1: %2</source>
        <translation>Переходный процесс не удался при t = %1: %2</translation>
    </message>
    <message>
        <source>Triangle</source>
        <translation>Треугольный</translation>
    </message>
    <message>
        <source>Try %1/%2  %3</source>
        <translation>Попытка %1/%2  %3</translation>
    </message>
    <message>
        <source>Turns ratio N1:N2</source>
        <translation>Коэффициент трансформации N1:N2</translation>
    </message>
    <message>
        <source>Turns ratio N1:N2:N3</source>
        <translation>Коэффициент трансформации N1:N2:N3</translation>
    </message>
    <message>
        <source>Type:</source>
        <translation>Тип:</translation>
    </message>
    <message>
        <source>Unchecked: normally open, conducts while held during simulation.
Checked: normally closed, opens while held.</source>
        <translation>Снято: нормально разомкнутый, проводит только пока удерживается во время моделирования.
Установлено: нормально замкнутый, размыкается пока удерживается.</translation>
    </message>
    <message>
        <source>Undo</source>
        <translation>Отменить</translation>
    </message>
    <message>
        <source>Unit mismatch, expected %1</source>
        <translation>Несовпадение единиц, ожидалось %1</translation>
    </message>
    <message>
        <source>Unknown component type "%1" (skipped).</source>
        <translation>Неизвестный тип компонента «%1» (пропущен).</translation>
    </message>
    <message>
        <source>Unknown error</source>
        <translation>Неизвестная ошибка</translation>
    </message>
    <message>
        <source>Unknown unit: %1</source>
        <translation>Неизвестная единица: %1</translation>
    </message>
    <message>
        <source>Unknown value: %1</source>
        <translation>Неизвестное значение: %1</translation>
    </message>
    <message>
        <source>Unsaved</source>
        <translation>Не сохранено</translation>
    </message>
    <message>
        <source>Untitled</source>
        <translation>Без названия</translation>
    </message>
    <message>
        <source>Update check failed: %1</source>
        <translation>Проверка обновлений не удалась: %1</translation>
    </message>
    <message>
        <source>V+ / V- power pins</source>
        <translation>Выводы питания V+ / V-</translation>
    </message>
    <message>
        <source>Value</source>
        <translation>Значение</translation>
    </message>
    <message>
        <source>Value (F)</source>
        <translation>Значение (Ф)</translation>
    </message>
    <message>
        <source>Value (H)</source>
        <translation>Значение (Гн)</translation>
    </message>
    <message>
        <source>Value (Ω)</source>
        <translation>Значение (Ом)</translation>
    </message>
    <message>
        <source>Version %1 available (%2 packages)</source>
        <translation>Доступна версия %1 (пакетов: %2)</translation>
    </message>
    <message>
        <source>Version %1 has been released</source>
        <translation>Выпущена версия %1</translation>
    </message>
    <message>
        <source>Volt/div</source>
        <translation>В/дел</translation>
    </message>
    <message>
        <source>Voltage (%1V)</source>
        <translation>Напряжение (%1В)</translation>
    </message>
    <message>
        <source>Voltage (V)</source>
        <translation>Напряжение (В)</translation>
    </message>
    <message>
        <source>Voltage must be greater than 0</source>
        <translation>Напряжение должно быть больше 0</translation>
    </message>
    <message>
        <source>Voltage probe</source>
        <translation>Щуп напряжения</translation>
    </message>
    <message>
        <source>Voltage source</source>
        <translation>Источник напряжения</translation>
    </message>
    <message>
        <source>Voltage-controlled current source</source>
        <translation>Источник тока, управляемый напряжением</translation>
    </message>
    <message>
        <source>Voltage-controlled voltage source</source>
        <translation>Источник напряжения, управляемый напряжением</translation>
    </message>
    <message>
        <source>Volts per microsecond. 0 means unlimited.</source>
        <translation>Вольт в микросекунду. 0 означает без ограничения.</translation>
    </message>
    <message>
        <source>Warning: %1</source>
        <translation>Предупреждение: %1</translation>
    </message>
    <message>
        <source>Waveform</source>
        <translation>Сигнал</translation>
    </message>
    <message>
        <source>Waveform Monitor</source>
        <translation>Монитор сигналов</translation>
    </message>
    <message>
        <source>Waveform Monitor — Circuit Master</source>
        <translation>Монитор сигналов — Мастер Схем</translation>
    </message>
    <message>
        <source>Waveform Viewer — %1 — Circuit Master</source>
        <translation>Просмотр сигналов — %1 — Мастер Схем</translation>
    </message>
    <message>
        <source>Waveform monitor (%1): Static Waveforms / Live Scope tabs (available while simulating)</source>
        <translation>Монитор сигналов (%1): вкладки «Статические сигналы» / «Живой осциллограф» (доступны во время моделирования)</translation>
    </message>
    <message>
        <source>Width</source>
        <translation>Ширина</translation>
    </message>
    <message>
        <source>Width must be between 0.5 and 20</source>
        <translation>Ширина должна быть от 0,5 до 20</translation>
    </message>
    <message>
        <source>Windings</source>
        <translation>Обмотки</translation>
    </message>
    <message>
        <source>Window</source>
        <translation>Окно</translation>
    </message>
    <message>
        <source>Wiper</source>
        <translation>Движок</translation>
    </message>
    <message>
        <source>Wiper position must be between 0 and 100 %</source>
        <translation>Положение движка должно быть от 0 до 100 %</translation>
    </message>
    <message>
        <source>Wiper position: 0 % = left end, 100 % = right end</source>
        <translation>Положение движка: 0 % — левый край, 100 % — правый край</translation>
    </message>
    <message>
        <source>Wire</source>
        <translation>Провод</translation>
    </message>
    <message>
        <source>Wire mode: click to add a corner, double-click or right-click to finish, Esc to cancel</source>
        <translation>Режим провода: щелчок добавляет излом, двойной или правый щелчок завершает, Esc отменяет</translation>
    </message>
    <message>
        <source>XNOR gate</source>
        <translation>Элемент И-НЕ (исключающее)</translation>
    </message>
    <message>
        <source>XOR gate</source>
        <translation>Элемент исключающее ИЛИ</translation>
    </message>
    <message>
        <source>Zener diode</source>
        <translation>Стабилитрон</translation>
    </message>
    <message>
        <source>Zoom In</source>
        <translation>Увеличить</translation>
    </message>
    <message>
        <source>Zoom In (%1)</source>
        <translation>Увеличить (%1)</translation>
    </message>
    <message>
        <source>Zoom Out</source>
        <translation>Уменьшить</translation>
    </message>
    <message>
        <source>Zoom Out (%1)</source>
        <translation>Уменьшить (%1)</translation>
    </message>
    <message>
        <source>Zoom level (click to type a percentage)</source>
        <translation>Масштаб (нажмите, чтобы ввести процент)</translation>
    </message>
    <message>
        <source>e.g. -15</source>
        <translation>напр. -15</translation>
    </message>
    <message>
        <source>e.g. 0%1</source>
        <translation>напр. 0%1</translation>
    </message>
    <message>
        <source>e.g. 0.2</source>
        <translation>напр. 0,2</translation>
    </message>
    <message>
        <source>e.g. 0.5</source>
        <translation>напр. 0,5</translation>
    </message>
    <message>
        <source>e.g. 0.7</source>
        <translation>напр. 0,7</translation>
    </message>
    <message>
        <source>e.g. 1</source>
        <translation>напр. 1</translation>
    </message>
    <message>
        <source>e.g. 1.2</source>
        <translation>напр. 1,2</translation>
    </message>
    <message>
        <source>e.g. 100</source>
        <translation>напр. 100</translation>
    </message>
    <message>
        <source>e.g. 100:1</source>
        <translation>напр. 100:1</translation>
    </message>
    <message>
        <source>e.g. 100k</source>
        <translation>напр. 100k</translation>
    </message>
    <message>
        <source>e.g. 100n</source>
        <translation>напр. 100n</translation>
    </message>
    <message>
        <source>e.g. 100nF / 1µF</source>
        <translation>напр. 100nF / 1µF</translation>
    </message>
    <message>
        <source>e.g. 10k / 4.7u</source>
        <translation>напр. 10k / 4,7u</translation>
    </message>
    <message>
        <source>e.g. 10kΩ / 4.7k</source>
        <translation>напр. 10kΩ / 4,7k</translation>
    </message>
    <message>
        <source>e.g. 10mH</source>
        <translation>напр. 10mH</translation>
    </message>
    <message>
        <source>e.g. 15</source>
        <translation>напр. 15</translation>
    </message>
    <message>
        <source>e.g. 16</source>
        <translation>напр. 16</translation>
    </message>
    <message>
        <source>e.g. 1G</source>
        <translation>напр. 1G</translation>
    </message>
    <message>
        <source>e.g. 1M</source>
        <translation>напр. 1M</translation>
    </message>
    <message>
        <source>e.g. 1kHz</source>
        <translation>напр. 1kHz</translation>
    </message>
    <message>
        <source>e.g. 1m</source>
        <translation>напр. 1m</translation>
    </message>
    <message>
        <source>e.g. 1ms</source>
        <translation>напр. 1ms</translation>
    </message>
    <message>
        <source>e.g. 2</source>
        <translation>напр. 2</translation>
    </message>
    <message>
        <source>e.g. 2 or 0.001</source>
        <translation>напр. 2 или 0,001</translation>
    </message>
    <message>
        <source>e.g. 2.5</source>
        <translation>напр. 2,5</translation>
    </message>
    <message>
        <source>e.g. 220%1</source>
        <translation>напр. 220%1</translation>
    </message>
    <message>
        <source>e.g. 2M</source>
        <translation>напр. 2M</translation>
    </message>
    <message>
        <source>e.g. 2m</source>
        <translation>напр. 2m</translation>
    </message>
    <message>
        <source>e.g. 3</source>
        <translation>напр. 3</translation>
    </message>
    <message>
        <source>e.g. 3.3</source>
        <translation>напр. 3,3</translation>
    </message>
    <message>
        <source>e.g. 5%1</source>
        <translation>напр. 5%1</translation>
    </message>
    <message>
        <source>e.g. 5.1</source>
        <translation>напр. 5,1</translation>
    </message>
    <message>
        <source>e.g. 50</source>
        <translation>напр. 50</translation>
    </message>
    <message>
        <source>e.g. 50Hz</source>
        <translation>напр. 50Hz</translation>
    </message>
    <message>
        <source>e.g. VCC / GND_D / OUT</source>
        <translation>напр. VCC / GND_D / OUT</translation>
    </message>
    <message>
        <source>landscape</source>
        <translation>альбомная</translation>
    </message>
    <message>
        <source>pkexec not found, cannot install automatically: %1</source>
        <translation>pkexec не найден, автоматическая установка невозможна: %1</translation>
    </message>
    <message>
        <source>portrait</source>
        <translation>книжная</translation>
    </message>
    <message>
        <source>t = %1  ·  %2/div  ·  step %3</source>
        <translation>t = %1  ·  %2/дел  ·  шаг %3</translation>
    </message>
    <message>
        <source>unknown error</source>
        <translation>неизвестная ошибка</translation>
    </message>
    <message>
        <source>──────── Simulation ────────</source>
        <translation>──────── Моделирование ────────</translation>
    </message>
    <message>
        <source>⚠ Could not restore the previous state: %1</source>
        <translation>⚠ Не удалось восстановить предыдущее состояние: %1</translation>
    </message>
    <message>
        <source>⚠ No test points in the circuit, the waveform is empty. Place a voltage (TP) or current (IP) test point.</source>
        <translation>⚠ В схеме нет контрольных точек, сигнал пуст. Поставьте контрольную точку напряжения (TP) или тока (IP).</translation>
    </message>
    <message>
        <source>⚠ The circuit cannot be solved: %1</source>
        <translation>⚠ Схема не разрешается: %1</translation>
    </message>
    <message>
        <source>⚠ The circuit changed a lot; the simulation restarts when you switch back</source>
        <translation>⚠ Схема сильно изменилась; при возврате моделирование начнётся заново</translation>
    </message>
    <message>
        <source>✔ Done in %1 ms</source>
        <translation>✔ Готово за %1 мс</translation>
    </message>
    <message>
        <source>✘ Simulation failed: </source>
        <translation>✘ Моделирование не удалось: </translation>
    </message>
    <message>
        <source>💥 %1 capacitor broke down: %2 exceeds its rated voltage %3</source>
        <translation>💥 %1 конденсатор пробит: %2 превышает номинальное напряжение %3</translation>
    </message>
    <message>
        <source>💥 %1 electrolytic capacitor broke down: reverse voltage %2</source>
        <translation>💥 Электролитический конденсатор %1 пробит: обратное напряжение %2</translation>
    </message>
</context>
</TS>
