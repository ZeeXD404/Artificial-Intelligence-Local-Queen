#!/usr/bin/env bash
set -euo pipefail

# Portable build helper for SplitBrain (LIVEBR10)
# Usage:
#   ./engine/build_mobile.sh scalar    # Portable Linux/desktop scalar build (no AVX2 required)
#   ./engine/build_mobile.sh android   # Requires ANDROID_NDK_HOME (arm64-v8a + ARM NEON)
#   ./engine/build_mobile.sh wasm      # Requires Emscripten SDK (emcmake / em++)

TARGET="${1:-scalar}"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
OUT_DIR="${ROOT_DIR}/build/${TARGET}"

case "${TARGET}" in
  scalar)
    mkdir -p "${OUT_DIR}"
    if command -v cmake >/dev/null 2>&1; then
      cmake -S "${SCRIPT_DIR}" -B "${OUT_DIR}" -DSPLITBRAIN_FORCE_SCALAR=ON
      cmake --build "${OUT_DIR}" --config Release
    else
      g++ -O3 -mno-avx2 -fopenmp -pthread -std=c++17 "${SCRIPT_DIR}/splitbrain.cpp" -o "${OUT_DIR}/splitbrain"
    fi
    echo "Built portable scalar binary at ${OUT_DIR}/splitbrain"
    ;;
  android)
    if [[ -z "${ANDROID_NDK_HOME:-}" ]]; then
      echo "ERROR: ANDROID_NDK_HOME is not set. Install Android NDK and export ANDROID_NDK_HOME." >&2
      exit 1
    fi
    TOOLCHAIN="${ANDROID_NDK_HOME}/build/cmake/android.toolchain.cmake"
    if [[ ! -f "${TOOLCHAIN}" ]]; then
      echo "ERROR: Missing CMake toolchain file at ${TOOLCHAIN}" >&2
      exit 1
    fi
    mkdir -p "${OUT_DIR}"
    cmake -S "${SCRIPT_DIR}" -B "${OUT_DIR}" \
      -DCMAKE_TOOLCHAIN_FILE="${TOOLCHAIN}" \
      -DANDROID_ABI=arm64-v8a \
      -DANDROID_PLATFORM=android-24 \
      -DSPLITBRAIN_ENABLE_OPENMP=ON
    cmake --build "${OUT_DIR}" --config Release
    echo "Built Android arm64-v8a NEON binary at ${OUT_DIR}/splitbrain"
    ;;
  wasm)
    if ! command -v emcmake >/dev/null 2>&1; then
      echo "ERROR: emcmake not found. Activate Emscripten SDK (emsdk_env.sh) first." >&2
      exit 1
    fi
    mkdir -p "${OUT_DIR}"
    emcmake cmake -S "${SCRIPT_DIR}" -B "${OUT_DIR}" \
      -DSPLITBRAIN_ENABLE_WASM=ON \
      -DSPLITBRAIN_ENABLE_OPENMP=OFF
    cmake --build "${OUT_DIR}" --config Release
    echo "Built WebAssembly artifacts in ${OUT_DIR}"
    ;;
  *)
    echo "Usage: $0 {scalar|android|wasm}" >&2
    exit 1
    ;;
esac
