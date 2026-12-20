#!/bin/sh
# SPDX-License-Identifier: MIT
# make clean と make distclean の削除。出力先の指定の誤りで、リポジトリやホームを消さないようにする。
# usage: guarded_rm.sh <リポジトリ> <出力先の数> <出力先...> <消すもの...>
# 出力先のどれかが、空か、リポジトリかホームと同じ、またはそれを含む場所(/ も)なら、何も消さずに止まる。
# シンボリックリンクをたどった実際の場所で比べる。
# 出力先が - か ~ で始まるときも止まる(rm のオプションや、シェルが展開していないホームと紛れるため)。
set -u
stop() { echo "消さずに止める: $1" >&2; exit 1; }
[ $# -ge 4 ] && [ -n "$1" ] || stop "引数が足りない"
top=$(realpath -m -- "$1") || stop "場所を調べられない: $1"
home=$(realpath -m -- "${HOME:-/}") || stop "場所を調べられない: ${HOME:-}"
count=$2
shift 2
while [ "$count" -gt 0 ]; do
    case "$1" in
        "") stop "出力先(O か LX)が空" ;;
        -* | "~"*) stop "出力先 $1 は使えない。絶対パスで指定してください" ;;
    esac
    dir=$(realpath -m -- "$1") || stop "場所を調べられない: $1"
    for keep in "$top" "$home"; do
        case "$keep/" in
            "${dir%/}"/*) stop "出力先 $1 は $keep と同じか、それを含む。専用のフォルダを指定してください" ;;
        esac
    done
    shift
    count=$((count - 1))
done
[ $# -ge 1 ] || stop "消すものの指定が無い"
exec rm -rf -- "$@"
