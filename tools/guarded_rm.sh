#!/bin/sh
# SPDX-License-Identifier: MIT
# make clean と make distclean の削除。出力先の指定の誤りで、リポジトリやホームを消さないようにする。
# usage: guarded_rm.sh <リポジトリ> <出力先...> -- <消すもの...>
# 出力先のどれかが、空か、リポジトリかホームと同じ、またはそれを含む場所(/ も)なら、何も消さずに止まる。
# シンボリックリンクをたどった実際の場所で比べる。
set -u
stop() { echo "消さずに止める: $1" >&2; exit 1; }
[ $# -ge 1 ] && [ -n "$1" ] || stop "リポジトリの指定が無い"
top=$(realpath -m -- "$1") || stop "場所を調べられない: $1"
home=$(realpath -m -- "${HOME:-/}") || stop "場所を調べられない: ${HOME:-}"
shift
while [ $# -gt 0 ] && [ "$1" != "--" ]; do
    [ -n "$1" ] || stop "出力先(O か LX)が空"
    dir=$(realpath -m -- "$1") || stop "場所を調べられない: $1"
    for keep in "$top" "$home"; do
        case "$keep/" in
            "${dir%/}"/*) stop "出力先 $1 は $keep と同じか、それを含む。専用のフォルダを指定してください" ;;
        esac
    done
    shift
done
[ $# -ge 2 ] || stop "消すものの指定が無い"
shift
exec rm -rf -- "$@"
