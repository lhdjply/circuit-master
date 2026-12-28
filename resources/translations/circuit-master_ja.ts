<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<!--
  日本語 翻译表。源码里的文案是英文（CSM_TR("Open File")），这里是 日本語 的译文。

  改完不用手动编译：构建时 lrelease 会把它编成 .qm 嵌进资源。
  源码里新增文案后跑一次：
      python3 scripts/update-translations.py
  （或构建 update_translations 目标）
  新条目会以空译文加入，界面在这些地方退回英文。
-->
<TS version="2.1" language="ja" sourcelanguage="en">
<context>
    <name>csm</name>
    <message>
        <source>
Waveform exceeds the range (scale locked), click Auto Scale to restore</source>
        <translation>
波形が範囲を超えました（スケール固定中）。自動スケールをクリックすると元に戻ります</translation>
    </message>
    <message>
        <source> (This release has no changelog; open the release page.)</source>
        <translation>（このバージョンには変更履歴がありません。リリースページを開いてください。）</translation>
    </message>
    <message>
        <source> (local)</source>
        <translation>（ローカル）</translation>
    </message>
    <message>
        <source> comes before </source>
        <translation> は次より前です: </translation>
    </message>
    <message>
        <source> is formatted as </source>
        <translation> の書式: </translation>
    </message>
    <message>
        <source> minutes</source>
        <translation> 分</translation>
    </message>
    <message>
        <source> mm</source>
        <translation> mm</translation>
    </message>
    <message>
        <source>"%1" has unsaved changes. Save them?</source>
        <translation>「%1」に未保存の変更があります。保存しますか？</translation>
    </message>
    <message>
        <source>"%1" is not a finite number, using %2.</source>
        <translation>「%1」は有限数ではありません。%2 を使います。</translation>
    </message>
    <message>
        <source>%1 %2 (%3 × %4 mm)</source>
        <translation>%1 %2（%3 × %4 mm）</translation>
    </message>
    <message>
        <source>%1 (%2): both control pins sit on the same net, so the control quantity is always zero. Wire the control pair to the sensing points.</source>
        <translation>%1（%2）: 2 つの制御ピンが同じネット上にあるため、制御量は常に 0 です。制御端子を検出点に配線してください。</translation>
    </message>
    <message>
        <source>%1 is already used by %2; pick another shortcut.</source>
        <translation>%1 は %2 が使用中です。別のショートカットを選んでください。</translation>
    </message>
    <message>
        <source>%1 s left</source>
        <translation>残り %1 秒</translation>
    </message>
    <message>
        <source>%1 signals, %2 selected
%3 data points</source>
        <translation>%1 個の信号、%2 個を選択
%3 データ点</translation>
    </message>
    <message>
        <source>%1 × %2 mm · %3 × %4 units on the canvas</source>
        <translation>%1 × %2 mm · キャンバス上 %3 × %4 単位</translation>
    </message>
    <message>
        <source>%1 — Multimeter</source>
        <translation>%1 — マルチメータ</translation>
    </message>
    <message>
        <source>%1%2 — Circuit Master</source>
        <translation>%1%2 — サーキットマスター</translation>
    </message>
    <message>
        <source>%1/s</source>
        <translation>%1/s</translation>
    </message>
    <message>
        <source>%1: both ends sit on the same net, so the reading is 0 V.</source>
        <translation>%1: 両端が同じネット上にあるため、読み値は 0 V です。</translation>
    </message>
    <message>
        <source>%1: output pins are shorted.</source>
        <translation>%1: 出力ピンが短絡しています。</translation>
    </message>
    <message>
        <source>&amp;Edit</source>
        <translation>編集(&amp;E)</translation>
    </message>
    <message>
        <source>&amp;File</source>
        <translation>ファイル(&amp;F)</translation>
    </message>
    <message>
        <source>&amp;Help</source>
        <translation>ヘルプ(&amp;H)</translation>
    </message>
    <message>
        <source>&amp;New</source>
        <translation>新規(&amp;N)</translation>
    </message>
    <message>
        <source>&amp;Open…</source>
        <translation>開く(&amp;O)…</translation>
    </message>
    <message>
        <source>&amp;Print…</source>
        <translation>印刷(&amp;P)…</translation>
    </message>
    <message>
        <source>&amp;Quit</source>
        <translation>終了(&amp;Q)</translation>
    </message>
    <message>
        <source>&amp;Save</source>
        <translation>保存(&amp;S)</translation>
    </message>
    <message>
        <source>&amp;Simulate</source>
        <translation>シミュレーション(&amp;S)</translation>
    </message>
    <message>
        <source>&amp;View</source>
        <translation>表示(&amp;V)</translation>
    </message>
    <message>
        <source>(unbound)</source>
        <translation>（未割り当て）</translation>
    </message>
    <message>
        <source>**Peak** amplitude, measured from the DC offset</source>
        <translation>DC オフセットから測った**ピーク**振幅</translation>
    </message>
    <message>
        <source>**RMS** value of the sine source; peak = RMS x 1.414</source>
        <translation>正弦波源の **RMS** 値。ピーク = RMS × 1.414</translation>
    </message>
    <message>
        <source>. Check for shorted voltage sources or parallel ideal sources, or for floating nodes that are not connected.</source>
        <translation>。短絡した電圧源や並列接続された理想電源、接続されていない浮遊ノードがないか確認してください。</translation>
    </message>
    <message>
        <source>0–100 %</source>
        <translation>0〜100 %</translation>
    </message>
    <message>
        <source>1 NC contact</source>
        <translation>1常閉接点（NC）</translation>
    </message>
    <message>
        <source>1 NO + 1 NC pair</source>
        <translation>NO+NC 1組（SPDT）</translation>
    </message>
    <message>
        <source>1 NO contact</source>
        <translation>1常開接点（NO）</translation>
    </message>
    <message>
        <source>2 NC contacts</source>
        <translation>2常閉接点（NC）</translation>
    </message>
    <message>
        <source>2 NO + 2 NC pairs</source>
        <translation>NO+NC 2組（2×SPDT）</translation>
    </message>
    <message>
        <source>2 NO contacts</source>
        <translation>2常開接点（NO）</translation>
    </message>
    <message>
        <source>&lt;b&gt;Three steps to a simulation&lt;/b&gt;&lt;ol&gt;&lt;li&gt;Drag parts from the &lt;b&gt;library&lt;/b&gt; on the left onto the canvas; select one and press &lt;b&gt;%1&lt;/b&gt; to rotate.&lt;/li&gt;&lt;li&gt;Click a &lt;b&gt;pin&lt;/b&gt; to start wiring (or press &lt;b&gt;Wire&lt;/b&gt;, %2), click to add corners and double-click to finish.&lt;br&gt;Wire ends snap to pins and a junction dot appears automatically.&lt;/li&gt;&lt;li&gt;Double-click a part to change its value (you can type 10kΩ, 4.7µF or 1mH; the default unit applies if omitted), then press &lt;b&gt;%3&lt;/b&gt; to run and see the waveforms.&lt;/li&gt;&lt;/ol&gt;&lt;b&gt;Note&lt;/b&gt;: the circuit must contain a GND symbol, otherwise the reference potential is undefined.&lt;br&gt;&lt;br&gt;&lt;span style='color:%4'&gt;Tip: Simulate → Example Circuits has several runnable examples.&lt;/span&gt;</source>
        <translation>&lt;b&gt;シミュレーションまでの 3 ステップ&lt;/b&gt;&lt;ol&gt;&lt;li&gt;左の&lt;b&gt;ライブラリ&lt;/b&gt;から部品をキャンバスへドラッグします。選択して &lt;b&gt;%1&lt;/b&gt; を押すと回転します。&lt;/li&gt;&lt;li&gt;部品の&lt;b&gt;ピン&lt;/b&gt;をクリックすると配線を開始します（または &lt;b&gt;配線&lt;/b&gt; %2）。クリックで折れ点を追加し、ダブルクリックで確定します。&lt;br&gt;配線の端はピンに吸着し、接続点の点が自動で付きます。&lt;/li&gt;&lt;li&gt;部品をダブルクリックして値を変更し（10kΩ、4.7µF、1mH のように単位付きで入力できます。省略すると既定の単位）、&lt;b&gt;%3&lt;/b&gt; を押すと波形が表示されます。&lt;/li&gt;&lt;/ol&gt;&lt;b&gt;注意&lt;/b&gt;: 回路に GND 記号がないと基準電位が定まりません。&lt;br&gt;&lt;br&gt;&lt;span style='color:%4'&gt;ヒント: 「シミュレーション → サンプル回路」に実行できる例があります。&lt;/span&gt;</translation>
    </message>
    <message>
        <source>&lt;p style='color:%1'&gt;This build has no bundled changelog.&lt;/p&gt;</source>
        <translation>&lt;p style='color:%1'&gt;このビルドには変更履歴が含まれていません。&lt;/p&gt;</translation>
    </message>
    <message>
        <source>A DC operating point has no time series
See the report on this page; switch to Live Scope for waveforms</source>
        <translation>直流動作点には時系列がありません
このページのレポートをご覧ください。波形はライブスコープに切り替えてください</translation>
    </message>
    <message>
        <source>AC Sweep</source>
        <translation>AC スイープ</translation>
    </message>
    <message>
        <source>AC amps</source>
        <translation>AC 電流</translation>
    </message>
    <message>
        <source>AC analysis done: %1 points (%2 ~ %3)</source>
        <translation>AC 解析が完了しました: %1 点（%2 〜 %3）</translation>
    </message>
    <message>
        <source>AC analysis failed at %1: %2</source>
        <translation>AC 解析が %1 で失敗しました: %2</translation>
    </message>
    <message>
        <source>AC current source</source>
        <translation>交流電流源</translation>
    </message>
    <message>
        <source>AC frequency</source>
        <translation>AC 周波数</translation>
    </message>
    <message>
        <source>AC frequency must be between %1 and %2 Hz</source>
        <translation>AC 周波数は %1 〜 %2 Hz の範囲で指定してください</translation>
    </message>
    <message>
        <source>AC mode averages one full period: window = 1 / this frequency (%1-%2 Hz).
Set it to the measured signal's frequency, otherwise the window does not line up with the waveform and the reading drifts.</source>
        <translation>AC モードは 1 周期分を平均します。窓 = 1 / この周波数（%1〜%2 Hz）。
測定する信号の周波数に合わせてください。合っていないと窓が波形と揃わず、読み値がふらつきます。</translation>
    </message>
    <message>
        <source>AC voltage source</source>
        <translation>交流電圧源</translation>
    </message>
    <message>
        <source>AC volts</source>
        <translation>AC 電圧</translation>
    </message>
    <message>
        <source>AGND (analog)</source>
        <translation>AGND（アナログ）</translation>
    </message>
    <message>
        <source>AND gate</source>
        <translation>AND ゲート</translation>
    </message>
    <message>
        <source>About Circuit Master</source>
        <translation>サーキットマスターについて</translation>
    </message>
    <message>
        <source>Actual size (1:1)</source>
        <translation>実寸（1:1）</translation>
    </message>
    <message>
        <source>Add junction here</source>
        <translation>ここに接続点を追加</translation>
    </message>
    <message>
        <source>Adds V+ (pin 4) and V- (pin 5).
With them wired, the output swing follows the real supply rails (minus %1 V) instead of the two swing fields below.</source>
        <translation>V+（ピン 4）と V-（ピン 5）を追加します。
配線すると出力振幅は下の 2 つの設定ではなく、実際の電源電圧（%1 V を引いた値）に従います。</translation>
    </message>
    <message>
        <source>Align and Distribute</source>
        <translation>整列と分布</translation>
    </message>
    <message>
        <source>Align bottom</source>
        <translation>下揃え</translation>
    </message>
    <message>
        <source>Align left</source>
        <translation>左揃え</translation>
    </message>
    <message>
        <source>Align top</source>
        <translation>上揃え</translation>
    </message>
    <message>
        <source>All</source>
        <translation>すべて</translation>
    </message>
    <message>
        <source>All download mirrors failed</source>
        <translation>すべてのダウンロードミラーで失敗しました</translation>
    </message>
    <message>
        <source>Already up to date (v%1).</source>
        <translation>最新版です（v%1）。</translation>
    </message>
    <message>
        <source>Amp/div</source>
        <translation>A/div</translation>
    </message>
    <message>
        <source>Amplitude (peak)</source>
        <translation>振幅（ピーク）</translation>
    </message>
    <message>
        <source>Analog ICs</source>
        <translation>アナログ IC</translation>
    </message>
    <message>
        <source>Analysis</source>
        <translation>解析</translation>
    </message>
    <message>
        <source>Analysis: AC %1 ~ %2</source>
        <translation>解析: AC %1 〜 %2</translation>
    </message>
    <message>
        <source>Analysis: DC operating point</source>
        <translation>解析: 直流動作点</translation>
    </message>
    <message>
        <source>Analysis: Fourier %1 / step %2</source>
        <translation>解析: フーリエ %1 / ステップ %2</translation>
    </message>
    <message>
        <source>Analysis: transient %1 / step %2</source>
        <translation>解析: 過渡 %1 / ステップ %2</translation>
    </message>
    <message>
        <source>Appearance</source>
        <translation>外観</translation>
    </message>
    <message>
        <source>Auto</source>
        <translation>自動</translation>
    </message>
    <message>
        <source>Auto Scale</source>
        <translation>自動スケール</translation>
    </message>
    <message>
        <source>Auto save failed: %1</source>
        <translation>自動保存に失敗しました: %1</translation>
    </message>
    <message>
        <source>Auto saved %1 circuit(s).</source>
        <translation>%1 件の回路を自動保存しました。</translation>
    </message>
    <message>
        <source>Autosave</source>
        <translation>自動保存</translation>
    </message>
    <message>
        <source>Basic</source>
        <translation>基本</translation>
    </message>
    <message>
        <source>Bias current flowing into each input terminal.</source>
        <translation>各入力端子に流れ込むバイアス電流。</translation>
    </message>
    <message>
        <source>Black and white</source>
        <translation>白黒</translation>
    </message>
    <message>
        <source>Blackman</source>
        <translation>ブラックマン窓</translation>
    </message>
    <message>
        <source>Both pins of %1 are shorted together.</source>
        <translation>%1 の両ピンが短絡しています。</translation>
    </message>
    <message>
        <source>Breakdown Vz</source>
        <translation>降伏電圧 Vz</translation>
    </message>
    <message>
        <source>Built with Qt %1 / C++17 / CMake　·　GPL-3.0 free software, a replacement for Multisim on Linux</source>
        <translation>Qt %1 / C++17 / CMake で構築　·　GPL-3.0 の自由ソフトウェア、Linux 版 Multisim の代替</translation>
    </message>
    <message>
        <source>Button %1 pressed (%2)</source>
        <translation>ボタン %1 を押しました（%2）</translation>
    </message>
    <message>
        <source>CSV files (*.csv)</source>
        <translation>CSV ファイル (*.csv)</translation>
    </message>
    <message>
        <source>CTR</source>
        <translation>CTR</translation>
    </message>
    <message>
        <source>Cancel</source>
        <translation>キャンセル</translation>
    </message>
    <message>
        <source>Cancel / Clear Selection</source>
        <translation>キャンセル / 選択解除</translation>
    </message>
    <message>
        <source>Cannot check for updates:
%1</source>
        <translation>更新を確認できません:
%1</translation>
    </message>
    <message>
        <source>Cannot open the example</source>
        <translation>サンプルを開けません</translation>
    </message>
    <message>
        <source>Cannot parse the update manifest: %1</source>
        <translation>更新マニフェストを解析できません: %1</translation>
    </message>
    <message>
        <source>Cannot read that value, e.g. 10kΩ, 4.7µF, 1meg</source>
        <translation>値を読み取れません（例: 10kΩ、4.7µF、1meg）</translation>
    </message>
    <message>
        <source>Cannot read that value, e.g. 2 or 0.001</source>
        <translation>値を読み取れません（例: 2 または 0.001）</translation>
    </message>
    <message>
        <source>Cannot simulate</source>
        <translation>シミュレーションできません</translation>
    </message>
    <message>
        <source>Cannot start the installer: %1</source>
        <translation>インストーラを起動できません: %1</translation>
    </message>
    <message>
        <source>Cannot start the live scope</source>
        <translation>ライブスコープを開始できません</translation>
    </message>
    <message>
        <source>Cannot start the live simulation: %1</source>
        <translation>ライブシミュレーションを開始できません: %1</translation>
    </message>
    <message>
        <source>Cannot write the PDF file.</source>
        <translation>PDF ファイルを書き込めません。</translation>
    </message>
    <message>
        <source>Cannot write the file.</source>
        <translation>ファイルを書き込めません。</translation>
    </message>
    <message>
        <source>Cannot write the image file.</source>
        <translation>画像ファイルを書き込めません。</translation>
    </message>
    <message>
        <source>Capacitor</source>
        <translation>コンデンサ</translation>
    </message>
    <message>
        <source>Carrier frequency</source>
        <translation>搬送波周波数</translation>
    </message>
    <message>
        <source>Center horizontally</source>
        <translation>水平方向に中央揃え</translation>
    </message>
    <message>
        <source>Center vertically</source>
        <translation>垂直方向に中央揃え</translation>
    </message>
    <message>
        <source>Changelog</source>
        <translation>変更履歴</translation>
    </message>
    <message>
        <source>Check for Updates</source>
        <translation>更新を確認</translation>
    </message>
    <message>
        <source>Check for Updates…</source>
        <translation>更新を確認…</translation>
    </message>
    <message>
        <source>Checking for updates…</source>
        <translation>更新を確認しています…</translation>
    </message>
    <message>
        <source>Checksum mismatch: expected %1, got %2</source>
        <translation>チェックサムが一致しません: 期待値 %1、実際 %2</translation>
    </message>
    <message>
        <source>Checksum verified. Installing, confirm in the authorization window…</source>
        <translation>チェックサムを確認しました。インストール中です。認証ウィンドウで確認してください…</translation>
    </message>
    <message>
        <source>Circle</source>
        <translation>円</translation>
    </message>
    <message>
        <source>Circle: click to set the first corner, click again to finish, hold Shift for a perfect circle, right-click to cancel</source>
        <translation>円: クリックで 1 点目を決め、もう一度クリックで確定します。Shift で真円、右クリックでキャンセル</translation>
    </message>
    <message>
        <source>Circuit Master</source>
        <translation>サーキットマスター</translation>
    </message>
    <message>
        <source>Circuit Master %1  —  Qt6 / MNA solver</source>
        <translation>サーキットマスター %1  —  Qt6 / MNA ソルバ</translation>
    </message>
    <message>
        <source>Circuit Master circuit (*.csm)</source>
        <translation>サーキットマスター回路 (*.csm)</translation>
    </message>
    <message>
        <source>Circuit Master circuit (*.csm);;All files (*)</source>
        <translation>サーキットマスター回路 (*.csm);;すべてのファイル (*)</translation>
    </message>
    <message>
        <source>Circuit check failed</source>
        <translation>回路チェックに失敗しました</translation>
    </message>
    <message>
        <source>Circuit update failed: %1</source>
        <translation>回路の更新に失敗しました: %1</translation>
    </message>
    <message>
        <source>Circuit updated, simulation continues</source>
        <translation>回路を更新しました。シミュレーションは続行します</translation>
    </message>
    <message>
        <source>Clear</source>
        <translation>クリア</translation>
    </message>
    <message>
        <source>Clear this shortcut, leaving the command unbound</source>
        <translation>このショートカットを消して、コマンドを未割り当てにします</translation>
    </message>
    <message>
        <source>Click a shortcut and press the new keys. The × at the end of a row clears it, leaving that command without a shortcut.</source>
        <translation>ショートカットをクリックして新しいキーを押してください。行末の × で消すと、そのコマンドはショートカットなしになります。</translation>
    </message>
    <message>
        <source>Close</source>
        <translation>閉じる</translation>
    </message>
    <message>
        <source>Close &amp;Tab</source>
        <translation>タブを閉じる(&amp;T)</translation>
    </message>
    <message>
        <source>Close the current tab; unsaved changes are confirmed first</source>
        <translation>現在のタブを閉じます（未保存の変更は先に確認します）</translation>
    </message>
    <message>
        <source>Closed</source>
        <translation>閉</translation>
    </message>
    <message>
        <source>Coil inductance</source>
        <translation>コイルインダクタンス</translation>
    </message>
    <message>
        <source>Coil rated voltage</source>
        <translation>コイル定格電圧</translation>
    </message>
    <message>
        <source>Coil resistance</source>
        <translation>コイル抵抗</translation>
    </message>
    <message>
        <source>Collapse</source>
        <translation>折りたたむ</translation>
    </message>
    <message>
        <source>Color</source>
        <translation>色</translation>
    </message>
    <message>
        <source>Color:</source>
        <translation>色:</translation>
    </message>
    <message>
        <source>Colour</source>
        <translation>色</translation>
    </message>
    <message>
        <source>Command</source>
        <translation>コマンド</translation>
    </message>
    <message>
        <source>Console</source>
        <translation>コンソール</translation>
    </message>
    <message>
        <source>Copy</source>
        <translation>コピー</translation>
    </message>
    <message>
        <source>Crash recovery</source>
        <translation>クラッシュ復元</translation>
    </message>
    <message>
        <source>Crash recovery copy could not be written: %1</source>
        <translation>クラッシュ復元用のコピーを書き込めません: %1</translation>
    </message>
    <message>
        <source>Cross-platform schematic capture and circuit simulation.&lt;br&gt;&lt;br&gt;&lt;b&gt;Solver&lt;/b&gt;　modified nodal analysis (MNA) with Newton-Raphson iteration,&lt;br&gt;　　　　　supporting DC operating point, transient and AC small-signal sweep.&lt;br&gt;&lt;b&gt;Parts&lt;/b&gt;　resistors, capacitors, inductors, transformers, diodes, transistors,&lt;br&gt;　　　　　MOSFETs, op-amps, logic gates, switches, sources, multimeters, probes, grounds.</source>
        <translation>クロスプラットフォームの回路図入力と回路シミュレーション。&lt;br&gt;&lt;br&gt;&lt;b&gt;ソルバ&lt;/b&gt;　修正節点解析（MNA）と Newton-Raphson 反復。&lt;br&gt;　　　　　直流動作点、過渡解析、AC 小信号スイープに対応。&lt;br&gt;&lt;b&gt;部品&lt;/b&gt;　抵抗、コンデンサ、コイル、トランス、ダイオード、トランジスタ、&lt;br&gt;　　　　　MOSFET、オペアンプ、論理ゲート、スイッチ、電源、マルチメータ、プローブ、グランド。</translation>
    </message>
    <message>
        <source>Current (%1A)</source>
        <translation>電流（%1A）</translation>
    </message>
    <message>
        <source>Current (A)</source>
        <translation>電流（A）</translation>
    </message>
    <message>
        <source>Current gain β</source>
        <translation>電流増幅率 β</translation>
    </message>
    <message>
        <source>Current probe</source>
        <translation>電流プローブ</translation>
    </message>
    <message>
        <source>Current ratio K (I1/I2)</source>
        <translation>変流比 K (I1/I2)</translation>
    </message>
    <message>
        <source>Current source</source>
        <translation>電流源</translation>
    </message>
    <message>
        <source>Current transformer</source>
        <translation>変流器</translation>
    </message>
    <message>
        <source>Current version v%1. The download is your call; the application never replaces itself.</source>
        <translation>現在のバージョンは v%1 です。ダウンロードするかどうかはお任せします。アプリが自動で置き換わることはありません。</translation>
    </message>
    <message>
        <source>Current-controlled current source</source>
        <translation>電流制御電流源</translation>
    </message>
    <message>
        <source>Current-controlled voltage source</source>
        <translation>電流制御電圧源</translation>
    </message>
    <message>
        <source>Custom</source>
        <translation>カスタム</translation>
    </message>
    <message>
        <source>Custom size</source>
        <translation>カスタムサイズ</translation>
    </message>
    <message>
        <source>Cut</source>
        <translation>切り取り</translation>
    </message>
    <message>
        <source>DC amps</source>
        <translation>DC 電流</translation>
    </message>
    <message>
        <source>DC current source</source>
        <translation>直流電流源</translation>
    </message>
    <message>
        <source>DC operating point computed; the report is in Waveform Monitor → Static Waveforms; switch to Live Scope to see continuous waveforms.</source>
        <translation>直流動作点を計算しました。レポートは波形モニタ → 静的波形にあります。連続波形を見るにはライブスコープに切り替えてください。</translation>
    </message>
    <message>
        <source>DC operating point failed: </source>
        <translation>直流動作点の計算に失敗しました: </translation>
    </message>
    <message>
        <source>DC operating point result</source>
        <translation>直流動作点の結果</translation>
    </message>
    <message>
        <source>DC value</source>
        <translation>DC 値</translation>
    </message>
    <message>
        <source>DC voltage source</source>
        <translation>直流電圧源</translation>
    </message>
    <message>
        <source>DC volts</source>
        <translation>DC 電圧</translation>
    </message>
    <message>
        <source>DGND (digital)</source>
        <translation>DGND（デジタル）</translation>
    </message>
    <message>
        <source>DPDT switch</source>
        <translation>双極双投スイッチ</translation>
    </message>
    <message>
        <source>Dark</source>
        <translation>ダーク</translation>
    </message>
    <message>
        <source>Delay</source>
        <translation>遅延</translation>
    </message>
    <message>
        <source>Delete</source>
        <translation>削除</translation>
    </message>
    <message>
        <source>Designator</source>
        <translation>参照番号</translation>
    </message>
    <message>
        <source>Detected a %1 build; will download: %2%3</source>
        <translation>%1 版を検出しました。ダウンロードするファイル: %2%3</translation>
    </message>
    <message>
        <source>Differential resistance between the + and − inputs.</source>
        <translation>+ 入力と − 入力の間の差動抵抗。</translation>
    </message>
    <message>
        <source>Differential voltage probe</source>
        <translation>差動電圧プローブ</translation>
    </message>
    <message>
        <source>Digital logic</source>
        <translation>デジタル論理</translation>
    </message>
    <message>
        <source>Digits</source>
        <translation>桁数</translation>
    </message>
    <message>
        <source>Diode</source>
        <translation>ダイオード</translation>
    </message>
    <message>
        <source>Discard</source>
        <translation>破棄</translation>
    </message>
    <message>
        <source>Distribute horizontally</source>
        <translation>水平方向に等間隔</translation>
    </message>
    <message>
        <source>Distribute vertically</source>
        <translation>垂直方向に等間隔</translation>
    </message>
    <message>
        <source>Dot polarity</source>
        <translation>ドット極性</translation>
    </message>
    <message>
        <source>Dots on top (in phase)</source>
        <translation>ドットが上（同相）</translation>
    </message>
    <message>
        <source>Download and Install</source>
        <translation>ダウンロードしてインストール</translation>
    </message>
    <message>
        <source>Download and Install Again</source>
        <translation>もう一度ダウンロードしてインストール</translation>
    </message>
    <message>
        <source>Download failed: %1</source>
        <translation>ダウンロードに失敗しました: %1</translation>
    </message>
    <message>
        <source>Downloaded %1</source>
        <translation>%1 をダウンロードしました</translation>
    </message>
    <message>
        <source>Downloaded %1 / %2</source>
        <translation>%1 / %2 をダウンロードしました</translation>
    </message>
    <message>
        <source>Downloaded, starting the installer…</source>
        <translation>ダウンロードしました。インストーラを起動します…</translation>
    </message>
    <message>
        <source>Downloading %1; it installs automatically when done…</source>
        <translation>%1 をダウンロードしています。完了すると自動でインストールします…</translation>
    </message>
    <message>
        <source>Downloading %2 from %1 …</source>
        <translation>%1 から %2 をダウンロードしています…</translation>
    </message>
    <message>
        <source>Downloading, please wait…</source>
        <translation>ダウンロード中です。お待ちください…</translation>
    </message>
    <message>
        <source>Drag on the plot to zoom, right-click to reset</source>
        <translation>グラフ上をドラッグで拡大、右クリックでリセット</translation>
    </message>
    <message>
        <source>Draw a circle on the sheet (%1)</source>
        <translation>用紙に円を描く（%1）</translation>
    </message>
    <message>
        <source>Draw a rectangle on the sheet (%1)</source>
        <translation>用紙に矩形を描く（%1）</translation>
    </message>
    <message>
        <source>Draw a straight line on the sheet (%1)</source>
        <translation>用紙に直線を描く（%1）</translation>
    </message>
    <message>
        <source>Draw wire (%1)</source>
        <translation>配線を描く（%1）</translation>
    </message>
    <message>
        <source>Drawing and view tools</source>
        <translation>描画と表示のツール</translation>
    </message>
    <message>
        <source>Duplicate component id %1, renumbered to %2.</source>
        <translation>部品 ID %1 が重複しています。%2 に振り直しました。</translation>
    </message>
    <message>
        <source>Duty %</source>
        <translation>デューティ %</translation>
    </message>
    <message>
        <source>Duty cycle of the square wave, 0-100 %</source>
        <translation>矩形波のデューティ比（0〜100 %）</translation>
    </message>
    <message>
        <source>EARTH (protective)</source>
        <translation>EARTH（保護接地）</translation>
    </message>
    <message>
        <source>Edit parameters…</source>
        <translation>パラメータを編集…</translation>
    </message>
    <message>
        <source>Element currents:</source>
        <translation>素子電流:</translation>
    </message>
    <message>
        <source>Enter N1:N2 or N1:N2:N3</source>
        <translation>N1:N2 または N1:N2:N3 を入力</translation>
    </message>
    <message>
        <source>Enter a value</source>
        <translation>値を入力してください</translation>
    </message>
    <message>
        <source>Every</source>
        <translation>間隔</translation>
    </message>
    <message>
        <source>Example "%1" loaded. Press %2 to run the simulation.</source>
        <translation>サンプル「%1」を読み込みました。%2 でシミュレーションを実行します。</translation>
    </message>
    <message>
        <source>Example Circuits</source>
        <translation>サンプル回路</translation>
    </message>
    <message>
        <source>Example is damaged</source>
        <translation>サンプルが壊れています</translation>
    </message>
    <message>
        <source>Expand</source>
        <translation>展開</translation>
    </message>
    <message>
        <source>Export CSV</source>
        <translation>CSV に書き出す</translation>
    </message>
    <message>
        <source>Export Image</source>
        <translation>画像に書き出す</translation>
    </message>
    <message>
        <source>Export failed</source>
        <translation>書き出しに失敗しました</translation>
    </message>
    <message>
        <source>Export waveform data</source>
        <translation>波形データを書き出す</translation>
    </message>
    <message>
        <source>Exported: %1</source>
        <translation>書き出しました: %1</translation>
    </message>
    <message>
        <source>Fall time</source>
        <translation>立ち下がり時間</translation>
    </message>
    <message>
        <source>Fill</source>
        <translation>塗り</translation>
    </message>
    <message>
        <source>Fill colour</source>
        <translation>塗りの色</translation>
    </message>
    <message>
        <source>Filled</source>
        <translation>塗りつぶし</translation>
    </message>
    <message>
        <source>Filter parts by category</source>
        <translation>カテゴリで部品を絞り込む</translation>
    </message>
    <message>
        <source>Finished: HTTP %1, %2 bytes received, error %3 (%4)</source>
        <translation>完了: HTTP %1、%2 バイト受信、エラー %3（%4）</translation>
    </message>
    <message>
        <source>Fit to Sheet</source>
        <translation>用紙に合わせる</translation>
    </message>
    <message>
        <source>Fit to Sheet (%1)</source>
        <translation>用紙に合わせる（%1）</translation>
    </message>
    <message>
        <source>Fit to Window</source>
        <translation>ウィンドウに合わせる</translation>
    </message>
    <message>
        <source>Fit to Window (%1)</source>
        <translation>ウィンドウに合わせる（%1）</translation>
    </message>
    <message>
        <source>Fit to sheet</source>
        <translation>用紙に合わせる</translation>
    </message>
    <message>
        <source>Flip horizontally</source>
        <translation>左右反転</translation>
    </message>
    <message>
        <source>Flip vertically</source>
        <translation>上下反転</translation>
    </message>
    <message>
        <source>Follow System</source>
        <translation>システムに従う</translation>
    </message>
    <message>
        <source>Font</source>
        <translation>フォント</translation>
    </message>
    <message>
        <source>Forward drop Vf</source>
        <translation>順方向電圧 Vf</translation>
    </message>
    <message>
        <source>Fourier</source>
        <translation>フーリエ</translation>
    </message>
    <message>
        <source>Fourier analysis</source>
        <translation>フーリエ解析</translation>
    </message>
    <message>
        <source>Fourier analysis done: %1 samples, %2 segment(s), step %3, resolution %4 (%5 window, DC removed)</source>
        <translation>フーリエ解析完了: %1 サンプル、%2 セグメント、ステップ %3、分解能 %4（%5 窓、直流除去）</translation>
    </message>
    <message>
        <source>Fourier analysis produced no spectrum; check the stop time and step.</source>
        <translation>フーリエ解析でスペクトルが得られません。停止時間とステップを確認してください。</translation>
    </message>
    <message>
        <source>Frequency</source>
        <translation>周波数</translation>
    </message>
    <message>
        <source>Frequency (%1)</source>
        <translation>周波数 (%1)</translation>
    </message>
    <message>
        <source>Frequency (Hz)</source>
        <translation>周波数（Hz）</translation>
    </message>
    <message>
        <source>GND (main)</source>
        <translation>GND（主）</translation>
    </message>
    <message>
        <source>Gain</source>
        <translation>ゲイン</translation>
    </message>
    <message>
        <source>Gain-bandwidth (Hz)</source>
        <translation>利得帯域幅（Hz）</translation>
    </message>
    <message>
        <source>Gain-bandwidth product. The dominant pole sits at GBW / A0;
0 means no bandwidth limit (ideal).</source>
        <translation>利得帯域幅積。主極は GBW / A0 の位置になります。
0 は帯域制限なし（理想）を意味します。</translation>
    </message>
    <message>
        <source>Giving up on %1: received %2 bytes in %3 ms</source>
        <translation>%1 を断念します: %3 ms で %2 バイト受信</translation>
    </message>
    <message>
        <source>Got it</source>
        <translation>了解</translation>
    </message>
    <message>
        <source>Grid size</source>
        <translation>グリッド間隔</translation>
    </message>
    <message>
        <source>Ground</source>
        <translation>グランド</translation>
    </message>
    <message>
        <source>Ground type</source>
        <translation>グランドの種類</translation>
    </message>
    <message>
        <source>Ground: left-click to place, right-click to cancel</source>
        <translation>グランド：左クリックで配置、右クリックでキャンセル</translation>
    </message>
    <message>
        <source>Hamming</source>
        <translation>ハミング窓</translation>
    </message>
    <message>
        <source>Hann</source>
        <translation>ハン窓</translation>
    </message>
    <message>
        <source>Hex</source>
        <translation>16 進</translation>
    </message>
    <message>
        <source>Hide panel</source>
        <translation>パネルを隠す</translation>
    </message>
    <message>
        <source>High level (V)</source>
        <translation>ハイレベル（V）</translation>
    </message>
    <message>
        <source>High level must be greater than 0</source>
        <translation>ハイレベルは 0 より大きくしてください</translation>
    </message>
    <message>
        <source>IGBT</source>
        <translation>IGBT</translation>
    </message>
    <message>
        <source>Inductance must not be negative</source>
        <translation>インダクタンスは負にできません</translation>
    </message>
    <message>
        <source>Inductor</source>
        <translation>コイル</translation>
    </message>
    <message>
        <source>Initial value</source>
        <translation>初期値</translation>
    </message>
    <message>
        <source>Input bias current (A)</source>
        <translation>入力バイアス電流（A）</translation>
    </message>
    <message>
        <source>Input offset (V)</source>
        <translation>入力オフセット（V）</translation>
    </message>
    <message>
        <source>Input offset voltage: shifts the +/− input difference.</source>
        <translation>入力オフセット電圧。+ 入力と − 入力の差をずらします。</translation>
    </message>
    <message>
        <source>Input resistance (Ω)</source>
        <translation>入力抵抗（Ω）</translation>
    </message>
    <message>
        <source>Insert a text box on the sheet (%1)</source>
        <translation>用紙にテキストボックスを挿入（%1）</translation>
    </message>
    <message>
        <source>Install did not finish (exit code %1). Installer kept at: %2%3</source>
        <translation>インストールが完了しませんでした（終了コード %1）。インストーラの場所: %2%3</translation>
    </message>
    <message>
        <source>Install finished and the installer was removed. Restart the application to use the new version.</source>
        <translation>インストールが完了し、インストーラは削除されました。新しいバージョンを使うにはアプリを再起動してください。</translation>
    </message>
    <message>
        <source>Installed</source>
        <translation>インストール済み</translation>
    </message>
    <message>
        <source>Installer downloaded: %1</source>
        <translation>インストーラをダウンロードしました: %1</translation>
    </message>
    <message>
        <source>Installing, confirm in the authorization window…</source>
        <translation>インストール中です。認証ウィンドウで確認してください…</translation>
    </message>
    <message>
        <source>JSON parse error: %1</source>
        <translation>JSON の解析エラー: %1</translation>
    </message>
    <message>
        <source>LED</source>
        <translation>LED</translation>
    </message>
    <message>
        <source>Landscape</source>
        <translation>横</translation>
    </message>
    <message>
        <source>Language</source>
        <translation>言語</translation>
    </message>
    <message>
        <source>Later</source>
        <translation>後で</translation>
    </message>
    <message>
        <source>Library</source>
        <translation>ライブラリ</translation>
    </message>
    <message>
        <source>Light</source>
        <translation>ライト</translation>
    </message>
    <message>
        <source>Line</source>
        <translation>直線</translation>
    </message>
    <message>
        <source>Line: click to set the start, click again to finish, hold Shift for horizontal or vertical, right-click to cancel</source>
        <translation>直線: クリックで始点を決め、もう一度クリックで確定します。Shift で水平・垂直、右クリックでキャンセル</translation>
    </message>
    <message>
        <source>Live Scope</source>
        <translation>ライブスコープ</translation>
    </message>
    <message>
        <source>Live Scope — Circuit Master</source>
        <translation>ライブスコープ — サーキットマスター</translation>
    </message>
    <message>
        <source>Live scope started: it keeps simulating; switch back to Static Waveforms or close the panel to stop.</source>
        <translation>ライブスコープを開始しました。シミュレーションは継続します。止めるには静的波形に戻すかパネルを閉じてください。</translation>
    </message>
    <message>
        <source>Live simulation starting…</source>
        <translation>ライブシミュレーションを開始しています…</translation>
    </message>
    <message>
        <source>Live simulation stopped: %1</source>
        <translation>ライブシミュレーションを停止しました: %1</translation>
    </message>
    <message>
        <source>Location:</source>
        <translation>場所:</translation>
    </message>
    <message>
        <source>Logic gate</source>
        <translation>論理ゲート</translation>
    </message>
    <message>
        <source>Magnitude (dB)</source>
        <translation>振幅（dB）</translation>
    </message>
    <message>
        <source>Main toolbar</source>
        <translation>メインツールバー</translation>
    </message>
    <message>
        <source>Max Step</source>
        <translation>最大ステップ</translation>
    </message>
    <message>
        <source>Maximize</source>
        <translation>最大化</translation>
    </message>
    <message>
        <source>Measurement</source>
        <translation>測定</translation>
    </message>
    <message>
        <source>Measurement probe</source>
        <translation>測定プローブ</translation>
    </message>
    <message>
        <source>Minimize</source>
        <translation>最小化</translation>
    </message>
    <message>
        <source>Mirror %1</source>
        <translation>%1 を反転</translation>
    </message>
    <message>
        <source>Modulation index</source>
        <translation>変調指数</translation>
    </message>
    <message>
        <source>Multimeter</source>
        <translation>マルチメータ</translation>
    </message>
    <message>
        <source>Multimeter readings:</source>
        <translation>マルチメータの読み値:</translation>
    </message>
    <message>
        <source>N-MOSFET</source>
        <translation>N チャネル MOSFET</translation>
    </message>
    <message>
        <source>N-channel MOSFET</source>
        <translation>N チャネル MOSFET</translation>
    </message>
    <message>
        <source>NOT gate</source>
        <translation>NOT ゲート</translation>
    </message>
    <message>
        <source>NPN transistor</source>
        <translation>NPN トランジスタ</translation>
    </message>
    <message>
        <source>Name:</source>
        <translation>名前:</translation>
    </message>
    <message>
        <source>Net label</source>
        <translation>ネットラベル</translation>
    </message>
    <message>
        <source>Net label: left-click to place, right-click to cancel</source>
        <translation>ネットラベル：左クリックで配置、右クリックでキャンセル</translation>
    </message>
    <message>
        <source>Net labels with the same name are merged into one net, so no wire is needed.</source>
        <translation>同じ名前のネットラベルは 1 つのネットに統合されるため、配線は不要です。</translation>
    </message>
    <message>
        <source>Net name</source>
        <translation>ネット名</translation>
    </message>
    <message>
        <source>New Tab</source>
        <translation>新しいタブ</translation>
    </message>
    <message>
        <source>New blank circuit (new tab).</source>
        <translation>新しい空の回路（新しいタブ）。</translation>
    </message>
    <message>
        <source>New blank circuit: drop parts from the library on the left, or load an example from Simulate → Example Circuits.</source>
        <translation>新しい空の回路です。左のライブラリから部品をドロップするか、「シミュレーション → サンプル回路」から例を読み込んでください。</translation>
    </message>
    <message>
        <source>New version available</source>
        <translation>新しいバージョンがあります</translation>
    </message>
    <message>
        <source>Newton iteration did not converge in 500 steps; check the loops with diodes or switches.</source>
        <translation>Newton 反復が 500 ステップで収束しませんでした。ダイオードやスイッチを含むループを確認してください。</translation>
    </message>
    <message>
        <source>Next Tab</source>
        <translation>次のタブ</translation>
    </message>
    <message>
        <source>Next page</source>
        <translation>次のページ</translation>
    </message>
    <message>
        <source>No GND in the circuit; %1 is used as the reference node (0 V).</source>
        <translation>回路に GND がありません。%1 を基準ノード（0 V）として使います。</translation>
    </message>
    <message>
        <source>No GND in the circuit; the negative terminal of multimeter %1 is used as the reference (0 V).</source>
        <translation>回路に GND がありません。マルチメータ %1 の負極を基準（0 V）として使います。</translation>
    </message>
    <message>
        <source>No package matches this system; download it manually from the release page: %1</source>
        <translation>このシステムに合うパッケージがありません。リリースページから手動でダウンロードしてください: %1</translation>
    </message>
    <message>
        <source>No test points in the circuit, the waveform is empty.
Add a voltage (TP) or current (IP) test point and run again.</source>
        <translation>回路にテストポイントがないため、波形は空です。
電圧（TP）または電流（IP）のテストポイントを追加して再実行してください。</translation>
    </message>
    <message>
        <source>No test points, the waveform is empty.</source>
        <translation>テストポイントがないため、波形は空です。</translation>
    </message>
    <message>
        <source>No update manifest URL available</source>
        <translation>更新マニフェストの URL がありません</translation>
    </message>
    <message>
        <source>Node %1</source>
        <translation>ノード %1</translation>
    </message>
    <message>
        <source>Node %1 (%2)</source>
        <translation>ノード %1（%2）</translation>
    </message>
    <message>
        <source>Node voltages exceed a sane range (&gt;1 GV); check the circuit wiring.</source>
        <translation>ノード電圧が常識的な範囲（1 GV 超）を超えています。配線を確認してください。</translation>
    </message>
    <message>
        <source>Node voltages:</source>
        <translation>ノード電圧:</translation>
    </message>
    <message>
        <source>Nodes %1, branch unknowns %2, components %3</source>
        <translation>ノード %1、枝の未知数 %2、部品 %3</translation>
    </message>
    <message>
        <source>Noise</source>
        <translation>ノイズ</translation>
    </message>
    <message>
        <source>Non-polarized capacitor</source>
        <translation>無極性コンデンサ</translation>
    </message>
    <message>
        <source>Normally closed</source>
        <translation>常時閉</translation>
    </message>
    <message>
        <source>Normally closed (conducts while released)</source>
        <translation>常時閉（離した状態で導通）</translation>
    </message>
    <message>
        <source>Normally open</source>
        <translation>常時開</translation>
    </message>
    <message>
        <source>Not a Circuit Master circuit file.</source>
        <translation>サーキットマスターの回路ファイルではありません。</translation>
    </message>
    <message>
        <source>Not saved to a file yet</source>
        <translation>まだファイルに保存されていません</translation>
    </message>
    <message>
        <source>Note: limited by the point cap, the step is still coarser than the circuit dynamics, so switching waveforms will be distorted. Consider a stop time below %1.</source>
        <translation>注意: 点数上限に達したため、ステップが回路のダイナミクスに対してまだ粗く、スイッチング波形は歪みます。終了時刻を %1 未満にすることを検討してください。</translation>
    </message>
    <message>
        <source>Nothing to plot
Place a voltage (TP) or current (IP) test point and run again</source>
        <translation>描画するものがありません
電圧（TP）または電流（IP）のテストポイントを置いて再実行してください</translation>
    </message>
    <message>
        <source>OB2362 controller</source>
        <translation>OB2362 コントローラ</translation>
    </message>
    <message>
        <source>OK</source>
        <translation>OK</translation>
    </message>
    <message>
        <source>OR gate</source>
        <translation>OR ゲート</translation>
    </message>
    <message>
        <source>Off resistance (Ω)</source>
        <translation>オフ抵抗 (Ω)</translation>
    </message>
    <message>
        <source>Off resistance must be greater than the on resistance</source>
        <translation>オフ抵抗はオン抵抗より大きくしてください</translation>
    </message>
    <message>
        <source>Offset</source>
        <translation>オフセット</translation>
    </message>
    <message>
        <source>On resistance (Ω)</source>
        <translation>オン抵抗 (Ω)</translation>
    </message>
    <message>
        <source>On-state drop Vf</source>
        <translation>オン電圧 Vf</translation>
    </message>
    <message>
        <source>Op-amp</source>
        <translation>オペアンプ</translation>
    </message>
    <message>
        <source>Open</source>
        <translation>開く</translation>
    </message>
    <message>
        <source>Open Circuit</source>
        <translation>回路を開く</translation>
    </message>
    <message>
        <source>Open Containing Folder</source>
        <translation>フォルダを開く</translation>
    </message>
    <message>
        <source>Open File</source>
        <translation>ファイルを開く</translation>
    </message>
    <message>
        <source>Open failed</source>
        <translation>開けませんでした</translation>
    </message>
    <message>
        <source>Open-loop gain</source>
        <translation>開ループ利得</translation>
    </message>
    <message>
        <source>Opened: %1 (%2 components)</source>
        <translation>開きました: %1（部品 %2 個）</translation>
    </message>
    <message>
        <source>Operating point</source>
        <translation>動作点</translation>
    </message>
    <message>
        <source>Operating point analysis: steady-state values.</source>
        <translation>動作点解析: 定常状態の値。</translation>
    </message>
    <message>
        <source>Optocoupler</source>
        <translation>フォトカプラ</translation>
    </message>
    <message>
        <source>Orientation</source>
        <translation>向き</translation>
    </message>
    <message>
        <source>Orientation:</source>
        <translation>向き:</translation>
    </message>
    <message>
        <source>Output file:</source>
        <translation>出力ファイル:</translation>
    </message>
    <message>
        <source>Output high level. Low level is fixed at 0 V; input threshold is half of it (5% hysteresis).</source>
        <translation>出力のハイレベル。ローレベルは 0 V 固定、入力しきい値はその半分（ヒステリシス 5%）。</translation>
    </message>
    <message>
        <source>Output resistance (Ω)</source>
        <translation>出力抵抗（Ω）</translation>
    </message>
    <message>
        <source>Output swing high (V)</source>
        <translation>出力振幅 上側（V）</translation>
    </message>
    <message>
        <source>Output swing low (V)</source>
        <translation>出力振幅 下側（V）</translation>
    </message>
    <message>
        <source>P-MOSFET</source>
        <translation>P チャネル MOSFET</translation>
    </message>
    <message>
        <source>P-channel MOSFET</source>
        <translation>P チャネル MOSFET</translation>
    </message>
    <message>
        <source>PDF document</source>
        <translation>PDF 文書</translation>
    </message>
    <message>
        <source>PDF document (*.pdf)</source>
        <translation>PDF 文書 (*.pdf)</translation>
    </message>
    <message>
        <source>PGND (power)</source>
        <translation>PGND（パワー）</translation>
    </message>
    <message>
        <source>PNG image (*.png)</source>
        <translation>PNG 画像 (*.png)</translation>
    </message>
    <message>
        <source>PNG images (*.png)</source>
        <translation>PNG 画像 (*.png)</translation>
    </message>
    <message>
        <source>PNP transistor</source>
        <translation>PNP トランジスタ</translation>
    </message>
    <message>
        <source>Page %1 / %2</source>
        <translation>%1 / %2 ページ</translation>
    </message>
    <message>
        <source>Page Set&amp;up…</source>
        <translation>ページ設定(&amp;U)…</translation>
    </message>
    <message>
        <source>Page Setup</source>
        <translation>ページ設定</translation>
    </message>
    <message>
        <source>Page Setup…</source>
        <translation>ページ設定…</translation>
    </message>
    <message>
        <source>Page: %1</source>
        <translation>ページ: %1</translation>
    </message>
    <message>
        <source>Paper size</source>
        <translation>用紙サイズ</translation>
    </message>
    <message>
        <source>Paper size and orientation for this sheet</source>
        <translation>このシートの用紙サイズと向き</translation>
    </message>
    <message>
        <source>Paper:</source>
        <translation>用紙:</translation>
    </message>
    <message>
        <source>Paste</source>
        <translation>貼り付け</translation>
    </message>
    <message>
        <source>Pause</source>
        <translation>一時停止</translation>
    </message>
    <message>
        <source>Period</source>
        <translation>周期</translation>
    </message>
    <message>
        <source>Phase °</source>
        <translation>位相 °</translation>
    </message>
    <message>
        <source>Pin %2 of %1 is floating, not connected to anything.</source>
        <translation>%1 のピン %2 が浮いており、どこにも接続されていません。</translation>
    </message>
    <message>
        <source>Place a ground (%1)</source>
        <translation>グランドを配置 (%1)</translation>
    </message>
    <message>
        <source>Place a net label (%1)</source>
        <translation>ネットラベルを配置 (%1)</translation>
    </message>
    <message>
        <source>Place some parts and wire them up first.</source>
        <translation>まず部品を置いて配線してください。</translation>
    </message>
    <message>
        <source>Point size (4 to 200)</source>
        <translation>文字サイズ（4〜200）</translation>
    </message>
    <message>
        <source>Points</source>
        <translation>点数</translation>
    </message>
    <message>
        <source>Polarized capacitor</source>
        <translation>有極性コンデンサ</translation>
    </message>
    <message>
        <source>Portable</source>
        <translation>ポータブル版</translation>
    </message>
    <message>
        <source>Portable package downloaded to %1; unzip it over the original folder</source>
        <translation>ポータブル版を %1 にダウンロードしました。元のフォルダに上書き展開してください</translation>
    </message>
    <message>
        <source>Portrait</source>
        <translation>縦</translation>
    </message>
    <message>
        <source>Potentiometer</source>
        <translation>可変抵抗</translation>
    </message>
    <message>
        <source>Power pins</source>
        <translation>電源ピン</translation>
    </message>
    <message>
        <source>Previous Tab</source>
        <translation>前のタブ</translation>
    </message>
    <message>
        <source>Previous page</source>
        <translation>前のページ</translation>
    </message>
    <message>
        <source>Primary + auxiliary + secondary</source>
        <translation>一次 + 補助 + 二次</translation>
    </message>
    <message>
        <source>Primary inductance L1</source>
        <translation>一次インダクタンス L1</translation>
    </message>
    <message>
        <source>Print</source>
        <translation>印刷</translation>
    </message>
    <message>
        <source>Print this sheet</source>
        <translation>このシートを印刷</translation>
    </message>
    <message>
        <source>Print to file</source>
        <translation>ファイルに印刷</translation>
    </message>
    <message>
        <source>Print to file (PDF)</source>
        <translation>ファイルに印刷（PDF）</translation>
    </message>
    <message>
        <source>Printed to: %1</source>
        <translation>印刷しました: %1</translation>
    </message>
    <message>
        <source>Printer</source>
        <translation>プリンタ</translation>
    </message>
    <message>
        <source>Probe I(dc): %1</source>
        <translation>プローブ I(dc): %1</translation>
    </message>
    <message>
        <source>Probe I(pp): %1</source>
        <translation>プローブ I(pp): %1</translation>
    </message>
    <message>
        <source>Probe I(rms): %1</source>
        <translation>プローブ I(rms): %1</translation>
    </message>
    <message>
        <source>Probe V(dc): %1</source>
        <translation>プローブ V(dc): %1</translation>
    </message>
    <message>
        <source>Probe V(pp): %1</source>
        <translation>プローブ V(pp): %1</translation>
    </message>
    <message>
        <source>Probe V(rms): %1</source>
        <translation>プローブ V(rms): %1</translation>
    </message>
    <message>
        <source>Probe f: %1</source>
        <translation>プローブ f: %1</translation>
    </message>
    <message>
        <source>Properties</source>
        <translation>プロパティ</translation>
    </message>
    <message>
        <source>Published %1. %2</source>
        <translation>%1 に公開されました。%2</translation>
    </message>
    <message>
        <source>Pulse current source</source>
        <translation>パルス電流源</translation>
    </message>
    <message>
        <source>Pulse value</source>
        <translation>パルス値</translation>
    </message>
    <message>
        <source>Pulse voltage source</source>
        <translation>パルス電圧源</translation>
    </message>
    <message>
        <source>Pulse width</source>
        <translation>パルス幅</translation>
    </message>
    <message>
        <source>Push button</source>
        <translation>押しボタン</translation>
    </message>
    <message>
        <source>Quick Start</source>
        <translation>クイックスタート</translation>
    </message>
    <message>
        <source>RMS</source>
        <translation>RMS</translation>
    </message>
    <message>
        <source>Range</source>
        <translation>レンジ</translation>
    </message>
    <message>
        <source>Rated voltage (V)</source>
        <translation>定格電圧 (V)</translation>
    </message>
    <message>
        <source>Rated voltage must be greater than 0</source>
        <translation>定格電圧は 0 より大きい値にしてください</translation>
    </message>
    <message>
        <source>Rated voltage: the capacitor breaks down when the voltage across it exceeds this</source>
        <translation>定格電圧：両端の電圧がこれを超えるとコンデンサが破壊されます</translation>
    </message>
    <message>
        <source>Re-pick the scale from the current waveform (use after setting Volt/div manually)</source>
        <translation>現在の波形からスケールを取り直します（V/div を手動で設定した後に使います）</translation>
    </message>
    <message>
        <source>Recover unsaved work?</source>
        <translation>未保存の作業を復元しますか？</translation>
    </message>
    <message>
        <source>Recovered %1 circuit(s).</source>
        <translation>%1 件の回路を復元しました。</translation>
    </message>
    <message>
        <source>Recovered circuit</source>
        <translation>復元した回路</translation>
    </message>
    <message>
        <source>Recovered files discarded.</source>
        <translation>復元したファイルを破棄しました。</translation>
    </message>
    <message>
        <source>Rectangle</source>
        <translation>矩形</translation>
    </message>
    <message>
        <source>Rectangle: click to set the first corner, click again to finish, hold Shift for a square, right-click to cancel</source>
        <translation>矩形: クリックで 1 点目を決め、もう一度クリックで確定します。Shift で正方形、右クリックでキャンセル</translation>
    </message>
    <message>
        <source>Rectangular</source>
        <translation>矩形窓</translation>
    </message>
    <message>
        <source>Redo</source>
        <translation>やり直し</translation>
    </message>
    <message>
        <source>Reference Vref</source>
        <translation>基準電圧 Vref</translation>
    </message>
    <message>
        <source>Relay</source>
        <translation>リレー</translation>
    </message>
    <message>
        <source>Relay 1 NC</source>
        <translation>リレー（常閉1つ）</translation>
    </message>
    <message>
        <source>Relay 1 NO</source>
        <translation>リレー（常開1つ）</translation>
    </message>
    <message>
        <source>Relay 1 NO + 1 NC</source>
        <translation>リレー（NO+NC 1組）</translation>
    </message>
    <message>
        <source>Relay 2 NC</source>
        <translation>リレー（常閉2つ）</translation>
    </message>
    <message>
        <source>Relay 2 NO</source>
        <translation>リレー（常開2つ）</translation>
    </message>
    <message>
        <source>Relay 2 NO + 2 NC</source>
        <translation>リレー（NO+NC 2組）</translation>
    </message>
    <message>
        <source>Request timed out</source>
        <translation>リクエストがタイムアウトしました</translation>
    </message>
    <message>
        <source>Reset label positions</source>
        <translation>ラベルの位置を戻す</translation>
    </message>
    <message>
        <source>Resistance</source>
        <translation>抵抗値</translation>
    </message>
    <message>
        <source>Resistance between the switch terminals when it is closed</source>
        <translation>スイッチが閉じているときの端子間抵抗</translation>
    </message>
    <message>
        <source>Resistance between the switch terminals when it is open</source>
        <translation>スイッチが開いているときの端子間抵抗</translation>
    </message>
    <message>
        <source>Resistance must be greater than 0</source>
        <translation>抵抗は 0 より大きくしてください</translation>
    </message>
    <message>
        <source>Resistor</source>
        <translation>抵抗</translation>
    </message>
    <message>
        <source>Restore</source>
        <translation>復元</translation>
    </message>
    <message>
        <source>Restore Defaults</source>
        <translation>既定に戻す</translation>
    </message>
    <message>
        <source>Resume</source>
        <translation>再開</translation>
    </message>
    <message>
        <source>Retrying with another mirror (%1/%2)…</source>
        <translation>別のミラーで再試行します（%1/%2）…</translation>
    </message>
    <message>
        <source>Right align</source>
        <translation>右揃え</translation>
    </message>
    <message>
        <source>Rise time</source>
        <translation>立ち上がり時間</translation>
    </message>
    <message>
        <source>Rotate 90°</source>
        <translation>90° 回転</translation>
    </message>
    <message>
        <source>Run Again</source>
        <translation>再実行</translation>
    </message>
    <message>
        <source>Run Simulation</source>
        <translation>シミュレーション実行</translation>
    </message>
    <message>
        <source>Run Simulation (%1)</source>
        <translation>シミュレーション実行（%1）</translation>
    </message>
    <message>
        <source>Run Simulation (F5)</source>
        <translation>シミュレーション実行（F5）</translation>
    </message>
    <message>
        <source>SPDT switch</source>
        <translation>単極双投スイッチ</translation>
    </message>
    <message>
        <source>Saturation Vce(sat)</source>
        <translation>飽和電圧 Vce(sat)</translation>
    </message>
    <message>
        <source>Save</source>
        <translation>保存</translation>
    </message>
    <message>
        <source>Save &amp;As…</source>
        <translation>名前を付けて保存(&amp;A)…</translation>
    </message>
    <message>
        <source>Save Changes</source>
        <translation>変更を保存</translation>
    </message>
    <message>
        <source>Save Circuit</source>
        <translation>回路を保存</translation>
    </message>
    <message>
        <source>Save failed</source>
        <translation>保存に失敗しました</translation>
    </message>
    <message>
        <source>Saved to %1</source>
        <translation>%1 に保存しました</translation>
    </message>
    <message>
        <source>Saved: %1</source>
        <translation>保存しました: %1</translation>
    </message>
    <message>
        <source>Saving</source>
        <translation>保存</translation>
    </message>
    <message>
        <source>Sawtooth</source>
        <translation>のこぎり波</translation>
    </message>
    <message>
        <source>Scale:</source>
        <translation>スケール:</translation>
    </message>
    <message>
        <source>Search parts…</source>
        <translation>部品を検索…</translation>
    </message>
    <message>
        <source>Secondary dot at bottom (inverted)</source>
        <translation>ドットが下（逆相）</translation>
    </message>
    <message>
        <source>Segments</source>
        <translation>セグメント数</translation>
    </message>
    <message>
        <source>Select</source>
        <translation>選択</translation>
    </message>
    <message>
        <source>Select All</source>
        <translation>すべて選択</translation>
    </message>
    <message>
        <source>Select a part on the schematic
to edit its parameters</source>
        <translation>回路図上の部品を選択すると
パラメータを編集できます</translation>
    </message>
    <message>
        <source>Select mode: drag to move, double-click to edit, click a pin to draw a wire, %1 to rotate</source>
        <translation>選択モード: ドラッグで移動、ダブルクリックで編集、ピンをクリックして配線、%1 で回転</translation>
    </message>
    <message>
        <source>Select mode: drag to move, double-click to edit, click a pin to draw a wire, Space to rotate</source>
        <translation>選択モード: ドラッグで移動、ダブルクリックで編集、ピンをクリックして配線、Space で回転</translation>
    </message>
    <message>
        <source>Select/move parts (%1)</source>
        <translation>部品の選択・移動（%1）</translation>
    </message>
    <message>
        <source>Semiconductors</source>
        <translation>半導体</translation>
    </message>
    <message>
        <source>Sent to printer: %1</source>
        <translation>プリンタに送信しました: %1</translation>
    </message>
    <message>
        <source>Series resistance at the output; the output sags under load.</source>
        <translation>出力の直列抵抗。負荷をかけると出力が下がります。</translation>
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
        <translation>図形</translation>
    </message>
    <message>
        <source>Shortcut</source>
        <translation>ショートカット</translation>
    </message>
    <message>
        <source>Shortcuts</source>
        <translation>ショートカット</translation>
    </message>
    <message>
        <source>Show Grid</source>
        <translation>グリッドを表示</translation>
    </message>
    <message>
        <source>Signal frequency; for noise it is the sample update rate</source>
        <translation>信号周波数（ノイズの場合はサンプリング更新レート）</translation>
    </message>
    <message>
        <source>Signal generator</source>
        <translation>信号発生器</translation>
    </message>
    <message>
        <source>Signals</source>
        <translation>信号</translation>
    </message>
    <message>
        <source>Simulation failed</source>
        <translation>シミュレーションに失敗しました</translation>
    </message>
    <message>
        <source>Simulation is running, but the circuit has no test points so the waveform is empty. Place a TP / IP to see curves.</source>
        <translation>シミュレーションは動作中ですが、回路にテストポイントがないため波形は空です。曲線を見るには TP / IP を置いてください。</translation>
    </message>
    <message>
        <source>Simulation running: click Waveform Monitor to see the traces, Stop Simulation to end.</source>
        <translation>シミュレーション実行中です。波形モニタをクリックすると波形が見られます。終了するにはシミュレーション停止を押してください。</translation>
    </message>
    <message>
        <source>Sine</source>
        <translation>正弦波</translation>
    </message>
    <message>
        <source>Single winding</source>
        <translation>単一巻線</translation>
    </message>
    <message>
        <source>Singular linear system (tiny pivot at row %1)</source>
        <translation>線形系が特異です（行 %1 のピボットが極小）</translation>
    </message>
    <message>
        <source>Size</source>
        <translation>サイズ</translation>
    </message>
    <message>
        <source>Size must be between 4 and 200</source>
        <translation>サイズは 4〜200 の範囲で指定してください</translation>
    </message>
    <message>
        <source>Slew rate (V/µs)</source>
        <translation>スルーレート（V/µs）</translation>
    </message>
    <message>
        <source>Snap Wires to Grid</source>
        <translation>配線をグリッドに吸着</translation>
    </message>
    <message>
        <source>Snap wire corners to the grid, fixing offsets left by older paste</source>
        <translation>配線の角をグリッドに吸着させ、以前の貼り付けで生じたずれを直します</translation>
    </message>
    <message>
        <source>Sources</source>
        <translation>電源</translation>
    </message>
    <message>
        <source>Space</source>
        <translation>スペース</translation>
    </message>
    <message>
        <source>Square</source>
        <translation>矩形波</translation>
    </message>
    <message>
        <source>Start</source>
        <translation>開始</translation>
    </message>
    <message>
        <source>Static Waveforms</source>
        <translation>静的波形</translation>
    </message>
    <message>
        <source>Stop</source>
        <translation>停止</translation>
    </message>
    <message>
        <source>Stop Simulation</source>
        <translation>シミュレーション停止</translation>
    </message>
    <message>
        <source>Stop Time</source>
        <translation>終了時刻</translation>
    </message>
    <message>
        <source>Stop the running live scope</source>
        <translation>実行中のライブスコープを止める</translation>
    </message>
    <message>
        <source>Stroke colour</source>
        <translation>線の色</translation>
    </message>
    <message>
        <source>Stroke width, in canvas units (0.5 to 20)</source>
        <translation>線幅（キャンバス単位、0.5〜20）</translation>
    </message>
    <message>
        <source>Switch</source>
        <translation>スイッチ</translation>
    </message>
    <message>
        <source>Switch %1 %2</source>
        <translation>スイッチ %1 %2</translation>
    </message>
    <message>
        <source>Switch %1 position %2</source>
        <translation>スイッチ %1 位置 %2</translation>
    </message>
    <message>
        <source>Switch closed</source>
        <translation>スイッチ閉</translation>
    </message>
    <message>
        <source>Switch in position 1</source>
        <translation>スイッチ位置 1</translation>
    </message>
    <message>
        <source>Switches</source>
        <translation>スイッチ</translation>
    </message>
    <message>
        <source>TL431 reference</source>
        <translation>TL431 リファレンス</translation>
    </message>
    <message>
        <source>Text</source>
        <translation>テキスト</translation>
    </message>
    <message>
        <source>Text Box</source>
        <translation>テキストボックス</translation>
    </message>
    <message>
        <source>Text box</source>
        <translation>テキストボックス</translation>
    </message>
    <message>
        <source>Text box: move the mouse to position it, left-click to place, right-click to cancel</source>
        <translation>テキストボックス: マウスで位置を決め、左クリックで配置、右クリックでキャンセル</translation>
    </message>
    <message>
        <source>Text colour</source>
        <translation>文字の色</translation>
    </message>
    <message>
        <source>That file is already open in a tab: %1</source>
        <translation>そのファイルはすでにタブで開いています: %1</translation>
    </message>
    <message>
        <source>The application did not exit cleanly last time; %1 unsaved circuit(s) were recovered.

%2

Restore them?</source>
        <translation>前回アプリが正常に終了しませんでした。未保存の回路を %1 件復元しました。

%2

復元しますか？</translation>
    </message>
    <message>
        <source>The circuit has no main ground symbol (GND). Place a GND and connect it, otherwise the reference node is undefined (AGND/DGND/PGND/EARTH do not count; a multimeter's negative terminal works as a reference too).</source>
        <translation>回路に主グランド記号（GND）がありません。GND を置いて接続してください。接続しないと基準ノードが定まりません（AGND/DGND/PGND/EARTH は対象外です。マルチメータの負極も基準として使えます）。</translation>
    </message>
    <message>
        <source>The circuit has no solvable nodes.</source>
        <translation>回路に解けるノードがありません。</translation>
    </message>
    <message>
        <source>The circuit has no solvable nodes. Place parts and wire them together.</source>
        <translation>回路に解けるノードがありません。部品を置いて配線してください。</translation>
    </message>
    <message>
        <source>The downloaded file did not match its checksum, trying another mirror (%1/%2)…</source>
        <translation>ダウンロードしたファイルのチェックサムが一致しません。別のミラーを試します（%1/%2）…</translation>
    </message>
    <message>
        <source>The example has no components.</source>
        <translation>サンプルに部品がありません。</translation>
    </message>
    <message>
        <source>The installer has started; the package is cleaned up automatically once you finish</source>
        <translation>インストーラを起動しました。完了するとパッケージは自動で削除されます</translation>
    </message>
    <message>
        <source>The interface language applies after a restart.</source>
        <translation>表示言語は再起動後に反映されます。</translation>
    </message>
    <message>
        <source>The interface language has been changed. Restart the application to apply it.</source>
        <translation>表示言語を変更しました。反映するにはアプリを再起動してください。</translation>
    </message>
    <message>
        <source>The manifest has no download URL</source>
        <translation>マニフェストにダウンロード URL がありません</translation>
    </message>
    <message>
        <source>The manifest has no usable version field</source>
        <translation>マニフェストに有効なバージョン情報がありません</translation>
    </message>
    <message>
        <source>The net name cannot be empty</source>
        <translation>ネット名は空にできません</translation>
    </message>
    <message>
        <source>The recovery record has no id.</source>
        <translation>復元記録に id がありません。</translation>
    </message>
    <message>
        <source>The solution contains non-finite values; the circuit may be diverging.</source>
        <translation>解に非有限値が含まれています。回路が発散している可能性があります。</translation>
    </message>
    <message>
        <source>The turns ratio must be positive</source>
        <translation>巻数比は正の値にしてください</translation>
    </message>
    <message>
        <source>The waveform monitor needs a GND symbol. This circuit has none, so only multimeter readings are available.</source>
        <translation>波形モニタには GND 記号が必要です。この回路にはないため、マルチメータの読み値だけが使えます。</translation>
    </message>
    <message>
        <source>Theme</source>
        <translation>テーマ</translation>
    </message>
    <message>
        <source>There is nothing on the schematic to export.</source>
        <translation>書き出せるものが回路図にありません。</translation>
    </message>
    <message>
        <source>This mirror is too slow, switching</source>
        <translation>このミラーは遅すぎるため切り替えます</translation>
    </message>
    <message>
        <source>This mirror sent no data, switching</source>
        <translation>このミラーからデータが来ないため切り替えます</translation>
    </message>
    <message>
        <source>This parameter is unitless; enter a plain number</source>
        <translation>このパラメータは無次元です。数値のみ入力してください</translation>
    </message>
    <message>
        <source>This release has no manifest</source>
        <translation>このリリースにはマニフェストがありません</translation>
    </message>
    <message>
        <source>Threshold Vth</source>
        <translation>しきい値 Vth</translation>
    </message>
    <message>
        <source>Time (%1)</source>
        <translation>時間（%1）</translation>
    </message>
    <message>
        <source>Time/div</source>
        <translation>時間/div</translation>
    </message>
    <message>
        <source>Tip: %1 is an AC range and needs one full period (%2 Hz → %3) before it reads; the current stop time %4 is too short, readings will show dashes.</source>
        <translation>ヒント: %1 は AC レンジで、読み取るには 1 周期分（%2 Hz → %3）が必要です。現在の終了時刻 %4 は短すぎるため、読み値は「—」になります。</translation>
    </message>
    <message>
        <source>Tip: a capacitor breaks down when the voltage across it exceeds its rated voltage.</source>
        <translation>ヒント: コンデンサは両端の電圧が定格電圧を超えると破壊されます。</translation>
    </message>
    <message>
        <source>Tip: left-drag to select and move, double-click to edit, %1 to rotate; %2 runs the simulation.</source>
        <translation>ヒント: 左ドラッグで選択と移動、ダブルクリックで編集、%1 で回転、%2 でシミュレーション実行。</translation>
    </message>
    <message>
        <source>Tip: the max step %1 is coarser than the switching dynamics (suggest ≤ %2), the waveforms will be distorted and the output may not resolve.</source>
        <translation>ヒント: 最大ステップ %1 はスイッチングのダイナミクスに対して粗すぎます（%2 以下を推奨）。波形が歪み、出力が正しく求まらない可能性があります。</translation>
    </message>
    <message>
        <source>Tip: the multimeter window opens only while the live simulation runs. Press %1, then click it.</source>
        <translation>ヒント: マルチメータウィンドウはライブシミュレーション中だけ開けます。%1 を押してからクリックしてください。</translation>
    </message>
    <message>
        <source>Tip: the positive terminal of an electrolytic capacitor is on pin 1; reversing it will break it down.</source>
        <translation>ヒント: 電解コンデンサの正極はピン 1 です。逆にすると破壊されます。</translation>
    </message>
    <message>
        <source>Tip: values may carry units (10kΩ, 4.7µF, 10mH, 5V, 1mA); without a unit the component default applies.</source>
        <translation>ヒント: 値には単位を付けられます（10kΩ、4.7µF、10mH、5V、1mA）。単位を省略すると部品の既定単位になります。</translation>
    </message>
    <message>
        <source>Too many steps; adjusted to %1 steps (step %2).</source>
        <translation>ステップ数が多すぎます。%1 ステップに調整しました（ステップ %2）。</translation>
    </message>
    <message>
        <source>Transformer</source>
        <translation>トランス</translation>
    </message>
    <message>
        <source>Transient</source>
        <translation>過渡</translation>
    </message>
    <message>
        <source>Transient analysis</source>
        <translation>過渡解析</translation>
    </message>
    <message>
        <source>Transient analysis done: %1 steps, step %2, ended at %3</source>
        <translation>過渡解析が完了しました: %1 ステップ、ステップ %2、終了 %3</translation>
    </message>
    <message>
        <source>Transient failed at t = %1: %2</source>
        <translation>過渡解析が t = %1 で失敗しました: %2</translation>
    </message>
    <message>
        <source>Triangle</source>
        <translation>三角波</translation>
    </message>
    <message>
        <source>Try %1/%2  %3</source>
        <translation>試行 %1/%2  %3</translation>
    </message>
    <message>
        <source>Turns ratio N1:N2</source>
        <translation>巻数比 N1:N2</translation>
    </message>
    <message>
        <source>Turns ratio N1:N2:N3</source>
        <translation>巻数比 N1:N2:N3</translation>
    </message>
    <message>
        <source>Type:</source>
        <translation>種類:</translation>
    </message>
    <message>
        <source>Unchecked: normally open, conducts while held during simulation.
Checked: normally closed, opens while held.</source>
        <translation>オフ: 常時開。シミュレーション中に押している間だけ導通します。
オン: 常時閉。押している間だけ開きます。</translation>
    </message>
    <message>
        <source>Undo</source>
        <translation>元に戻す</translation>
    </message>
    <message>
        <source>Unit mismatch, expected %1</source>
        <translation>単位が一致しません（%1 を想定）</translation>
    </message>
    <message>
        <source>Unknown component type "%1" (skipped).</source>
        <translation>不明な部品種別「%1」（スキップしました）。</translation>
    </message>
    <message>
        <source>Unknown error</source>
        <translation>不明なエラー</translation>
    </message>
    <message>
        <source>Unknown unit: %1</source>
        <translation>不明な単位: %1</translation>
    </message>
    <message>
        <source>Unknown value: %1</source>
        <translation>不明な値: %1</translation>
    </message>
    <message>
        <source>Unsaved</source>
        <translation>未保存</translation>
    </message>
    <message>
        <source>Untitled</source>
        <translation>無題</translation>
    </message>
    <message>
        <source>Update check failed: %1</source>
        <translation>更新の確認に失敗しました: %1</translation>
    </message>
    <message>
        <source>V+ / V- power pins</source>
        <translation>V+ / V- 電源ピン</translation>
    </message>
    <message>
        <source>Value</source>
        <translation>値</translation>
    </message>
    <message>
        <source>Value (F)</source>
        <translation>値（F）</translation>
    </message>
    <message>
        <source>Value (H)</source>
        <translation>値（H）</translation>
    </message>
    <message>
        <source>Value (Ω)</source>
        <translation>値（Ω）</translation>
    </message>
    <message>
        <source>Version %1 available (%2 packages)</source>
        <translation>バージョン %1 があります（%2 パッケージ）</translation>
    </message>
    <message>
        <source>Version %1 has been released</source>
        <translation>バージョン %1 が公開されました</translation>
    </message>
    <message>
        <source>Volt/div</source>
        <translation>V/div</translation>
    </message>
    <message>
        <source>Voltage (%1V)</source>
        <translation>電圧（%1V）</translation>
    </message>
    <message>
        <source>Voltage (V)</source>
        <translation>電圧（V）</translation>
    </message>
    <message>
        <source>Voltage must be greater than 0</source>
        <translation>電圧は 0 より大きい必要があります</translation>
    </message>
    <message>
        <source>Voltage probe</source>
        <translation>電圧プローブ</translation>
    </message>
    <message>
        <source>Voltage source</source>
        <translation>電圧源</translation>
    </message>
    <message>
        <source>Voltage-controlled current source</source>
        <translation>電圧制御電流源</translation>
    </message>
    <message>
        <source>Voltage-controlled voltage source</source>
        <translation>電圧制御電圧源</translation>
    </message>
    <message>
        <source>Volts per microsecond. 0 means unlimited.</source>
        <translation>1 マイクロ秒あたりの電圧。0 は無制限。</translation>
    </message>
    <message>
        <source>Warning: %1</source>
        <translation>警告: %1</translation>
    </message>
    <message>
        <source>Waveform</source>
        <translation>波形</translation>
    </message>
    <message>
        <source>Waveform Monitor</source>
        <translation>波形モニタ</translation>
    </message>
    <message>
        <source>Waveform Monitor — Circuit Master</source>
        <translation>波形モニタ — サーキットマスター</translation>
    </message>
    <message>
        <source>Waveform Viewer — %1 — Circuit Master</source>
        <translation>波形ビューア — %1 — サーキットマスター</translation>
    </message>
    <message>
        <source>Waveform monitor (%1): Static Waveforms / Live Scope tabs (available while simulating)</source>
        <translation>波形モニタ（%1）: 静的波形 / ライブスコープのタブ（シミュレーション中に使えます）</translation>
    </message>
    <message>
        <source>Width</source>
        <translation>幅</translation>
    </message>
    <message>
        <source>Width must be between 0.5 and 20</source>
        <translation>幅は 0.5〜20 の範囲で指定してください</translation>
    </message>
    <message>
        <source>Windings</source>
        <translation>巻線</translation>
    </message>
    <message>
        <source>Window</source>
        <translation>窓関数</translation>
    </message>
    <message>
        <source>Wiper</source>
        <translation>摺動子</translation>
    </message>
    <message>
        <source>Wiper position must be between 0 and 100 %</source>
        <translation>摺動子の位置は 0〜100 % の範囲で指定してください</translation>
    </message>
    <message>
        <source>Wiper position: 0 % = left end, 100 % = right end</source>
        <translation>摺動子の位置: 0 % = 左端、100 % = 右端</translation>
    </message>
    <message>
        <source>Wire</source>
        <translation>配線</translation>
    </message>
    <message>
        <source>Wire mode: click to add a corner, double-click or right-click to finish, Esc to cancel</source>
        <translation>配線モード: クリックで折れ点を追加、ダブルクリックまたは右クリックで確定、Esc でキャンセル</translation>
    </message>
    <message>
        <source>XNOR gate</source>
        <translation>XNOR ゲート</translation>
    </message>
    <message>
        <source>XOR gate</source>
        <translation>XOR ゲート</translation>
    </message>
    <message>
        <source>Zener diode</source>
        <translation>ツェナーダイオード</translation>
    </message>
    <message>
        <source>Zoom In</source>
        <translation>拡大</translation>
    </message>
    <message>
        <source>Zoom In (%1)</source>
        <translation>拡大（%1）</translation>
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
        <translation>ズーム率（クリックしてパーセントを入力）</translation>
    </message>
    <message>
        <source>e.g. -15</source>
        <translation>例: -15</translation>
    </message>
    <message>
        <source>e.g. 0%1</source>
        <translation>例: 0%1</translation>
    </message>
    <message>
        <source>e.g. 0.2</source>
        <translation>例: 0.2</translation>
    </message>
    <message>
        <source>e.g. 0.5</source>
        <translation>例: 0.5</translation>
    </message>
    <message>
        <source>e.g. 0.7</source>
        <translation>例: 0.7</translation>
    </message>
    <message>
        <source>e.g. 1</source>
        <translation>例: 1</translation>
    </message>
    <message>
        <source>e.g. 1.2</source>
        <translation>例: 1.2</translation>
    </message>
    <message>
        <source>e.g. 100</source>
        <translation>例: 100</translation>
    </message>
    <message>
        <source>e.g. 100:1</source>
        <translation>例: 100:1</translation>
    </message>
    <message>
        <source>e.g. 100k</source>
        <translation>例: 100k</translation>
    </message>
    <message>
        <source>e.g. 100n</source>
        <translation>例: 100n</translation>
    </message>
    <message>
        <source>e.g. 100nF / 1µF</source>
        <translation>例: 100nF / 1µF</translation>
    </message>
    <message>
        <source>e.g. 10k / 4.7u</source>
        <translation>例: 10k / 4.7u</translation>
    </message>
    <message>
        <source>e.g. 10kΩ / 4.7k</source>
        <translation>例: 10kΩ / 4.7k</translation>
    </message>
    <message>
        <source>e.g. 10mH</source>
        <translation>例: 10mH</translation>
    </message>
    <message>
        <source>e.g. 15</source>
        <translation>例: 15</translation>
    </message>
    <message>
        <source>e.g. 16</source>
        <translation>例: 16</translation>
    </message>
    <message>
        <source>e.g. 1G</source>
        <translation>例: 1G</translation>
    </message>
    <message>
        <source>e.g. 1M</source>
        <translation>例: 1M</translation>
    </message>
    <message>
        <source>e.g. 1kHz</source>
        <translation>例: 1kHz</translation>
    </message>
    <message>
        <source>e.g. 1m</source>
        <translation>例: 1m</translation>
    </message>
    <message>
        <source>e.g. 1ms</source>
        <translation>例: 1ms</translation>
    </message>
    <message>
        <source>e.g. 2</source>
        <translation>例: 2</translation>
    </message>
    <message>
        <source>e.g. 2 or 0.001</source>
        <translation>例: 2 または 0.001</translation>
    </message>
    <message>
        <source>e.g. 2.5</source>
        <translation>例: 2.5</translation>
    </message>
    <message>
        <source>e.g. 220%1</source>
        <translation>例: 220%1</translation>
    </message>
    <message>
        <source>e.g. 2M</source>
        <translation>例: 2M</translation>
    </message>
    <message>
        <source>e.g. 2m</source>
        <translation>例: 2m</translation>
    </message>
    <message>
        <source>e.g. 3</source>
        <translation>例: 3</translation>
    </message>
    <message>
        <source>e.g. 3.3</source>
        <translation>例: 3.3</translation>
    </message>
    <message>
        <source>e.g. 5%1</source>
        <translation>例: 5%1</translation>
    </message>
    <message>
        <source>e.g. 5.1</source>
        <translation>例: 5.1</translation>
    </message>
    <message>
        <source>e.g. 50</source>
        <translation>例: 50</translation>
    </message>
    <message>
        <source>e.g. 50Hz</source>
        <translation>例: 50Hz</translation>
    </message>
    <message>
        <source>e.g. VCC / GND_D / OUT</source>
        <translation>例: VCC / GND_D / OUT</translation>
    </message>
    <message>
        <source>landscape</source>
        <translation>横</translation>
    </message>
    <message>
        <source>pkexec not found, cannot install automatically: %1</source>
        <translation>pkexec が見つからないため自動インストールできません: %1</translation>
    </message>
    <message>
        <source>portrait</source>
        <translation>縦</translation>
    </message>
    <message>
        <source>t = %1  ·  %2/div  ·  step %3</source>
        <translation>t = %1  ·  %2/div  ·  ステップ %3</translation>
    </message>
    <message>
        <source>unknown error</source>
        <translation>不明なエラー</translation>
    </message>
    <message>
        <source>──────── Simulation ────────</source>
        <translation>──────── シミュレーション ────────</translation>
    </message>
    <message>
        <source>⚠ Could not restore the previous state: %1</source>
        <translation>⚠ 前回の状態を復元できませんでした: %1</translation>
    </message>
    <message>
        <source>⚠ No test points in the circuit, the waveform is empty. Place a voltage (TP) or current (IP) test point.</source>
        <translation>⚠ 回路にテストポイントがないため、波形は空です。電圧（TP）または電流（IP）のテストポイントを置いてください。</translation>
    </message>
    <message>
        <source>⚠ The circuit cannot be solved: %1</source>
        <translation>⚠ 回路を解けません: %1</translation>
    </message>
    <message>
        <source>⚠ The circuit changed a lot; the simulation restarts when you switch back</source>
        <translation>⚠ 回路が大きく変わったため、戻ったときにシミュレーションをやり直します</translation>
    </message>
    <message>
        <source>✔ Done in %1 ms</source>
        <translation>✔ %1 ms で完了</translation>
    </message>
    <message>
        <source>✘ Simulation failed: </source>
        <translation>✘ シミュレーションに失敗しました: </translation>
    </message>
    <message>
        <source>💥 %1 capacitor broke down: %2 exceeds its rated voltage %3</source>
        <translation>💥 %1 コンデンサが破壊されました：%2 が定格電圧 %3 を超えています</translation>
    </message>
    <message>
        <source>💥 %1 electrolytic capacitor broke down: reverse voltage %2</source>
        <translation>💥 %1 の電解コンデンサが破壊されました: 逆電圧 %2</translation>
    </message>
</context>
</TS>
