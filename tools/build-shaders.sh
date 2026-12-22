#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-or-later
# Builds src/app/shaders/*.qsb for OpenGL, Direct3D, Metal and Vulkan. The results are kept in the
# repository so that building the application needs no Qt Shader Tools. Fedora: qt6-qtshadertools.
set -euo pipefail
cd "$(dirname "$0")/../src/app/shaders"
qsb=$(command -v qsb-qt6 || command -v qsb || echo /usr/lib64/qt6/bin/qsb)
for shader in *.frag; do
    "$qsb" --glsl "100 es,120,150" --hlsl 50 --msl 12 -o "$shader.qsb" "$shader"
done
