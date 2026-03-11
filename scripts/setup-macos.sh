#!/usr/bin/env bash
set -e

echo "== LexOS setup (macOS) =="
echo "1) Instalar Homebrew si no existe"
echo "2) Instalar dependencias:"
echo "   brew install node rust"
echo "3) Instalar herramientas Xcode: xcode-select --install"
echo "4) En esta carpeta ejecutar:"
echo "   npm install"
echo "   npm run tauri:dev"
echo "Para crear .app/.dmg: npm run desktop:build:macos"
