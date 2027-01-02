#!/usr/bin/env bash
# Shapes (componente AutoLevel) - instalador directo desde GitHub Releases (sin .exe)
#
# Uso local:
#   ./install.sh
#   ./install.sh --tag v0.5.3
#   ./install.sh --dir "C:\Program Files\Common Files\VST3"
#   ./install.sh --dry-run
#
# Uso remoto (one-liner en Git Bash):
#   bash <(curl -fsSL --ssl-no-revoke https://raw.githubusercontent.com/x-aolivares/shapes-plugins/master/install.sh)
#
# Variables opcionales:
#   SHAPES_REPO          (default: x-aolivares/shapes-plugins; alias AUTOLEVEL_REPO)
#   AUTOLEVEL_VST3_DIR   (default: C:\Program Files\Common Files\VST3)
#   GH_TOKEN / GITHUB_TOKEN  (opcional, evita rate-limit de GitHub API)
set -euo pipefail

REPO="${SHAPES_REPO:-${AUTOLEVEL_REPO:-x-aolivares/shapes-plugins}}"
PLUGIN_NAME="AutoLevel.vst3"
ASSET_NAME="Shapes-AutoLevel-Windows-x64-VST3.zip"
DEFAULT_VST3_DIR='C:\Program Files\Common Files\VST3'
TARGET_DIR="${AUTOLEVEL_VST3_DIR:-$DEFAULT_VST3_DIR}"
TAG=""
DRY_RUN=0

# --- Colors (mismo estilo que Odin / Ares / Horus) --------------------------
if [ -t 1 ]; then
  C_GREEN=$'\033[0;32m'; C_YELLOW=$'\033[1;33m'; C_RED=$'\033[0;31m'
  C_CYAN=$'\033[0;36m'; C_RESET=$'\033[0m'
else
  C_GREEN=""; C_YELLOW=""; C_RED=""; C_CYAN=""; C_RESET=""
fi
info()    { printf '%s[shapes]%s %s\n' "$C_CYAN" "$C_RESET" "$*"; }
success() { printf '%s[ok]%s        %s\n' "$C_GREEN" "$C_RESET" "$*"; }
warn()    { printf '%s[warn]%s      %s\n' "$C_YELLOW" "$C_RESET" "$*" >&2; }
die()     { printf '%s[err]%s       %s\n' "$C_RED" "$C_RESET" "$*" >&2; exit 1; }

usage() {
  sed -n '2,16p' "$0"
}

while [ $# -gt 0 ]; do
  case "$1" in
    --tag)
      [ $# -ge 2 ] || die "--tag requiere una version (ej. v0.5.3)"
      TAG="$2"; shift 2 ;;
    --dir)
      [ $# -ge 2 ] || die "--dir requiere una ruta de destino"
      TARGET_DIR="$2"; shift 2 ;;
    --dry-run)
      DRY_RUN=1; shift ;;
    --help|-h)
      usage; exit 0 ;;
    *)
      die "Argumento no reconocido: $1 (usa --tag | --dir | --dry-run | --help)" ;;
  esac
done

# --- Platform check ---------------------------------------------------------
OS="$(uname -s 2>/dev/null || echo unknown)"
case "$OS" in
  MINGW*|MSYS*|CYGWIN*|Windows_NT) PLATFORM="windows" ;;
  *) die "Este script actualmente solo instala el paquete Windows ($ASSET_NAME). Detectado: $OS" ;;
esac

command -v curl >/dev/null 2>&1 || die "No se encontro curl."
command -v powershell.exe >/dev/null 2>&1 || die "No se encontro powershell.exe."

# --- Resolver release y URL del asset ---------------------------------------
if [ -n "$TAG" ]; then
  API_URL="https://api.github.com/repos/${REPO}/releases/tags/${TAG}"
  info "Consultando release ${TAG} en ${REPO}..."
else
  API_URL="https://api.github.com/repos/${REPO}/releases/latest"
  info "Consultando ultimo release en ${REPO}..."
fi

AUTH_ARGS=()
if [ -n "${GITHUB_TOKEN:-}" ]; then
  AUTH_ARGS=(-H "Authorization: Bearer ${GITHUB_TOKEN}")
elif [ -n "${GH_TOKEN:-}" ]; then
  AUTH_ARGS=(-H "Authorization: Bearer ${GH_TOKEN}")
fi

RELEASE_JSON="$(curl -fsSL --ssl-no-revoke "${AUTH_ARGS[@]}" -H "Accept: application/vnd.github+json" "$API_URL")" \
  || die "No se pudo consultar ${API_URL}. Verifica que el release exista y tenga conexion."

PARSED="$(printf '%s' "$RELEASE_JSON" | powershell.exe -NoProfile -Command '
  $raw = [Console]::In.ReadToEnd()
  $data = $raw | ConvertFrom-Json
  $tag = $data.tag_name
  $asset = $data.assets | Where-Object { $_.name -eq "'"$ASSET_NAME"'" } | Select-Object -First 1
  if ($asset) { Write-Output ($tag + "|" + $asset.browser_download_url) }
  else { Write-Output ($tag + "|") }
' | tr -d '\r')"

RELEASE_TAG="${PARSED%%|*}"
ASSET_URL="${PARSED#*|}"

[ -n "$RELEASE_TAG" ] || die "No se pudo determinar el tag del release."
[ -n "$ASSET_URL" ]   || die "El release ${RELEASE_TAG} no contiene ${ASSET_NAME}."

info "Release: ${RELEASE_TAG}"
info "Asset:   ${ASSET_NAME}"
info "Destino: ${TARGET_DIR}\\${PLUGIN_NAME}"

if [ "$DRY_RUN" -eq 1 ]; then
  success "Dry-run OK. URL: ${ASSET_URL}"
  exit 0
fi

# --- Aviso si Cubase esta abierto -------------------------------------------
if powershell.exe -NoProfile -Command "if (Get-Process -Name 'Cubase*' -ErrorAction SilentlyContinue) { exit 0 } else { exit 1 }" >/dev/null 2>&1; then
  warn "Cubase esta abierto. Si el DLL esta en uso no podra sobrescribirse; cierralo y vuelve a abrirlo despues de instalar."
fi

# --- Descargar y extraer en temporal ----------------------------------------
TMP_DIR="$(mktemp -d "${TMPDIR:-/tmp}/shapes-install.XXXXXX")"
cleanup() { rm -rf "$TMP_DIR"; }
trap cleanup EXIT

ZIP_PATH="${TMP_DIR}/${ASSET_NAME}"
EXTRACT_DIR="${TMP_DIR}/extract"
mkdir -p "$EXTRACT_DIR"

info "Descargando ${ASSET_NAME}..."
curl -fL --ssl-no-revoke --progress-bar "${AUTH_ARGS[@]}" -o "$ZIP_PATH" "$ASSET_URL" \
  || die "Fallo la descarga de ${ASSET_URL}"

ZIP_WIN="$(cygpath -w "$ZIP_PATH")"
EXTRACT_WIN="$(cygpath -w "$EXTRACT_DIR")"

info "Extrayendo paquete..."
powershell.exe -NoProfile -Command "Expand-Archive -LiteralPath '${ZIP_WIN}' -DestinationPath '${EXTRACT_WIN}' -Force" \
  || die "No se pudo extraer ${ASSET_NAME}."

SRC_PLUGIN_POSIX="$(find "$EXTRACT_DIR" -maxdepth 3 -type d -name "$PLUGIN_NAME" | head -n 1 || true)"
[ -n "$SRC_PLUGIN_POSIX" ] || die "No se encontro ${PLUGIN_NAME} dentro de ${ASSET_NAME}."

SRC_WIN="$(cygpath -w "$SRC_PLUGIN_POSIX")"
DST_ROOT_WIN="$(cygpath -w "$TARGET_DIR")"
DST_WIN="${DST_ROOT_WIN}\\${PLUGIN_NAME}"

# --- Copiar a destino (eleva via UAC solo si hace falta permiso admin) ------
COPY_SCRIPT="${TMP_DIR}/copy-vst3.ps1"
cat > "$COPY_SCRIPT" <<EOF
\$ErrorActionPreference = 'Stop'
if (-not (Test-Path -LiteralPath '${DST_ROOT_WIN}')) {
    New-Item -ItemType Directory -Force -Path '${DST_ROOT_WIN}' | Out-Null
}
if (Test-Path -LiteralPath '${DST_WIN}') {
    Remove-Item -LiteralPath '${DST_WIN}' -Recurse -Force
}
Copy-Item -LiteralPath '${SRC_WIN}' -Destination '${DST_ROOT_WIN}' -Recurse -Force
EOF
COPY_SCRIPT_WIN="$(cygpath -w "$COPY_SCRIPT")"

info "Instalando ${PLUGIN_NAME} en ${DST_WIN}..."
if powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$COPY_SCRIPT_WIN" >/dev/null 2>&1; then
  success "Instalado ${PLUGIN_NAME} (${RELEASE_TAG}) en ${DST_WIN}"
else
  info "Se requieren permisos de administrador; solicitando UAC..."
  powershell.exe -NoProfile -Command "
    \$p = Start-Process powershell.exe -ArgumentList '-NoProfile -ExecutionPolicy Bypass -File \"${COPY_SCRIPT_WIN}\"' -Verb RunAs -Wait -PassThru
    exit \$p.ExitCode
  " || die "No se pudo copiar ${PLUGIN_NAME} a ${DST_WIN}. Verifica que Cubase este cerrado."
  success "Instalado ${PLUGIN_NAME} (${RELEASE_TAG}) en ${DST_WIN}"
fi

# Verificacion minima
if [ -f "$(cygpath -u "$DST_WIN")/Contents/x86_64-win/AutoLevel.vst3" ]; then
  success "Verificado: binario x86_64-win/AutoLevel.vst3 presente."
else
  warn "Se copio el paquete, pero no se encontro Contents/x86_64-win/AutoLevel.vst3."
fi

info "Reinicia Cubase (o reescanea plugins) para cargar la nueva version."
