#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-only
# 図（*.puml）を svg/ へ描画する。usage: PLANTUML_JAR=... GRAPHVIZ_DOT=... bash render.sh
# 検証に使った版: PlantUML 1.2024.3（https://github.com/plantuml/plantuml/releases の plantuml-1.2024.3.jar）、Graphviz 2.44.1、Java 21。
# 日本語フォントは Meiryo で寸法を決める。SVG の font-family には代替を足す（閲覧側で Meiryo が無くても読めるように）。
set -euo pipefail
cd "$(dirname "$0")"
: "${PLANTUML_JAR:?set PLANTUML_JAR}"
: "${GRAPHVIZ_DOT:?set GRAPHVIZ_DOT}"
export GRAPHVIZ_DOT
for f in components boot-sequence loader-states memory-map boot-protocol key-sequence; do
  java -jar "$PLANTUML_JAR" -tsvg -o svg "$f.puml"
  sed -i "s/font-family=\"Meiryo\"/font-family=\"Meiryo, 'Yu Gothic', 'Hiragino Sans', 'Noto Sans CJK JP', sans-serif\"/g" "svg/$f.svg"
done
