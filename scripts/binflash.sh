#!/usr/bin/env bash
set -e

# -----------------------------
# Resolve project root
# scripts/flash.sh → project root
# -----------------------------
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

# -----------------------------
# Usage check
# -----------------------------
if [ "$#" -ne 2 ]; then
    echo "Usage: $0 <elf_directory> <elf_filename>"
    echo "Example: $0 build bluepill_display.elf"
    exit 1
fi

ELF_DIR_REL="$1"
ELF_NAME="$2"

ELF_DIR="${PROJECT_ROOT}/${ELF_DIR_REL}"
ELF_PATH="${ELF_DIR}/${ELF_NAME}"

BIN_NAME="${ELF_NAME%.elf}.bin"
BIN_PATH="${ELF_DIR}/${BIN_NAME}"

PORT="/dev/ttyUSB0"

# -----------------------------
# Sanity checks
# -----------------------------
if [ ! -f "${ELF_PATH}" ]; then
    echo "Error: ELF file not found:"
    echo "  ${ELF_PATH}"
    exit 1
fi

command -v arm-none-eabi-objcopy >/dev/null 2>&1 || {
    echo "Error: arm-none-eabi-objcopy not found in PATH"
    exit 1
}

command -v stm32flash >/dev/null 2>&1 || {
    echo "Error: stm32flash not found in PATH"
    exit 1
}

# -----------------------------
# ELF → BIN
# -----------------------------
echo "Converting ELF → BIN"
arm-none-eabi-objcopy -O binary "${ELF_PATH}" "${BIN_PATH}"

# -----------------------------
# Flash
# -----------------------------
echo "Flashing ${BIN_PATH} via ${PORT}"
stm32flash -w "${BIN_PATH}" -v "${PORT}"

echo "Flash complete."
