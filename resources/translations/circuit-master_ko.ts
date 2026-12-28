<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<!--
  한국어 翻译表。源码里的文案是英文（CSM_TR("Open File")），这里是 한국어 的译文。

  改完不用手动编译：构建时 lrelease 会把它编成 .qm 嵌进资源。
  源码里新增文案后跑一次：
      python3 scripts/update-translations.py
  （或构建 update_translations 目标）
  新条目会以空译文加入，界面在这些地方退回英文。
-->
<TS version="2.1" language="ko" sourcelanguage="en">
<context>
    <name>csm</name>
    <message>
        <source>
Waveform exceeds the range (scale locked), click Auto Scale to restore</source>
        <translation>
파형이 범위를 벗어났습니다(스케일 고정됨). 자동 스케일을 눌러 복원하세요</translation>
    </message>
    <message>
        <source> (This release has no changelog; open the release page.)</source>
        <translation> (이 버전에는 변경 내역이 없습니다. 릴리스 페이지를 여세요.)</translation>
    </message>
    <message>
        <source> (local)</source>
        <translation> (로컬)</translation>
    </message>
    <message>
        <source> comes before </source>
        <translation> 다음보다 앞에 옵니다: </translation>
    </message>
    <message>
        <source> is formatted as </source>
        <translation> 의 형식: </translation>
    </message>
    <message>
        <source> minutes</source>
        <translation> 분</translation>
    </message>
    <message>
        <source> mm</source>
        <translation> mm</translation>
    </message>
    <message>
        <source>"%1" has unsaved changes. Save them?</source>
        <translation>「%1」에 저장하지 않은 변경 사항이 있습니다. 저장할까요?</translation>
    </message>
    <message>
        <source>"%1" is not a finite number, using %2.</source>
        <translation>「%1」은(는) 유한한 수가 아닙니다. %2을(를) 사용합니다.</translation>
    </message>
    <message>
        <source>%1 %2 (%3 × %4 mm)</source>
        <translation>%1 %2 (%3 × %4 mm)</translation>
    </message>
    <message>
        <source>%1 (%2): both control pins sit on the same net, so the control quantity is always zero. Wire the control pair to the sensing points.</source>
        <translation>%1(%2): 두 제어 핀이 같은 네트에 있어 제어량이 항상 0입니다. 제어 단자를 검출 지점에 연결하세요.</translation>
    </message>
    <message>
        <source>%1 is already used by %2; pick another shortcut.</source>
        <translation>%1은(는) %2에서 사용 중입니다. 다른 단축키를 고르세요.</translation>
    </message>
    <message>
        <source>%1 s left</source>
        <translation>%1초 남음</translation>
    </message>
    <message>
        <source>%1 signals, %2 selected
%3 data points</source>
        <translation>%1개 신호, %2개 선택
%3개 데이터 포인트</translation>
    </message>
    <message>
        <source>%1 × %2 mm · %3 × %4 units on the canvas</source>
        <translation>%1 × %2 mm · 캔버스 %3 × %4 단위</translation>
    </message>
    <message>
        <source>%1 — Multimeter</source>
        <translation>%1 — 멀티미터</translation>
    </message>
    <message>
        <source>%1%2 — Circuit Master</source>
        <translation>%1%2 — 서킷 마스터</translation>
    </message>
    <message>
        <source>%1/s</source>
        <translation>%1/s</translation>
    </message>
    <message>
        <source>%1: both ends sit on the same net, so the reading is 0 V.</source>
        <translation>%1: 양쪽 끝이 같은 네트에 있어 측정값이 0 V입니다.</translation>
    </message>
    <message>
        <source>%1: output pins are shorted.</source>
        <translation>%1: 출력 핀이 단락되었습니다.</translation>
    </message>
    <message>
        <source>&amp;Edit</source>
        <translation>편집(&amp;E)</translation>
    </message>
    <message>
        <source>&amp;File</source>
        <translation>파일(&amp;F)</translation>
    </message>
    <message>
        <source>&amp;Help</source>
        <translation>도움말(&amp;H)</translation>
    </message>
    <message>
        <source>&amp;New</source>
        <translation>새로 만들기(&amp;N)</translation>
    </message>
    <message>
        <source>&amp;Open…</source>
        <translation>열기(&amp;O)…</translation>
    </message>
    <message>
        <source>&amp;Print…</source>
        <translation>인쇄(&amp;P)…</translation>
    </message>
    <message>
        <source>&amp;Quit</source>
        <translation>끝내기(&amp;Q)</translation>
    </message>
    <message>
        <source>&amp;Save</source>
        <translation>저장(&amp;S)</translation>
    </message>
    <message>
        <source>&amp;Simulate</source>
        <translation>시뮬레이션(&amp;S)</translation>
    </message>
    <message>
        <source>&amp;View</source>
        <translation>보기(&amp;V)</translation>
    </message>
    <message>
        <source>(unbound)</source>
        <translation>(지정 안 됨)</translation>
    </message>
    <message>
        <source>**Peak** amplitude, measured from the DC offset</source>
        <translation>DC 오프셋에서 측정한 **피크** 진폭</translation>
    </message>
    <message>
        <source>**RMS** value of the sine source; peak = RMS x 1.414</source>
        <translation>사인 소스의 **실효값**; 피크 = RMS × 1.414</translation>
    </message>
    <message>
        <source>. Check for shorted voltage sources or parallel ideal sources, or for floating nodes that are not connected.</source>
        <translation>. 단락된 전압원, 병렬로 연결된 이상 전원, 연결되지 않은 부유 노드가 있는지 확인하세요.</translation>
    </message>
    <message>
        <source>0–100 %</source>
        <translation>0–100 %</translation>
    </message>
    <message>
        <source>1 NC contact</source>
        <translation>NC 접점 1개</translation>
    </message>
    <message>
        <source>1 NO + 1 NC pair</source>
        <translation>NO+NC 1쌍(SPDT)</translation>
    </message>
    <message>
        <source>1 NO contact</source>
        <translation>NO 접점 1개</translation>
    </message>
    <message>
        <source>2 NC contacts</source>
        <translation>NC 접점 2개</translation>
    </message>
    <message>
        <source>2 NO + 2 NC pairs</source>
        <translation>NO+NC 2쌍(2×SPDT)</translation>
    </message>
    <message>
        <source>2 NO contacts</source>
        <translation>NO 접점 2개</translation>
    </message>
    <message>
        <source>&lt;b&gt;Three steps to a simulation&lt;/b&gt;&lt;ol&gt;&lt;li&gt;Drag parts from the &lt;b&gt;library&lt;/b&gt; on the left onto the canvas; select one and press &lt;b&gt;%1&lt;/b&gt; to rotate.&lt;/li&gt;&lt;li&gt;Click a &lt;b&gt;pin&lt;/b&gt; to start wiring (or press &lt;b&gt;Wire&lt;/b&gt;, %2), click to add corners and double-click to finish.&lt;br&gt;Wire ends snap to pins and a junction dot appears automatically.&lt;/li&gt;&lt;li&gt;Double-click a part to change its value (you can type 10kΩ, 4.7µF or 1mH; the default unit applies if omitted), then press &lt;b&gt;%3&lt;/b&gt; to run and see the waveforms.&lt;/li&gt;&lt;/ol&gt;&lt;b&gt;Note&lt;/b&gt;: the circuit must contain a GND symbol, otherwise the reference potential is undefined.&lt;br&gt;&lt;br&gt;&lt;span style='color:%4'&gt;Tip: Simulate → Example Circuits has several runnable examples.&lt;/span&gt;</source>
        <translation>&lt;b&gt;시뮬레이션까지 세 단계&lt;/b&gt;&lt;ol&gt;&lt;li&gt;왼쪽 &lt;b&gt;라이브러리&lt;/b&gt;에서 부품을 캔버스로 끌어다 놓고, 하나를 선택해 &lt;b&gt;%1&lt;/b&gt;을 눌러 회전합니다.&lt;/li&gt;&lt;li&gt;부품의 &lt;b&gt;핀&lt;/b&gt;을 클릭하면 배선이 시작됩니다(또는 &lt;b&gt;배선&lt;/b&gt; %2). 클릭해 꺾는 점을 추가하고 두 번 클릭해 마칩니다.&lt;br&gt;배선 끝은 핀에 붙고 접속점이 자동으로 생깁니다.&lt;/li&gt;&lt;li&gt;부품을 두 번 클릭해 값을 바꾸고(10kΩ, 4.7µF, 1mH처럼 단위와 함께 입력할 수 있으며 생략하면 기본 단위) &lt;b&gt;%3&lt;/b&gt;을 눌러 실행하면 파형이 보입니다.&lt;/li&gt;&lt;/ol&gt;&lt;b&gt;참고&lt;/b&gt;: 회로에 GND 기호가 없으면 기준 전위가 정해지지 않습니다.&lt;br&gt;&lt;br&gt;&lt;span style='color:%4'&gt;팁: 시뮬레이션 → 예제 회로에 바로 실행할 수 있는 예제가 있습니다.&lt;/span&gt;</translation>
    </message>
    <message>
        <source>&lt;p style='color:%1'&gt;This build has no bundled changelog.&lt;/p&gt;</source>
        <translation>&lt;p style='color:%1'&gt;이 빌드에는 변경 내역이 포함되어 있지 않습니다.&lt;/p&gt;</translation>
    </message>
    <message>
        <source>A DC operating point has no time series
See the report on this page; switch to Live Scope for waveforms</source>
        <translation>DC 동작점에는 시간 축이 없습니다
이 페이지의 보고서를 보세요. 파형은 라이브 스코프로 전환하세요</translation>
    </message>
    <message>
        <source>AC Sweep</source>
        <translation>AC 스윕</translation>
    </message>
    <message>
        <source>AC amps</source>
        <translation>AC 전류</translation>
    </message>
    <message>
        <source>AC analysis done: %1 points (%2 ~ %3)</source>
        <translation>AC 해석 완료: %1개 지점(%2 ~ %3)</translation>
    </message>
    <message>
        <source>AC analysis failed at %1: %2</source>
        <translation>AC 해석이 %1에서 실패했습니다: %2</translation>
    </message>
    <message>
        <source>AC current source</source>
        <translation>교류 전류원</translation>
    </message>
    <message>
        <source>AC frequency</source>
        <translation>AC 주파수</translation>
    </message>
    <message>
        <source>AC frequency must be between %1 and %2 Hz</source>
        <translation>AC 주파수는 %1 ~ %2 Hz 범위여야 합니다</translation>
    </message>
    <message>
        <source>AC mode averages one full period: window = 1 / this frequency (%1-%2 Hz).
Set it to the measured signal's frequency, otherwise the window does not line up with the waveform and the reading drifts.</source>
        <translation>AC 모드는 한 주기 전체를 평균합니다: 창 = 1 / 이 주파수(%1-%2 Hz).
측정하는 신호의 주파수로 맞추세요. 맞지 않으면 창이 파형과 정렬되지 않아 측정값이 흔들립니다.</translation>
    </message>
    <message>
        <source>AC voltage source</source>
        <translation>교류 전압원</translation>
    </message>
    <message>
        <source>AC volts</source>
        <translation>AC 전압</translation>
    </message>
    <message>
        <source>AGND (analog)</source>
        <translation>AGND(아날로그)</translation>
    </message>
    <message>
        <source>AND gate</source>
        <translation>AND 게이트</translation>
    </message>
    <message>
        <source>About Circuit Master</source>
        <translation>서킷 마스터 정보</translation>
    </message>
    <message>
        <source>Actual size (1:1)</source>
        <translation>실제 크기(1:1)</translation>
    </message>
    <message>
        <source>Add junction here</source>
        <translation>여기에 접속점 추가</translation>
    </message>
    <message>
        <source>Adds V+ (pin 4) and V- (pin 5).
With them wired, the output swing follows the real supply rails (minus %1 V) instead of the two swing fields below.</source>
        <translation>V+(4번 핀)와 V-(5번 핀)를 추가합니다.
이들을 연결하면 출력 진폭이 아래 두 항목 대신 실제 전원 레일(-%1 V)을 따릅니다.</translation>
    </message>
    <message>
        <source>Align and Distribute</source>
        <translation>정렬 및 분포</translation>
    </message>
    <message>
        <source>Align bottom</source>
        <translation>아래 맞춤</translation>
    </message>
    <message>
        <source>Align left</source>
        <translation>왼쪽 맞춤</translation>
    </message>
    <message>
        <source>Align top</source>
        <translation>위 맞춤</translation>
    </message>
    <message>
        <source>All</source>
        <translation>전체</translation>
    </message>
    <message>
        <source>All download mirrors failed</source>
        <translation>모든 다운로드 미러가 실패했습니다</translation>
    </message>
    <message>
        <source>Already up to date (v%1).</source>
        <translation>이미 최신 버전입니다(v%1).</translation>
    </message>
    <message>
        <source>Amp/div</source>
        <translation>A/div</translation>
    </message>
    <message>
        <source>Amplitude (peak)</source>
        <translation>진폭(피크)</translation>
    </message>
    <message>
        <source>Analog ICs</source>
        <translation>아날로그 IC</translation>
    </message>
    <message>
        <source>Analysis</source>
        <translation>해석</translation>
    </message>
    <message>
        <source>Analysis: AC %1 ~ %2</source>
        <translation>해석: AC %1 ~ %2</translation>
    </message>
    <message>
        <source>Analysis: DC operating point</source>
        <translation>해석: DC 동작점</translation>
    </message>
    <message>
        <source>Analysis: Fourier %1 / step %2</source>
        <translation>해석: 푸리에 %1 / 스텝 %2</translation>
    </message>
    <message>
        <source>Analysis: transient %1 / step %2</source>
        <translation>해석: 과도 %1 / 스텝 %2</translation>
    </message>
    <message>
        <source>Appearance</source>
        <translation>모양</translation>
    </message>
    <message>
        <source>Auto</source>
        <translation>자동</translation>
    </message>
    <message>
        <source>Auto Scale</source>
        <translation>자동 스케일</translation>
    </message>
    <message>
        <source>Auto save failed: %1</source>
        <translation>자동 저장 실패: %1</translation>
    </message>
    <message>
        <source>Auto saved %1 circuit(s).</source>
        <translation>회로 %1개를 자동 저장했습니다.</translation>
    </message>
    <message>
        <source>Autosave</source>
        <translation>자동 저장</translation>
    </message>
    <message>
        <source>Basic</source>
        <translation>기본</translation>
    </message>
    <message>
        <source>Bias current flowing into each input terminal.</source>
        <translation>각 입력 단자로 흘러 들어가는 바이어스 전류입니다.</translation>
    </message>
    <message>
        <source>Black and white</source>
        <translation>흑백</translation>
    </message>
    <message>
        <source>Blackman</source>
        <translation>블랙먼 창</translation>
    </message>
    <message>
        <source>Both pins of %1 are shorted together.</source>
        <translation>%1의 두 핀이 서로 단락되었습니다.</translation>
    </message>
    <message>
        <source>Breakdown Vz</source>
        <translation>항복 전압 Vz</translation>
    </message>
    <message>
        <source>Built with Qt %1 / C++17 / CMake　·　GPL-3.0 free software, a replacement for Multisim on Linux</source>
        <translation>Qt %1 / C++17 / CMake로 제작　·　GPL-3.0 자유 소프트웨어, 리눅스용 Multisim 대체</translation>
    </message>
    <message>
        <source>Button %1 pressed (%2)</source>
        <translation>버튼 %1 눌림(%2)</translation>
    </message>
    <message>
        <source>CSV files (*.csv)</source>
        <translation>CSV 파일 (*.csv)</translation>
    </message>
    <message>
        <source>CTR</source>
        <translation>CTR</translation>
    </message>
    <message>
        <source>Cancel</source>
        <translation>취소</translation>
    </message>
    <message>
        <source>Cancel / Clear Selection</source>
        <translation>취소 / 선택 해제</translation>
    </message>
    <message>
        <source>Cannot check for updates:
%1</source>
        <translation>업데이트를 확인할 수 없습니다:
%1</translation>
    </message>
    <message>
        <source>Cannot open the example</source>
        <translation>예제를 열 수 없습니다</translation>
    </message>
    <message>
        <source>Cannot parse the update manifest: %1</source>
        <translation>업데이트 매니페스트를 해석할 수 없습니다: %1</translation>
    </message>
    <message>
        <source>Cannot read that value, e.g. 10kΩ, 4.7µF, 1meg</source>
        <translation>값을 읽을 수 없습니다. 예: 10kΩ, 4.7µF, 1meg</translation>
    </message>
    <message>
        <source>Cannot read that value, e.g. 2 or 0.001</source>
        <translation>값을 읽을 수 없습니다. 예: 2 또는 0.001</translation>
    </message>
    <message>
        <source>Cannot simulate</source>
        <translation>시뮬레이션할 수 없습니다</translation>
    </message>
    <message>
        <source>Cannot start the installer: %1</source>
        <translation>설치 프로그램을 시작할 수 없습니다: %1</translation>
    </message>
    <message>
        <source>Cannot start the live scope</source>
        <translation>라이브 스코프를 시작할 수 없습니다</translation>
    </message>
    <message>
        <source>Cannot start the live simulation: %1</source>
        <translation>라이브 시뮬레이션을 시작할 수 없습니다: %1</translation>
    </message>
    <message>
        <source>Cannot write the PDF file.</source>
        <translation>PDF 파일을 쓸 수 없습니다.</translation>
    </message>
    <message>
        <source>Cannot write the file.</source>
        <translation>파일을 쓸 수 없습니다.</translation>
    </message>
    <message>
        <source>Cannot write the image file.</source>
        <translation>이미지 파일을 쓸 수 없습니다.</translation>
    </message>
    <message>
        <source>Capacitor</source>
        <translation>커패시터</translation>
    </message>
    <message>
        <source>Carrier frequency</source>
        <translation>반송파 주파수</translation>
    </message>
    <message>
        <source>Center horizontally</source>
        <translation>가로 가운데 맞춤</translation>
    </message>
    <message>
        <source>Center vertically</source>
        <translation>세로 가운데 맞춤</translation>
    </message>
    <message>
        <source>Changelog</source>
        <translation>변경 내역</translation>
    </message>
    <message>
        <source>Check for Updates</source>
        <translation>업데이트 확인</translation>
    </message>
    <message>
        <source>Check for Updates…</source>
        <translation>업데이트 확인…</translation>
    </message>
    <message>
        <source>Checking for updates…</source>
        <translation>업데이트 확인 중…</translation>
    </message>
    <message>
        <source>Checksum mismatch: expected %1, got %2</source>
        <translation>체크섬이 일치하지 않습니다: 예상 %1, 실제 %2</translation>
    </message>
    <message>
        <source>Checksum verified. Installing, confirm in the authorization window…</source>
        <translation>체크섬을 확인했습니다. 설치 중입니다. 권한 창에서 확인하세요…</translation>
    </message>
    <message>
        <source>Circle</source>
        <translation>원</translation>
    </message>
    <message>
        <source>Circle: click to set the first corner, click again to finish, hold Shift for a perfect circle, right-click to cancel</source>
        <translation>원: 클릭해 첫 모서리를 정하고 다시 클릭해 마칩니다. Shift로 정원, 오른쪽 클릭으로 취소</translation>
    </message>
    <message>
        <source>Circuit Master</source>
        <translation>서킷 마스터</translation>
    </message>
    <message>
        <source>Circuit Master %1  —  Qt6 / MNA solver</source>
        <translation>서킷 마스터 %1  —  Qt6 / MNA 솔버</translation>
    </message>
    <message>
        <source>Circuit Master circuit (*.csm)</source>
        <translation>서킷 마스터 회로 (*.csm)</translation>
    </message>
    <message>
        <source>Circuit Master circuit (*.csm);;All files (*)</source>
        <translation>서킷 마스터 회로 (*.csm);;모든 파일 (*)</translation>
    </message>
    <message>
        <source>Circuit check failed</source>
        <translation>회로 검사에 실패했습니다</translation>
    </message>
    <message>
        <source>Circuit update failed: %1</source>
        <translation>회로 갱신에 실패했습니다: %1</translation>
    </message>
    <message>
        <source>Circuit updated, simulation continues</source>
        <translation>회로를 갱신했습니다. 시뮬레이션은 계속됩니다</translation>
    </message>
    <message>
        <source>Clear</source>
        <translation>지우기</translation>
    </message>
    <message>
        <source>Clear this shortcut, leaving the command unbound</source>
        <translation>이 단축키를 지워 명령을 미지정 상태로 둡니다</translation>
    </message>
    <message>
        <source>Click a shortcut and press the new keys. The × at the end of a row clears it, leaving that command without a shortcut.</source>
        <translation>단축키를 클릭하고 새 키를 누르세요. 줄 끝의 ×를 누르면 지워지고 그 명령은 단축키가 없어집니다.</translation>
    </message>
    <message>
        <source>Close</source>
        <translation>닫기</translation>
    </message>
    <message>
        <source>Close &amp;Tab</source>
        <translation>탭 닫기(&amp;T)</translation>
    </message>
    <message>
        <source>Close the current tab; unsaved changes are confirmed first</source>
        <translation>현재 탭을 닫습니다. 저장하지 않은 변경은 먼저 확인합니다</translation>
    </message>
    <message>
        <source>Closed</source>
        <translation>닫힘</translation>
    </message>
    <message>
        <source>Coil inductance</source>
        <translation>코일 인덕턴스</translation>
    </message>
    <message>
        <source>Coil rated voltage</source>
        <translation>코일 정격 전압</translation>
    </message>
    <message>
        <source>Coil resistance</source>
        <translation>코일 저항</translation>
    </message>
    <message>
        <source>Collapse</source>
        <translation>접기</translation>
    </message>
    <message>
        <source>Color</source>
        <translation>색</translation>
    </message>
    <message>
        <source>Color:</source>
        <translation>색:</translation>
    </message>
    <message>
        <source>Colour</source>
        <translation>색</translation>
    </message>
    <message>
        <source>Command</source>
        <translation>명령</translation>
    </message>
    <message>
        <source>Console</source>
        <translation>콘솔</translation>
    </message>
    <message>
        <source>Copy</source>
        <translation>복사</translation>
    </message>
    <message>
        <source>Crash recovery</source>
        <translation>충돌 복구</translation>
    </message>
    <message>
        <source>Crash recovery copy could not be written: %1</source>
        <translation>충돌 복구용 사본을 쓸 수 없습니다: %1</translation>
    </message>
    <message>
        <source>Cross-platform schematic capture and circuit simulation.&lt;br&gt;&lt;br&gt;&lt;b&gt;Solver&lt;/b&gt;　modified nodal analysis (MNA) with Newton-Raphson iteration,&lt;br&gt;　　　　　supporting DC operating point, transient and AC small-signal sweep.&lt;br&gt;&lt;b&gt;Parts&lt;/b&gt;　resistors, capacitors, inductors, transformers, diodes, transistors,&lt;br&gt;　　　　　MOSFETs, op-amps, logic gates, switches, sources, multimeters, probes, grounds.</source>
        <translation>크로스 플랫폼 회로도 작성 및 회로 시뮬레이션.&lt;br&gt;&lt;br&gt;&lt;b&gt;솔버&lt;/b&gt;　수정 노드 해석(MNA)과 Newton-Raphson 반복,&lt;br&gt;　　　　　DC 동작점, 과도 해석, AC 소신호 스윕 지원.&lt;br&gt;&lt;b&gt;부품&lt;/b&gt;　저항, 커패시터, 인덕터, 변압기, 다이오드, 트랜지스터,&lt;br&gt;　　　　　MOSFET, 연산 증폭기, 논리 게이트, 스위치, 전원, 멀티미터, 프로브, 접지.</translation>
    </message>
    <message>
        <source>Current (%1A)</source>
        <translation>전류(%1A)</translation>
    </message>
    <message>
        <source>Current (A)</source>
        <translation>전류(A)</translation>
    </message>
    <message>
        <source>Current gain β</source>
        <translation>전류 이득 β</translation>
    </message>
    <message>
        <source>Current probe</source>
        <translation>전류 프로브</translation>
    </message>
    <message>
        <source>Current ratio K (I1/I2)</source>
        <translation>변류비 K (I1/I2)</translation>
    </message>
    <message>
        <source>Current source</source>
        <translation>전류원</translation>
    </message>
    <message>
        <source>Current transformer</source>
        <translation>변류기</translation>
    </message>
    <message>
        <source>Current version v%1. The download is your call; the application never replaces itself.</source>
        <translation>현재 버전은 v%1입니다. 내려받을지는 직접 정하세요. 앱이 스스로 교체되지는 않습니다.</translation>
    </message>
    <message>
        <source>Current-controlled current source</source>
        <translation>전류 제어 전류원</translation>
    </message>
    <message>
        <source>Current-controlled voltage source</source>
        <translation>전류 제어 전압원</translation>
    </message>
    <message>
        <source>Custom</source>
        <translation>사용자 지정</translation>
    </message>
    <message>
        <source>Custom size</source>
        <translation>사용자 지정 크기</translation>
    </message>
    <message>
        <source>Cut</source>
        <translation>잘라내기</translation>
    </message>
    <message>
        <source>DC amps</source>
        <translation>DC 전류</translation>
    </message>
    <message>
        <source>DC current source</source>
        <translation>직류 전류원</translation>
    </message>
    <message>
        <source>DC operating point computed; the report is in Waveform Monitor → Static Waveforms; switch to Live Scope to see continuous waveforms.</source>
        <translation>DC 동작점을 계산했습니다. 보고서는 파형 모니터 → 정적 파형에 있습니다. 연속 파형은 라이브 스코프로 전환하세요.</translation>
    </message>
    <message>
        <source>DC operating point failed: </source>
        <translation>DC 동작점 계산에 실패했습니다: </translation>
    </message>
    <message>
        <source>DC operating point result</source>
        <translation>DC 동작점 결과</translation>
    </message>
    <message>
        <source>DC value</source>
        <translation>DC 값</translation>
    </message>
    <message>
        <source>DC voltage source</source>
        <translation>직류 전압원</translation>
    </message>
    <message>
        <source>DC volts</source>
        <translation>DC 전압</translation>
    </message>
    <message>
        <source>DGND (digital)</source>
        <translation>DGND(디지털)</translation>
    </message>
    <message>
        <source>DPDT switch</source>
        <translation>2극 2투 스위치</translation>
    </message>
    <message>
        <source>Dark</source>
        <translation>어두움</translation>
    </message>
    <message>
        <source>Delay</source>
        <translation>지연</translation>
    </message>
    <message>
        <source>Delete</source>
        <translation>삭제</translation>
    </message>
    <message>
        <source>Designator</source>
        <translation>지정 번호</translation>
    </message>
    <message>
        <source>Detected a %1 build; will download: %2%3</source>
        <translation>%1 빌드를 감지했습니다. 내려받을 파일: %2%3</translation>
    </message>
    <message>
        <source>Differential resistance between the + and − inputs.</source>
        <translation>+ 입력과 − 입력 사이의 차동 저항입니다.</translation>
    </message>
    <message>
        <source>Differential voltage probe</source>
        <translation>차동 전압 프로브</translation>
    </message>
    <message>
        <source>Digital logic</source>
        <translation>디지털 논리</translation>
    </message>
    <message>
        <source>Digits</source>
        <translation>자릿수</translation>
    </message>
    <message>
        <source>Diode</source>
        <translation>다이오드</translation>
    </message>
    <message>
        <source>Discard</source>
        <translation>버리기</translation>
    </message>
    <message>
        <source>Distribute horizontally</source>
        <translation>가로로 균등 배치</translation>
    </message>
    <message>
        <source>Distribute vertically</source>
        <translation>세로로 균등 배치</translation>
    </message>
    <message>
        <source>Dot polarity</source>
        <translation>점 극성</translation>
    </message>
    <message>
        <source>Dots on top (in phase)</source>
        <translation>점이 위(동상)</translation>
    </message>
    <message>
        <source>Download and Install</source>
        <translation>내려받아 설치</translation>
    </message>
    <message>
        <source>Download and Install Again</source>
        <translation>다시 내려받아 설치</translation>
    </message>
    <message>
        <source>Download failed: %1</source>
        <translation>다운로드 실패: %1</translation>
    </message>
    <message>
        <source>Downloaded %1</source>
        <translation>%1 내려받음</translation>
    </message>
    <message>
        <source>Downloaded %1 / %2</source>
        <translation>%1 / %2 내려받음</translation>
    </message>
    <message>
        <source>Downloaded, starting the installer…</source>
        <translation>내려받았습니다. 설치 프로그램을 시작합니다…</translation>
    </message>
    <message>
        <source>Downloading %1; it installs automatically when done…</source>
        <translation>%1 내려받는 중입니다. 끝나면 자동으로 설치합니다…</translation>
    </message>
    <message>
        <source>Downloading %2 from %1 …</source>
        <translation>%1에서 %2 내려받는 중 …</translation>
    </message>
    <message>
        <source>Downloading, please wait…</source>
        <translation>내려받는 중입니다. 잠시 기다려 주세요…</translation>
    </message>
    <message>
        <source>Drag on the plot to zoom, right-click to reset</source>
        <translation>그래프에서 끌어 확대하고 오른쪽 클릭으로 초기화</translation>
    </message>
    <message>
        <source>Draw a circle on the sheet (%1)</source>
        <translation>용지에 원 그리기(%1)</translation>
    </message>
    <message>
        <source>Draw a rectangle on the sheet (%1)</source>
        <translation>용지에 사각형 그리기(%1)</translation>
    </message>
    <message>
        <source>Draw a straight line on the sheet (%1)</source>
        <translation>용지에 직선 그리기(%1)</translation>
    </message>
    <message>
        <source>Draw wire (%1)</source>
        <translation>배선 그리기(%1)</translation>
    </message>
    <message>
        <source>Drawing and view tools</source>
        <translation>그리기 및 보기 도구</translation>
    </message>
    <message>
        <source>Duplicate component id %1, renumbered to %2.</source>
        <translation>부품 ID %1이(가) 중복되어 %2(으)로 다시 매겼습니다.</translation>
    </message>
    <message>
        <source>Duty %</source>
        <translation>듀티 %</translation>
    </message>
    <message>
        <source>Duty cycle of the square wave, 0-100 %</source>
        <translation>사각파의 듀티비, 0-100 %</translation>
    </message>
    <message>
        <source>EARTH (protective)</source>
        <translation>EARTH(보호 접지)</translation>
    </message>
    <message>
        <source>Edit parameters…</source>
        <translation>매개변수 편집…</translation>
    </message>
    <message>
        <source>Element currents:</source>
        <translation>소자 전류:</translation>
    </message>
    <message>
        <source>Enter N1:N2 or N1:N2:N3</source>
        <translation>N1:N2 또는 N1:N2:N3 입력</translation>
    </message>
    <message>
        <source>Enter a value</source>
        <translation>값을 입력하세요</translation>
    </message>
    <message>
        <source>Every</source>
        <translation>간격</translation>
    </message>
    <message>
        <source>Example "%1" loaded. Press %2 to run the simulation.</source>
        <translation>예제 「%1」을 불러왔습니다. %2을 눌러 시뮬레이션을 실행하세요.</translation>
    </message>
    <message>
        <source>Example Circuits</source>
        <translation>예제 회로</translation>
    </message>
    <message>
        <source>Example is damaged</source>
        <translation>예제가 손상되었습니다</translation>
    </message>
    <message>
        <source>Expand</source>
        <translation>펼치기</translation>
    </message>
    <message>
        <source>Export CSV</source>
        <translation>CSV로 내보내기</translation>
    </message>
    <message>
        <source>Export Image</source>
        <translation>이미지로 내보내기</translation>
    </message>
    <message>
        <source>Export failed</source>
        <translation>내보내기 실패</translation>
    </message>
    <message>
        <source>Export waveform data</source>
        <translation>파형 데이터 내보내기</translation>
    </message>
    <message>
        <source>Exported: %1</source>
        <translation>내보냈습니다: %1</translation>
    </message>
    <message>
        <source>Fall time</source>
        <translation>하강 시간</translation>
    </message>
    <message>
        <source>Fill</source>
        <translation>채우기</translation>
    </message>
    <message>
        <source>Fill colour</source>
        <translation>채우기 색</translation>
    </message>
    <message>
        <source>Filled</source>
        <translation>채움</translation>
    </message>
    <message>
        <source>Filter parts by category</source>
        <translation>범주로 부품 필터링</translation>
    </message>
    <message>
        <source>Finished: HTTP %1, %2 bytes received, error %3 (%4)</source>
        <translation>완료: HTTP %1, %2바이트 수신, 오류 %3(%4)</translation>
    </message>
    <message>
        <source>Fit to Sheet</source>
        <translation>용지에 맞추기</translation>
    </message>
    <message>
        <source>Fit to Sheet (%1)</source>
        <translation>용지에 맞추기(%1)</translation>
    </message>
    <message>
        <source>Fit to Window</source>
        <translation>창에 맞추기</translation>
    </message>
    <message>
        <source>Fit to Window (%1)</source>
        <translation>창에 맞추기(%1)</translation>
    </message>
    <message>
        <source>Fit to sheet</source>
        <translation>용지에 맞추기</translation>
    </message>
    <message>
        <source>Flip horizontally</source>
        <translation>가로로 뒤집기</translation>
    </message>
    <message>
        <source>Flip vertically</source>
        <translation>세로로 뒤집기</translation>
    </message>
    <message>
        <source>Follow System</source>
        <translation>시스템 설정 따르기</translation>
    </message>
    <message>
        <source>Font</source>
        <translation>글꼴</translation>
    </message>
    <message>
        <source>Forward drop Vf</source>
        <translation>순방향 전압 Vf</translation>
    </message>
    <message>
        <source>Fourier</source>
        <translation>푸리에</translation>
    </message>
    <message>
        <source>Fourier analysis</source>
        <translation>푸리에 해석</translation>
    </message>
    <message>
        <source>Fourier analysis done: %1 samples, %2 segment(s), step %3, resolution %4 (%5 window, DC removed)</source>
        <translation>푸리에 해석 완료: 샘플 %1개, 세그먼트 %2개, 스텝 %3, 분해능 %4 (%5 창, DC 제거)</translation>
    </message>
    <message>
        <source>Fourier analysis produced no spectrum; check the stop time and step.</source>
        <translation>푸리에 해석에서 스펙트럼을 얻지 못했습니다. 정지 시간과 스텝을 확인하세요.</translation>
    </message>
    <message>
        <source>Frequency</source>
        <translation>주파수</translation>
    </message>
    <message>
        <source>Frequency (%1)</source>
        <translation>주파수 (%1)</translation>
    </message>
    <message>
        <source>Frequency (Hz)</source>
        <translation>주파수(Hz)</translation>
    </message>
    <message>
        <source>GND (main)</source>
        <translation>GND(주 접지)</translation>
    </message>
    <message>
        <source>Gain</source>
        <translation>이득</translation>
    </message>
    <message>
        <source>Gain-bandwidth (Hz)</source>
        <translation>이득 대역폭(Hz)</translation>
    </message>
    <message>
        <source>Gain-bandwidth product. The dominant pole sits at GBW / A0;
0 means no bandwidth limit (ideal).</source>
        <translation>이득 대역폭 곱입니다. 주극점은 GBW / A0에 있습니다.
0은 대역폭 제한 없음(이상적)을 뜻합니다.</translation>
    </message>
    <message>
        <source>Giving up on %1: received %2 bytes in %3 ms</source>
        <translation>%1을(를) 포기합니다: %3 ms 동안 %2바이트 수신</translation>
    </message>
    <message>
        <source>Got it</source>
        <translation>확인</translation>
    </message>
    <message>
        <source>Grid size</source>
        <translation>격자 간격</translation>
    </message>
    <message>
        <source>Ground</source>
        <translation>접지</translation>
    </message>
    <message>
        <source>Ground type</source>
        <translation>접지 종류</translation>
    </message>
    <message>
        <source>Ground: left-click to place, right-click to cancel</source>
        <translation>접지: 왼쪽 클릭으로 배치, 오른쪽 클릭으로 취소</translation>
    </message>
    <message>
        <source>Hamming</source>
        <translation>해밍 창</translation>
    </message>
    <message>
        <source>Hann</source>
        <translation>한 창</translation>
    </message>
    <message>
        <source>Hex</source>
        <translation>16진</translation>
    </message>
    <message>
        <source>Hide panel</source>
        <translation>패널 숨기기</translation>
    </message>
    <message>
        <source>High level (V)</source>
        <translation>하이 레벨(V)</translation>
    </message>
    <message>
        <source>High level must be greater than 0</source>
        <translation>하이 레벨은 0보다 커야 합니다</translation>
    </message>
    <message>
        <source>IGBT</source>
        <translation>IGBT</translation>
    </message>
    <message>
        <source>Inductance must not be negative</source>
        <translation>인덕턴스는 음수일 수 없습니다</translation>
    </message>
    <message>
        <source>Inductor</source>
        <translation>인덕터</translation>
    </message>
    <message>
        <source>Initial value</source>
        <translation>초깃값</translation>
    </message>
    <message>
        <source>Input bias current (A)</source>
        <translation>입력 바이어스 전류(A)</translation>
    </message>
    <message>
        <source>Input offset (V)</source>
        <translation>입력 오프셋(V)</translation>
    </message>
    <message>
        <source>Input offset voltage: shifts the +/− input difference.</source>
        <translation>입력 오프셋 전압: + 와 − 입력의 차이를 이동시킵니다.</translation>
    </message>
    <message>
        <source>Input resistance (Ω)</source>
        <translation>입력 저항(Ω)</translation>
    </message>
    <message>
        <source>Insert a text box on the sheet (%1)</source>
        <translation>용지에 텍스트 상자 넣기(%1)</translation>
    </message>
    <message>
        <source>Install did not finish (exit code %1). Installer kept at: %2%3</source>
        <translation>설치가 끝나지 않았습니다(종료 코드 %1). 설치 프로그램 위치: %2%3</translation>
    </message>
    <message>
        <source>Install finished and the installer was removed. Restart the application to use the new version.</source>
        <translation>설치가 끝나고 설치 프로그램이 제거되었습니다. 새 버전을 쓰려면 앱을 다시 시작하세요.</translation>
    </message>
    <message>
        <source>Installed</source>
        <translation>설치됨</translation>
    </message>
    <message>
        <source>Installer downloaded: %1</source>
        <translation>설치 프로그램을 내려받았습니다: %1</translation>
    </message>
    <message>
        <source>Installing, confirm in the authorization window…</source>
        <translation>설치 중입니다. 권한 창에서 확인하세요…</translation>
    </message>
    <message>
        <source>JSON parse error: %1</source>
        <translation>JSON 해석 오류: %1</translation>
    </message>
    <message>
        <source>LED</source>
        <translation>LED</translation>
    </message>
    <message>
        <source>Landscape</source>
        <translation>가로</translation>
    </message>
    <message>
        <source>Language</source>
        <translation>언어</translation>
    </message>
    <message>
        <source>Later</source>
        <translation>나중에</translation>
    </message>
    <message>
        <source>Library</source>
        <translation>라이브러리</translation>
    </message>
    <message>
        <source>Light</source>
        <translation>밝음</translation>
    </message>
    <message>
        <source>Line</source>
        <translation>직선</translation>
    </message>
    <message>
        <source>Line: click to set the start, click again to finish, hold Shift for horizontal or vertical, right-click to cancel</source>
        <translation>직선: 클릭해 시작점을 정하고 다시 클릭해 마칩니다. Shift로 수평·수직, 오른쪽 클릭으로 취소</translation>
    </message>
    <message>
        <source>Live Scope</source>
        <translation>라이브 스코프</translation>
    </message>
    <message>
        <source>Live Scope — Circuit Master</source>
        <translation>라이브 스코프 — 서킷 마스터</translation>
    </message>
    <message>
        <source>Live scope started: it keeps simulating; switch back to Static Waveforms or close the panel to stop.</source>
        <translation>라이브 스코프를 시작했습니다. 시뮬레이션은 계속됩니다. 멈추려면 정적 파형으로 돌아가거나 패널을 닫으세요.</translation>
    </message>
    <message>
        <source>Live simulation starting…</source>
        <translation>라이브 시뮬레이션을 시작하는 중…</translation>
    </message>
    <message>
        <source>Live simulation stopped: %1</source>
        <translation>라이브 시뮬레이션을 멈췄습니다: %1</translation>
    </message>
    <message>
        <source>Location:</source>
        <translation>위치:</translation>
    </message>
    <message>
        <source>Logic gate</source>
        <translation>논리 게이트</translation>
    </message>
    <message>
        <source>Magnitude (dB)</source>
        <translation>크기(dB)</translation>
    </message>
    <message>
        <source>Main toolbar</source>
        <translation>기본 도구 모음</translation>
    </message>
    <message>
        <source>Max Step</source>
        <translation>최대 스텝</translation>
    </message>
    <message>
        <source>Maximize</source>
        <translation>최대화</translation>
    </message>
    <message>
        <source>Measurement</source>
        <translation>측정</translation>
    </message>
    <message>
        <source>Measurement probe</source>
        <translation>측정 프로브</translation>
    </message>
    <message>
        <source>Minimize</source>
        <translation>최소화</translation>
    </message>
    <message>
        <source>Mirror %1</source>
        <translation>%1 뒤집기</translation>
    </message>
    <message>
        <source>Modulation index</source>
        <translation>변조 지수</translation>
    </message>
    <message>
        <source>Multimeter</source>
        <translation>멀티미터</translation>
    </message>
    <message>
        <source>Multimeter readings:</source>
        <translation>멀티미터 측정값:</translation>
    </message>
    <message>
        <source>N-MOSFET</source>
        <translation>N-MOSFET</translation>
    </message>
    <message>
        <source>N-channel MOSFET</source>
        <translation>N채널 MOSFET</translation>
    </message>
    <message>
        <source>NOT gate</source>
        <translation>NOT 게이트</translation>
    </message>
    <message>
        <source>NPN transistor</source>
        <translation>NPN 트랜지스터</translation>
    </message>
    <message>
        <source>Name:</source>
        <translation>이름:</translation>
    </message>
    <message>
        <source>Net label</source>
        <translation>네트 라벨</translation>
    </message>
    <message>
        <source>Net label: left-click to place, right-click to cancel</source>
        <translation>네트 라벨: 왼쪽 클릭으로 배치, 오른쪽 클릭으로 취소</translation>
    </message>
    <message>
        <source>Net labels with the same name are merged into one net, so no wire is needed.</source>
        <translation>같은 이름의 네트 라벨은 하나의 네트로 합쳐지므로 배선이 필요 없습니다.</translation>
    </message>
    <message>
        <source>Net name</source>
        <translation>네트 이름</translation>
    </message>
    <message>
        <source>New Tab</source>
        <translation>새 탭</translation>
    </message>
    <message>
        <source>New blank circuit (new tab).</source>
        <translation>새 빈 회로(새 탭).</translation>
    </message>
    <message>
        <source>New blank circuit: drop parts from the library on the left, or load an example from Simulate → Example Circuits.</source>
        <translation>새 빈 회로입니다. 왼쪽 라이브러리에서 부품을 끌어다 놓거나 시뮬레이션 → 예제 회로에서 예제를 불러오세요.</translation>
    </message>
    <message>
        <source>New version available</source>
        <translation>새 버전이 있습니다</translation>
    </message>
    <message>
        <source>Newton iteration did not converge in 500 steps; check the loops with diodes or switches.</source>
        <translation>Newton 반복이 500스텝 안에 수렴하지 않았습니다. 다이오드나 스위치가 있는 루프를 확인하세요.</translation>
    </message>
    <message>
        <source>Next Tab</source>
        <translation>다음 탭</translation>
    </message>
    <message>
        <source>Next page</source>
        <translation>다음 페이지</translation>
    </message>
    <message>
        <source>No GND in the circuit; %1 is used as the reference node (0 V).</source>
        <translation>회로에 GND가 없습니다. %1을(를) 기준 노드(0 V)로 사용합니다.</translation>
    </message>
    <message>
        <source>No GND in the circuit; the negative terminal of multimeter %1 is used as the reference (0 V).</source>
        <translation>회로에 GND가 없습니다. 멀티미터 %1의 음극을 기준(0 V)으로 사용합니다.</translation>
    </message>
    <message>
        <source>No package matches this system; download it manually from the release page: %1</source>
        <translation>이 시스템에 맞는 패키지가 없습니다. 릴리스 페이지에서 직접 내려받으세요: %1</translation>
    </message>
    <message>
        <source>No test points in the circuit, the waveform is empty.
Add a voltage (TP) or current (IP) test point and run again.</source>
        <translation>회로에 테스트 포인트가 없어 파형이 비어 있습니다.
전압(TP) 또는 전류(IP) 테스트 포인트를 추가하고 다시 실행하세요.</translation>
    </message>
    <message>
        <source>No test points, the waveform is empty.</source>
        <translation>테스트 포인트가 없어 파형이 비어 있습니다.</translation>
    </message>
    <message>
        <source>No update manifest URL available</source>
        <translation>업데이트 매니페스트 URL이 없습니다</translation>
    </message>
    <message>
        <source>Node %1</source>
        <translation>노드 %1</translation>
    </message>
    <message>
        <source>Node %1 (%2)</source>
        <translation>노드 %1(%2)</translation>
    </message>
    <message>
        <source>Node voltages exceed a sane range (&gt;1 GV); check the circuit wiring.</source>
        <translation>노드 전압이 정상 범위(1 GV 초과)를 벗어났습니다. 회로 배선을 확인하세요.</translation>
    </message>
    <message>
        <source>Node voltages:</source>
        <translation>노드 전압:</translation>
    </message>
    <message>
        <source>Nodes %1, branch unknowns %2, components %3</source>
        <translation>노드 %1, 가지 미지수 %2, 부품 %3</translation>
    </message>
    <message>
        <source>Noise</source>
        <translation>노이즈</translation>
    </message>
    <message>
        <source>Non-polarized capacitor</source>
        <translation>무극성 커패시터</translation>
    </message>
    <message>
        <source>Normally closed</source>
        <translation>상시 닫힘</translation>
    </message>
    <message>
        <source>Normally closed (conducts while released)</source>
        <translation>상시 닫힘(놓았을 때 도통)</translation>
    </message>
    <message>
        <source>Normally open</source>
        <translation>상시 열림</translation>
    </message>
    <message>
        <source>Not a Circuit Master circuit file.</source>
        <translation>서킷 마스터 회로 파일이 아닙니다.</translation>
    </message>
    <message>
        <source>Not saved to a file yet</source>
        <translation>아직 파일로 저장하지 않았습니다</translation>
    </message>
    <message>
        <source>Note: limited by the point cap, the step is still coarser than the circuit dynamics, so switching waveforms will be distorted. Consider a stop time below %1.</source>
        <translation>참고: 포인트 상한에 걸려 스텝이 아직 회로 동특성보다 거칠어 스위칭 파형이 왜곡됩니다. 종료 시간을 %1보다 작게 잡아 보세요.</translation>
    </message>
    <message>
        <source>Nothing to plot
Place a voltage (TP) or current (IP) test point and run again</source>
        <translation>그릴 것이 없습니다
전압(TP) 또는 전류(IP) 테스트 포인트를 놓고 다시 실행하세요</translation>
    </message>
    <message>
        <source>OB2362 controller</source>
        <translation>OB2362 컨트롤러</translation>
    </message>
    <message>
        <source>OK</source>
        <translation>확인</translation>
    </message>
    <message>
        <source>OR gate</source>
        <translation>OR 게이트</translation>
    </message>
    <message>
        <source>Off resistance (Ω)</source>
        <translation>오프 저항 (Ω)</translation>
    </message>
    <message>
        <source>Off resistance must be greater than the on resistance</source>
        <translation>오프 저항은 온 저항보다 커야 합니다</translation>
    </message>
    <message>
        <source>Offset</source>
        <translation>오프셋</translation>
    </message>
    <message>
        <source>On resistance (Ω)</source>
        <translation>온 저항 (Ω)</translation>
    </message>
    <message>
        <source>On-state drop Vf</source>
        <translation>도통 전압 Vf</translation>
    </message>
    <message>
        <source>Op-amp</source>
        <translation>연산 증폭기</translation>
    </message>
    <message>
        <source>Open</source>
        <translation>열기</translation>
    </message>
    <message>
        <source>Open Circuit</source>
        <translation>회로 열기</translation>
    </message>
    <message>
        <source>Open Containing Folder</source>
        <translation>포함된 폴더 열기</translation>
    </message>
    <message>
        <source>Open File</source>
        <translation>파일 열기</translation>
    </message>
    <message>
        <source>Open failed</source>
        <translation>열기 실패</translation>
    </message>
    <message>
        <source>Open-loop gain</source>
        <translation>개루프 이득</translation>
    </message>
    <message>
        <source>Opened: %1 (%2 components)</source>
        <translation>열었습니다: %1(부품 %2개)</translation>
    </message>
    <message>
        <source>Operating point</source>
        <translation>동작점</translation>
    </message>
    <message>
        <source>Operating point analysis: steady-state values.</source>
        <translation>동작점 해석: 정상 상태 값.</translation>
    </message>
    <message>
        <source>Optocoupler</source>
        <translation>광커플러</translation>
    </message>
    <message>
        <source>Orientation</source>
        <translation>방향</translation>
    </message>
    <message>
        <source>Orientation:</source>
        <translation>방향:</translation>
    </message>
    <message>
        <source>Output file:</source>
        <translation>출력 파일:</translation>
    </message>
    <message>
        <source>Output high level. Low level is fixed at 0 V; input threshold is half of it (5% hysteresis).</source>
        <translation>출력 하이 레벨. 로 레벨은 0 V로 고정되며 입력 임계값은 그 절반입니다(히스테리시스 5 %).</translation>
    </message>
    <message>
        <source>Output resistance (Ω)</source>
        <translation>출력 저항(Ω)</translation>
    </message>
    <message>
        <source>Output swing high (V)</source>
        <translation>출력 진폭 상한(V)</translation>
    </message>
    <message>
        <source>Output swing low (V)</source>
        <translation>출력 진폭 하한(V)</translation>
    </message>
    <message>
        <source>P-MOSFET</source>
        <translation>P-MOSFET</translation>
    </message>
    <message>
        <source>P-channel MOSFET</source>
        <translation>P채널 MOSFET</translation>
    </message>
    <message>
        <source>PDF document</source>
        <translation>PDF 문서</translation>
    </message>
    <message>
        <source>PDF document (*.pdf)</source>
        <translation>PDF 문서 (*.pdf)</translation>
    </message>
    <message>
        <source>PGND (power)</source>
        <translation>PGND(전원)</translation>
    </message>
    <message>
        <source>PNG image (*.png)</source>
        <translation>PNG 이미지 (*.png)</translation>
    </message>
    <message>
        <source>PNG images (*.png)</source>
        <translation>PNG 이미지 (*.png)</translation>
    </message>
    <message>
        <source>PNP transistor</source>
        <translation>PNP 트랜지스터</translation>
    </message>
    <message>
        <source>Page %1 / %2</source>
        <translation>페이지 %1 / %2</translation>
    </message>
    <message>
        <source>Page Set&amp;up…</source>
        <translation>페이지 설정(&amp;U)…</translation>
    </message>
    <message>
        <source>Page Setup</source>
        <translation>페이지 설정</translation>
    </message>
    <message>
        <source>Page Setup…</source>
        <translation>페이지 설정…</translation>
    </message>
    <message>
        <source>Page: %1</source>
        <translation>페이지: %1</translation>
    </message>
    <message>
        <source>Paper size</source>
        <translation>용지 크기</translation>
    </message>
    <message>
        <source>Paper size and orientation for this sheet</source>
        <translation>이 시트의 용지 크기와 방향</translation>
    </message>
    <message>
        <source>Paper:</source>
        <translation>용지:</translation>
    </message>
    <message>
        <source>Paste</source>
        <translation>붙여넣기</translation>
    </message>
    <message>
        <source>Pause</source>
        <translation>일시 정지</translation>
    </message>
    <message>
        <source>Period</source>
        <translation>주기</translation>
    </message>
    <message>
        <source>Phase °</source>
        <translation>위상 °</translation>
    </message>
    <message>
        <source>Pin %2 of %1 is floating, not connected to anything.</source>
        <translation>%1의 %2번 핀이 떠 있어 아무것도 연결되지 않았습니다.</translation>
    </message>
    <message>
        <source>Place a ground (%1)</source>
        <translation>접지 배치 (%1)</translation>
    </message>
    <message>
        <source>Place a net label (%1)</source>
        <translation>네트 라벨 배치 (%1)</translation>
    </message>
    <message>
        <source>Place some parts and wire them up first.</source>
        <translation>먼저 부품을 놓고 배선하세요.</translation>
    </message>
    <message>
        <source>Point size (4 to 200)</source>
        <translation>글자 크기(4~200)</translation>
    </message>
    <message>
        <source>Points</source>
        <translation>포인트</translation>
    </message>
    <message>
        <source>Polarized capacitor</source>
        <translation>유극성 커패시터</translation>
    </message>
    <message>
        <source>Portable</source>
        <translation>포터블</translation>
    </message>
    <message>
        <source>Portable package downloaded to %1; unzip it over the original folder</source>
        <translation>포터블 패키지를 %1에 내려받았습니다. 원래 폴더 위에 압축을 푸세요</translation>
    </message>
    <message>
        <source>Portrait</source>
        <translation>세로</translation>
    </message>
    <message>
        <source>Potentiometer</source>
        <translation>가변저항</translation>
    </message>
    <message>
        <source>Power pins</source>
        <translation>전원 핀</translation>
    </message>
    <message>
        <source>Previous Tab</source>
        <translation>이전 탭</translation>
    </message>
    <message>
        <source>Previous page</source>
        <translation>이전 페이지</translation>
    </message>
    <message>
        <source>Primary + auxiliary + secondary</source>
        <translation>1차 + 보조 + 2차</translation>
    </message>
    <message>
        <source>Primary inductance L1</source>
        <translation>1차 인덕턴스 L1</translation>
    </message>
    <message>
        <source>Print</source>
        <translation>인쇄</translation>
    </message>
    <message>
        <source>Print this sheet</source>
        <translation>이 시트 인쇄</translation>
    </message>
    <message>
        <source>Print to file</source>
        <translation>파일로 인쇄</translation>
    </message>
    <message>
        <source>Print to file (PDF)</source>
        <translation>파일로 인쇄(PDF)</translation>
    </message>
    <message>
        <source>Printed to: %1</source>
        <translation>인쇄 위치: %1</translation>
    </message>
    <message>
        <source>Printer</source>
        <translation>프린터</translation>
    </message>
    <message>
        <source>Probe I(dc): %1</source>
        <translation>프로브 I(dc): %1</translation>
    </message>
    <message>
        <source>Probe I(pp): %1</source>
        <translation>프로브 I(pp): %1</translation>
    </message>
    <message>
        <source>Probe I(rms): %1</source>
        <translation>프로브 I(rms): %1</translation>
    </message>
    <message>
        <source>Probe V(dc): %1</source>
        <translation>프로브 V(dc): %1</translation>
    </message>
    <message>
        <source>Probe V(pp): %1</source>
        <translation>프로브 V(pp): %1</translation>
    </message>
    <message>
        <source>Probe V(rms): %1</source>
        <translation>프로브 V(rms): %1</translation>
    </message>
    <message>
        <source>Probe f: %1</source>
        <translation>프로브 f: %1</translation>
    </message>
    <message>
        <source>Properties</source>
        <translation>속성</translation>
    </message>
    <message>
        <source>Published %1. %2</source>
        <translation>%1에 게시되었습니다. %2</translation>
    </message>
    <message>
        <source>Pulse current source</source>
        <translation>펄스 전류원</translation>
    </message>
    <message>
        <source>Pulse value</source>
        <translation>펄스 값</translation>
    </message>
    <message>
        <source>Pulse voltage source</source>
        <translation>펄스 전압원</translation>
    </message>
    <message>
        <source>Pulse width</source>
        <translation>펄스 폭</translation>
    </message>
    <message>
        <source>Push button</source>
        <translation>누름 버튼</translation>
    </message>
    <message>
        <source>Quick Start</source>
        <translation>빠른 시작</translation>
    </message>
    <message>
        <source>RMS</source>
        <translation>RMS</translation>
    </message>
    <message>
        <source>Range</source>
        <translation>범위</translation>
    </message>
    <message>
        <source>Rated voltage (V)</source>
        <translation>정격 전압 (V)</translation>
    </message>
    <message>
        <source>Rated voltage must be greater than 0</source>
        <translation>정격 전압은 0보다 커야 합니다</translation>
    </message>
    <message>
        <source>Rated voltage: the capacitor breaks down when the voltage across it exceeds this</source>
        <translation>정격 전압: 양단 전압이 이를 넘으면 커패시터가 파손됩니다</translation>
    </message>
    <message>
        <source>Re-pick the scale from the current waveform (use after setting Volt/div manually)</source>
        <translation>현재 파형에서 스케일을 다시 잡습니다(V/div를 직접 설정한 뒤 사용)</translation>
    </message>
    <message>
        <source>Recover unsaved work?</source>
        <translation>저장하지 않은 작업을 복구할까요?</translation>
    </message>
    <message>
        <source>Recovered %1 circuit(s).</source>
        <translation>회로 %1개를 복구했습니다.</translation>
    </message>
    <message>
        <source>Recovered circuit</source>
        <translation>복구된 회로</translation>
    </message>
    <message>
        <source>Recovered files discarded.</source>
        <translation>복구된 파일을 버렸습니다.</translation>
    </message>
    <message>
        <source>Rectangle</source>
        <translation>사각형</translation>
    </message>
    <message>
        <source>Rectangle: click to set the first corner, click again to finish, hold Shift for a square, right-click to cancel</source>
        <translation>사각형: 클릭해 첫 모서리를 정하고 다시 클릭해 마칩니다. Shift로 정사각형, 오른쪽 클릭으로 취소</translation>
    </message>
    <message>
        <source>Rectangular</source>
        <translation>사각창</translation>
    </message>
    <message>
        <source>Redo</source>
        <translation>다시 실행</translation>
    </message>
    <message>
        <source>Reference Vref</source>
        <translation>기준 전압 Vref</translation>
    </message>
    <message>
        <source>Relay</source>
        <translation>릴레이</translation>
    </message>
    <message>
        <source>Relay 1 NC</source>
        <translation>릴레이（NC 1개）</translation>
    </message>
    <message>
        <source>Relay 1 NO</source>
        <translation>릴레이（NO 1개）</translation>
    </message>
    <message>
        <source>Relay 1 NO + 1 NC</source>
        <translation>릴레이（NO+NC 1쌍）</translation>
    </message>
    <message>
        <source>Relay 2 NC</source>
        <translation>릴레이（NC 2개）</translation>
    </message>
    <message>
        <source>Relay 2 NO</source>
        <translation>릴레이（NO 2개）</translation>
    </message>
    <message>
        <source>Relay 2 NO + 2 NC</source>
        <translation>릴레이（NO+NC 2쌍）</translation>
    </message>
    <message>
        <source>Request timed out</source>
        <translation>요청 시간이 초과되었습니다</translation>
    </message>
    <message>
        <source>Reset label positions</source>
        <translation>라벨 위치 초기화</translation>
    </message>
    <message>
        <source>Resistance</source>
        <translation>저항값</translation>
    </message>
    <message>
        <source>Resistance between the switch terminals when it is closed</source>
        <translation>스위치가 닫혀 있을 때 단자 간 저항</translation>
    </message>
    <message>
        <source>Resistance between the switch terminals when it is open</source>
        <translation>스위치가 열려 있을 때 단자 간 저항</translation>
    </message>
    <message>
        <source>Resistance must be greater than 0</source>
        <translation>저항은 0보다 커야 합니다</translation>
    </message>
    <message>
        <source>Resistor</source>
        <translation>저항</translation>
    </message>
    <message>
        <source>Restore</source>
        <translation>복원</translation>
    </message>
    <message>
        <source>Restore Defaults</source>
        <translation>기본값 복원</translation>
    </message>
    <message>
        <source>Resume</source>
        <translation>계속</translation>
    </message>
    <message>
        <source>Retrying with another mirror (%1/%2)…</source>
        <translation>다른 미러로 다시 시도(%1/%2)…</translation>
    </message>
    <message>
        <source>Right align</source>
        <translation>오른쪽 맞춤</translation>
    </message>
    <message>
        <source>Rise time</source>
        <translation>상승 시간</translation>
    </message>
    <message>
        <source>Rotate 90°</source>
        <translation>90° 회전</translation>
    </message>
    <message>
        <source>Run Again</source>
        <translation>다시 실행</translation>
    </message>
    <message>
        <source>Run Simulation</source>
        <translation>시뮬레이션 실행</translation>
    </message>
    <message>
        <source>Run Simulation (%1)</source>
        <translation>시뮬레이션 실행(%1)</translation>
    </message>
    <message>
        <source>Run Simulation (F5)</source>
        <translation>시뮬레이션 실행(F5)</translation>
    </message>
    <message>
        <source>SPDT switch</source>
        <translation>단극 쌍투 스위치</translation>
    </message>
    <message>
        <source>Saturation Vce(sat)</source>
        <translation>포화 Vce(sat)</translation>
    </message>
    <message>
        <source>Save</source>
        <translation>저장</translation>
    </message>
    <message>
        <source>Save &amp;As…</source>
        <translation>다른 이름으로 저장(&amp;A)…</translation>
    </message>
    <message>
        <source>Save Changes</source>
        <translation>변경 사항 저장</translation>
    </message>
    <message>
        <source>Save Circuit</source>
        <translation>회로 저장</translation>
    </message>
    <message>
        <source>Save failed</source>
        <translation>저장 실패</translation>
    </message>
    <message>
        <source>Saved to %1</source>
        <translation>%1에 저장했습니다</translation>
    </message>
    <message>
        <source>Saved: %1</source>
        <translation>저장했습니다: %1</translation>
    </message>
    <message>
        <source>Saving</source>
        <translation>저장</translation>
    </message>
    <message>
        <source>Sawtooth</source>
        <translation>톱니파</translation>
    </message>
    <message>
        <source>Scale:</source>
        <translation>스케일:</translation>
    </message>
    <message>
        <source>Search parts…</source>
        <translation>부품 검색…</translation>
    </message>
    <message>
        <source>Secondary dot at bottom (inverted)</source>
        <translation>2차 권선 점이 아래(반전)</translation>
    </message>
    <message>
        <source>Segments</source>
        <translation>세그먼트 수</translation>
    </message>
    <message>
        <source>Select</source>
        <translation>선택</translation>
    </message>
    <message>
        <source>Select All</source>
        <translation>모두 선택</translation>
    </message>
    <message>
        <source>Select a part on the schematic
to edit its parameters</source>
        <translation>회로도에서 부품을 선택하면
매개변수를 편집할 수 있습니다</translation>
    </message>
    <message>
        <source>Select mode: drag to move, double-click to edit, click a pin to draw a wire, %1 to rotate</source>
        <translation>선택 모드: 끌어서 이동, 두 번 클릭해 편집, 핀을 클릭해 배선, %1로 회전</translation>
    </message>
    <message>
        <source>Select mode: drag to move, double-click to edit, click a pin to draw a wire, Space to rotate</source>
        <translation>선택 모드: 끌어서 이동, 두 번 클릭해 편집, 핀을 클릭해 배선, Space로 회전</translation>
    </message>
    <message>
        <source>Select/move parts (%1)</source>
        <translation>부품 선택/이동(%1)</translation>
    </message>
    <message>
        <source>Semiconductors</source>
        <translation>반도체</translation>
    </message>
    <message>
        <source>Sent to printer: %1</source>
        <translation>프린터로 보냈습니다: %1</translation>
    </message>
    <message>
        <source>Series resistance at the output; the output sags under load.</source>
        <translation>출력의 직렬 저항입니다. 부하를 걸면 출력이 떨어집니다.</translation>
    </message>
    <message>
        <source>Settings</source>
        <translation>설정</translation>
    </message>
    <message>
        <source>Settings…</source>
        <translation>설정…</translation>
    </message>
    <message>
        <source>Shape</source>
        <translation>도형</translation>
    </message>
    <message>
        <source>Shortcut</source>
        <translation>단축키</translation>
    </message>
    <message>
        <source>Shortcuts</source>
        <translation>단축키</translation>
    </message>
    <message>
        <source>Show Grid</source>
        <translation>격자 표시</translation>
    </message>
    <message>
        <source>Signal frequency; for noise it is the sample update rate</source>
        <translation>신호 주파수(노이즈의 경우 샘플 업데이트 속도)</translation>
    </message>
    <message>
        <source>Signal generator</source>
        <translation>신호 발생기</translation>
    </message>
    <message>
        <source>Signals</source>
        <translation>신호</translation>
    </message>
    <message>
        <source>Simulation failed</source>
        <translation>시뮬레이션 실패</translation>
    </message>
    <message>
        <source>Simulation is running, but the circuit has no test points so the waveform is empty. Place a TP / IP to see curves.</source>
        <translation>시뮬레이션은 실행 중이지만 회로에 테스트 포인트가 없어 파형이 비어 있습니다. TP / IP를 놓으면 곡선이 보입니다.</translation>
    </message>
    <message>
        <source>Simulation running: click Waveform Monitor to see the traces, Stop Simulation to end.</source>
        <translation>시뮬레이션 실행 중입니다. 파형 모니터를 눌러 파형을 보고, 시뮬레이션 중지를 눌러 끝내세요.</translation>
    </message>
    <message>
        <source>Sine</source>
        <translation>사인파</translation>
    </message>
    <message>
        <source>Single winding</source>
        <translation>단일 권선</translation>
    </message>
    <message>
        <source>Singular linear system (tiny pivot at row %1)</source>
        <translation>특이 선형 시스템(행 %1의 피벗이 극소)</translation>
    </message>
    <message>
        <source>Size</source>
        <translation>크기</translation>
    </message>
    <message>
        <source>Size must be between 4 and 200</source>
        <translation>크기는 4~200이어야 합니다</translation>
    </message>
    <message>
        <source>Slew rate (V/µs)</source>
        <translation>슬루율(V/µs)</translation>
    </message>
    <message>
        <source>Snap Wires to Grid</source>
        <translation>배선을 격자에 맞추기</translation>
    </message>
    <message>
        <source>Snap wire corners to the grid, fixing offsets left by older paste</source>
        <translation>배선의 꺾인 점을 격자에 맞추고 예전 붙여넣기로 생긴 어긋남을 바로잡습니다</translation>
    </message>
    <message>
        <source>Sources</source>
        <translation>전원</translation>
    </message>
    <message>
        <source>Space</source>
        <translation>스페이스</translation>
    </message>
    <message>
        <source>Square</source>
        <translation>사각파</translation>
    </message>
    <message>
        <source>Start</source>
        <translation>시작</translation>
    </message>
    <message>
        <source>Static Waveforms</source>
        <translation>정적 파형</translation>
    </message>
    <message>
        <source>Stop</source>
        <translation>중지</translation>
    </message>
    <message>
        <source>Stop Simulation</source>
        <translation>시뮬레이션 중지</translation>
    </message>
    <message>
        <source>Stop Time</source>
        <translation>종료 시간</translation>
    </message>
    <message>
        <source>Stop the running live scope</source>
        <translation>실행 중인 라이브 스코프 멈추기</translation>
    </message>
    <message>
        <source>Stroke colour</source>
        <translation>선 색</translation>
    </message>
    <message>
        <source>Stroke width, in canvas units (0.5 to 20)</source>
        <translation>선 두께, 캔버스 단위(0.5~20)</translation>
    </message>
    <message>
        <source>Switch</source>
        <translation>스위치</translation>
    </message>
    <message>
        <source>Switch %1 %2</source>
        <translation>스위치 %1 %2</translation>
    </message>
    <message>
        <source>Switch %1 position %2</source>
        <translation>스위치 %1 위치 %2</translation>
    </message>
    <message>
        <source>Switch closed</source>
        <translation>스위치 닫힘</translation>
    </message>
    <message>
        <source>Switch in position 1</source>
        <translation>스위치 위치 1</translation>
    </message>
    <message>
        <source>Switches</source>
        <translation>스위치</translation>
    </message>
    <message>
        <source>TL431 reference</source>
        <translation>TL431 기준 전압</translation>
    </message>
    <message>
        <source>Text</source>
        <translation>텍스트</translation>
    </message>
    <message>
        <source>Text Box</source>
        <translation>텍스트 상자</translation>
    </message>
    <message>
        <source>Text box</source>
        <translation>텍스트 상자</translation>
    </message>
    <message>
        <source>Text box: move the mouse to position it, left-click to place, right-click to cancel</source>
        <translation>텍스트 상자: 마우스를 움직여 위치를 잡고 왼쪽 클릭으로 놓습니다. 오른쪽 클릭으로 취소</translation>
    </message>
    <message>
        <source>Text colour</source>
        <translation>글자 색</translation>
    </message>
    <message>
        <source>That file is already open in a tab: %1</source>
        <translation>그 파일은 이미 탭에서 열려 있습니다: %1</translation>
    </message>
    <message>
        <source>The application did not exit cleanly last time; %1 unsaved circuit(s) were recovered.

%2

Restore them?</source>
        <translation>지난번에 앱이 정상 종료되지 않았습니다. 저장하지 않은 회로 %1개를 복구했습니다.

%2

복원할까요?</translation>
    </message>
    <message>
        <source>The circuit has no main ground symbol (GND). Place a GND and connect it, otherwise the reference node is undefined (AGND/DGND/PGND/EARTH do not count; a multimeter's negative terminal works as a reference too).</source>
        <translation>회로에 주 접지 기호(GND)가 없습니다. GND를 놓고 연결하세요. 연결하지 않으면 기준 노드가 정해지지 않습니다(AGND/DGND/PGND/EARTH는 해당되지 않으며 멀티미터의 음극도 기준으로 쓸 수 있습니다).</translation>
    </message>
    <message>
        <source>The circuit has no solvable nodes.</source>
        <translation>회로에 풀 수 있는 노드가 없습니다.</translation>
    </message>
    <message>
        <source>The circuit has no solvable nodes. Place parts and wire them together.</source>
        <translation>회로에 풀 수 있는 노드가 없습니다. 부품을 놓고 서로 연결하세요.</translation>
    </message>
    <message>
        <source>The downloaded file did not match its checksum, trying another mirror (%1/%2)…</source>
        <translation>내려받은 파일의 체크섬이 맞지 않습니다. 다른 미러로 시도합니다(%1/%2)…</translation>
    </message>
    <message>
        <source>The example has no components.</source>
        <translation>예제에 부품이 없습니다.</translation>
    </message>
    <message>
        <source>The installer has started; the package is cleaned up automatically once you finish</source>
        <translation>설치 프로그램을 시작했습니다. 끝나면 패키지는 자동으로 정리됩니다</translation>
    </message>
    <message>
        <source>The interface language applies after a restart.</source>
        <translation>인터페이스 언어는 다시 시작한 뒤 적용됩니다.</translation>
    </message>
    <message>
        <source>The interface language has been changed. Restart the application to apply it.</source>
        <translation>인터페이스 언어를 바꿨습니다. 적용하려면 앱을 다시 시작하세요.</translation>
    </message>
    <message>
        <source>The manifest has no download URL</source>
        <translation>매니페스트에 다운로드 URL이 없습니다</translation>
    </message>
    <message>
        <source>The manifest has no usable version field</source>
        <translation>매니페스트에 쓸 만한 버전 항목이 없습니다</translation>
    </message>
    <message>
        <source>The net name cannot be empty</source>
        <translation>네트 이름은 비워 둘 수 없습니다</translation>
    </message>
    <message>
        <source>The recovery record has no id.</source>
        <translation>복구 기록에 id가 없습니다.</translation>
    </message>
    <message>
        <source>The solution contains non-finite values; the circuit may be diverging.</source>
        <translation>해에 유한하지 않은 값이 있습니다. 회로가 발산하는 것일 수 있습니다.</translation>
    </message>
    <message>
        <source>The turns ratio must be positive</source>
        <translation>권선비는 양수여야 합니다</translation>
    </message>
    <message>
        <source>The waveform monitor needs a GND symbol. This circuit has none, so only multimeter readings are available.</source>
        <translation>파형 모니터에는 GND 기호가 필요합니다. 이 회로에는 없어서 멀티미터 측정값만 쓸 수 있습니다.</translation>
    </message>
    <message>
        <source>Theme</source>
        <translation>테마</translation>
    </message>
    <message>
        <source>There is nothing on the schematic to export.</source>
        <translation>회로도에 내보낼 것이 없습니다.</translation>
    </message>
    <message>
        <source>This mirror is too slow, switching</source>
        <translation>이 미러가 너무 느려 바꿉니다</translation>
    </message>
    <message>
        <source>This mirror sent no data, switching</source>
        <translation>이 미러가 데이터를 보내지 않아 바꿉니다</translation>
    </message>
    <message>
        <source>This parameter is unitless; enter a plain number</source>
        <translation>이 매개변수는 단위가 없습니다. 숫자만 입력하세요</translation>
    </message>
    <message>
        <source>This release has no manifest</source>
        <translation>이 버전에는 매니페스트가 없습니다</translation>
    </message>
    <message>
        <source>Threshold Vth</source>
        <translation>임계값 Vth</translation>
    </message>
    <message>
        <source>Time (%1)</source>
        <translation>시간(%1)</translation>
    </message>
    <message>
        <source>Time/div</source>
        <translation>시간/div</translation>
    </message>
    <message>
        <source>Tip: %1 is an AC range and needs one full period (%2 Hz → %3) before it reads; the current stop time %4 is too short, readings will show dashes.</source>
        <translation>팁: %1은(는) AC 범위라 값을 읽으려면 한 주기(%2 Hz → %3)가 필요합니다. 현재 종료 시간 %4이(가) 너무 짧아 측정값이 빗금으로 표시됩니다.</translation>
    </message>
    <message>
        <source>Tip: a capacitor breaks down when the voltage across it exceeds its rated voltage.</source>
        <translation>팁: 커패시터는 양단 전압이 정격 전압을 넘으면 파손됩니다.</translation>
    </message>
    <message>
        <source>Tip: left-drag to select and move, double-click to edit, %1 to rotate; %2 runs the simulation.</source>
        <translation>팁: 왼쪽 버튼으로 끌어 선택하고 이동, 두 번 클릭해 편집, %1로 회전, %2로 시뮬레이션 실행.</translation>
    </message>
    <message>
        <source>Tip: the max step %1 is coarser than the switching dynamics (suggest ≤ %2), the waveforms will be distorted and the output may not resolve.</source>
        <translation>팁: 최대 스텝 %1이(가) 스위칭 동특성보다 거칠어(%2 이하 권장) 파형이 왜곡되고 출력이 제대로 풀리지 않을 수 있습니다.</translation>
    </message>
    <message>
        <source>Tip: the multimeter window opens only while the live simulation runs. Press %1, then click it.</source>
        <translation>팁: 멀티미터 창은 라이브 시뮬레이션이 실행되는 동안에만 열립니다. %1을 누른 뒤 클릭하세요.</translation>
    </message>
    <message>
        <source>Tip: the positive terminal of an electrolytic capacitor is on pin 1; reversing it will break it down.</source>
        <translation>팁: 전해 커패시터의 양극은 1번 핀입니다. 반대로 연결하면 파손됩니다.</translation>
    </message>
    <message>
        <source>Tip: values may carry units (10kΩ, 4.7µF, 10mH, 5V, 1mA); without a unit the component default applies.</source>
        <translation>팁: 값에 단위를 붙일 수 있습니다(10kΩ, 4.7µF, 10mH, 5V, 1mA). 단위를 생략하면 부품의 기본 단위를 씁니다.</translation>
    </message>
    <message>
        <source>Too many steps; adjusted to %1 steps (step %2).</source>
        <translation>스텝이 너무 많습니다. %1스텝으로 조정했습니다(스텝 %2).</translation>
    </message>
    <message>
        <source>Transformer</source>
        <translation>변압기</translation>
    </message>
    <message>
        <source>Transient</source>
        <translation>과도</translation>
    </message>
    <message>
        <source>Transient analysis</source>
        <translation>과도 해석</translation>
    </message>
    <message>
        <source>Transient analysis done: %1 steps, step %2, ended at %3</source>
        <translation>과도 해석 완료: %1스텝, 스텝 %2, %3에서 종료</translation>
    </message>
    <message>
        <source>Transient failed at t = %1: %2</source>
        <translation>과도 해석이 t = %1에서 실패했습니다: %2</translation>
    </message>
    <message>
        <source>Triangle</source>
        <translation>삼각파</translation>
    </message>
    <message>
        <source>Try %1/%2  %3</source>
        <translation>시도 %1/%2  %3</translation>
    </message>
    <message>
        <source>Turns ratio N1:N2</source>
        <translation>권선비 N1:N2</translation>
    </message>
    <message>
        <source>Turns ratio N1:N2:N3</source>
        <translation>권선비 N1:N2:N3</translation>
    </message>
    <message>
        <source>Type:</source>
        <translation>종류:</translation>
    </message>
    <message>
        <source>Unchecked: normally open, conducts while held during simulation.
Checked: normally closed, opens while held.</source>
        <translation>해제: 상시 열림, 시뮬레이션 중 누르고 있는 동안만 도통합니다.
설정: 상시 닫힘, 누르고 있는 동안 열립니다.</translation>
    </message>
    <message>
        <source>Undo</source>
        <translation>실행 취소</translation>
    </message>
    <message>
        <source>Unit mismatch, expected %1</source>
        <translation>단위가 맞지 않습니다. %1을(를) 예상했습니다</translation>
    </message>
    <message>
        <source>Unknown component type "%1" (skipped).</source>
        <translation>알 수 없는 부품 종류 「%1」(건너뜀).</translation>
    </message>
    <message>
        <source>Unknown error</source>
        <translation>알 수 없는 오류</translation>
    </message>
    <message>
        <source>Unknown unit: %1</source>
        <translation>알 수 없는 단위: %1</translation>
    </message>
    <message>
        <source>Unknown value: %1</source>
        <translation>알 수 없는 값: %1</translation>
    </message>
    <message>
        <source>Unsaved</source>
        <translation>저장되지 않음</translation>
    </message>
    <message>
        <source>Untitled</source>
        <translation>제목 없음</translation>
    </message>
    <message>
        <source>Update check failed: %1</source>
        <translation>업데이트 확인 실패: %1</translation>
    </message>
    <message>
        <source>V+ / V- power pins</source>
        <translation>V+ / V- 전원 핀</translation>
    </message>
    <message>
        <source>Value</source>
        <translation>값</translation>
    </message>
    <message>
        <source>Value (F)</source>
        <translation>값(F)</translation>
    </message>
    <message>
        <source>Value (H)</source>
        <translation>값(H)</translation>
    </message>
    <message>
        <source>Value (Ω)</source>
        <translation>값(Ω)</translation>
    </message>
    <message>
        <source>Version %1 available (%2 packages)</source>
        <translation>버전 %1 사용 가능(패키지 %2개)</translation>
    </message>
    <message>
        <source>Version %1 has been released</source>
        <translation>버전 %1이(가) 공개되었습니다</translation>
    </message>
    <message>
        <source>Volt/div</source>
        <translation>V/div</translation>
    </message>
    <message>
        <source>Voltage (%1V)</source>
        <translation>전압(%1V)</translation>
    </message>
    <message>
        <source>Voltage (V)</source>
        <translation>전압(V)</translation>
    </message>
    <message>
        <source>Voltage must be greater than 0</source>
        <translation>전압은 0보다 커야 합니다</translation>
    </message>
    <message>
        <source>Voltage probe</source>
        <translation>전압 프로브</translation>
    </message>
    <message>
        <source>Voltage source</source>
        <translation>전압원</translation>
    </message>
    <message>
        <source>Voltage-controlled current source</source>
        <translation>전압 제어 전류원</translation>
    </message>
    <message>
        <source>Voltage-controlled voltage source</source>
        <translation>전압 제어 전압원</translation>
    </message>
    <message>
        <source>Volts per microsecond. 0 means unlimited.</source>
        <translation>마이크로초당 전압. 0은 제한 없음을 뜻합니다.</translation>
    </message>
    <message>
        <source>Warning: %1</source>
        <translation>경고: %1</translation>
    </message>
    <message>
        <source>Waveform</source>
        <translation>파형</translation>
    </message>
    <message>
        <source>Waveform Monitor</source>
        <translation>파형 모니터</translation>
    </message>
    <message>
        <source>Waveform Monitor — Circuit Master</source>
        <translation>파형 모니터 — 서킷 마스터</translation>
    </message>
    <message>
        <source>Waveform Viewer — %1 — Circuit Master</source>
        <translation>파형 뷰어 — %1 — 서킷 마스터</translation>
    </message>
    <message>
        <source>Waveform monitor (%1): Static Waveforms / Live Scope tabs (available while simulating)</source>
        <translation>파형 모니터(%1): 정적 파형 / 라이브 스코프 탭(시뮬레이션 중 사용 가능)</translation>
    </message>
    <message>
        <source>Width</source>
        <translation>너비</translation>
    </message>
    <message>
        <source>Width must be between 0.5 and 20</source>
        <translation>너비는 0.5~20이어야 합니다</translation>
    </message>
    <message>
        <source>Windings</source>
        <translation>권선</translation>
    </message>
    <message>
        <source>Window</source>
        <translation>창 함수</translation>
    </message>
    <message>
        <source>Wiper</source>
        <translation>와이퍼</translation>
    </message>
    <message>
        <source>Wiper position must be between 0 and 100 %</source>
        <translation>와이퍼 위치는 0~100 %여야 합니다</translation>
    </message>
    <message>
        <source>Wiper position: 0 % = left end, 100 % = right end</source>
        <translation>와이퍼 위치: 0 % = 왼쪽 끝, 100 % = 오른쪽 끝</translation>
    </message>
    <message>
        <source>Wire</source>
        <translation>배선</translation>
    </message>
    <message>
        <source>Wire mode: click to add a corner, double-click or right-click to finish, Esc to cancel</source>
        <translation>배선 모드: 클릭해 꺾인 점 추가, 두 번 클릭이나 오른쪽 클릭으로 마침, Esc로 취소</translation>
    </message>
    <message>
        <source>XNOR gate</source>
        <translation>XNOR 게이트</translation>
    </message>
    <message>
        <source>XOR gate</source>
        <translation>XOR 게이트</translation>
    </message>
    <message>
        <source>Zener diode</source>
        <translation>제너 다이오드</translation>
    </message>
    <message>
        <source>Zoom In</source>
        <translation>확대</translation>
    </message>
    <message>
        <source>Zoom In (%1)</source>
        <translation>확대(%1)</translation>
    </message>
    <message>
        <source>Zoom Out</source>
        <translation>축소</translation>
    </message>
    <message>
        <source>Zoom Out (%1)</source>
        <translation>축소(%1)</translation>
    </message>
    <message>
        <source>Zoom level (click to type a percentage)</source>
        <translation>확대/축소 비율 (클릭하여 백분율 입력)</translation>
    </message>
    <message>
        <source>e.g. -15</source>
        <translation>예: -15</translation>
    </message>
    <message>
        <source>e.g. 0%1</source>
        <translation>예: 0%1</translation>
    </message>
    <message>
        <source>e.g. 0.2</source>
        <translation>예: 0.2</translation>
    </message>
    <message>
        <source>e.g. 0.5</source>
        <translation>예: 0.5</translation>
    </message>
    <message>
        <source>e.g. 0.7</source>
        <translation>예: 0.7</translation>
    </message>
    <message>
        <source>e.g. 1</source>
        <translation>예: 1</translation>
    </message>
    <message>
        <source>e.g. 1.2</source>
        <translation>예: 1.2</translation>
    </message>
    <message>
        <source>e.g. 100</source>
        <translation>예: 100</translation>
    </message>
    <message>
        <source>e.g. 100:1</source>
        <translation>예: 100:1</translation>
    </message>
    <message>
        <source>e.g. 100k</source>
        <translation>예: 100k</translation>
    </message>
    <message>
        <source>e.g. 100n</source>
        <translation>예: 100n</translation>
    </message>
    <message>
        <source>e.g. 100nF / 1µF</source>
        <translation>예: 100nF / 1µF</translation>
    </message>
    <message>
        <source>e.g. 10k / 4.7u</source>
        <translation>예: 10k / 4.7u</translation>
    </message>
    <message>
        <source>e.g. 10kΩ / 4.7k</source>
        <translation>예: 10kΩ / 4.7k</translation>
    </message>
    <message>
        <source>e.g. 10mH</source>
        <translation>예: 10mH</translation>
    </message>
    <message>
        <source>e.g. 15</source>
        <translation>예: 15</translation>
    </message>
    <message>
        <source>e.g. 16</source>
        <translation>예: 16</translation>
    </message>
    <message>
        <source>e.g. 1G</source>
        <translation>예: 1G</translation>
    </message>
    <message>
        <source>e.g. 1M</source>
        <translation>예: 1M</translation>
    </message>
    <message>
        <source>e.g. 1kHz</source>
        <translation>예: 1kHz</translation>
    </message>
    <message>
        <source>e.g. 1m</source>
        <translation>예: 1m</translation>
    </message>
    <message>
        <source>e.g. 1ms</source>
        <translation>예: 1ms</translation>
    </message>
    <message>
        <source>e.g. 2</source>
        <translation>예: 2</translation>
    </message>
    <message>
        <source>e.g. 2 or 0.001</source>
        <translation>예: 2 또는 0.001</translation>
    </message>
    <message>
        <source>e.g. 2.5</source>
        <translation>예: 2.5</translation>
    </message>
    <message>
        <source>e.g. 220%1</source>
        <translation>예: 220%1</translation>
    </message>
    <message>
        <source>e.g. 2M</source>
        <translation>예: 2M</translation>
    </message>
    <message>
        <source>e.g. 2m</source>
        <translation>예: 2m</translation>
    </message>
    <message>
        <source>e.g. 3</source>
        <translation>예: 3</translation>
    </message>
    <message>
        <source>e.g. 3.3</source>
        <translation>예: 3.3</translation>
    </message>
    <message>
        <source>e.g. 5%1</source>
        <translation>예: 5%1</translation>
    </message>
    <message>
        <source>e.g. 5.1</source>
        <translation>예: 5.1</translation>
    </message>
    <message>
        <source>e.g. 50</source>
        <translation>예: 50</translation>
    </message>
    <message>
        <source>e.g. 50Hz</source>
        <translation>예: 50Hz</translation>
    </message>
    <message>
        <source>e.g. VCC / GND_D / OUT</source>
        <translation>예: VCC / GND_D / OUT</translation>
    </message>
    <message>
        <source>landscape</source>
        <translation>가로</translation>
    </message>
    <message>
        <source>pkexec not found, cannot install automatically: %1</source>
        <translation>pkexec를 찾을 수 없어 자동 설치를 할 수 없습니다: %1</translation>
    </message>
    <message>
        <source>portrait</source>
        <translation>세로</translation>
    </message>
    <message>
        <source>t = %1  ·  %2/div  ·  step %3</source>
        <translation>t = %1  ·  %2/div  ·  스텝 %3</translation>
    </message>
    <message>
        <source>unknown error</source>
        <translation>알 수 없는 오류</translation>
    </message>
    <message>
        <source>──────── Simulation ────────</source>
        <translation>──────── 시뮬레이션 ────────</translation>
    </message>
    <message>
        <source>⚠ Could not restore the previous state: %1</source>
        <translation>⚠ 이전 상태를 복원할 수 없습니다: %1</translation>
    </message>
    <message>
        <source>⚠ No test points in the circuit, the waveform is empty. Place a voltage (TP) or current (IP) test point.</source>
        <translation>⚠ 회로에 테스트 포인트가 없어 파형이 비어 있습니다. 전압(TP) 또는 전류(IP) 테스트 포인트를 놓으세요.</translation>
    </message>
    <message>
        <source>⚠ The circuit cannot be solved: %1</source>
        <translation>⚠ 회로를 풀 수 없습니다: %1</translation>
    </message>
    <message>
        <source>⚠ The circuit changed a lot; the simulation restarts when you switch back</source>
        <translation>⚠ 회로가 크게 바뀌어 다시 돌아올 때 시뮬레이션을 다시 시작합니다</translation>
    </message>
    <message>
        <source>✔ Done in %1 ms</source>
        <translation>✔ %1 ms 만에 완료</translation>
    </message>
    <message>
        <source>✘ Simulation failed: </source>
        <translation>✘ 시뮬레이션 실패: </translation>
    </message>
    <message>
        <source>💥 %1 capacitor broke down: %2 exceeds its rated voltage %3</source>
        <translation>💥 %1 커패시터 파손: %2 이(가) 정격 전압 %3 을 초과함</translation>
    </message>
    <message>
        <source>💥 %1 electrolytic capacitor broke down: reverse voltage %2</source>
        <translation>💥 %1 전해 커패시터가 파손되었습니다: 역전압 %2</translation>
    </message>
</context>
</TS>
