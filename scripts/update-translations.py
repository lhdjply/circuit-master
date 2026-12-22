#!/usr/bin/env python3
"""从源码里抽取 CSM_TR("...") 的文案，更新 resources/translations 下的 .ts。

为什么不用 lupdate：lupdate 只认 tr() / QCoreApplication::translate() 这些固定
写法，认不出我们的 CSM_TR 宏（它没有对应的 -tr-function-alias 可用）。
这个脚本按同一条约定（CSM_TR("英文原文")）抽取，简单可预测。

用法：
    python3 scripts/update-translations.py          # 更新并写回
    python3 scripts/update-translations.py --check   # 只检查有没有漏翻

行为：
  * 已存在的条目保留原译文（按 source 文本匹配）
  * 新出现的条目加进去，译文留空（界面会退回英文）
  * 源码里已删掉的条目从 .ts 移除
  * 同时生成 circuit-master_en.ts 作为「源语言」对照表
"""

from __future__ import annotations

import json
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "src"
TS_DIR = ROOT / "resources" / "translations"
BUILTIN_LIBRARY_DIR = ROOT / "resources" / "libraries"
CONTEXT = "csm"

# CSM_TR("a") / CSM_TR("a" "b" "c") —— 相邻字面量在预处理阶段会拼成一个
CALL = re.compile(r"CSM_TR\(\s*((?:\"(?:[^\"\\]|\\.)*\"\s*)+)\)", re.S)
LITERAL = re.compile(r"\"((?:[^\"\\]|\\.)*)\"")


def unescape(text: str) -> str:
    out = []
    i = 0
    while i < len(text):
        ch = text[i]
        if ch == "\\" and i + 1 < len(text):
            nxt = text[i + 1]
            out.append({"n": "\n", "t": "\t", '"': '"', "\\": "\\", "'": "'"}.get(nxt, nxt))
            i += 2
            continue
        out.append(ch)
        i += 1
    return "".join(out)


def collect() -> dict[str, list[str]]:
    """返回 {英文原文: [出现位置, ...]}"""
    found: dict[str, list[str]] = {}
    for path in sorted(list(SRC.rglob("*.cpp")) + list(SRC.rglob("*.h"))):
        text = path.read_text(encoding="utf-8")
        for match in CALL.finditer(text):
            parts = [unescape(p) for p in LITERAL.findall(match.group(1))]
            if not parts:
                continue
            source = "".join(parts)
            found.setdefault(source, []).append(str(path.relative_to(ROOT)))
    # 内置元件库已经迁到「一个元件一个 JSON」，名称和分类也要纳入翻译抽取。
    if BUILTIN_LIBRARY_DIR.exists():
        for path in sorted(BUILTIN_LIBRARY_DIR.glob("*.csmmodel")):
            data = json.loads(path.read_text(encoding="utf-8"))
            for key in ("name", "category"):
                source = data.get(key)
                if isinstance(source, str) and source:
                    found.setdefault(source, []).append(str(path.relative_to(ROOT)))
            for field in data.get("fields", []):
                if not isinstance(field, dict) or field.get("translate") is False:
                    continue
                for key in ("label", "placeholder", "text", "tooltip"):
                    if key == "placeholder" and field.get("translatePlaceholder") is False:
                        continue
                    source = field.get(key)
                    if isinstance(source, str) and source:
                        found.setdefault(source, []).append(str(path.relative_to(ROOT)))
                for option in field.get("options", []):
                    if not isinstance(option, dict) or option.get("translate") is False:
                        continue
                    source = option.get("label")
                    if isinstance(source, str) and source:
                        found.setdefault(source, []).append(str(path.relative_to(ROOT)))
    return found


def load_ts(path: Path) -> tuple[dict[str, str], str]:
    """读出现有 .ts：{source: translation} 与 language 属性"""
    if not path.exists():
        return {}, "zh_CN"
    tree = ET.parse(path)
    root = tree.getroot()
    messages: dict[str, str] = {}
    for ctx in root.findall("context"):
        for msg in ctx.findall("message"):
            src = msg.findtext("source") or ""
            tr = msg.find("translation")
            messages[src] = (tr.text or "") if tr is not None else ""
    return messages, root.get("language", "zh_CN")


def write_ts(path: Path, language: str, messages: dict[str, str], header: str) -> None:
    # XML 注释里不许出现连续两个短横线，否则整份 .ts 解析不了
    header = header.replace("--", "－").replace("－?-", "－") if False else header
    lines = [header.rstrip(), f'<TS version="2.1" language="{language}" sourcelanguage="en">',
             "<context>", f"    <name>{CONTEXT}</name>"]
    for source in sorted(messages):
        translation = messages[source]
        lines.append("    <message>")
        lines.append(f"        <source>{escape(source)}</source>")
        lines.append(f"        <translation>{escape(translation)}</translation>")
        lines.append("    </message>")
    lines += ["</context>", "</TS>", ""]
    path.write_text("\n".join(lines), encoding="utf-8")


def escape(text: str) -> str:
    return (text.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;"))


HEADER = """<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<!--
  {name} 翻译表。源码里的文案是英文（CSM_TR("Open File")），这里是 {name} 的译文。

  改完不用手动编译：构建时 lrelease 会把它编成 .qm 嵌进资源。
  源码里新增文案后跑一次：
      python3 scripts/update-translations.py
  （或构建 update_translations 目标）
  新条目会以空译文加入，界面在这些地方退回英文。
-->"""

EN_HEADER = """<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<!--
  英文对照表。英文就是源码里的原文，所以译文与原文相同 ——
  这个文件主要用于：核对有没有漏抽的文案、给其他语言做参照。

  与其他语言的 .ts 一样由 scripts/update-translations.py 生成。
-->"""


LANGUAGE_NAMES = {
    "zh_CN": "简体中文",
    "zh_TW": "繁體中文",
    "ja": "日本語",
    "ko": "한국어",
    "de": "Deutsch",
    "fr": "Français",
    "es": "Español",
    "ru": "Русский",
    "it": "Italiano",
    "pt_BR": "Português (Brasil)",
}


def targets() -> list[tuple[Path, str]]:
    """要维护的翻译表：circuit-master_<code>.ts，英文（源语言）除外"""
    out = []
    for path in sorted(TS_DIR.glob("circuit-master_*.ts")):
        code = path.stem.split("_", 1)[1]
        if code == "en":
            continue
        out.append((path, code))
    return out


def main() -> int:
    TS_DIR.mkdir(parents=True, exist_ok=True)
    found = collect()

    if "--check" in sys.argv:
        # 顺带核对两份 CHANGELOG 的版本小节是否对齐
        def headings(path: Path) -> list[str]:
            text = path.read_text(encoding="utf-8") if path.exists() else ""
            # 只比版本小节；「未发布 / Unreleased」各自用母语写，不参与比较
            return [line.split("]")[0] + "]" for line in text.splitlines()
                    if line.startswith("## [v")]

        zh_heads = headings(ROOT / "CHANGELOG.md")
        en_heads = headings(ROOT / "CHANGELOG.en.md")
        if zh_heads != en_heads:
            print("CHANGELOG.md 与 CHANGELOG.en.md 的版本小节不一致：")
            print("  中文：", zh_heads)
            print("  英文：", en_heads)
            return 1

        failed = False
        # 桌面入口也带各语言的名称 / 说明，新增语言时容易漏，一起核对
        desktop = ROOT / "resources" / "linux" / "circuit-master.desktop.in"
        if desktop.exists():
            # 按行取键名再比对：直接找子串的话，GenericName[de] 里也含 Name[de]
            keys = {line.split("=", 1)[0].strip()
                    for line in desktop.read_text(encoding="utf-8").splitlines()
                    if "=" in line}
            for key in ("Name", "GenericName", "Comment", "Keywords"):
                for code in LANGUAGE_NAMES:
                    if f"{key}[{code}]" not in keys:
                        print(f"桌面入口缺少 {key}[{code}]（{LANGUAGE_NAMES[code]}）")
                        failed = True

        # macOS 的显示名与 Windows 安装器的程序名也要跟着语言走，缺了同样算失败
        # （两个平台只在各自的 CI 上构建，本地不容易发现漏项）
        iss_names = {
            "zh_CN": "chinese", "zh_TW": "chinesetraditional", "ja": "japanese",
            "ko": "korean", "de": "german", "fr": "french", "es": "spanish",
            "ru": "russian", "it": "italian", "pt_BR": "brazilianportuguese",
        }
        iss = ROOT / "resources" / "win" / "circuit-master.iss"
        iss_text = iss.read_text(encoding="utf-8") if iss.exists() else ""
        # 两份中文语言包随仓库分发，Inno 官方不带；少了 ISCC 会读不到文件
        for isl in ("ChineseSimplified.isl", "ChineseTraditional.isl"):
            if not (ROOT / "resources" / "win" / isl).exists():
                print(f"Windows 安装器缺少语言包 {isl}")
                failed = True
        for code, name in LANGUAGE_NAMES.items():
            lproj = ROOT / "resources" / "mac" / f"{code}.lproj" / "InfoPlist.strings"
            if not lproj.exists():
                print(f"macOS 缺少 {code}.lproj/InfoPlist.strings（{name}）")
                failed = True
            iss_lang = iss_names.get(code)
            if iss_lang and iss.exists() and f"{iss_lang}.MyAppName=" not in iss_text:
                print(f"Windows 安装器缺少 {iss_lang}.MyAppName（{name}）")
                failed = True

        # 安装器里的 {#X} 是 ISPP 预处理标识符，必须由 #define 或 /D 传入。
        # 把 [CustomMessages] 里的名字当成 ISPP 变量引用会直接编译失败，
        # 而 ISCC 只有 Windows 上有，本地不容易发现。
        if iss_text:
            # [CustomMessages] 的语言前缀必须写在前面（english.MyAppName），
            # 写成 MyAppName.english 的话 Inno 会把 MyAppName 当语言名报错
            for line in iss_text.splitlines():
                bad = re.match(r"^(My\w+)\.(\w+)=", line.strip())
                if bad:
                    print(f"Windows 安装器的自定义消息前缀写反了：{line.strip()}"
                          f"（应为 {bad.group(2)}.{bad.group(1)}=）")
                    failed = True
            declared = set(re.findall(r"^\s*#define\s+(\w+)", iss_text, re.M))
            declared |= set(re.findall(r"^\s*#ifndef\s+(\w+)", iss_text, re.M))
            used = set(re.findall(r"\{#\s*(\w+)", iss_text))
            used |= set(re.findall(r"\{#StringChange\(\s*(\w+)", iss_text))
            used.discard("StringChange")          # ISPP 内置函数
            for ident in sorted(used - declared):
                print(f"Windows 安装器用了未定义的 ISPP 标识符 {ident}")
                failed = True

        for path, code in targets():
            existing, _ = load_ts(path)
            kept = {src: existing[src] for src in found if src in existing}
            added = [src for src in found if src not in existing]
            untranslated = [src for src in kept if not kept[src].strip()]
            name = LANGUAGE_NAMES.get(code, code)
            print(f"{name}（{code}）：已译 {len(kept) - len(untranslated)}，"
                  f"未译 {len(untranslated)}，源码里有但表里没有 {len(added)}")
            if added or untranslated:
                failed = True
        return 1 if failed else 0

    for path, code in targets():
        existing, _ = load_ts(path)
        kept = {src: existing[src] for src in found if src in existing}
        added = [src for src in found if src not in existing]
        dropped = [src for src in existing if src not in found]
        messages = {src: kept.get(src, "") for src in found}
        name = LANGUAGE_NAMES.get(code, code)
        write_ts(path, code, messages, HEADER.format(name=name))
        print(f"{name}（{code}）：文案 {len(found)} 条，"
              f"保留 {len(messages) - len(added)} 条，新增 {len(added)} 条，"
              f"移除 {len(dropped)} 条")

    # 英文对照表：源语言，译文即原文
    write_ts(TS_DIR / "circuit-master_en.ts", "en", {src: src for src in found}, EN_HEADER)
    print(f"英文对照表：{len(found)} 条")
    return 0


if __name__ == "__main__":
    sys.exit(main())
