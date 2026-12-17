#!/usr/bin/env python3
"""重拍 docs/screenshots 里的截图。

截图工具的 C++ 源码就放在这个脚本里：运行时先把源码写到
build/doc_screenshots.cpp，再让 CMake 的 doc_screenshots 目标编译它，最后逐张
运行并覆盖 docs/screenshots 里的文件。不弹窗口、不依赖桌面环境。

用法：
    python3 scripts/update-docs-screenshots.py
    python3 scripts/update-docs-screenshots.py --only main,scope
    cmake --build build --target update_docs_screenshots
"""

from __future__ import annotations

import argparse
import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
# docs/screenshots 下的所有图片；文件名就是截图名字加 .png。
SHOTS = [
    ("ac_dc_supply", "ac_dc_supply.png"),
    ("ac_lowpass", "ac_lowpass.png"),
    ("capacitor_polarity", "capacitor_polarity.png"),
    ("cap_explosion_frames", "cap_explosion_frames.png"),
    ("cap_explosion", "cap_explosion.png"),
    ("gnd_rotation", "gnd_rotation.png"),
    ("ground_kinds", "ground_kinds.png"),
    ("junction", "junction.png"),
    ("led_on", "led_on.png"),
    ("main", "main.png"),
    ("monitor", "monitor.png"),
    ("ob2362", "ob2362.png"),
    ("opamp", "opamp.png"),
    ("optocoupler", "optocoupler.png"),
    ("properties", "properties.png"),
    ("scope", "scope.png"),
    ("static_plot_dc", "static_plot_dc.png"),
    ("tl431_example", "tl431_example.png"),
    ("tl431", "tl431.png"),
    ("transformer_kinds", "transformer_kinds.png"),
    ("transformer", "transformer.png"),
    ("transformer_polarity", "transformer_polarity.png"),
    ("transformer_rotation", "transformer_rotation.png"),
    ("transformer_three_windings", "transformer_three_windings.png"),
    ("transient_diode", "transient_diode.png"),
    ("transient_opamp", "transient_opamp.png"),
    ("transient_rc", "transient_rc.png"),
    ("transistors", "transistors.png"),
    ("update_dialog", "update_dialog.png"),
    ("update_dialog_portable", "update_dialog_portable.png"),
    ("wire_orthogonal", "wire_orthogonal.png"),
]


# ---------------------------------------------------------------------------
# 截图工具（C++）的源码。脚本运行时把它写到 build/doc_screenshots.cpp，
# 再由 CMake 的 doc_screenshots 目标编译；维护时只需要看这一个 Python 文件。
# ---------------------------------------------------------------------------
DOC_SCREENSHOTS_CPP = r'''// ---------------------------------------------------------------------------
//  docs/screenshots 截图生成器
//
//  在 Qt 的 offscreen 平台上把文档里用到的界面、符号图和画布局部重新画一遍，
//  不弹窗口、不依赖桌面环境。每张图的名字就是 docs/screenshots 下的文件名
//  （不带 .png）。用法见 scripts/update-docs-screenshots.py。
// ---------------------------------------------------------------------------

#include "csm_version.h"

#include "core/Grid.h"
#include "core/Language.h"
#include "core/UpdateChecker.h"
#include "ui/ComponentItem.h"
#include "ui/I18n.h"
#include "ui/MainWindow.h"
#include "ui/SchematicScene.h"
#include "ui/SchematicView.h"
#include "ui/Symbols.h"
#include "ui/Theme.h"
#include "ui/UpdateDialog.h"
#include "ui/WireItem.h"

#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QEventLoop>
#include <QFileInfo>
#include <QFont>
#include <QGraphicsScene>
#include <QImage>
#include <QLabel>
#include <QListWidget>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QSettings>
#include <QSignalBlocker>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTextStream>
#include <QTimer>
#include <QWidget>
#include <QtGlobal>

#include <functional>

using namespace csm;

namespace
{

const char * const kShots[] = {
  "main", "properties", "opamp", "ac_dc_supply", "transient_rc", "ac_lowpass",
  "transient_diode", "scope", "static_plot_dc", "transient_opamp", "monitor",
  "capacitor_polarity", "cap_explosion_frames", "cap_explosion", "gnd_rotation",
  "ground_kinds", "junction", "led_on", "ob2362", "optocoupler", "tl431",
  "tl431_example", "transformer", "transformer_kinds", "transformer_polarity",
  "transformer_rotation", "transformer_three_windings", "transistors",
  "update_dialog", "update_dialog_portable", "wire_orthogonal",
};

void usage()
{
  QTextStream out(stderr);
  out << "Usage: doc_screenshots <shot> <output.png>\nShots:";
  for(const char * shot : kShots)
    out << ' ' << shot;
  out << '\n';
}

void wait(int ms)
{
  QEventLoop loop;
  QTimer::singleShot(ms, &loop, &QEventLoop::quit);
  loop.exec();
}

bool saveImage(const QImage & image, const QString & path)
{
  if(image.isNull())
    return false;
  QDir().mkpath(QFileInfo(path).absolutePath());
  return image.save(path);
}

QString examplePath(const QString & fileName)
{
  return QDir(QStringLiteral(CSM_SOURCE_DIR))
    .filePath(QStringLiteral("resources/examples/") + fileName);
}

PageSetup hugePage()
{
  PageSetup page;
  page.size = PaperSize::Custom;
  page.landscape = false;
  page.customWidthMm = 4000.0;
  page.customHeightMm = 4000.0;
  return page;
}

// ---------------------------------------------------------------- 符号图

Component makeComponent(ComponentType type, const QString & refdes = QString(),
                        double value = 0.0)
{
  Component comp;
  comp.id = 1;
  comp.type = type;
  comp.refdes = refdes;
  comp.value = value;
  return comp;
}

ComponentItem * addComponent(QGraphicsScene & scene, const Component & comp,
                             const QPointF & pos, double scale = 1.0)
{
  auto * item = new ComponentItem(comp);
  scene.addItem(item);
  item->setPos(pos);
  if(scale != 1.0)
    item->setScale(scale);
  return item;
}

QImage symbolSheet(const QSize & size, const std::function<void(QGraphicsScene &)> & build)
{
  QGraphicsScene scene;
  scene.setSceneRect(0, 0, size.width(), size.height());
  scene.setBackgroundBrush(Qt::white);
  build(scene);

  QImage image(size, QImage::Format_ARGB32_Premultiplied);
  image.fill(Qt::white);
  QPainter painter(&image);
  painter.setRenderHint(QPainter::Antialiasing, true);
  painter.setRenderHint(QPainter::TextAntialiasing, true);
  scene.render(&painter, QRectF(QPointF(0, 0), QSizeF(size)), scene.sceneRect());
  return image;
}

void paintBareSymbol(QPainter & painter, const Component & comp, const QPointF & at,
                     double scale = 1.0)
{
  painter.save();
  painter.translate(at);
  painter.scale(scale, scale);
  painter.scale(comp.mirrorX ? -1.0 : 1.0, comp.mirrorY ? -1.0 : 1.0);
  painter.rotate(double(comp.rotation));
  paintSymbol(&painter, comp, false, true, comp.rotation, comp.mirrorX, comp.mirrorY);
  painter.restore();
}

QImage bareSymbolSheet(const QSize & size, const std::function<void(QPainter &)> & paint)
{
  QImage image(size, QImage::Format_ARGB32_Premultiplied);
  image.fill(Qt::white);
  QPainter painter(&image);
  painter.setRenderHint(QPainter::Antialiasing, true);
  painter.setRenderHint(QPainter::TextAntialiasing, true);
  paint(painter);
  return image;
}

Component groundComponent(GroundKind kind)
{
  Component comp = makeComponent(ComponentType::Ground, QStringLiteral("GND"));
  comp.groundKind = kind;
  return comp;
}

Component transformerComponent(const QString & refdes, double ratio, bool threeWinding,
                               bool inverted)
{
  Component comp = makeComponent(ComponentType::Transformer, refdes, ratio);
  comp.turnsPrimary = 1.0;
  comp.auxRatio = 1.0;
  comp.transformerKind =
    threeWinding ? TransformerKind::PrimaryAuxSecondary : TransformerKind::Single;
  comp.secondaryInverted = inverted;
  return comp;
}

bool shotCapacitorPolarity(const QString & out)
{
  return saveImage(bareSymbolSheet(QSize(240, 120), [](QPainter & painter) {
    Component plain = makeComponent(ComponentType::Capacitor, QString(), 100e-6);
    paintBareSymbol(painter, plain, QPointF(60, 60));
    Component polarized = plain;
    polarized.polarized = true;
    paintBareSymbol(painter, polarized, QPointF(180, 60));
  }), out);
}

bool shotGroundKinds(const QString & out)
{
  return saveImage(symbolSheet(QSize(820, 200), [](QGraphicsScene & scene) {
    const GroundKind kinds[] = {GroundKind::Gnd, GroundKind::Agnd, GroundKind::Dgnd,
                                GroundKind::Pgnd, GroundKind::Earth};
    for(int i = 0; i < 5; ++i)
      addComponent(scene, groundComponent(kinds[i]), QPointF(82.0 + 164.0 * i, 55.0), 1.75);
  }), out);
}

bool shotGndRotation(const QString & out)
{
  return saveImage(symbolSheet(QSize(500, 200), [](QGraphicsScene & scene) {
    const QPointF at[] = {QPointF(65, 95), QPointF(180, 95), QPointF(315, 95), QPointF(430, 95)};
    const int rotation[] = {0, 90, 180, 270};
    for(int i = 0; i < 4; ++i) {
      Component comp = groundComponent(GroundKind::Gnd);
      comp.rotation = rotation[i];
      addComponent(scene, comp, at[i]);
    }
  }), out);
}

bool shotTransformer(const QString & out)
{
  return saveImage(symbolSheet(QSize(400, 220), [](QGraphicsScene & scene) {
    addComponent(scene, transformerComponent(QStringLiteral("T1"), 2.0, false, false),
                 QPointF(200, 120), 2.4);
  }), out);
}

bool shotTransformerKinds(const QString & out)
{
  return saveImage(symbolSheet(QSize(720, 330), [](QGraphicsScene & scene) {
    addComponent(scene, transformerComponent(QStringLiteral("T1"), 2.0, false, false),
                 QPointF(170, 175), 1.5);
    addComponent(scene, transformerComponent(QStringLiteral("T2"), 2.0, true, false),
                 QPointF(545, 165), 1.5);
  }), out);
}

bool shotTransformerPolarity(const QString & out)
{
  return saveImage(symbolSheet(QSize(900, 640), [](QGraphicsScene & scene) {
    addComponent(scene, transformerComponent(QStringLiteral("T1"), 2.0, false, false),
                 QPointF(210, 115), 1.2);
    addComponent(scene, transformerComponent(QStringLiteral("T2"), 2.0, false, true),
                 QPointF(790, 115), 1.2);
    addComponent(scene, transformerComponent(QStringLiteral("T3"), 2.0, true, false),
                 QPointF(210, 420), 1.2);
    addComponent(scene, transformerComponent(QStringLiteral("T4"), 2.0, true, true),
                 QPointF(790, 420), 1.2);
  }), out);
}

bool shotTransformerRotation(const QString & out)
{
  return saveImage(symbolSheet(QSize(760, 420), [](QGraphicsScene & scene) {
    const QPointF at[] = {QPointF(110, 100), QPointF(360, 100), QPointF(610, 100),
                          QPointF(150, 315), QPointF(410, 315)};
    const int rotation[] = {0, 90, 180, 270, 0};
    for(int i = 0; i < 5; ++i) {
      Component comp = transformerComponent(QStringLiteral("T1"), 2.0, false, false);
      comp.rotation = rotation[i];
      comp.mirrorX = (i == 4);
      addComponent(scene, comp, at[i], 1.6);
    }
  }), out);
}

bool shotTransformerThreeWindings(const QString & out)
{
  return saveImage(symbolSheet(QSize(520, 420), [](QGraphicsScene & scene) {
    addComponent(scene, transformerComponent(QStringLiteral("T1"), 2.0, true, false),
                 QPointF(260, 210), 1.6);
  }), out);
}

bool shotOb2362(const QString & out)
{
  return saveImage(symbolSheet(QSize(440, 320), [](QGraphicsScene & scene) {
    Component comp = makeComponent(ComponentType::Ob2362, QStringLiteral("U1"));
    comp.frequency = 65000.0;
    addComponent(scene, comp, QPointF(220, 160), 1.9);
  }), out);
}

bool shotTl431(const QString & out)
{
  return saveImage(bareSymbolSheet(QSize(240, 200), [](QPainter & painter) {
    Component comp = makeComponent(ComponentType::Tl431);
    paintBareSymbol(painter, comp, QPointF(120, 100), 2.1);
  }), out);
}

bool shotCapExplosionFrames(const QString & out)
{
  return saveImage(symbolSheet(QSize(700, 230), [](QGraphicsScene & scene) {
    const double progress[] = {0.10, 0.28, 0.42, 0.55, 0.75, 1.0};
    for(int i = 0; i < 6; ++i) {
      Component comp = makeComponent(ComponentType::Capacitor, QStringLiteral("C1"), 100e-6);
      comp.polarized = true;
      ComponentItem * item =
        addComponent(scene, comp, QPointF(60.0 + 115.0 * i, 180.0), 1.1);
      item->setBlown(true);
      item->setBlastProgress(progress[i]);
    }
  }), out);
}

// ---------------------------------------------------------------- 画布局部

QImage renderScene(SchematicScene & scene, const QRectF & source, const QSize & size)
{
  QImage image(size, QImage::Format_ARGB32_Premultiplied);
  image.fill(Qt::white);
  QPainter painter(&image);
  painter.setRenderHint(QPainter::Antialiasing, true);
  painter.setRenderHint(QPainter::TextAntialiasing, true);
  scene.render(&painter, QRectF(QPointF(0, 0), QSizeF(size)), source);
  return image;
}

/// 把画布上的所有图元整体挪开，避开纸张左上角的图框。
/// 文档截图是局部特写，不想在图里看到那两圈图框线。
void shiftItems(SchematicScene & scene, const QPointF & delta)
{
  // 元件 setPos 会发 movedBy，场景据此把连着它的导线顶点也带走 —— 整幅平移时
  // 这会让导线被搬两次。临时屏蔽信号，让每个图元只按同一个位移走一遍。
  for(QGraphicsItem * item : scene.items()) {
    if(QGraphicsObject * object = item->toGraphicsObject()) {
      QSignalBlocker blocker(object);
      item->setPos(item->pos() + delta);
    }
    else {
      item->setPos(item->pos() + delta);
    }
  }
}

bool shotJunction(const QString & out)
{
  SchematicScene scene;
  scene.setPageSetup(hugePage());
  scene.addWire({QPointF(160, 350), QPointF(400, 350)});
  scene.addWire({QPointF(280, 220), QPointF(280, 480)});
  scene.addWire({QPointF(450, 350), QPointF(700, 350)});
  scene.addWire({QPointF(600, 220), QPointF(600, 480)});
  scene.connectWiresAt(QPointF(280, 350));
  return saveImage(renderScene(scene, QRectF(100, 100, 700, 420), QSize(700, 420)), out);
}

bool shotTl431Example(const QString & out)
{
  MainWindow window;
  window.resize(1460, 940);
  window.openPath(examplePath(QStringLiteral("07_tl431_regulator.csm")));
  window.show();
  wait(500);
  auto * scene = window.findChild<SchematicScene *>();
  if(!scene)
    return false;
  scene->setPageSetup(hugePage());
  shiftItems(*scene, QPointF(300, 300));
  const QRectF content = scene->itemsBoundingRect();
  const QPointF centre = content.center();
  const QRectF source(centre.x() - 380.0, centre.y() - 210.0, 760.0, 420.0);
  return saveImage(renderScene(*scene, source, QSize(760, 420)), out);
}

bool shotOptocoupler(const QString & out)
{
  MainWindow window;
  window.resize(1460, 940);
  window.show();
  wait(500);
  auto * scene = window.findChild<SchematicScene *>();
  if(!scene)
    return false;
  scene->setPageSetup(hugePage());
  ComponentItem * item =
    scene->placeComponent(ComponentType::Optocoupler, QPointF(300, 300));
  if(!item)
    return false;
  Component comp = item->component();
  comp.ctr = 0.5;
  item->setComponent(comp);
  item->setScale(1.6);
  scene->clearSelection();
  item->setSelected(true);
  shiftItems(*scene, QPointF(300, 200));
  wait(100);
  return saveImage(renderScene(*scene, QRectF(item->pos().x() - 390.0,
                                               item->pos().y() - 270.0, 780.0, 540.0),
                               QSize(780, 540)), out);
}

bool shotWireOrthogonal(const QString & out)
{
  MainWindow window;
  window.resize(1460, 940);
  window.show();
  wait(500);
  auto * scene = window.findChild<SchematicScene *>();
  if(!scene)
    return false;
  scene->setPageSetup(hugePage());
  scene->placeComponent(ComponentType::Resistor, QPointF(200, 300));
  scene->addWire({QPointF(230, 300), QPointF(230, 150), QPointF(500, 150)});
  shiftItems(*scene, QPointF(300, 300));
  return saveImage(renderScene(*scene, QRectF(215, 255, 840, 540), QSize(840, 540)), out);
}

bool shotCapExplosion(const QString & out)
{
  MainWindow window;
  window.resize(1460, 940);
  window.show();
  wait(500);
  auto * scene = window.findChild<SchematicScene *>();
  if(!scene)
    return false;
  scene->setPageSetup(hugePage());

  auto * source = scene->placeComponent(ComponentType::VoltageSource, QPointF(100, 300));
  source->setRotationAngle(90);
  Component src = source->component();
  src.dcValue = 5.0;
  source->setComponent(src);

  auto * cap = scene->placeComponent(ComponentType::Capacitor, QPointF(300, 300));
  cap->setRotationAngle(90);
  Component cc = cap->component();
  cc.value = 100e-6;
  cc.polarized = true;
  cap->setComponent(cc);

  scene->placeComponent(ComponentType::Ground, QPointF(100, 400));
  scene->placeComponent(ComponentType::Ground, QPointF(300, 400));

  scene->addWire({QPointF(100, 270), QPointF(100, 200), QPointF(380, 200),
                  QPointF(380, 330), QPointF(300, 330)});
  scene->addWire({QPointF(300, 270), QPointF(300, 100), QPointF(60, 100),
                  QPointF(60, 400)});
  scene->addWire({QPointF(60, 400), QPointF(300, 400)});
  scene->addWire({QPointF(100, 330), QPointF(100, 400)});
  wait(100);

  window.runSimulation();
  wait(200);
  for(int i = 0; i < 80 && cap->blastProgress() < 1.0; ++i)
    wait(50);
  wait(300);
  shiftItems(*scene, QPointF(300, 300));
  return saveImage(renderScene(*scene, QRectF(cap->pos().x() - 312.0,
                                              cap->pos().y() - 300.0, 624.0, 520.0),
                               QSize(624, 520)), out);
}

// ---------------------------------------------------------------- 主窗口

MainWindow * makeWindow(const QSize & size)
{
  auto * window = new MainWindow;
  window->resize(size);
  return window;
}

bool shotMain(const QString & out)
{
  MainWindow window;
  window.resize(1400, 880);
  window.openPath(examplePath(QStringLiteral("01_rc_charge.csm")));
  window.show();
  wait(500);
  return saveImage(window.grab().toImage(), out);
}

bool shotProperties(const QString & out)
{
  MainWindow window;
  window.resize(1400, 880);
  window.openPath(examplePath(QStringLiteral("01_rc_charge.csm")));
  window.show();
  wait(500);
  auto * scene = window.findChild<SchematicScene *>();
  if(!scene)
    return false;
  ComponentItem * target = nullptr;
  for(ComponentItem * item : scene->componentItems()) {
    if(item->component().refdes == QLatin1String("R1"))
      target = item;
  }
  if(!target)
    return false;
  scene->clearSelection();
  target->setSelected(true);
  wait(150);
  return saveImage(window.grab().toImage(), out);
}

bool shotExampleWindow(const QString & out, const QString & example)
{
  MainWindow window;
  window.resize(1400, 880);
  window.openPath(examplePath(example));
  window.show();
  wait(500);
  return saveImage(window.grab().toImage(), out);
}

bool shotTransistors(const QString & out)
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  wait(500);
  auto * scene = window.findChild<SchematicScene *>();
  if(!scene)
    return false;
  const QVector<ComponentType> types = {
    ComponentType::Npn,  ComponentType::Pnp,  ComponentType::Nmos,
    ComponentType::Pmos, ComponentType::Igbt, ComponentType::Led,
    ComponentType::Diode
  };
  for(int i = 0; i < types.size(); ++i) {
    const QPointF pos(150 + (i % 3) * 120, i < 3 ? 250 : 400);
    scene->placeComponent(types.at(i), pos);
  }
  if(auto * view = window.findChild<SchematicView *>())
    view->zoomFit();
  wait(150);
  return saveImage(window.grab().toImage(), out);
}

bool shotLedOn(const QString & out)
{
  MainWindow window;
  window.resize(1200, 800);
  window.show();
  wait(500);
  auto * scene = window.findChild<SchematicScene *>();
  if(!scene)
    return false;

  auto * source = scene->placeComponent(ComponentType::VoltageSource, QPointF(100, 300));
  source->setRotationAngle(90);
  Component src = source->component();
  src.function = SourceFunction::Constant;
  src.dcValue = 5.0;
  source->setComponent(src);

  auto * resistor = scene->placeComponent(ComponentType::Resistor, QPointF(250, 200));
  Component r = resistor->component();
  r.value = 1000.0;
  resistor->setComponent(r);

  auto * led = scene->placeComponent(ComponentType::Led, QPointF(400, 300));
  led->setRotationAngle(90);
  scene->placeComponent(ComponentType::Ground, QPointF(100, 400));
  scene->placeComponent(ComponentType::Ground, QPointF(400, 400));

  scene->addWire({QPointF(100, 270), QPointF(100, 200), QPointF(220, 200)});
  scene->addWire({QPointF(280, 200), QPointF(400, 200), QPointF(400, 270)});
  scene->addWire({QPointF(400, 330), QPointF(400, 400)});
  scene->addWire({QPointF(100, 330), QPointF(100, 400)});
  wait(100);

  window.runSimulation();
  wait(200);
  if(auto * view = window.findChild<SchematicView *>())
    view->zoomFit();
  wait(150);
  return saveImage(window.grab().toImage(), out);
}

// ---------------------------------------------------------------- 波形窗口

QTabWidget * waveTabs(MainWindow & window)
{
  return window.findChild<QTabWidget *>(QStringLiteral("waveTabs"));
}

QWidget * waveWindow(MainWindow & window)
{
  return window.findChild<QWidget *>(QStringLiteral("waveMonitorWindow"));
}

void openMonitor(MainWindow & window, int tab)
{
  if(QAction * monitor = window.findChild<QAction *>(QStringLiteral("actMonitor"))) {
    if(!monitor->isChecked())
      monitor->setChecked(true);
  }
  if(QTabWidget * tabs = waveTabs(window))
    tabs->setCurrentIndex(tab);
}

QListWidget * signalList(QWidget * wave)
{
  if(!wave)
    return nullptr;
  for(QListWidget * list : wave->findChildren<QListWidget *>()) {
    if(list->count() > 0 && list->item(0)->text().contains(QLatin1Char('(')))
      return list;
  }
  return nullptr;
}

bool shotWaveformStatic(const QString & out, const QString & example)
{
  MainWindow window;
  window.resize(1460, 940);
  window.openPath(examplePath(example));
  window.show();
  wait(500);
  window.runSimulation();
  wait(250);
  openMonitor(window, 0);
  wait(250);
  QWidget * wave = waveWindow(window);
  if(!wave)
    return false;
  return saveImage(wave->grab().toImage(), out);
}

bool shotStaticPlotDc(const QString & out)
{
  // 纯直流电路：瞬态分析下的读数是一条平线，用来说明静态波形页。
  MainWindow window;
  window.resize(1460, 940);
  window.show();
  wait(500);
  auto * scene = window.findChild<SchematicScene *>();
  if(!scene)
    return false;

  auto * source = scene->placeComponent(ComponentType::VoltageSource, QPointF(100, 300));
  source->setRotationAngle(90);
  Component src = source->component();
  src.function = SourceFunction::Constant;
  src.dcValue = 5.0;
  source->setComponent(src);

  auto * r1 = scene->placeComponent(ComponentType::Resistor, QPointF(250, 200));
  Component r1c = r1->component();
  r1c.value = 1000.0;
  r1->setComponent(r1c);

  auto * r2 = scene->placeComponent(ComponentType::Resistor, QPointF(400, 200));
  Component r2c = r2->component();
  r2c.value = 1000.0;
  r2->setComponent(r2c);

  scene->placeComponent(ComponentType::Ground, QPointF(100, 400));
  scene->placeComponent(ComponentType::Ground, QPointF(460, 300));
  scene->placeComponent(ComponentType::Probe, QPointF(100, 200));
  scene->placeComponent(ComponentType::Probe, QPointF(300, 200));

  scene->addWire({QPointF(100, 270), QPointF(100, 200), QPointF(220, 200)});
  scene->addWire({QPointF(280, 200), QPointF(370, 200)});
  scene->addWire({QPointF(430, 200), QPointF(460, 200), QPointF(460, 300)});
  scene->addWire({QPointF(100, 330), QPointF(100, 400)});
  wait(100);

  window.runSimulation();
  wait(250);
  openMonitor(window, 0);
  wait(250);
  QWidget * wave = waveWindow(window);
  if(!wave)
    return false;
  return saveImage(wave->grab().toImage(), out);
}

bool shotWaveformLive(const QString & out, const QString & example, const QString & timeBase)
{
  MainWindow window;
  window.resize(1460, 940);
  window.openPath(examplePath(example));
  window.show();
  wait(500);
  window.runSimulation();
  wait(200);
  window.openScope();
  wait(200);
  QWidget * wave = waveWindow(window);
  if(!wave)
    return false;

  // 波形窗口里有静态、动态两个标签页，各自都有时间/格等控件；要操作的是当前页
  QTabWidget * tabs = wave->findChild<QTabWidget *>(QStringLiteral("waveTabs"));
  QWidget * livePage = tabs ? tabs->currentWidget() : nullptr;
  if(!livePage)
    return false;

  // 实时示波器按真实时间推进，截图会随运行时刻变化。先停掉实时定时器，把时基
  // 定成指定档位（scope 用 1 ms/div 看完整周期，monitor 用 500 µs/div 看细节），
  // 再用 500 ms 的间隔触发：每次触发都走满 4000 步的上限，波形因此固定，
  // 每次拍出来都一样。
  QTimer * liveTimer = livePage->findChild<QTimer *>();
  if(liveTimer)
    liveTimer->stop();
  for(QComboBox * box : livePage->findChildren<QComboBox *>()) {
    if(box->currentText().contains(QStringLiteral("/div"))) {
      const int index = box->findText(timeBase);
      if(index >= 0) {
        if(box->currentIndex() == index) {
          // 已经是这个档位时也要切一下再切回来，让实时引擎重启到 t=0
          box->setCurrentIndex(index == 0 ? 1 : index - 1);
        }
        box->setCurrentIndex(index);
      }
      break;
    }
  }

  if(liveTimer) {
    liveTimer->setInterval(500);
    liveTimer->start();
    QEventLoop loop;
    int ticks = 0;
    QObject::connect(liveTimer, &QTimer::timeout, &loop, [&] {
      if(++ticks >= 2) {
        liveTimer->stop();
        loop.quit();
      }
    });
    QTimer::singleShot(10000, &loop, &QEventLoop::quit);
    loop.exec();
    liveTimer->stop();
  }
  wait(100);
  return saveImage(wave->grab().toImage(), out);
}

// ---------------------------------------------------------------- 更新对话框

QString fixedUpdateNotes()
{
  // 固定快照：截图不能跟着 CHANGELOG.md 的编辑而变。
  return QString::fromUtf8(R"CSMNOTES(### 新增

- **工作区界面重构**：顶部统一为一条标题栏（品牌字标、菜单、文档名胶囊、窗口按钮），
  主命令收成一行，绘图与视图工具独立成左侧竖向工具轨；运行仿真和波形监控紧跟
  在「连线」工具后面。品牌字标接入翻译，中文界面显示「电路仿真大师」。
- **统一的文档标签样式**：标签栏与内容区共用底色，选中标签用一条浅灰细描边与当前
  工作区连成整体；设置对话框和波形监控窗口的标签页也使用同一套样式。
- **元件库改进**：改为两列图标卡片，增加搜索框、分类胶囊和数量徽标；面板变窄时
  自动切换为图标在左、名称在右的紧凑单列。
- **画布悬浮缩放条**：画布右下角增加缩小、放大、适应图纸按钮和实时缩放比例。
- **文档截图**：重新生成 README 的主界面、属性编辑、运放、反激电源、静态波形和
  动态示波器截图。

### 变更

- **停靠面板**：标题只保留中文；右侧面板恢复「属性」名称；底部「消息」面板改为
  「控制台」，默认收起并占满整行；属性面板空态改为纯文字提示。
- **配色**：恢复原版浅色（白底蓝灰）与深色（蓝黑）配色，保留原有蓝色强调、橙色
  选中和导线颜色；工具栏与菜单图标恢复彩色。
- **其它控件样式**：按钮、输入、下拉框、数字框、单选按钮、标签页和滚动条统一为
  新样式；页面设置的数字框按钮和单选按钮状态也一并调整。
- **启动与缩放**：启动时等待窗口布局稳定后再执行一次适应图纸；适应图纸计算时
  临时关闭滚动条，连续点击的结果保持一致。
- **翻译**：本轮新增的界面文案已同步到全部语言。
)CSMNOTES");
}

ReleaseInfo docsRelease()
{
  ReleaseInfo release;
  release.version = QStringLiteral("0.9.0");
  release.tagName = QStringLiteral("v0.9.0");
  release.title = QStringLiteral("circuit-master v0.9.0");
  release.publishedAt = QStringLiteral("2026-12-16T10:00:00Z");
  release.pageUrl =
    QUrl(QStringLiteral("https://github.com/lhdjply/circuit-master/releases/tag/v0.9.0"));

  release.notes = fixedUpdateNotes();

  const QVector<QPair<QString, qint64>> assets = {
    {QStringLiteral("circuit-master_0.9.0_amd64.deb"), 2100000},
    {QStringLiteral("circuit-master_0.9.0_arm64.deb"), 2000000},
    {QStringLiteral("circuit-master-0.9.0-linux-amd64.tar.gz"), 32400000},
    {QStringLiteral("circuit-master-0.9.0-linux-arm64.tar.gz"), 31000000},
    {QStringLiteral("circuit-master-0.9.0-windows-x64-setup.exe"), 38000000},
    {QStringLiteral("circuit-master-0.9.0-windows-x64.zip"), 42000000},
    {QStringLiteral("circuit-master-0.9.0-macos-arm64.dmg"), 52000000},
    {QStringLiteral("circuit-master-0.9.0-macos-x64.dmg"), 56000000},
  };
  for(const auto & entry : assets) {
    ReleaseAsset asset;
    asset.name = entry.first;
    asset.url = release.pageUrl.toString() + QLatin1Char('/') + entry.first;
    asset.size = entry.second;
    release.assets.append(asset);
  }
  return release;
}

bool shotUpdateDialog(const QString & out, bool portable)
{
  if(portable)
    qputenv("CSM_INSTALL_KIND", "portable");
  else
    qputenv("CSM_INSTALL_KIND", "system");
  // Release 信息（版本、日期、更新日志）全部固定，改 CHANGELOG.md 不会让这两张图跟着变
  UpdateDialog dialog(docsRelease());
  qunsetenv("CSM_INSTALL_KIND");

  // 「当前版本」那行取自编译期版本号，发版时会变；文档截图里也固定成同一个值。
  const QString appVersion = QString::fromLatin1(CSM_VERSION_NUMBER);
  const QString currentLine =
    CSM_TR("Current version v%1. The download is your call; the application never replaces itself.")
      .arg(appVersion);
  for(QLabel * label : dialog.findChildren<QLabel *>()) {
    if(label->text() == currentLine) {
      label->setText(
        CSM_TR("Current version v%1. The download is your call; the application never replaces itself.")
          .arg(QStringLiteral("0.8.4")));
      break;
    }
  }

  dialog.show();
  wait(300);
  return saveImage(dialog.grab().toImage(), out);
}

// ---------------------------------------------------------------- 分派

bool renderShot(const QString & shot, const QString & out)
{
  if(shot == QLatin1String("main"))
    return shotMain(out);
  if(shot == QLatin1String("properties"))
    return shotProperties(out);
  if(shot == QLatin1String("opamp"))
    return shotExampleWindow(out, QStringLiteral("06_opamp_inverting.csm"));
  if(shot == QLatin1String("ac_dc_supply"))
    return shotExampleWindow(out, QStringLiteral("08_ac_dc_supply.csm"));

  if(shot == QLatin1String("transient_rc"))
    return shotWaveformStatic(out, QStringLiteral("01_rc_charge.csm"));
  if(shot == QLatin1String("ac_lowpass"))
    return shotWaveformStatic(out, QStringLiteral("05_rc_lowpass.csm"));
  if(shot == QLatin1String("transient_diode"))
    return shotWaveformStatic(out, QStringLiteral("03_diode_rectifier.csm"));
  if(shot == QLatin1String("transient_opamp"))
    return shotWaveformStatic(out, QStringLiteral("06_opamp_inverting.csm"));
  if(shot == QLatin1String("static_plot_dc"))
    return shotStaticPlotDc(out);
  if(shot == QLatin1String("scope"))
    return shotWaveformLive(out, QStringLiteral("01_rc_charge.csm"),
                             QStringLiteral("1 ms/div"));
  if(shot == QLatin1String("monitor"))
    return shotWaveformLive(out, QStringLiteral("01_rc_charge.csm"),
                             QStringLiteral("500 µs/div"));

  if(shot == QLatin1String("capacitor_polarity"))
    return shotCapacitorPolarity(out);
  if(shot == QLatin1String("ground_kinds"))
    return shotGroundKinds(out);
  if(shot == QLatin1String("gnd_rotation"))
    return shotGndRotation(out);
  if(shot == QLatin1String("transformer"))
    return shotTransformer(out);
  if(shot == QLatin1String("transformer_kinds"))
    return shotTransformerKinds(out);
  if(shot == QLatin1String("transformer_polarity"))
    return shotTransformerPolarity(out);
  if(shot == QLatin1String("transformer_rotation"))
    return shotTransformerRotation(out);
  if(shot == QLatin1String("transformer_three_windings"))
    return shotTransformerThreeWindings(out);
  if(shot == QLatin1String("ob2362"))
    return shotOb2362(out);
  if(shot == QLatin1String("tl431"))
    return shotTl431(out);
  if(shot == QLatin1String("cap_explosion_frames"))
    return shotCapExplosionFrames(out);

  if(shot == QLatin1String("junction"))
    return shotJunction(out);
  if(shot == QLatin1String("tl431_example"))
    return shotTl431Example(out);
  if(shot == QLatin1String("optocoupler"))
    return shotOptocoupler(out);
  if(shot == QLatin1String("wire_orthogonal"))
    return shotWireOrthogonal(out);
  if(shot == QLatin1String("cap_explosion"))
    return shotCapExplosion(out);

  if(shot == QLatin1String("led_on"))
    return shotLedOn(out);
  if(shot == QLatin1String("transistors"))
    return shotTransistors(out);

  if(shot == QLatin1String("update_dialog"))
    return shotUpdateDialog(out, false);
  if(shot == QLatin1String("update_dialog_portable"))
    return shotUpdateDialog(out, true);

  return false;
}

} // namespace

int main(int argc, char ** argv)
{
  // 文档截图在后台生成，不弹可见窗口，也不做联网的更新检查。
  if(qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
    qputenv("QT_QPA_PLATFORM", "offscreen");
  if(qEnvironmentVariableIsEmpty("CSM_NO_UPDATE_CHECK"))
    qputenv("CSM_NO_UPDATE_CHECK", "1");

  QApplication app(argc, argv);
  QApplication::setApplicationName(QStringLiteral("Circuit Master"));
  QApplication::setOrganizationName(QStringLiteral("CircuitMaster"));

  if(argc == 2 && (QString::fromLocal8Bit(argv[1]) == QLatin1String("--help")
                   || QString::fromLocal8Bit(argv[1]) == QLatin1String("-h"))) {
    usage();
    return 0;
  }
  if(argc != 3) {
    usage();
    return 2;
  }

  const QString shot = QString::fromLocal8Bit(argv[1]);
  const QString output = QString::fromLocal8Bit(argv[2]);
  bool known = false;
  for(const char * name : kShots) {
    if(shot == QLatin1String(name)) {
      known = true;
      break;
    }
  }
  if(!known) {
    QTextStream(stderr) << "Unknown shot: " << shot << '\n';
    usage();
    return 2;
  }

  // 不碰用户自己的主题 / 语言设置：把 QSettings 指向临时目录。
  QTemporaryDir settingsDir;
  if(!settingsDir.isValid()) {
    QTextStream(stderr) << "Could not create a temporary settings directory\n";
    return 1;
  }
  QSettings::setDefaultFormat(QSettings::IniFormat);
  QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir.path());

  // 文档截图固定用中文界面、浅色主题，不受本机语言 / 主题设置影响。
  csm::saveLanguage(csm::Language::SimplifiedChinese);
  csm::installQtTranslations(&app);
  QApplication::setStyle(csm::Theme::appStyle());
  csm::Theme::save(csm::Theme::Mode::Light);
  csm::Theme::apply(app);
  csm::Grid::load();

  QFont font = app.font();
  font.setPointSizeF(10.0);
  app.setFont(font);

  if(!renderShot(shot, output)) {
    QTextStream(stderr) << "Could not render shot: " << shot << '\n';
    return 1;
  }
  return 0;
}
'''


def write_cpp_source(path: Path, *, force: bool = False) -> bool:
    """把内嵌的 C++ 源码写到 path；内容没变时不动它，避免每次重编译。"""
    path.parent.mkdir(parents=True, exist_ok=True)
    if not force and path.is_file():
        try:
            if path.read_text(encoding="utf-8") == DOC_SCREENSHOTS_CPP:
                return False
        except UnicodeDecodeError:
            pass
    path.write_text(DOC_SCREENSHOTS_CPP, encoding="utf-8")
    return True


def run(command: list[str], *, env: dict[str, str] | None = None) -> None:
    print("+", " ".join(command), flush=True)
    subprocess.run(command, check=True, env=env)


def find_helper(build_dir: Path) -> Path:
    exe = "doc_screenshots.exe" if os.name == "nt" else "doc_screenshots"
    candidates = [
        build_dir / exe,
        build_dir / "Release" / exe,
        build_dir / "RelWithDebInfo" / exe,
        build_dir / "Debug" / exe,
        build_dir / "MinSizeRel" / exe,
    ]
    for candidate in candidates:
        if candidate.is_file():
            return candidate
    raise SystemExit(
        f"找不到 {exe}：先执行 cmake -S . -B {build_dir} && cmake --build {build_dir} --target doc_screenshots"
    )


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Regenerate the README screenshots in docs/screenshots."
    )
    parser.add_argument(
        "--build-dir",
        type=Path,
        default=ROOT / "build",
        help="CMake build directory (default: build)",
    )
    parser.add_argument(
        "--out-dir",
        type=Path,
        default=ROOT / "docs" / "screenshots",
        help="Output directory (default: docs/screenshots)",
    )
    parser.add_argument(
        "--only",
        metavar="SHOT[,SHOT...]",
        help="Only regenerate these shots (e.g. --only main,scope)",
    )
    parser.add_argument(
        "--no-build",
        action="store_true",
        help="Use the existing doc_screenshots binary without building it",
    )
    parser.add_argument(
        "--list",
        action="store_true",
        help="List the available shot names and exit",
    )
    parser.add_argument(
        "--emit-cpp",
        type=Path,
        metavar="PATH",
        help="（内部使用）只把生成器的 C++ 源码写到 PATH 后退出",
    )
    args = parser.parse_args()

    if args.emit_cpp:
        # CMake 的自定义命令用这个模式；即使内容相同也要更新输出文件的时间戳，
        # 否则 CMake 下次还会认为它比脚本旧，反复重新生成。
        write_cpp_source(args.emit_cpp, force=True)
        return 0

    names = [shot for shot, _ in SHOTS]
    if args.list:
        print("\n".join(names))
        return 0

    if args.only:
        selected = [name.strip() for name in args.only.split(",") if name.strip()]
        unknown = [name for name in selected if name not in names]
        if unknown:
            parser.error(f"unknown shot(s): {', '.join(unknown)}; choose from {', '.join(names)}")
        shots = [(shot, filename) for shot, filename in SHOTS if shot in selected]
    else:
        shots = SHOTS

    build_dir = args.build_dir.resolve()
    out_dir = args.out_dir.resolve()
    out_dir.mkdir(parents=True, exist_ok=True)

    if not args.no_build:
        # 生成器源码先落到构建目录；doc_screenshots 目标编译的就是这份
        cpp_path = build_dir / "doc_screenshots.cpp"
        if write_cpp_source(cpp_path):
            print(f"generated {cpp_path}", flush=True)
        cmake = os.environ.get("CMAKE_COMMAND", "cmake")
        if not (build_dir / "CMakeCache.txt").is_file():
            print(f"build directory has no CMake cache, configuring {build_dir} ...", flush=True)
            run([cmake, "-S", str(ROOT), "-B", str(build_dir), "-DCMAKE_BUILD_TYPE=Release"])
        # csm_translations 是 doc_screenshots 的依赖，会在构建工具时顺便生成 .qm。
        run([cmake, "--build", str(build_dir), "--target", "doc_screenshots", "--parallel"])

    helper = find_helper(build_dir)
    translations = build_dir / "translations"
    if not (translations / "circuit-master_zh_CN.qm").is_file():
        raise SystemExit(
            f"找不到中文翻译 {translations / 'circuit-master_zh_CN.qm'}："
            "请确认 Qt LinguistTools 可用，并构建 csm_translations 目标"
        )

    env = os.environ.copy()
    env["QT_QPA_PLATFORM"] = "offscreen"
    env["CSM_NO_UPDATE_CHECK"] = "1"
    env["QT_SCALE_FACTOR"] = "1"
    # 私有主题插件可能会影响 offscreen 下的控件样式，文档截图统一用 Qt 自带样式。
    env.pop("QT_QPA_PLATFORMTHEME", None)

    for shot, filename in shots:
        output = out_dir / filename
        run([str(helper), shot, str(output)], env=env)
        if not output.is_file() or output.stat().st_size == 0:
            raise SystemExit(f"截图没有生成: {output}")
        try:
            shown = output.relative_to(ROOT)
        except ValueError:
            shown = output
        print(f"updated {shown}", flush=True)

    print(f"done: {len(shots)} screenshot(s) in {out_dir}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
