<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<!--
  繁體中文 翻译表。源码里的文案是英文（CSM_TR("Open File")），这里是 繁體中文 的译文。

  改完不用手动编译：构建时 lrelease 会把它编成 .qm 嵌进资源。
  源码里新增文案后跑一次：
      python3 scripts/update-translations.py
  （或构建 update_translations 目标）
  新条目会以空译文加入，界面在这些地方退回英文。
-->
<TS version="2.1" language="zh_TW" sourcelanguage="en">
<context>
    <name>csm</name>
    <message>
        <source>
Waveform exceeds the range (scale locked), click Auto Scale to restore</source>
        <translation>
波形超出量程（手動量程已鎖定），點「自動縮放」恢復自動</translation>
    </message>
    <message>
        <source> (This release has no changelog; open the release page.)</source>
        <translation>（該版本沒有更新日志，請打開發布頁查看。）</translation>
    </message>
    <message>
        <source> (local)</source>
        <translation>（本地）</translation>
    </message>
    <message>
        <source> comes before </source>
        <translation> 先於 </translation>
    </message>
    <message>
        <source> is formatted as </source>
        <translation> 被格式化成 </translation>
    </message>
    <message>
        <source> minutes</source>
        <translation> 分鐘</translation>
    </message>
    <message>
        <source> mm</source>
        <translation> mm</translation>
    </message>
    <message>
        <source>"%1" has unsaved changes. Save them?</source>
        <translation>「%1」有未儲存的更改，是否儲存？</translation>
    </message>
    <message>
        <source>"%1" is not a finite number, using %2.</source>
        <translation>「%1」不是有限數，改用 %2。</translation>
    </message>
    <message>
        <source>%1 %2 (%3 × %4 mm)</source>
        <translation>%1 %2（%3 × %4 mm）</translation>
    </message>
    <message>
        <source>%1 (%2): both control pins sit on the same net, so the control quantity is always zero. Wire the control pair to the sensing points.</source>
        <translation>%1（%2）：兩個控制引腳接在同一個網路上，控制量恆為 0。請把控制端接到要檢測的兩點上。</translation>
    </message>
    <message>
        <source>%1 is already used by %2; pick another shortcut.</source>
        <translation>%1 已經被「%2」佔用，請換一個組合。</translation>
    </message>
    <message>
        <source>%1 s left</source>
        <translation>剩餘 %1 s</translation>
    </message>
    <message>
        <source>%1 signals, %2 selected
%3 data points</source>
        <translation>%1 個訊號，已選 %2 個
共 %3 個數據點</translation>
    </message>
    <message>
        <source>%1 × %2 mm · %3 × %4 units on the canvas</source>
        <translation>%1 × %2 mm · 畫布上 %3 × %4 個單位</translation>
    </message>
    <message>
        <source>%1 — Multimeter</source>
        <translation>%1 — 三用電表</translation>
    </message>
    <message>
        <source>%1%2 — Circuit Master</source>
        <translation>%1%2 — 電路模擬大師</translation>
    </message>
    <message>
        <source>%1/s</source>
        <translation>速度 %1/s</translation>
    </message>
    <message>
        <source>%1: both ends sit on the same net, so the reading is 0 V.</source>
        <translation>%1：兩端接在同一個網路上，讀數為 0 V。</translation>
    </message>
    <message>
        <source>%1: output pins are shorted.</source>
        <translation>%1：輸出兩端被短接了。</translation>
    </message>
    <message>
        <source>&amp;Edit</source>
        <translation>編輯(&amp;E)</translation>
    </message>
    <message>
        <source>&amp;File</source>
        <translation>檔案(&amp;F)</translation>
    </message>
    <message>
        <source>&amp;Help</source>
        <translation>幫助(&amp;H)</translation>
    </message>
    <message>
        <source>&amp;New</source>
        <translation>新建(&amp;N)</translation>
    </message>
    <message>
        <source>&amp;Open…</source>
        <translation>打開(&amp;O)…</translation>
    </message>
    <message>
        <source>&amp;Print…</source>
        <translation>列印(&amp;P)…</translation>
    </message>
    <message>
        <source>&amp;Quit</source>
        <translation>退出(&amp;Q)</translation>
    </message>
    <message>
        <source>&amp;Save</source>
        <translation>儲存(&amp;S)</translation>
    </message>
    <message>
        <source>&amp;Simulate</source>
        <translation>模擬(&amp;S)</translation>
    </message>
    <message>
        <source>&amp;View</source>
        <translation>視圖(&amp;V)</translation>
    </message>
    <message>
        <source>(unbound)</source>
        <translation>（未綁定）</translation>
    </message>
    <message>
        <source>**Peak** amplitude, measured from the DC offset</source>
        <translation>**峰值**幅值，從直流偏置算起</translation>
    </message>
    <message>
        <source>**RMS** value of the sine source; peak = RMS x 1.414</source>
        <translation>正弦源的**有效值**（RMS）；峰值 = 有效值 × 1.414</translation>
    </message>
    <message>
        <source>. Check for shorted voltage sources or parallel ideal sources, or for floating nodes that are not connected.</source>
        <translation>。請檢查是否存在電壓源短路回路、理想電壓源並聯，或未連接的懸空節點。</translation>
    </message>
    <message>
        <source>0–100 %</source>
        <translation>0–100 %</translation>
    </message>
    <message>
        <source>1 NC contact</source>
        <translation>一個常閉（1NC）</translation>
    </message>
    <message>
        <source>1 NO + 1 NC pair</source>
        <translation>一對常開常閉（SPDT）</translation>
    </message>
    <message>
        <source>1 NO contact</source>
        <translation>一個常開（1NO）</translation>
    </message>
    <message>
        <source>2 NC contacts</source>
        <translation>兩個常閉（2NC）</translation>
    </message>
    <message>
        <source>2 NO + 2 NC pairs</source>
        <translation>兩對常開常閉（2×SPDT）</translation>
    </message>
    <message>
        <source>2 NO contacts</source>
        <translation>兩個常開（2NO）</translation>
    </message>
    <message>
        <source>&lt;b&gt;Three steps to a simulation&lt;/b&gt;&lt;ol&gt;&lt;li&gt;Drag parts from the &lt;b&gt;library&lt;/b&gt; on the left onto the canvas; select one and press &lt;b&gt;%1&lt;/b&gt; to rotate.&lt;/li&gt;&lt;li&gt;Click a &lt;b&gt;pin&lt;/b&gt; to start wiring (or press &lt;b&gt;Wire&lt;/b&gt;, %2), click to add corners and double-click to finish.&lt;br&gt;Wire ends snap to pins and a junction dot appears automatically.&lt;/li&gt;&lt;li&gt;Double-click a part to change its value (you can type 10kΩ, 4.7µF or 1mH; the default unit applies if omitted), then press &lt;b&gt;%3&lt;/b&gt; to run and see the waveforms.&lt;/li&gt;&lt;/ol&gt;&lt;b&gt;Note&lt;/b&gt;: the circuit must contain a GND symbol, otherwise the reference potential is undefined.&lt;br&gt;&lt;br&gt;&lt;span style='color:%4'&gt;Tip: Simulate → Example Circuits has several runnable examples.&lt;/span&gt;</source>
        <translation>&lt;b&gt;三步完成一次模擬&lt;/b&gt;&lt;ol&gt;&lt;li&gt;從左側&lt;b&gt;元件庫&lt;/b&gt;把元件拖到畫布上；選中後按 &lt;b&gt;%1&lt;/b&gt; 旋轉。&lt;/li&gt;&lt;li&gt;點擊元件的&lt;b&gt;引腳&lt;/b&gt;即可開始連線（或按&lt;b&gt;連線&lt;/b&gt; %2），單擊加拐點，雙擊結束。&lt;br&gt;導線端點吸附到引腳後會自動出現連接點。&lt;/li&gt;&lt;li&gt;雙擊元件修改數值（可直接寫 10kΩ、4.7µF、1mH，不寫單位按預設單位），按 &lt;b&gt;%3&lt;/b&gt; 運行模擬，波形顯示在查看器中。&lt;/li&gt;&lt;/ol&gt;&lt;b&gt;注意&lt;/b&gt;：電路必須包含接地符號（GND），否則無法確定參考電位。&lt;br&gt;&lt;br&gt;&lt;span style='color:%4'&gt;提示：菜單「模擬 → 示例電路」內置多個可直接運行的例子。&lt;/span&gt;</translation>
    </message>
    <message>
        <source>&lt;p style='color:%1'&gt;This build has no bundled changelog.&lt;/p&gt;</source>
        <translation>&lt;p style='color:%1'&gt;這個構建裡沒有內置更新日志。&lt;/p&gt;</translation>
    </message>
    <message>
        <source>A DC operating point has no time series
See the report on this page; switch to Live Scope for waveforms</source>
        <translation>直流工作點沒有時間序列
報告顯示在本頁；要看連續波形請切到「動態示波器」</translation>
    </message>
    <message>
        <source>AC Sweep</source>
        <translation>交流掃頻</translation>
    </message>
    <message>
        <source>AC amps</source>
        <translation>交流電流檔</translation>
    </message>
    <message>
        <source>AC analysis done: %1 points (%2 ~ %3)</source>
        <translation>交流分析完成：%1 個頻點（%2 ~ %3）</translation>
    </message>
    <message>
        <source>AC analysis failed at %1: %2</source>
        <translation>交流分析在 %1 處失敗：%2</translation>
    </message>
    <message>
        <source>AC current source</source>
        <translation>交流電流源</translation>
    </message>
    <message>
        <source>AC frequency</source>
        <translation>交流頻率</translation>
    </message>
    <message>
        <source>AC frequency must be between %1 and %2 Hz</source>
        <translation>交流頻率要在 %1 ~ %2 Hz 之間</translation>
    </message>
    <message>
        <source>AC mode averages one full period: window = 1 / this frequency (%1-%2 Hz).
Set it to the measured signal's frequency, otherwise the window does not line up with the waveform and the reading drifts.</source>
        <translation>交流檔按一個完整周期取平均：窗口 = 1 / 這個頻率（%1~%2 Hz）。
填成被測訊號的頻率，否則窗口和波形對不齊，讀數會飄。</translation>
    </message>
    <message>
        <source>AC voltage source</source>
        <translation>交流電壓源</translation>
    </message>
    <message>
        <source>AC volts</source>
        <translation>交流電壓檔</translation>
    </message>
    <message>
        <source>AGND (analog)</source>
        <translation>AGND（類比地）</translation>
    </message>
    <message>
        <source>AND gate</source>
        <translation>與門</translation>
    </message>
    <message>
        <source>About Circuit Master</source>
        <translation>關於電路模擬大師</translation>
    </message>
    <message>
        <source>Actual size (1:1)</source>
        <translation>實際大小 (1:1)</translation>
    </message>
    <message>
        <source>Add junction here</source>
        <translation>在此處打交點</translation>
    </message>
    <message>
        <source>Adds V+ (pin 4) and V- (pin 5).
With them wired, the output swing follows the real supply rails (minus %1 V) instead of the two swing fields below.</source>
        <translation>多出 V+（引腳 4）與 V−（引腳 5）。
接上之後輸出擺幅跟著實際電源軌走（各留 %1 V 餘量），下面那兩個擺幅框不再生效。</translation>
    </message>
    <message>
        <source>Align and Distribute</source>
        <translation>對齊與分布</translation>
    </message>
    <message>
        <source>Align bottom</source>
        <translation>底部對齊</translation>
    </message>
    <message>
        <source>Align left</source>
        <translation>左對齊</translation>
    </message>
    <message>
        <source>Align top</source>
        <translation>頂部對齊</translation>
    </message>
    <message>
        <source>All</source>
        <translation>全部</translation>
    </message>
    <message>
        <source>All download mirrors failed</source>
        <translation>所有下載地址都失敗了</translation>
    </message>
    <message>
        <source>Already up to date (v%1).</source>
        <translation>已是最新版本（v%1）。</translation>
    </message>
    <message>
        <source>Amp/div</source>
        <translation>電流/格</translation>
    </message>
    <message>
        <source>Amplitude (peak)</source>
        <translation>幅值（峰值）</translation>
    </message>
    <message>
        <source>Analog ICs</source>
        <translation>類比 IC</translation>
    </message>
    <message>
        <source>Analysis</source>
        <translation>分析</translation>
    </message>
    <message>
        <source>Analysis: AC %1 ~ %2</source>
        <translation>分析：交流 %1 ~ %2</translation>
    </message>
    <message>
        <source>Analysis: DC operating point</source>
        <translation>分析：直流工作點</translation>
    </message>
    <message>
        <source>Analysis: Fourier %1 / step %2</source>
        <translation>分析：傅立葉 %1 / 步長 %2</translation>
    </message>
    <message>
        <source>Analysis: transient %1 / step %2</source>
        <translation>分析：瞬態 %1 / 步長 %2</translation>
    </message>
    <message>
        <source>Appearance</source>
        <translation>外觀</translation>
    </message>
    <message>
        <source>Auto</source>
        <translation>自動</translation>
    </message>
    <message>
        <source>Auto Scale</source>
        <translation>自動縮放</translation>
    </message>
    <message>
        <source>Auto save failed: %1</source>
        <translation>自動儲存失敗：%1</translation>
    </message>
    <message>
        <source>Auto saved %1 circuit(s).</source>
        <translation>已自動儲存 %1 份電路。</translation>
    </message>
    <message>
        <source>Autosave</source>
        <translation>自動儲存</translation>
    </message>
    <message>
        <source>Basic</source>
        <translation>基礎</translation>
    </message>
    <message>
        <source>Bias current flowing into each input terminal.</source>
        <translation>兩個輸入端各自流進器件的電流。</translation>
    </message>
    <message>
        <source>Black and white</source>
        <translation>黑白</translation>
    </message>
    <message>
        <source>Blackman</source>
        <translation>布萊克曼窗</translation>
    </message>
    <message>
        <source>Both pins of %1 are shorted together.</source>
        <translation>%1 的兩個引腳被短接在一起。</translation>
    </message>
    <message>
        <source>Breakdown Vz</source>
        <translation>擊穿電壓 Vz</translation>
    </message>
    <message>
        <source>Built with Qt %1 / C++17 / CMake　·　GPL-3.0 free software, a replacement for Multisim on Linux</source>
        <translation>基於 Qt %1 / C++17 / CMake　·　GPL-3.0 自由軟體，可作為 Multisim 在 Linux 上的替代方案</translation>
    </message>
    <message>
        <source>Button %1 pressed (%2)</source>
        <translation>按鈕 %1 按下（%2）</translation>
    </message>
    <message>
        <source>CSV files (*.csv)</source>
        <translation>CSV 檔案 (*.csv)</translation>
    </message>
    <message>
        <source>CTR</source>
        <translation>電流傳輸比 CTR</translation>
    </message>
    <message>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <source>Cancel / Clear Selection</source>
        <translation>取消 / 取消選擇</translation>
    </message>
    <message>
        <source>Cannot check for updates:
%1</source>
        <translation>無法檢查更新：
%1</translation>
    </message>
    <message>
        <source>Cannot open the example</source>
        <translation>無法打開示例</translation>
    </message>
    <message>
        <source>Cannot parse the update manifest: %1</source>
        <translation>無法解析更新清單：%1</translation>
    </message>
    <message>
        <source>Cannot read that value, e.g. 10kΩ, 4.7µF, 1meg</source>
        <translation>無法識別該數值，示例：10kΩ、4.7µF、1meg</translation>
    </message>
    <message>
        <source>Cannot read that value, e.g. 2 or 0.001</source>
        <translation>讀不出這個數值，例如 2 或 0.001</translation>
    </message>
    <message>
        <source>Cannot simulate</source>
        <translation>無法模擬</translation>
    </message>
    <message>
        <source>Cannot start the installer: %1</source>
        <translation>無法啟動安裝程式：%1</translation>
    </message>
    <message>
        <source>Cannot start the live scope</source>
        <translation>無法運行示波器</translation>
    </message>
    <message>
        <source>Cannot start the live simulation: %1</source>
        <translation>無法啟動實時模擬：%1</translation>
    </message>
    <message>
        <source>Cannot write the PDF file.</source>
        <translation>無法寫入 PDF 檔案。</translation>
    </message>
    <message>
        <source>Cannot write the file.</source>
        <translation>無法寫入檔案。</translation>
    </message>
    <message>
        <source>Cannot write the image file.</source>
        <translation>無法寫入圖片檔案。</translation>
    </message>
    <message>
        <source>Capacitor</source>
        <translation>電容</translation>
    </message>
    <message>
        <source>Carrier frequency</source>
        <translation>載波頻率</translation>
    </message>
    <message>
        <source>Center horizontally</source>
        <translation>左右居中</translation>
    </message>
    <message>
        <source>Center vertically</source>
        <translation>上下居中</translation>
    </message>
    <message>
        <source>Changelog</source>
        <translation>更新日志</translation>
    </message>
    <message>
        <source>Check for Updates</source>
        <translation>檢查更新</translation>
    </message>
    <message>
        <source>Check for Updates…</source>
        <translation>檢查更新…</translation>
    </message>
    <message>
        <source>Checking for updates…</source>
        <translation>正在檢查更新…</translation>
    </message>
    <message>
        <source>Checksum mismatch: expected %1, got %2</source>
        <translation>校驗和對不上：清單是 %1，實際是 %2</translation>
    </message>
    <message>
        <source>Checksum verified. Installing, confirm in the authorization window…</source>
        <translation>校驗通過，正在安裝，請在授權窗口確認…</translation>
    </message>
    <message>
        <source>Circle</source>
        <translation>圓形</translation>
    </message>
    <message>
        <source>Circle: click to set the first corner, click again to finish, hold Shift for a perfect circle, right-click to cancel</source>
        <translation>圓形：點一下定第一個角，再點一下完成，按住 Shift 畫正圓，右鍵取消</translation>
    </message>
    <message>
        <source>Circuit Master</source>
        <translation>電路模擬大師</translation>
    </message>
    <message>
        <source>Circuit Master %1  —  Qt6 / MNA solver</source>
        <translation>電路模擬大師 %1  —  Qt6 / MNA 求解器</translation>
    </message>
    <message>
        <source>Circuit Master circuit (*.csm)</source>
        <translation>電路模擬大師電路 (*.csm)</translation>
    </message>
    <message>
        <source>Circuit Master circuit (*.csm);;All files (*)</source>
        <translation>電路模擬大師電路 (*.csm);;所有檔案 (*)</translation>
    </message>
    <message>
        <source>Circuit check failed</source>
        <translation>電路檢查未通過</translation>
    </message>
    <message>
        <source>Circuit update failed: %1</source>
        <translation>電路更新失敗：%1</translation>
    </message>
    <message>
        <source>Circuit updated, simulation continues</source>
        <translation>電路已更新，模擬繼續</translation>
    </message>
    <message>
        <source>Clear</source>
        <translation>清除</translation>
    </message>
    <message>
        <source>Clear this shortcut, leaving the command unbound</source>
        <translation>清空這一行的快捷鍵（改為不綁定）</translation>
    </message>
    <message>
        <source>Click a shortcut and press the new keys. The × at the end of a row clears it, leaving that command without a shortcut.</source>
        <translation>點一下快捷鍵再按下新的按鍵。點行尾的「×」可清空這一行，該命令就不再綁定按鍵。</translation>
    </message>
    <message>
        <source>Close</source>
        <translation>關閉</translation>
    </message>
    <message>
        <source>Close &amp;Tab</source>
        <translation>關閉標簽頁(&amp;W)</translation>
    </message>
    <message>
        <source>Close the current tab; unsaved changes are confirmed first</source>
        <translation>關閉當前標簽頁；有未儲存的更改會先問一句</translation>
    </message>
    <message>
        <source>Closed</source>
        <translation>閉合</translation>
    </message>
    <message>
        <source>Coil inductance</source>
        <translation>線圈電感</translation>
    </message>
    <message>
        <source>Coil rated voltage</source>
        <translation>線圈額定電壓</translation>
    </message>
    <message>
        <source>Coil resistance</source>
        <translation>線圈電阻</translation>
    </message>
    <message>
        <source>Collapse</source>
        <translation>收合</translation>
    </message>
    <message>
        <source>Color</source>
        <translation>彩色</translation>
    </message>
    <message>
        <source>Color:</source>
        <translation>顏色：</translation>
    </message>
    <message>
        <source>Colour</source>
        <translation>顏色</translation>
    </message>
    <message>
        <source>Command</source>
        <translation>命令</translation>
    </message>
    <message>
        <source>Console</source>
        <translation>控制台</translation>
    </message>
    <message>
        <source>Copy</source>
        <translation>複制</translation>
    </message>
    <message>
        <source>Crash recovery</source>
        <translation>崩潰恢復</translation>
    </message>
    <message>
        <source>Crash recovery copy could not be written: %1</source>
        <translation>崩潰恢復副本沒能寫成：%1</translation>
    </message>
    <message>
        <source>Cross-platform schematic capture and circuit simulation.&lt;br&gt;&lt;br&gt;&lt;b&gt;Solver&lt;/b&gt;　modified nodal analysis (MNA) with Newton-Raphson iteration,&lt;br&gt;　　　　　supporting DC operating point, transient and AC small-signal sweep.&lt;br&gt;&lt;b&gt;Parts&lt;/b&gt;　resistors, capacitors, inductors, transformers, diodes, transistors,&lt;br&gt;　　　　　MOSFETs, op-amps, logic gates, switches, sources, multimeters, probes, grounds.</source>
        <translation>跨平臺的電路原理圖與模擬軟體。&lt;br&gt;&lt;br&gt;&lt;b&gt;求解器&lt;/b&gt;　改進節點法（MNA）+ 牛頓-拉夫遜迭代，&lt;br&gt;　　　　　　支援直流工作點、瞬態與交流小訊號掃頻。&lt;br&gt;&lt;b&gt;元件&lt;/b&gt;　　電阻、電容、電感、變壓器、二極體、電晶體、&lt;br&gt;　　　　　　MOS、運算放大器、邏輯門、開關、電源、三用電表、測試點、接地。</translation>
    </message>
    <message>
        <source>Current (%1A)</source>
        <translation>電流 (%1A)</translation>
    </message>
    <message>
        <source>Current (A)</source>
        <translation>電流 (A)</translation>
    </message>
    <message>
        <source>Current gain β</source>
        <translation>電流放大 β</translation>
    </message>
    <message>
        <source>Current probe</source>
        <translation>電流測試點</translation>
    </message>
    <message>
        <source>Current ratio K (I1/I2)</source>
        <translation>變比 K (I1/I2)</translation>
    </message>
    <message>
        <source>Current source</source>
        <translation>電流源</translation>
    </message>
    <message>
        <source>Current transformer</source>
        <translation>電流互感器</translation>
    </message>
    <message>
        <source>Current version v%1. The download is your call; the application never replaces itself.</source>
        <translation>當前版本 v%1。下載由你決定，本程式不會自行替換自身。</translation>
    </message>
    <message>
        <source>Current-controlled current source</source>
        <translation>電流控制電流源</translation>
    </message>
    <message>
        <source>Current-controlled voltage source</source>
        <translation>電流控制電壓源</translation>
    </message>
    <message>
        <source>Custom</source>
        <translation>自定義</translation>
    </message>
    <message>
        <source>Custom size</source>
        <translation>自定義尺寸</translation>
    </message>
    <message>
        <source>Cut</source>
        <translation>剪切</translation>
    </message>
    <message>
        <source>DC amps</source>
        <translation>直流電流檔</translation>
    </message>
    <message>
        <source>DC current source</source>
        <translation>直流電流源</translation>
    </message>
    <message>
        <source>DC operating point computed; the report is in Waveform Monitor → Static Waveforms; switch to Live Scope to see continuous waveforms.</source>
        <translation>直流工作點已算出：報告顯示在「波形監控 → 靜態波形」；要看連續波形請切到「動態示波器」。</translation>
    </message>
    <message>
        <source>DC operating point failed: </source>
        <translation>直流工作點求解失敗：</translation>
    </message>
    <message>
        <source>DC operating point result</source>
        <translation>直流工作點分析結果</translation>
    </message>
    <message>
        <source>DC value</source>
        <translation>直流值</translation>
    </message>
    <message>
        <source>DC voltage source</source>
        <translation>直流電壓源</translation>
    </message>
    <message>
        <source>DC volts</source>
        <translation>直流電壓檔</translation>
    </message>
    <message>
        <source>DGND (digital)</source>
        <translation>DGND（數位地）</translation>
    </message>
    <message>
        <source>DPDT switch</source>
        <translation>雙刀雙擲開關</translation>
    </message>
    <message>
        <source>Dark</source>
        <translation>深色</translation>
    </message>
    <message>
        <source>Delay</source>
        <translation>延遲</translation>
    </message>
    <message>
        <source>Delete</source>
        <translation>刪除</translation>
    </message>
    <message>
        <source>Designator</source>
        <translation>編號</translation>
    </message>
    <message>
        <source>Detected a %1 build; will download: %2%3</source>
        <translation>檢測到當前是%1運行，將下載：%2%3</translation>
    </message>
    <message>
        <source>Differential resistance between the + and − inputs.</source>
        <translation>接在 +/− 兩個輸入之間的差模電阻。</translation>
    </message>
    <message>
        <source>Differential voltage probe</source>
        <translation>差分電壓測試點</translation>
    </message>
    <message>
        <source>Digital logic</source>
        <translation>數位邏輯</translation>
    </message>
    <message>
        <source>Digits</source>
        <translation>位數</translation>
    </message>
    <message>
        <source>Diode</source>
        <translation>二極體</translation>
    </message>
    <message>
        <source>Discard</source>
        <translation>丟棄</translation>
    </message>
    <message>
        <source>Distribute horizontally</source>
        <translation>水平等距</translation>
    </message>
    <message>
        <source>Distribute vertically</source>
        <translation>垂直等距</translation>
    </message>
    <message>
        <source>Dot polarity</source>
        <translation>同名端</translation>
    </message>
    <message>
        <source>Dots on top (in phase)</source>
        <translation>同名端都在上（同相）</translation>
    </message>
    <message>
        <source>Download and Install</source>
        <translation>下載並安裝</translation>
    </message>
    <message>
        <source>Download and Install Again</source>
        <translation>重新下載並安裝</translation>
    </message>
    <message>
        <source>Download failed: %1</source>
        <translation>下載失敗：%1</translation>
    </message>
    <message>
        <source>Downloaded %1</source>
        <translation>已下載 %1</translation>
    </message>
    <message>
        <source>Downloaded %1 / %2</source>
        <translation>已下載 %1 / %2</translation>
    </message>
    <message>
        <source>Downloaded, starting the installer…</source>
        <translation>已下載，正在啟動安裝程式…</translation>
    </message>
    <message>
        <source>Downloading %1; it installs automatically when done…</source>
        <translation>正在下載 %1，完成後會自動安裝…</translation>
    </message>
    <message>
        <source>Downloading %2 from %1 …</source>
        <translation>正在從 %1 下載 %2 …</translation>
    </message>
    <message>
        <source>Downloading, please wait…</source>
        <translation>正在下載，請稍候…</translation>
    </message>
    <message>
        <source>Drag on the plot to zoom, right-click to reset</source>
        <translation>在圖上拖拽可框選放大，右鍵複位</translation>
    </message>
    <message>
        <source>Draw a circle on the sheet (%1)</source>
        <translation>在圖紙上畫一個圓（%1）</translation>
    </message>
    <message>
        <source>Draw a rectangle on the sheet (%1)</source>
        <translation>在圖紙上畫一個矩形框（%1）</translation>
    </message>
    <message>
        <source>Draw a straight line on the sheet (%1)</source>
        <translation>在圖紙上畫一條直線（%1）</translation>
    </message>
    <message>
        <source>Draw wire (%1)</source>
        <translation>繪制導線 (%1)</translation>
    </message>
    <message>
        <source>Drawing and view tools</source>
        <translation>繪圖與檢視工具</translation>
    </message>
    <message>
        <source>Duplicate component id %1, renumbered to %2.</source>
        <translation>元件編號 %1 重複，已改成 %2。</translation>
    </message>
    <message>
        <source>Duty %</source>
        <translation>佔空比 %</translation>
    </message>
    <message>
        <source>Duty cycle of the square wave, 0-100 %</source>
        <translation>方波的佔空比，0-100 %</translation>
    </message>
    <message>
        <source>EARTH (protective)</source>
        <translation>EARTH（保護地）</translation>
    </message>
    <message>
        <source>Edit parameters…</source>
        <translation>編輯參數…</translation>
    </message>
    <message>
        <source>Element currents:</source>
        <translation>元件電流：</translation>
    </message>
    <message>
        <source>Enter N1:N2 or N1:N2:N3</source>
        <translation>請按 N1:N2 或 N1:N2:N3 填寫</translation>
    </message>
    <message>
        <source>Enter a value</source>
        <translation>請輸入數值</translation>
    </message>
    <message>
        <source>Every</source>
        <translation>每隔</translation>
    </message>
    <message>
        <source>Example "%1" loaded. Press %2 to run the simulation.</source>
        <translation>已載入示例「%1」。按 %2 運行模擬。</translation>
    </message>
    <message>
        <source>Example Circuits</source>
        <translation>示例電路</translation>
    </message>
    <message>
        <source>Example is damaged</source>
        <translation>示例損壞</translation>
    </message>
    <message>
        <source>Expand</source>
        <translation>展開</translation>
    </message>
    <message>
        <source>Export CSV</source>
        <translation>導出 CSV</translation>
    </message>
    <message>
        <source>Export Image</source>
        <translation>導出圖片</translation>
    </message>
    <message>
        <source>Export failed</source>
        <translation>導出失敗</translation>
    </message>
    <message>
        <source>Export waveform data</source>
        <translation>導出波形數據</translation>
    </message>
    <message>
        <source>Exported: %1</source>
        <translation>已導出：%1</translation>
    </message>
    <message>
        <source>Fall time</source>
        <translation>下降時間</translation>
    </message>
    <message>
        <source>Fill</source>
        <translation>填充</translation>
    </message>
    <message>
        <source>Fill colour</source>
        <translation>填充顏色</translation>
    </message>
    <message>
        <source>Filled</source>
        <translation>填充</translation>
    </message>
    <message>
        <source>Filter parts by category</source>
        <translation>按類別篩選元件</translation>
    </message>
    <message>
        <source>Finished: HTTP %1, %2 bytes received, error %3 (%4)</source>
        <translation>結束：HTTP %1，已收 %2 字節，錯誤 %3（%4）</translation>
    </message>
    <message>
        <source>Fit to Sheet</source>
        <translation>適應圖紙</translation>
    </message>
    <message>
        <source>Fit to Sheet (%1)</source>
        <translation>適應圖紙（%1）</translation>
    </message>
    <message>
        <source>Fit to Window</source>
        <translation>適應窗口</translation>
    </message>
    <message>
        <source>Fit to Window (%1)</source>
        <translation>適應窗口（%1）</translation>
    </message>
    <message>
        <source>Fit to sheet</source>
        <translation>適應圖紙</translation>
    </message>
    <message>
        <source>Flip horizontally</source>
        <translation>水平翻轉</translation>
    </message>
    <message>
        <source>Flip vertically</source>
        <translation>垂直翻轉</translation>
    </message>
    <message>
        <source>Follow System</source>
        <translation>跟隨系統</translation>
    </message>
    <message>
        <source>Font</source>
        <translation>字型</translation>
    </message>
    <message>
        <source>Forward drop Vf</source>
        <translation>正向壓降 Vf</translation>
    </message>
    <message>
        <source>Fourier</source>
        <translation>傅立葉</translation>
    </message>
    <message>
        <source>Fourier analysis</source>
        <translation>傅立葉分析</translation>
    </message>
    <message>
        <source>Fourier analysis done: %1 samples, %2 segment(s), step %3, resolution %4 (%5 window, DC removed)</source>
        <translation>傅立葉分析完成：%1 個取樣點，%2 段，步長 %3，解析度 %4（%5 窗，已去直流）</translation>
    </message>
    <message>
        <source>Fourier analysis produced no spectrum; check the stop time and step.</source>
        <translation>傅立葉分析沒有得到頻譜，請檢查停止時間和步長。</translation>
    </message>
    <message>
        <source>Frequency</source>
        <translation>頻率</translation>
    </message>
    <message>
        <source>Frequency (%1)</source>
        <translation>頻率 (%1)</translation>
    </message>
    <message>
        <source>Frequency (Hz)</source>
        <translation>頻率 (Hz)</translation>
    </message>
    <message>
        <source>GND (main)</source>
        <translation>GND（主地）</translation>
    </message>
    <message>
        <source>Gain</source>
        <translation>增益</translation>
    </message>
    <message>
        <source>Gain-bandwidth (Hz)</source>
        <translation>增益帶寬積 (Hz)</translation>
    </message>
    <message>
        <source>Gain-bandwidth product. The dominant pole sits at GBW / A0;
0 means no bandwidth limit (ideal).</source>
        <translation>增益帶寬積。主極點位於 GBW / A0；填 0 表示不限帶寬（理想）。</translation>
    </message>
    <message>
        <source>Giving up on %1: received %2 bytes in %3 ms</source>
        <translation>放棄當前地址（%1）：已收 %2 字節，用時 %3 ms</translation>
    </message>
    <message>
        <source>Got it</source>
        <translation>知道了</translation>
    </message>
    <message>
        <source>Grid size</source>
        <translation>網格大小</translation>
    </message>
    <message>
        <source>Ground</source>
        <translation>接地</translation>
    </message>
    <message>
        <source>Ground type</source>
        <translation>接地種類</translation>
    </message>
    <message>
        <source>Ground: left-click to place, right-click to cancel</source>
        <translation>接地：左鍵按一下放置，右鍵按一下取消</translation>
    </message>
    <message>
        <source>Hamming</source>
        <translation>漢明窗</translation>
    </message>
    <message>
        <source>Hann</source>
        <translation>漢寧窗</translation>
    </message>
    <message>
        <source>Hex</source>
        <translation>十六進制</translation>
    </message>
    <message>
        <source>Hide panel</source>
        <translation>隱藏面板</translation>
    </message>
    <message>
        <source>High level (V)</source>
        <translation>高位準 (V)</translation>
    </message>
    <message>
        <source>High level must be greater than 0</source>
        <translation>高位準必須大於 0</translation>
    </message>
    <message>
        <source>IGBT</source>
        <translation>IGBT</translation>
    </message>
    <message>
        <source>Inductance must not be negative</source>
        <translation>電感不能為負</translation>
    </message>
    <message>
        <source>Inductor</source>
        <translation>電感</translation>
    </message>
    <message>
        <source>Initial value</source>
        <translation>初始值</translation>
    </message>
    <message>
        <source>Input bias current (A)</source>
        <translation>輸入偏置電流 (A)</translation>
    </message>
    <message>
        <source>Input offset (V)</source>
        <translation>輸入失調 (V)</translation>
    </message>
    <message>
        <source>Input offset voltage: shifts the +/− input difference.</source>
        <translation>輸入失調電壓：等效成 +/− 輸入之間的固定偏差。</translation>
    </message>
    <message>
        <source>Input resistance (Ω)</source>
        <translation>輸入電阻 (Ω)</translation>
    </message>
    <message>
        <source>Insert a text box on the sheet (%1)</source>
        <translation>在圖紙上插入一個文本框（%1）</translation>
    </message>
    <message>
        <source>Install did not finish (exit code %1). Installer kept at: %2%3</source>
        <translation>安裝未完成（退出碼 %1）。安裝包保留在：%2%3</translation>
    </message>
    <message>
        <source>Install finished and the installer was removed. Restart the application to use the new version.</source>
        <translation>安裝完成，安裝包已刪除。重新啟動程式即可用新版本。</translation>
    </message>
    <message>
        <source>Installed</source>
        <translation>安裝版</translation>
    </message>
    <message>
        <source>Installer downloaded: %1</source>
        <translation>安裝包已下載：%1</translation>
    </message>
    <message>
        <source>Installing, confirm in the authorization window…</source>
        <translation>正在安裝，請在授權窗口裡確認…</translation>
    </message>
    <message>
        <source>JSON parse error: %1</source>
        <translation>JSON 解析錯誤：%1</translation>
    </message>
    <message>
        <source>LED</source>
        <translation>發光二極體</translation>
    </message>
    <message>
        <source>Landscape</source>
        <translation>橫向</translation>
    </message>
    <message>
        <source>Language</source>
        <translation>語言</translation>
    </message>
    <message>
        <source>Later</source>
        <translation>稍後</translation>
    </message>
    <message>
        <source>Library</source>
        <translation>元件庫</translation>
    </message>
    <message>
        <source>Light</source>
        <translation>淺色</translation>
    </message>
    <message>
        <source>Line</source>
        <translation>直線</translation>
    </message>
    <message>
        <source>Line: click to set the start, click again to finish, hold Shift for horizontal or vertical, right-click to cancel</source>
        <translation>直線：點一下定起點，再點一下完成，按住 Shift 只走橫或豎，右鍵取消</translation>
    </message>
    <message>
        <source>Live Scope</source>
        <translation>動態示波器</translation>
    </message>
    <message>
        <source>Live Scope — Circuit Master</source>
        <translation>實時示波器 — 電路模擬大師</translation>
    </message>
    <message>
        <source>Live scope started: it keeps simulating; switch back to Static Waveforms or close the panel to stop.</source>
        <translation>動態示波器已啟動：連續模擬，切回靜態波形或關閉面板即停止。</translation>
    </message>
    <message>
        <source>Live simulation starting…</source>
        <translation>實時模擬啟動…</translation>
    </message>
    <message>
        <source>Live simulation stopped: %1</source>
        <translation>實時模擬中止：%1</translation>
    </message>
    <message>
        <source>Location:</source>
        <translation>位置：</translation>
    </message>
    <message>
        <source>Logic gate</source>
        <translation>邏輯門</translation>
    </message>
    <message>
        <source>Magnitude (dB)</source>
        <translation>幅值 (dB)</translation>
    </message>
    <message>
        <source>Main toolbar</source>
        <translation>主工具欄</translation>
    </message>
    <message>
        <source>Max Step</source>
        <translation>最大步長</translation>
    </message>
    <message>
        <source>Maximize</source>
        <translation>最大化</translation>
    </message>
    <message>
        <source>Measurement</source>
        <translation>測量</translation>
    </message>
    <message>
        <source>Measurement probe</source>
        <translation>測量探針</translation>
    </message>
    <message>
        <source>Minimize</source>
        <translation>最小化</translation>
    </message>
    <message>
        <source>Mirror %1</source>
        <translation>地址 %1</translation>
    </message>
    <message>
        <source>Modulation index</source>
        <translation>調變指數</translation>
    </message>
    <message>
        <source>Multimeter</source>
        <translation>三用電表</translation>
    </message>
    <message>
        <source>Multimeter readings:</source>
        <translation>三用電表讀數：</translation>
    </message>
    <message>
        <source>N-MOSFET</source>
        <translation>N 溝道 MOS</translation>
    </message>
    <message>
        <source>N-channel MOSFET</source>
        <translation>N 溝道 MOS</translation>
    </message>
    <message>
        <source>NOT gate</source>
        <translation>非門</translation>
    </message>
    <message>
        <source>NPN transistor</source>
        <translation>NPN 電晶體</translation>
    </message>
    <message>
        <source>Name:</source>
        <translation>名稱：</translation>
    </message>
    <message>
        <source>Net label</source>
        <translation>網路標簽</translation>
    </message>
    <message>
        <source>Net label: left-click to place, right-click to cancel</source>
        <translation>網路標簽：左鍵按一下放置，右鍵按一下取消</translation>
    </message>
    <message>
        <source>Net labels with the same name are merged into one net, so no wire is needed.</source>
        <translation>同名的網路標簽在網表裡並成一個網路 —— 不用拉線也能把兩處連起來。</translation>
    </message>
    <message>
        <source>Net name</source>
        <translation>網路名</translation>
    </message>
    <message>
        <source>New Tab</source>
        <translation>新建標簽頁</translation>
    </message>
    <message>
        <source>New blank circuit (new tab).</source>
        <translation>已新建空白電路（新標簽頁）。</translation>
    </message>
    <message>
        <source>New blank circuit: drop parts from the library on the left, or load an example from Simulate → Example Circuits.</source>
        <translation>已新建空白電路：可從左側元件庫放置元件，或通過「模擬 → 示例電路」載入示例。</translation>
    </message>
    <message>
        <source>New version available</source>
        <translation>發現新版本</translation>
    </message>
    <message>
        <source>Newton iteration did not converge in 500 steps; check the loops with diodes or switches.</source>
        <translation>牛頓迭代 500 次仍未收斂，請檢查二極體/開關所在回路。</translation>
    </message>
    <message>
        <source>Next Tab</source>
        <translation>下一個標簽頁</translation>
    </message>
    <message>
        <source>Next page</source>
        <translation>下一頁</translation>
    </message>
    <message>
        <source>No GND in the circuit; %1 is used as the reference node (0 V).</source>
        <translation>電路裡沒有 GND，已把 %1 當作參考節點（0 V）。</translation>
    </message>
    <message>
        <source>No GND in the circuit; the negative terminal of multimeter %1 is used as the reference (0 V).</source>
        <translation>電路裡沒有 GND，已把三用電表 %1 的負端當作參考節點（0 V）。</translation>
    </message>
    <message>
        <source>No package matches this system; download it manually from the release page: %1</source>
        <translation>沒有找到適合當前系統的安裝包，可到發布頁手動下載：%1</translation>
    </message>
    <message>
        <source>No test points in the circuit, the waveform is empty.
Add a voltage (TP) or current (IP) test point and run again.</source>
        <translation>電路中沒有測試點，波形為空。
放置電壓測試點（TP）或電流測試點（IP）後再運行。</translation>
    </message>
    <message>
        <source>No test points, the waveform is empty.</source>
        <translation>沒有測試點，波形為空。</translation>
    </message>
    <message>
        <source>No update manifest URL available</source>
        <translation>沒有可用的更新清單地址</translation>
    </message>
    <message>
        <source>Node %1</source>
        <translation>節點 %1</translation>
    </message>
    <message>
        <source>Node %1 (%2)</source>
        <translation>節點 %1 (%2)</translation>
    </message>
    <message>
        <source>Node voltages exceed a sane range (&gt;1 GV); check the circuit wiring.</source>
        <translation>節點電壓超出合理範圍（&gt;1 GV），請檢查電路連接。</translation>
    </message>
    <message>
        <source>Node voltages:</source>
        <translation>節點電壓：</translation>
    </message>
    <message>
        <source>Nodes %1, branch unknowns %2, components %3</source>
        <translation>節點數 %1，支路未知量 %2，元件 %3</translation>
    </message>
    <message>
        <source>Noise</source>
        <translation>雜訊</translation>
    </message>
    <message>
        <source>Non-polarized capacitor</source>
        <translation>無極性電容</translation>
    </message>
    <message>
        <source>Normally closed</source>
        <translation>常閉</translation>
    </message>
    <message>
        <source>Normally closed (conducts while released)</source>
        <translation>常閉（鬆開時接通）</translation>
    </message>
    <message>
        <source>Normally open</source>
        <translation>常開</translation>
    </message>
    <message>
        <source>Not a Circuit Master circuit file.</source>
        <translation>不是電路模擬大師的電路檔案。</translation>
    </message>
    <message>
        <source>Not saved to a file yet</source>
        <translation>尚未儲存到檔案</translation>
    </message>
    <message>
        <source>Note: limited by the point cap, the step is still coarser than the circuit dynamics, so switching waveforms will be distorted. Consider a stop time below %1.</source>
        <translation>注意：受點數上限限制，當前步長仍比電路動態粗，開關波形會失真。建議把停止時間縮短到 %1 以內。</translation>
    </message>
    <message>
        <source>Nothing to plot
Place a voltage (TP) or current (IP) test point and run again</source>
        <translation>沒有可顯示的波形
請在原理圖中放置電壓測試點（TP）或電流測試點（IP）後重新運行</translation>
    </message>
    <message>
        <source>OB2362 controller</source>
        <translation>OB2362 控制器</translation>
    </message>
    <message>
        <source>OK</source>
        <translation>確定</translation>
    </message>
    <message>
        <source>OR gate</source>
        <translation>或門</translation>
    </message>
    <message>
        <source>Off resistance (Ω)</source>
        <translation>斷開電阻 (Ω)</translation>
    </message>
    <message>
        <source>Off resistance must be greater than the on resistance</source>
        <translation>斷開電阻必須大於導通電阻</translation>
    </message>
    <message>
        <source>Offset</source>
        <translation>偏置</translation>
    </message>
    <message>
        <source>On resistance (Ω)</source>
        <translation>導通電阻 (Ω)</translation>
    </message>
    <message>
        <source>On-state drop Vf</source>
        <translation>導通壓降 Vf</translation>
    </message>
    <message>
        <source>Op-amp</source>
        <translation>運算放大器</translation>
    </message>
    <message>
        <source>Open</source>
        <translation>斷開</translation>
    </message>
    <message>
        <source>Open Circuit</source>
        <translation>打開電路</translation>
    </message>
    <message>
        <source>Open Containing Folder</source>
        <translation>打開所在檔案夾</translation>
    </message>
    <message>
        <source>Open File</source>
        <translation>打開檔案</translation>
    </message>
    <message>
        <source>Open failed</source>
        <translation>打開失敗</translation>
    </message>
    <message>
        <source>Open-loop gain</source>
        <translation>開環增益</translation>
    </message>
    <message>
        <source>Opened: %1 (%2 components)</source>
        <translation>已打開：%1（%2 個元件）</translation>
    </message>
    <message>
        <source>Operating point</source>
        <translation>工作點</translation>
    </message>
    <message>
        <source>Operating point analysis: steady-state values.</source>
        <translation>工作點分析：結果為穩態值。</translation>
    </message>
    <message>
        <source>Optocoupler</source>
        <translation>光耦</translation>
    </message>
    <message>
        <source>Orientation</source>
        <translation>方向</translation>
    </message>
    <message>
        <source>Orientation:</source>
        <translation>方向：</translation>
    </message>
    <message>
        <source>Output file:</source>
        <translation>輸出檔案：</translation>
    </message>
    <message>
        <source>Output high level. Low level is fixed at 0 V; input threshold is half of it (5% hysteresis).</source>
        <translation>輸出的高位準。低位準固定 0 V，輸入閾值取它的一半（帶 5% 回差）。</translation>
    </message>
    <message>
        <source>Output resistance (Ω)</source>
        <translation>輸出電阻 (Ω)</translation>
    </message>
    <message>
        <source>Output swing high (V)</source>
        <translation>輸出上限 (V)</translation>
    </message>
    <message>
        <source>Output swing low (V)</source>
        <translation>輸出下限 (V)</translation>
    </message>
    <message>
        <source>P-MOSFET</source>
        <translation>P 溝道 MOS</translation>
    </message>
    <message>
        <source>P-channel MOSFET</source>
        <translation>P 溝道 MOS</translation>
    </message>
    <message>
        <source>PDF document</source>
        <translation>PDF 檔案</translation>
    </message>
    <message>
        <source>PDF document (*.pdf)</source>
        <translation>PDF 文檔 (*.pdf)</translation>
    </message>
    <message>
        <source>PGND (power)</source>
        <translation>PGND（功率地）</translation>
    </message>
    <message>
        <source>PNG image (*.png)</source>
        <translation>PNG 圖片 (*.png)</translation>
    </message>
    <message>
        <source>PNG images (*.png)</source>
        <translation>PNG 圖片 (*.png)</translation>
    </message>
    <message>
        <source>PNP transistor</source>
        <translation>PNP 電晶體</translation>
    </message>
    <message>
        <source>Page %1 / %2</source>
        <translation>第 %1 / %2 頁</translation>
    </message>
    <message>
        <source>Page Set&amp;up…</source>
        <translation>頁面設定(&amp;U)…</translation>
    </message>
    <message>
        <source>Page Setup</source>
        <translation>頁面設定</translation>
    </message>
    <message>
        <source>Page Setup…</source>
        <translation>頁面設定…</translation>
    </message>
    <message>
        <source>Page: %1</source>
        <translation>圖紙：%1</translation>
    </message>
    <message>
        <source>Paper size</source>
        <translation>紙張大小</translation>
    </message>
    <message>
        <source>Paper size and orientation for this sheet</source>
        <translation>設定這張圖紙的紙張大小與方向</translation>
    </message>
    <message>
        <source>Paper:</source>
        <translation>紙張：</translation>
    </message>
    <message>
        <source>Paste</source>
        <translation>粘貼</translation>
    </message>
    <message>
        <source>Pause</source>
        <translation>暫停</translation>
    </message>
    <message>
        <source>Period</source>
        <translation>周期</translation>
    </message>
    <message>
        <source>Phase °</source>
        <translation>相位 °</translation>
    </message>
    <message>
        <source>Pin %2 of %1 is floating, not connected to anything.</source>
        <translation>%1 的引腳 %2 懸空，未與任何元件相連。</translation>
    </message>
    <message>
        <source>Place a ground (%1)</source>
        <translation>放置接地 (%1)</translation>
    </message>
    <message>
        <source>Place a net label (%1)</source>
        <translation>放置網路標簽 (%1)</translation>
    </message>
    <message>
        <source>Place some parts and wire them up first.</source>
        <translation>請先放置元件並連接電路。</translation>
    </message>
    <message>
        <source>Point size (4 to 200)</source>
        <translation>字號（4 ~ 200）</translation>
    </message>
    <message>
        <source>Points</source>
        <translation>點數</translation>
    </message>
    <message>
        <source>Polarized capacitor</source>
        <translation>有極性電容</translation>
    </message>
    <message>
        <source>Portable</source>
        <translation>便攜版</translation>
    </message>
    <message>
        <source>Portable package downloaded to %1; unzip it over the original folder</source>
        <translation>便攜包已下載到 %1，解壓後覆蓋原目錄即可</translation>
    </message>
    <message>
        <source>Portrait</source>
        <translation>縱向</translation>
    </message>
    <message>
        <source>Potentiometer</source>
        <translation>電位器</translation>
    </message>
    <message>
        <source>Power pins</source>
        <translation>電源引腳</translation>
    </message>
    <message>
        <source>Previous Tab</source>
        <translation>上一個標簽頁</translation>
    </message>
    <message>
        <source>Previous page</source>
        <translation>上一頁</translation>
    </message>
    <message>
        <source>Primary + auxiliary + secondary</source>
        <translation>初級 + 輔助 + 次級</translation>
    </message>
    <message>
        <source>Primary inductance L1</source>
        <translation>初級電感 L1</translation>
    </message>
    <message>
        <source>Print</source>
        <translation>列印</translation>
    </message>
    <message>
        <source>Print this sheet</source>
        <translation>列印這張圖紙</translation>
    </message>
    <message>
        <source>Print to file</source>
        <translation>列印到檔案</translation>
    </message>
    <message>
        <source>Print to file (PDF)</source>
        <translation>列印到檔案（PDF）</translation>
    </message>
    <message>
        <source>Printed to: %1</source>
        <translation>已列印到：%1</translation>
    </message>
    <message>
        <source>Printer</source>
        <translation>列印機</translation>
    </message>
    <message>
        <source>Probe I(dc): %1</source>
        <translation>I(直流): %1</translation>
    </message>
    <message>
        <source>Probe I(pp): %1</source>
        <translation>I(峰-峰): %1</translation>
    </message>
    <message>
        <source>Probe I(rms): %1</source>
        <translation>I(有效值): %1</translation>
    </message>
    <message>
        <source>Probe V(dc): %1</source>
        <translation>V(直流): %1</translation>
    </message>
    <message>
        <source>Probe V(pp): %1</source>
        <translation>V(峰-峰): %1</translation>
    </message>
    <message>
        <source>Probe V(rms): %1</source>
        <translation>V(有效值): %1</translation>
    </message>
    <message>
        <source>Probe f: %1</source>
        <translation>頻率: %1</translation>
    </message>
    <message>
        <source>Properties</source>
        <translation>屬性</translation>
    </message>
    <message>
        <source>Published %1. %2</source>
        <translation>發布於 %1。%2</translation>
    </message>
    <message>
        <source>Pulse current source</source>
        <translation>脈衝電流源</translation>
    </message>
    <message>
        <source>Pulse value</source>
        <translation>脈衝值</translation>
    </message>
    <message>
        <source>Pulse voltage source</source>
        <translation>脈衝電壓源</translation>
    </message>
    <message>
        <source>Pulse width</source>
        <translation>脈寬</translation>
    </message>
    <message>
        <source>Push button</source>
        <translation>按鈕開關</translation>
    </message>
    <message>
        <source>Quick Start</source>
        <translation>快速上手</translation>
    </message>
    <message>
        <source>RMS</source>
        <translation>有效值 (RMS)</translation>
    </message>
    <message>
        <source>Range</source>
        <translation>檔位</translation>
    </message>
    <message>
        <source>Rated voltage (V)</source>
        <translation>額定電壓 (V)</translation>
    </message>
    <message>
        <source>Rated voltage must be greater than 0</source>
        <translation>額定電壓必須大於 0</translation>
    </message>
    <message>
        <source>Rated voltage: the capacitor breaks down when the voltage across it exceeds this</source>
        <translation>額定電壓：端電壓超過它就擊穿</translation>
    </message>
    <message>
        <source>Re-pick the scale from the current waveform (use after setting Volt/div manually)</source>
        <translation>按當前波形重新自動選量程（手動改過「電壓/格」之後用它恢復自動）</translation>
    </message>
    <message>
        <source>Recover unsaved work?</source>
        <translation>恢復上次未儲存的電路？</translation>
    </message>
    <message>
        <source>Recovered %1 circuit(s).</source>
        <translation>已恢復 %1 份電路。</translation>
    </message>
    <message>
        <source>Recovered circuit</source>
        <translation>恢復的電路</translation>
    </message>
    <message>
        <source>Recovered files discarded.</source>
        <translation>已丟棄恢復的檔案。</translation>
    </message>
    <message>
        <source>Rectangle</source>
        <translation>矩形框</translation>
    </message>
    <message>
        <source>Rectangle: click to set the first corner, click again to finish, hold Shift for a square, right-click to cancel</source>
        <translation>矩形框：點一下定第一個角，再點一下完成，按住 Shift 畫正方形，右鍵取消</translation>
    </message>
    <message>
        <source>Rectangular</source>
        <translation>矩形窗</translation>
    </message>
    <message>
        <source>Redo</source>
        <translation>重做</translation>
    </message>
    <message>
        <source>Reference Vref</source>
        <translation>基準電壓 Vref</translation>
    </message>
    <message>
        <source>Relay</source>
        <translation>繼電器</translation>
    </message>
    <message>
        <source>Relay 1 NC</source>
        <translation>繼電器（一常閉）</translation>
    </message>
    <message>
        <source>Relay 1 NO</source>
        <translation>繼電器（一常開）</translation>
    </message>
    <message>
        <source>Relay 1 NO + 1 NC</source>
        <translation>繼電器（一對常開常閉）</translation>
    </message>
    <message>
        <source>Relay 2 NC</source>
        <translation>繼電器（兩個常閉）</translation>
    </message>
    <message>
        <source>Relay 2 NO</source>
        <translation>繼電器（兩個常開）</translation>
    </message>
    <message>
        <source>Relay 2 NO + 2 NC</source>
        <translation>繼電器（兩對常開常閉）</translation>
    </message>
    <message>
        <source>Request timed out</source>
        <translation>請求超時</translation>
    </message>
    <message>
        <source>Reset label positions</source>
        <translation>還原標簽位置</translation>
    </message>
    <message>
        <source>Resistance</source>
        <translation>電阻檔</translation>
    </message>
    <message>
        <source>Resistance between the switch terminals when it is closed</source>
        <translation>開關閉合時兩端之間的電阻</translation>
    </message>
    <message>
        <source>Resistance between the switch terminals when it is open</source>
        <translation>開關斷開時兩端之間的電阻</translation>
    </message>
    <message>
        <source>Resistance must be greater than 0</source>
        <translation>電阻必須大於 0</translation>
    </message>
    <message>
        <source>Resistor</source>
        <translation>電阻</translation>
    </message>
    <message>
        <source>Restore</source>
        <translation>還原</translation>
    </message>
    <message>
        <source>Restore Defaults</source>
        <translation>恢復預設</translation>
    </message>
    <message>
        <source>Resume</source>
        <translation>繼續</translation>
    </message>
    <message>
        <source>Retrying with another mirror (%1/%2)…</source>
        <translation>換個地址重試（%1/%2）…</translation>
    </message>
    <message>
        <source>Right align</source>
        <translation>右對齊</translation>
    </message>
    <message>
        <source>Rise time</source>
        <translation>上升時間</translation>
    </message>
    <message>
        <source>Rotate 90°</source>
        <translation>旋轉 90°</translation>
    </message>
    <message>
        <source>Run Again</source>
        <translation>重新模擬</translation>
    </message>
    <message>
        <source>Run Simulation</source>
        <translation>運行模擬</translation>
    </message>
    <message>
        <source>Run Simulation (%1)</source>
        <translation>運行模擬（%1）</translation>
    </message>
    <message>
        <source>Run Simulation (F5)</source>
        <translation>運行模擬（F5）</translation>
    </message>
    <message>
        <source>SPDT switch</source>
        <translation>單刀雙擲開關</translation>
    </message>
    <message>
        <source>Saturation Vce(sat)</source>
        <translation>飽和壓降 Vce(sat)</translation>
    </message>
    <message>
        <source>Save</source>
        <translation>儲存</translation>
    </message>
    <message>
        <source>Save &amp;As…</source>
        <translation>另存為(&amp;A)…</translation>
    </message>
    <message>
        <source>Save Changes</source>
        <translation>儲存更改</translation>
    </message>
    <message>
        <source>Save Circuit</source>
        <translation>儲存電路</translation>
    </message>
    <message>
        <source>Save failed</source>
        <translation>儲存失敗</translation>
    </message>
    <message>
        <source>Saved to %1</source>
        <translation>已儲存到 %1</translation>
    </message>
    <message>
        <source>Saved: %1</source>
        <translation>已儲存：%1</translation>
    </message>
    <message>
        <source>Saving</source>
        <translation>儲存</translation>
    </message>
    <message>
        <source>Sawtooth</source>
        <translation>鋸齒波</translation>
    </message>
    <message>
        <source>Scale:</source>
        <translation>比例：</translation>
    </message>
    <message>
        <source>Search parts…</source>
        <translation>搜尋元件…</translation>
    </message>
    <message>
        <source>Secondary dot at bottom (inverted)</source>
        <translation>次級同名端在下（反相）</translation>
    </message>
    <message>
        <source>Segments</source>
        <translation>段數</translation>
    </message>
    <message>
        <source>Select</source>
        <translation>選擇</translation>
    </message>
    <message>
        <source>Select All</source>
        <translation>全選</translation>
    </message>
    <message>
        <source>Select a part on the schematic
to edit its parameters</source>
        <translation>在原理圖中選擇一個元件
以編輯其參數</translation>
    </message>
    <message>
        <source>Select mode: drag to move, double-click to edit, click a pin to draw a wire, %1 to rotate</source>
        <translation>選擇模式：拖動元件移動，雙擊元件編輯參數，點引腳直接連線，%1 旋轉</translation>
    </message>
    <message>
        <source>Select mode: drag to move, double-click to edit, click a pin to draw a wire, Space to rotate</source>
        <translation>選擇模式：拖動元件移動，雙擊元件編輯參數，點引腳直接連線，空格鍵旋轉</translation>
    </message>
    <message>
        <source>Select/move parts (%1)</source>
        <translation>選擇/移動元件 (%1)</translation>
    </message>
    <message>
        <source>Semiconductors</source>
        <translation>半導體</translation>
    </message>
    <message>
        <source>Sent to printer: %1</source>
        <translation>已發送到列印機：%1</translation>
    </message>
    <message>
        <source>Series resistance at the output; the output sags under load.</source>
        <translation>輸出端的等效串聯電阻，帶載時輸出電壓會掉。</translation>
    </message>
    <message>
        <source>Settings</source>
        <translation>設定</translation>
    </message>
    <message>
        <source>Settings…</source>
        <translation>設定…</translation>
    </message>
    <message>
        <source>Shape</source>
        <translation>圖形</translation>
    </message>
    <message>
        <source>Shortcut</source>
        <translation>快捷鍵</translation>
    </message>
    <message>
        <source>Shortcuts</source>
        <translation>快捷鍵</translation>
    </message>
    <message>
        <source>Show Grid</source>
        <translation>顯示網格</translation>
    </message>
    <message>
        <source>Signal frequency; for noise it is the sample update rate</source>
        <translation>訊號頻率；雜訊模式下為取樣更新率</translation>
    </message>
    <message>
        <source>Signal generator</source>
        <translation>訊號發生器</translation>
    </message>
    <message>
        <source>Signals</source>
        <translation>訊號</translation>
    </message>
    <message>
        <source>Simulation failed</source>
        <translation>模擬失敗</translation>
    </message>
    <message>
        <source>Simulation is running, but the circuit has no test points so the waveform is empty. Place a TP / IP to see curves.</source>
        <translation>模擬運行中，但電路沒有測試點，波形為空。放置 TP / IP 後可看到曲線。</translation>
    </message>
    <message>
        <source>Simulation running: click Waveform Monitor to see the traces, Stop Simulation to end.</source>
        <translation>模擬運行中：點「波形監控」查看波形，點「停止模擬」結束。</translation>
    </message>
    <message>
        <source>Sine</source>
        <translation>正弦</translation>
    </message>
    <message>
        <source>Single winding</source>
        <translation>單繞組</translation>
    </message>
    <message>
        <source>Singular linear system (tiny pivot at row %1)</source>
        <translation>線性方程組奇異（第 %1 行主元過小）</translation>
    </message>
    <message>
        <source>Size</source>
        <translation>字號</translation>
    </message>
    <message>
        <source>Size must be between 4 and 200</source>
        <translation>字號要在 4 ~ 200 之間</translation>
    </message>
    <message>
        <source>Slew rate (V/µs)</source>
        <translation>壓擺率 (V/µs)</translation>
    </message>
    <message>
        <source>Snap Wires to Grid</source>
        <translation>導線對齊網格</translation>
    </message>
    <message>
        <source>Snap wire corners to the grid, fixing offsets left by older paste</source>
        <translation>把導線的拐點吸到網格上，修老版本粘貼留下的歪線</translation>
    </message>
    <message>
        <source>Sources</source>
        <translation>電源</translation>
    </message>
    <message>
        <source>Space</source>
        <translation>空格</translation>
    </message>
    <message>
        <source>Square</source>
        <translation>方波</translation>
    </message>
    <message>
        <source>Start</source>
        <translation>起始</translation>
    </message>
    <message>
        <source>Static Waveforms</source>
        <translation>靜態波形</translation>
    </message>
    <message>
        <source>Stop</source>
        <translation>終止</translation>
    </message>
    <message>
        <source>Stop Simulation</source>
        <translation>停止模擬</translation>
    </message>
    <message>
        <source>Stop Time</source>
        <translation>停止時間</translation>
    </message>
    <message>
        <source>Stop the running live scope</source>
        <translation>停止正在運行的動態示波器</translation>
    </message>
    <message>
        <source>Stroke colour</source>
        <translation>描邊顏色</translation>
    </message>
    <message>
        <source>Stroke width, in canvas units (0.5 to 20)</source>
        <translation>描邊寬度，畫布單位（0.5 ~ 20）</translation>
    </message>
    <message>
        <source>Switch</source>
        <translation>開關</translation>
    </message>
    <message>
        <source>Switch %1 %2</source>
        <translation>開關 %1 %2</translation>
    </message>
    <message>
        <source>Switch %1 position %2</source>
        <translation>開關 %1 位置 %2</translation>
    </message>
    <message>
        <source>Switch closed</source>
        <translation>開關閉合</translation>
    </message>
    <message>
        <source>Switch in position 1</source>
        <translation>開關處於位置 1</translation>
    </message>
    <message>
        <source>Switches</source>
        <translation>開關</translation>
    </message>
    <message>
        <source>TL431 reference</source>
        <translation>TL431 基準</translation>
    </message>
    <message>
        <source>Text</source>
        <translation>文字</translation>
    </message>
    <message>
        <source>Text Box</source>
        <translation>文本框</translation>
    </message>
    <message>
        <source>Text box</source>
        <translation>文本框</translation>
    </message>
    <message>
        <source>Text box: move the mouse to position it, left-click to place, right-click to cancel</source>
        <translation>文本框：移動滑鼠定位，左鍵放下，右鍵取消</translation>
    </message>
    <message>
        <source>Text colour</source>
        <translation>文字顏色</translation>
    </message>
    <message>
        <source>That file is already open in a tab: %1</source>
        <translation>該檔案已經在標簽頁裡：%1</translation>
    </message>
    <message>
        <source>The application did not exit cleanly last time; %1 unsaved circuit(s) were recovered.

%2

Restore them?</source>
        <translation>上次程式沒有正常退出，恢復了 %1 份未儲存的電路。

%2

要恢復嗎？</translation>
    </message>
    <message>
        <source>The circuit has no main ground symbol (GND). Place a GND and connect it, otherwise the reference node is undefined (AGND/DGND/PGND/EARTH do not count; a multimeter's negative terminal works as a reference too).</source>
        <translation>電路中沒有主接地符號（GND）。請放置 GND 並連接到電路，否則無法確定參考節點（AGND/DGND/PGND/EARTH 不算參考地；有三用電表時也可以拿它的負端當參考）。</translation>
    </message>
    <message>
        <source>The circuit has no solvable nodes.</source>
        <translation>電路中沒有可求解的節點。</translation>
    </message>
    <message>
        <source>The circuit has no solvable nodes. Place parts and wire them together.</source>
        <translation>電路中沒有可求解的節點。請放置元件並用導線連接。</translation>
    </message>
    <message>
        <source>The downloaded file did not match its checksum, trying another mirror (%1/%2)…</source>
        <translation>下載的檔案校驗對不上，換一個鏡像重試（%1/%2）…</translation>
    </message>
    <message>
        <source>The example has no components.</source>
        <translation>示例中沒有元件。</translation>
    </message>
    <message>
        <source>The installer has started; the package is cleaned up automatically once you finish</source>
        <translation>安裝程式已啟動，按提示完成後會自動清理安裝包</translation>
    </message>
    <message>
        <source>The interface language applies after a restart.</source>
        <translation>界面語言在重啟後生效。</translation>
    </message>
    <message>
        <source>The interface language has been changed. Restart the application to apply it.</source>
        <translation>界面語言已修改，重啟程式後生效。</translation>
    </message>
    <message>
        <source>The manifest has no download URL</source>
        <translation>清單裡沒有下載地址</translation>
    </message>
    <message>
        <source>The manifest has no usable version field</source>
        <translation>更新清單裡沒有可用的 version 字段</translation>
    </message>
    <message>
        <source>The net name cannot be empty</source>
        <translation>網路名不能為空</translation>
    </message>
    <message>
        <source>The recovery record has no id.</source>
        <translation>恢復記錄缺少 id。</translation>
    </message>
    <message>
        <source>The solution contains non-finite values; the circuit may be diverging.</source>
        <translation>求解結果出現非有限數值，電路可能發散。</translation>
    </message>
    <message>
        <source>The turns ratio must be positive</source>
        <translation>匝數比必須是正數</translation>
    </message>
    <message>
        <source>The waveform monitor needs a GND symbol. This circuit has none, so only multimeter readings are available.</source>
        <translation>波形監控需要有接地符號（GND）。當前電路沒有 GND，只能看三用電表讀數。</translation>
    </message>
    <message>
        <source>Theme</source>
        <translation>主題</translation>
    </message>
    <message>
        <source>There is nothing on the schematic to export.</source>
        <translation>原理圖裡沒有可導出的內容。</translation>
    </message>
    <message>
        <source>This mirror is too slow, switching</source>
        <translation>這個地址太慢，換一個</translation>
    </message>
    <message>
        <source>This mirror sent no data, switching</source>
        <translation>這個地址一直沒有數據，換一個</translation>
    </message>
    <message>
        <source>This parameter is unitless; enter a plain number</source>
        <translation>該參數沒有單位，請直接輸入數位</translation>
    </message>
    <message>
        <source>This release has no manifest</source>
        <translation>該 Release 沒有更新清單</translation>
    </message>
    <message>
        <source>Threshold Vth</source>
        <translation>開啟電壓 Vth</translation>
    </message>
    <message>
        <source>Time (%1)</source>
        <translation>時間 (%1)</translation>
    </message>
    <message>
        <source>Time/div</source>
        <translation>時間/格</translation>
    </message>
    <message>
        <source>Tip: %1 is an AC range and needs one full period (%2 Hz → %3) before it reads; the current stop time %4 is too short, readings will show dashes.</source>
        <translation>提示：%1 是交流檔，需要一個完整周期（%2 Hz → %3）才有讀數；當前停止時間 %4 不夠，讀數會顯示橫槓。</translation>
    </message>
    <message>
        <source>Tip: a capacitor breaks down when the voltage across it exceeds its rated voltage.</source>
        <translation>提示：電容端電壓超過額定電壓會擊穿。</translation>
    </message>
    <message>
        <source>Tip: left-drag to select and move, double-click to edit, %1 to rotate; %2 runs the simulation.</source>
        <translation>提示：左鍵選擇拖動，雙擊編輯參數，%1 旋轉；按 %2 運行模擬。</translation>
    </message>
    <message>
        <source>Tip: the max step %1 is coarser than the switching dynamics (suggest ≤ %2), the waveforms will be distorted and the output may not resolve.</source>
        <translation>提示：最大步長 %1 比電路的開關動態粗（建議 ≤ %2），開關波形會失真，輸出可能算不出來。</translation>
    </message>
    <message>
        <source>Tip: the multimeter window opens only while the live simulation runs. Press %1, then click it.</source>
        <translation>提示：三用電表讀數窗口只在實時模擬運行時打開。按 %1 運行模擬後再點它。</translation>
    </message>
    <message>
        <source>Tip: the positive terminal of an electrolytic capacitor is on pin 1; reversing it will break it down.</source>
        <translation>提示：電解電容的正極在引腳 1 一側，反接會擊穿。</translation>
    </message>
    <message>
        <source>Tip: values may carry units (10kΩ, 4.7µF, 10mH, 5V, 1mA); without a unit the component default applies.</source>
        <translation>提示：數值可直接帶單位（10kΩ、4.7µF、10mH、5V、1mA）；不寫單位時按元件預設單位。</translation>
    </message>
    <message>
        <source>Too many steps; adjusted to %1 steps (step %2).</source>
        <translation>步數過多，已自動調整為 %1 步（步長 %2）。</translation>
    </message>
    <message>
        <source>Transformer</source>
        <translation>變壓器</translation>
    </message>
    <message>
        <source>Transient</source>
        <translation>瞬態</translation>
    </message>
    <message>
        <source>Transient analysis</source>
        <translation>瞬態分析</translation>
    </message>
    <message>
        <source>Transient analysis done: %1 steps, step %2, ended at %3</source>
        <translation>瞬態分析完成：%1 步，步長 %2，終止於 %3</translation>
    </message>
    <message>
        <source>Transient failed at t = %1: %2</source>
        <translation>瞬態求解在 t = %1 時失敗：%2</translation>
    </message>
    <message>
        <source>Triangle</source>
        <translation>三角波</translation>
    </message>
    <message>
        <source>Try %1/%2  %3</source>
        <translation>嘗試 %1/%2  %3</translation>
    </message>
    <message>
        <source>Turns ratio N1:N2</source>
        <translation>匝數比 N1:N2</translation>
    </message>
    <message>
        <source>Turns ratio N1:N2:N3</source>
        <translation>匝數比 N1:N2:N3</translation>
    </message>
    <message>
        <source>Type:</source>
        <translation>類型：</translation>
    </message>
    <message>
        <source>Unchecked: normally open, conducts while held during simulation.
Checked: normally closed, opens while held.</source>
        <translation>不勾：常開，模擬時按住才接通。
勾上：常閉，模擬時按住才斷開。</translation>
    </message>
    <message>
        <source>Undo</source>
        <translation>撤銷</translation>
    </message>
    <message>
        <source>Unit mismatch, expected %1</source>
        <translation>單位不匹配，應為 %1</translation>
    </message>
    <message>
        <source>Unknown component type "%1" (skipped).</source>
        <translation>認不出的元件型號「%1」，已跳過。</translation>
    </message>
    <message>
        <source>Unknown error</source>
        <translation>未知錯誤</translation>
    </message>
    <message>
        <source>Unknown unit: %1</source>
        <translation>無法識別的單位：%1</translation>
    </message>
    <message>
        <source>Unknown value: %1</source>
        <translation>無法識別的數值：%1</translation>
    </message>
    <message>
        <source>Unsaved</source>
        <translation>未儲存</translation>
    </message>
    <message>
        <source>Untitled</source>
        <translation>未命名</translation>
    </message>
    <message>
        <source>Update check failed: %1</source>
        <translation>檢查更新失敗：%1</translation>
    </message>
    <message>
        <source>V+ / V- power pins</source>
        <translation>V+ / V− 電源引腳</translation>
    </message>
    <message>
        <source>Value</source>
        <translation>數值</translation>
    </message>
    <message>
        <source>Value (F)</source>
        <translation>數值 (F)</translation>
    </message>
    <message>
        <source>Value (H)</source>
        <translation>數值 (H)</translation>
    </message>
    <message>
        <source>Value (Ω)</source>
        <translation>數值 (Ω)</translation>
    </message>
    <message>
        <source>Version %1 available (%2 packages)</source>
        <translation>發現新版本 %1（%2 個安裝包）</translation>
    </message>
    <message>
        <source>Version %1 has been released</source>
        <translation>新版本 %1 已發布</translation>
    </message>
    <message>
        <source>Volt/div</source>
        <translation>電壓/格</translation>
    </message>
    <message>
        <source>Voltage (%1V)</source>
        <translation>電壓 (%1V)</translation>
    </message>
    <message>
        <source>Voltage (V)</source>
        <translation>電壓 (V)</translation>
    </message>
    <message>
        <source>Voltage must be greater than 0</source>
        <translation>電壓必須大於 0</translation>
    </message>
    <message>
        <source>Voltage probe</source>
        <translation>電壓測試點</translation>
    </message>
    <message>
        <source>Voltage source</source>
        <translation>電壓源</translation>
    </message>
    <message>
        <source>Voltage-controlled current source</source>
        <translation>電壓控制電流源</translation>
    </message>
    <message>
        <source>Voltage-controlled voltage source</source>
        <translation>電壓控制電壓源</translation>
    </message>
    <message>
        <source>Volts per microsecond. 0 means unlimited.</source>
        <translation>單位 V/µs；0 表示不限速。</translation>
    </message>
    <message>
        <source>Warning: %1</source>
        <translation>提示：%1</translation>
    </message>
    <message>
        <source>Waveform</source>
        <translation>波形</translation>
    </message>
    <message>
        <source>Waveform Monitor</source>
        <translation>波形監控</translation>
    </message>
    <message>
        <source>Waveform Monitor — Circuit Master</source>
        <translation>波形監控 — 電路模擬大師</translation>
    </message>
    <message>
        <source>Waveform Viewer — %1 — Circuit Master</source>
        <translation>波形查看器 — %1 — 電路模擬大師</translation>
    </message>
    <message>
        <source>Waveform monitor (%1): Static Waveforms / Live Scope tabs (available while simulating)</source>
        <translation>波形監控（%1）：靜態波形 / 動態示波器兩頁（模擬運行時可用）</translation>
    </message>
    <message>
        <source>Width</source>
        <translation>線寬</translation>
    </message>
    <message>
        <source>Width must be between 0.5 and 20</source>
        <translation>線寬要在 0.5 ~ 20 之間</translation>
    </message>
    <message>
        <source>Windings</source>
        <translation>繞組形式</translation>
    </message>
    <message>
        <source>Window</source>
        <translation>窗函數</translation>
    </message>
    <message>
        <source>Wiper</source>
        <translation>滑臂</translation>
    </message>
    <message>
        <source>Wiper position must be between 0 and 100 %</source>
        <translation>滑臂位置要在 0 ~ 100 % 之間</translation>
    </message>
    <message>
        <source>Wiper position: 0 % = left end, 100 % = right end</source>
        <translation>滑臂位置：0 % 在左端，100 % 在右端</translation>
    </message>
    <message>
        <source>Wire</source>
        <translation>連線</translation>
    </message>
    <message>
        <source>Wire mode: click to add a corner, double-click or right-click to finish, Esc to cancel</source>
        <translation>連線模式：單擊放置拐點，雙擊或右鍵結束，Esc 取消</translation>
    </message>
    <message>
        <source>XNOR gate</source>
        <translation>同或門</translation>
    </message>
    <message>
        <source>XOR gate</source>
        <translation>異或門</translation>
    </message>
    <message>
        <source>Zener diode</source>
        <translation>穩壓二極體</translation>
    </message>
    <message>
        <source>Zoom In</source>
        <translation>放大</translation>
    </message>
    <message>
        <source>Zoom In (%1)</source>
        <translation>放大（%1）</translation>
    </message>
    <message>
        <source>Zoom Out</source>
        <translation>縮小</translation>
    </message>
    <message>
        <source>Zoom Out (%1)</source>
        <translation>縮小（%1）</translation>
    </message>
    <message>
        <source>Zoom level (click to type a percentage)</source>
        <translation>縮放比例（點擊輸入百分比）</translation>
    </message>
    <message>
        <source>e.g. -15</source>
        <translation>例如 -15</translation>
    </message>
    <message>
        <source>e.g. 0%1</source>
        <translation>例如 0%1</translation>
    </message>
    <message>
        <source>e.g. 0.2</source>
        <translation>例如 0.2</translation>
    </message>
    <message>
        <source>e.g. 0.5</source>
        <translation>例如 0.5</translation>
    </message>
    <message>
        <source>e.g. 0.7</source>
        <translation>例如 0.7</translation>
    </message>
    <message>
        <source>e.g. 1</source>
        <translation>例如 1</translation>
    </message>
    <message>
        <source>e.g. 1.2</source>
        <translation>例如 1.2</translation>
    </message>
    <message>
        <source>e.g. 100</source>
        <translation>例如 100</translation>
    </message>
    <message>
        <source>e.g. 100:1</source>
        <translation>例如 100:1</translation>
    </message>
    <message>
        <source>e.g. 100k</source>
        <translation>例如 100k</translation>
    </message>
    <message>
        <source>e.g. 100n</source>
        <translation>例如 100n</translation>
    </message>
    <message>
        <source>e.g. 100nF / 1µF</source>
        <translation>例如 100nF / 1µF</translation>
    </message>
    <message>
        <source>e.g. 10k / 4.7u</source>
        <translation>例如 10k / 4.7u</translation>
    </message>
    <message>
        <source>e.g. 10kΩ / 4.7k</source>
        <translation>例如 10kΩ / 4.7k</translation>
    </message>
    <message>
        <source>e.g. 10mH</source>
        <translation>例如 10mH</translation>
    </message>
    <message>
        <source>e.g. 15</source>
        <translation>例如 15</translation>
    </message>
    <message>
        <source>e.g. 16</source>
        <translation>例如 16</translation>
    </message>
    <message>
        <source>e.g. 1G</source>
        <translation>例如 1G</translation>
    </message>
    <message>
        <source>e.g. 1M</source>
        <translation>例如 1M</translation>
    </message>
    <message>
        <source>e.g. 1kHz</source>
        <translation>例如 1kHz</translation>
    </message>
    <message>
        <source>e.g. 1m</source>
        <translation>例如 1m</translation>
    </message>
    <message>
        <source>e.g. 1ms</source>
        <translation>例如 1ms</translation>
    </message>
    <message>
        <source>e.g. 2</source>
        <translation>例如 2</translation>
    </message>
    <message>
        <source>e.g. 2 or 0.001</source>
        <translation>例如 2 或 0.001</translation>
    </message>
    <message>
        <source>e.g. 2.5</source>
        <translation>例如 2.5</translation>
    </message>
    <message>
        <source>e.g. 220%1</source>
        <translation>例如 220%1</translation>
    </message>
    <message>
        <source>e.g. 2M</source>
        <translation>例如 2M</translation>
    </message>
    <message>
        <source>e.g. 2m</source>
        <translation>例如 2m</translation>
    </message>
    <message>
        <source>e.g. 3</source>
        <translation>例如 3</translation>
    </message>
    <message>
        <source>e.g. 3.3</source>
        <translation>例如 3.3</translation>
    </message>
    <message>
        <source>e.g. 5%1</source>
        <translation>例如 5%1</translation>
    </message>
    <message>
        <source>e.g. 5.1</source>
        <translation>例如 5.1</translation>
    </message>
    <message>
        <source>e.g. 50</source>
        <translation>例如 50</translation>
    </message>
    <message>
        <source>e.g. 50Hz</source>
        <translation>例如 50Hz</translation>
    </message>
    <message>
        <source>e.g. VCC / GND_D / OUT</source>
        <translation>例如 VCC / GND_D / OUT</translation>
    </message>
    <message>
        <source>landscape</source>
        <translation>橫向</translation>
    </message>
    <message>
        <source>pkexec not found, cannot install automatically: %1</source>
        <translation>未找到 pkexec，無法自動安裝：%1</translation>
    </message>
    <message>
        <source>portrait</source>
        <translation>縱向</translation>
    </message>
    <message>
        <source>t = %1  ·  %2/div  ·  step %3</source>
        <translation>t = %1  ·  %2/div  ·  步長 %3</translation>
    </message>
    <message>
        <source>unknown error</source>
        <translation>未知錯誤</translation>
    </message>
    <message>
        <source>──────── Simulation ────────</source>
        <translation>──────── 模擬 ────────</translation>
    </message>
    <message>
        <source>⚠ Could not restore the previous state: %1</source>
        <translation>⚠ 無法恢復歷史狀態：%1</translation>
    </message>
    <message>
        <source>⚠ No test points in the circuit, the waveform is empty. Place a voltage (TP) or current (IP) test point.</source>
        <translation>⚠ 電路中沒有測試點，波形為空。請放置電壓測試點（TP）或電流測試點（IP）。</translation>
    </message>
    <message>
        <source>⚠ The circuit cannot be solved: %1</source>
        <translation>⚠ 電路無法求解：%1</translation>
    </message>
    <message>
        <source>⚠ The circuit changed a lot; the simulation restarts when you switch back</source>
        <translation>⚠ 電路結構變化較大，切回該圖紙後模擬會重新開始</translation>
    </message>
    <message>
        <source>✔ Done in %1 ms</source>
        <translation>✔ 完成，用時 %1 ms</translation>
    </message>
    <message>
        <source>✘ Simulation failed: </source>
        <translation>✘ 模擬失敗：</translation>
    </message>
    <message>
        <source>💥 %1 capacitor broke down: %2 exceeds its rated voltage %3</source>
        <translation>💥 %1 電容擊穿：%2 超過了額定電壓 %3</translation>
    </message>
    <message>
        <source>💥 %1 electrolytic capacitor broke down: reverse voltage %2</source>
        <translation>💥 %1 電解電容反接擊穿：反向電壓 %2</translation>
    </message>
</context>
</TS>
