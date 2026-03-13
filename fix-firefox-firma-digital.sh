#!/bin/bash
###############################################################################
# fix-firefox-firma-digital.sh
#
# Script para corregir problemas de firma digital en Linux:
#   A) Verificar si Firefox Snap fue removido y el .deb instalado
#   B) Si Snap sigue, removerlo e instalar Firefox .deb de Mozilla
#   C) Migrar perfil de Snap a ~/.mozilla/firefox/
#   D) Verificar que /usr/lib/libeToken.so sea accesible
#   E) Verificar que proXSign esté corriendo en puerto 14972
#
# Token: Gemalto eToken 5110+ FIPS
# Certificado: CN=CARUGATI Sergio Damian, CUIL 24320116054
#
# Uso: sudo bash fix-firefox-firma-digital.sh
###############################################################################

set -euo pipefail

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

REAL_USER="${SUDO_USER:-$USER}"
REAL_HOME=$(eval echo "~$REAL_USER")

ok()   { echo -e "${GREEN}[OK]${NC} $1"; }
warn() { echo -e "${YELLOW}[WARN]${NC} $1"; }
fail() { echo -e "${RED}[FAIL]${NC} $1"; }
info() { echo -e "${BLUE}[INFO]${NC} $1"; }

SNAP_PROFILE_DIR="$REAL_HOME/snap/firefox/common/.mozilla/firefox"
SNAP_PROFILE_NAME="nsuqgiw0.default"
DEB_PROFILE_DIR="$REAL_HOME/.mozilla/firefox"
ETOKEN_LIB="/usr/lib/libeToken.so"
PROXSIGN_APPIMAGE="$REAL_HOME/Escritorio/SETCCE_proXSign-x86_64.AppImage"
PROXSIGN_PORT=14972

echo ""
echo "============================================================"
echo "  Fix Firefox + Firma Digital (Linux)"
echo "  $(date)"
echo "============================================================"
echo ""

###############################################################################
# A) Verificar estado de Firefox (Snap vs .deb)
###############################################################################
echo "============================================================"
echo "  PASO A: Verificar estado de Firefox"
echo "============================================================"

FIREFOX_IS_SNAP=false
FIREFOX_IS_DEB=false
FIREFOX_INSTALLED=false

if command -v snap &>/dev/null && snap list firefox &>/dev/null; then
    FIREFOX_IS_SNAP=true
    SNAP_VER=$(snap list firefox 2>/dev/null | awk '/firefox/{print $2}')
    warn "Firefox Snap DETECTADO (versión: $SNAP_VER)"
    warn "El Snap causa errores 'unshare(CLONE_NEWPID): EPERM' y problemas Wayland Proxy"
else
    ok "Firefox Snap NO está instalado"
fi

if dpkg -l firefox 2>/dev/null | grep -q "^ii"; then
    FIREFOX_IS_DEB=true
    DEB_VER=$(dpkg -l firefox 2>/dev/null | awk '/^ii.*firefox/{print $3}')
    ok "Firefox .deb instalado (versión: $DEB_VER)"
elif dpkg -l firefox-esr 2>/dev/null | grep -q "^ii"; then
    FIREFOX_IS_DEB=true
    ok "Firefox ESR .deb instalado"
fi

if command -v firefox &>/dev/null; then
    FIREFOX_INSTALLED=true
    FIREFOX_PATH=$(which firefox)
    info "Firefox binario en: $FIREFOX_PATH"
    # Verificar si el binario es del snap
    if [[ "$FIREFOX_PATH" == *"snap"* ]]; then
        FIREFOX_IS_SNAP=true
        warn "El binario de Firefox apunta al Snap"
    fi
fi

###############################################################################
# B) Remover Snap e instalar .deb de Mozilla si es necesario
###############################################################################
echo ""
echo "============================================================"
echo "  PASO B: Remover Snap / Instalar .deb de Mozilla"
echo "============================================================"

if $FIREFOX_IS_SNAP; then
    info "Removiendo Firefox Snap..."

    # Cerrar Firefox si está corriendo
    if pgrep -x firefox &>/dev/null; then
        warn "Cerrando Firefox..."
        pkill -x firefox 2>/dev/null || true
        sleep 2
    fi

    # Remover Firefox Snap
    snap remove firefox 2>/dev/null && ok "Firefox Snap removido" || warn "No se pudo remover Snap (puede que no esté instalado como snap)"

    # Prevenir que Ubuntu reinstale el Snap
    info "Creando pin para prevenir reinstalación del Snap..."
    cat > /etc/apt/preferences.d/firefox-no-snap <<'PINEOF'
Package: firefox*
Pin: release o=Ubuntu*
Pin-Priority: -1

Package: firefox*
Pin: release o=LP-PPA-mozillateam
Pin-Priority: 1001
PINEOF
    ok "Pin creado para bloquear Firefox Snap"
fi

if ! $FIREFOX_IS_DEB || $FIREFOX_IS_SNAP; then
    info "Instalando Firefox .deb desde PPA de Mozilla..."

    # Agregar PPA de Mozilla Team
    if ! grep -r "mozillateam" /etc/apt/sources.list.d/ &>/dev/null; then
        add-apt-repository -y ppa:mozillateam/ppa 2>/dev/null || {
            warn "No se pudo agregar PPA. Intentando método alternativo..."
            # Método alternativo: repositorio oficial de Mozilla
            install -d -m 0755 /etc/apt/keyrings 2>/dev/null || true
            wget -q "https://packages.mozilla.org/apt/repo-signing-key.gpg" \
                -O /etc/apt/keyrings/packages.mozilla.org.asc 2>/dev/null || true
            echo "deb [signed-by=/etc/apt/keyrings/packages.mozilla.org.asc] https://packages.mozilla.org/apt mozilla main" \
                > /etc/apt/sources.list.d/mozilla.list 2>/dev/null || true
            # Priorizar el repo de Mozilla
            cat > /etc/apt/preferences.d/mozilla <<'MOZPINEOF'
Package: firefox*
Pin: origin packages.mozilla.org
Pin-Priority: 1001
MOZPINEOF
        }
    fi

    apt-get update -qq 2>/dev/null
    apt-get install -y firefox 2>/dev/null && ok "Firefox .deb instalado correctamente" || fail "No se pudo instalar Firefox .deb"
else
    ok "Firefox .deb ya está instalado, no se requiere acción"
fi

# Verificar resultado
if command -v firefox &>/dev/null; then
    FF_VER=$(firefox --version 2>/dev/null || echo "desconocida")
    ok "Firefox disponible: $FF_VER"
    FF_BIN=$(which firefox)
    if [[ "$FF_BIN" != *"snap"* ]]; then
        ok "Firefox NO es Snap (binario: $FF_BIN)"
    else
        fail "Firefox TODAVÍA apunta a Snap. Verificá manualmente."
    fi
else
    fail "Firefox no encontrado después de la instalación"
fi

###############################################################################
# C) Migrar perfil de Snap a ~/.mozilla/firefox/
###############################################################################
echo ""
echo "============================================================"
echo "  PASO C: Migrar perfil Firefox de Snap a .deb"
echo "============================================================"

if [ -d "$SNAP_PROFILE_DIR/$SNAP_PROFILE_NAME" ]; then
    info "Perfil Snap encontrado: $SNAP_PROFILE_DIR/$SNAP_PROFILE_NAME"

    # Crear directorio destino
    mkdir -p "$DEB_PROFILE_DIR"

    if [ -d "$DEB_PROFILE_DIR/$SNAP_PROFILE_NAME" ]; then
        warn "Ya existe un perfil con el mismo nombre en destino."
        warn "Creando backup: ${SNAP_PROFILE_NAME}.bak"
        cp -a "$DEB_PROFILE_DIR/$SNAP_PROFILE_NAME" "$DEB_PROFILE_DIR/${SNAP_PROFILE_NAME}.bak.$(date +%s)" 2>/dev/null || true
    fi

    # Copiar perfil
    cp -a "$SNAP_PROFILE_DIR/$SNAP_PROFILE_NAME" "$DEB_PROFILE_DIR/$SNAP_PROFILE_NAME"
    ok "Perfil copiado a $DEB_PROFILE_DIR/$SNAP_PROFILE_NAME"

    # Crear/actualizar profiles.ini
    PROFILES_INI="$DEB_PROFILE_DIR/profiles.ini"
    if [ ! -f "$PROFILES_INI" ]; then
        cat > "$PROFILES_INI" <<PROFEOF
[Install4F96D1932A9F858E]
Default=$SNAP_PROFILE_NAME
Locked=1

[Profile0]
Name=default
IsRelative=1
Path=$SNAP_PROFILE_NAME
Default=1

[General]
StartWithLastProfile=1
Version=2
PROFEOF
        ok "profiles.ini creado"
    else
        # Verificar si el perfil ya está registrado
        if ! grep -q "$SNAP_PROFILE_NAME" "$PROFILES_INI"; then
            # Agregar perfil al ini existente
            PROFILE_COUNT=$(grep -c "^\[Profile" "$PROFILES_INI" 2>/dev/null || echo 0)
            cat >> "$PROFILES_INI" <<PROFEOF

[Profile${PROFILE_COUNT}]
Name=migrated-snap
IsRelative=1
Path=$SNAP_PROFILE_NAME
PROFEOF
            ok "Perfil agregado a profiles.ini existente"
        else
            ok "Perfil ya registrado en profiles.ini"
        fi
    fi

    # Copiar también installs.ini si existe
    if [ -f "$SNAP_PROFILE_DIR/installs.ini" ]; then
        cp -a "$SNAP_PROFILE_DIR/installs.ini" "$DEB_PROFILE_DIR/" 2>/dev/null || true
    fi

    # Ajustar permisos
    chown -R "$REAL_USER:$REAL_USER" "$DEB_PROFILE_DIR"
    ok "Permisos corregidos para $REAL_USER"

    # Verificar módulos PKCS#11 en el perfil migrado
    PKCS11_TXT="$DEB_PROFILE_DIR/$SNAP_PROFILE_NAME/pkcs11.txt"
    if [ -f "$PKCS11_TXT" ]; then
        info "Contenido actual de pkcs11.txt:"
        cat "$PKCS11_TXT"
        echo ""
    fi
else
    if [ -d "$DEB_PROFILE_DIR" ]; then
        ok "No se encontró perfil Snap. Perfil .deb ya existe en $DEB_PROFILE_DIR"
        ls -la "$DEB_PROFILE_DIR/" 2>/dev/null || true
    else
        warn "No se encontró perfil Snap en $SNAP_PROFILE_DIR/$SNAP_PROFILE_NAME"
        warn "Firefox creará un perfil nuevo al iniciar"
    fi
fi

###############################################################################
# D) Verificar /usr/lib/libeToken.so
###############################################################################
echo ""
echo "============================================================"
echo "  PASO D: Verificar libeToken.so (SafeNet/Gemalto)"
echo "============================================================"

ETOKEN_FOUND=false
ETOKEN_PATHS=(
    "/usr/lib/libeToken.so"
    "/usr/lib/x86_64-linux-gnu/libeToken.so"
    "/usr/lib64/libeToken.so"
    "/opt/safenet/lunaclient/lib/libeToken.so"
    "/usr/local/lib/libeToken.so"
)

for path in "${ETOKEN_PATHS[@]}"; do
    if [ -f "$path" ]; then
        ETOKEN_FOUND=true
        ok "libeToken.so encontrado: $path"
        ls -la "$path"
        file "$path" 2>/dev/null || true
        # Verificar dependencias
        info "Verificando dependencias de la biblioteca..."
        ldd "$path" 2>/dev/null | head -20 || true
        break
    fi
done

if ! $ETOKEN_FOUND; then
    fail "libeToken.so NO encontrado en rutas estándar"
    info "Buscando en todo el sistema..."
    FOUND_PATHS=$(find / -name "libeToken*" -o -name "libIDPrimePKCS11*" -o -name "libsafenetpkcs11*" 2>/dev/null || true)
    if [ -n "$FOUND_PATHS" ]; then
        warn "Se encontraron estas bibliotecas PKCS#11 relacionadas:"
        echo "$FOUND_PATHS"
        # Intentar crear symlink
        FIRST_FOUND=$(echo "$FOUND_PATHS" | head -1)
        if [ -f "$FIRST_FOUND" ]; then
            info "Creando symlink: $ETOKEN_LIB -> $FIRST_FOUND"
            ln -sf "$FIRST_FOUND" "$ETOKEN_LIB"
            ok "Symlink creado"
        fi
    else
        fail "No se encontró ninguna biblioteca PKCS#11 de SafeNet/Gemalto"
        warn "Verificá que el driver SAC (SafeNet Authentication Client) esté instalado"
        warn "Descargalo desde: https://supportportal.thalesgroup.com"
        info "Buscando paquetes instalados relacionados..."
        dpkg -l | grep -iE "safenet|etoken|gemalto|thales|pkcs11" 2>/dev/null || warn "No se encontraron paquetes SafeNet/Gemalto instalados"
    fi
fi

# Verificar si el token USB está conectado
echo ""
info "Verificando dispositivos USB (token Gemalto eToken 5110+ FIPS)..."
if command -v lsusb &>/dev/null; then
    GEMALTO_USB=$(lsusb 2>/dev/null | grep -iE "gemalto|safenet|0529:|thales" || true)
    if [ -n "$GEMALTO_USB" ]; then
        ok "Token USB detectado: $GEMALTO_USB"
    else
        warn "Token Gemalto/SafeNet NO detectado en USB. Verificá que esté conectado."
        info "Dispositivos USB disponibles:"
        lsusb 2>/dev/null || true
    fi
else
    warn "lsusb no disponible"
fi

# Verificar con pkcs11-tool si está disponible
if command -v pkcs11-tool &>/dev/null && $ETOKEN_FOUND; then
    info "Verificando token con pkcs11-tool..."
    pkcs11-tool --module "$ETOKEN_LIB" --list-slots 2>/dev/null && ok "Token accesible via PKCS#11" || warn "No se pudo listar slots del token"
fi

###############################################################################
# E) Verificar proXSign en puerto 14972
###############################################################################
echo ""
echo "============================================================"
echo "  PASO E: Verificar proXSign (AppImage en puerto $PROXSIGN_PORT)"
echo "============================================================"

PROXSIGN_RUNNING=false

# Verificar si proXSign está corriendo
if pgrep -f -i "proxsign" &>/dev/null; then
    PROXSIGN_RUNNING=true
    ok "proXSign está corriendo:"
    ps aux | grep -i "[p]roxsign" 2>/dev/null || true
else
    warn "proXSign NO está corriendo"
fi

# Verificar puerto 14972
PORT_OPEN=false
if command -v ss &>/dev/null; then
    if ss -tlnp 2>/dev/null | grep -q ":${PROXSIGN_PORT}"; then
        PORT_OPEN=true
        ok "Puerto $PROXSIGN_PORT está escuchando:"
        ss -tlnp 2>/dev/null | grep ":${PROXSIGN_PORT}" || true
    fi
elif command -v netstat &>/dev/null; then
    if netstat -tlnp 2>/dev/null | grep -q ":${PROXSIGN_PORT}"; then
        PORT_OPEN=true
        ok "Puerto $PROXSIGN_PORT está escuchando:"
        netstat -tlnp 2>/dev/null | grep ":${PROXSIGN_PORT}" || true
    fi
fi

if ! $PORT_OPEN; then
    warn "Puerto $PROXSIGN_PORT NO está escuchando"
fi

# Verificar AppImage
if [ -f "$PROXSIGN_APPIMAGE" ]; then
    ok "AppImage encontrado: $PROXSIGN_APPIMAGE"
    ls -la "$PROXSIGN_APPIMAGE"

    # Verificar que sea ejecutable
    if [ ! -x "$PROXSIGN_APPIMAGE" ]; then
        info "Marcando AppImage como ejecutable..."
        chmod +x "$PROXSIGN_APPIMAGE"
        ok "Permisos de ejecución agregados"
    fi

    # Si no está corriendo, intentar iniciarlo
    if ! $PROXSIGN_RUNNING; then
        info "Intentando iniciar proXSign..."
        # Ejecutar como el usuario real, no como root
        sudo -u "$REAL_USER" bash -c "nohup '$PROXSIGN_APPIMAGE' &>/dev/null &" 2>/dev/null || {
            warn "No se pudo iniciar con sudo -u. Intentando directamente..."
            su - "$REAL_USER" -c "nohup '$PROXSIGN_APPIMAGE' &>/dev/null &" 2>/dev/null || true
        }
        sleep 3

        # Verificar si inició
        if pgrep -f -i "proxsign" &>/dev/null; then
            ok "proXSign iniciado correctamente"
            PROXSIGN_RUNNING=true
        else
            fail "proXSign no se pudo iniciar automáticamente"
            warn "Inicialo manualmente: doble clic en $PROXSIGN_APPIMAGE o ejecutá:"
            warn "  $PROXSIGN_APPIMAGE &"
        fi
    fi
else
    # Buscar en otras ubicaciones
    FOUND_PROXSIGN=$(find "$REAL_HOME" -name "*proXSign*" -o -name "*proxsign*" 2>/dev/null | head -5)
    if [ -n "$FOUND_PROXSIGN" ]; then
        warn "AppImage no encontrado en $PROXSIGN_APPIMAGE"
        info "Se encontraron estos archivos proXSign:"
        echo "$FOUND_PROXSIGN"
    else
        fail "proXSign AppImage NO encontrado en $PROXSIGN_APPIMAGE ni en $REAL_HOME"
    fi
fi

# Test de conectividad a proXSign
if $PROXSIGN_RUNNING || $PORT_OPEN; then
    info "Testeando conectividad a proXSign..."
    if command -v curl &>/dev/null; then
        HTTP_CODE=$(curl -sk -o /dev/null -w "%{http_code}" "https://localhost:${PROXSIGN_PORT}" 2>/dev/null || echo "000")
        if [ "$HTTP_CODE" != "000" ]; then
            ok "proXSign responde en https://localhost:${PROXSIGN_PORT} (HTTP $HTTP_CODE)"
        else
            # Intentar HTTP sin SSL
            HTTP_CODE=$(curl -s -o /dev/null -w "%{http_code}" "http://localhost:${PROXSIGN_PORT}" 2>/dev/null || echo "000")
            if [ "$HTTP_CODE" != "000" ]; then
                ok "proXSign responde en http://localhost:${PROXSIGN_PORT} (HTTP $HTTP_CODE)"
            else
                warn "proXSign no responde en puerto $PROXSIGN_PORT"
            fi
        fi
    fi
fi

###############################################################################
# F) Verificar configuración PKCS#11 en el perfil Firefox migrado
###############################################################################
echo ""
echo "============================================================"
echo "  PASO F: Verificar configuración PKCS#11 en perfil Firefox"
echo "============================================================"

TARGET_PROFILE="$DEB_PROFILE_DIR/$SNAP_PROFILE_NAME"
if [ ! -d "$TARGET_PROFILE" ]; then
    # Buscar cualquier perfil existente
    TARGET_PROFILE=$(find "$DEB_PROFILE_DIR" -maxdepth 1 -name "*.default*" -type d 2>/dev/null | head -1)
fi

if [ -n "$TARGET_PROFILE" ] && [ -d "$TARGET_PROFILE" ]; then
    info "Perfil Firefox: $TARGET_PROFILE"

    # Verificar/actualizar pkcs11.txt
    PKCS11_FILE="$TARGET_PROFILE/pkcs11.txt"
    if [ -f "$PKCS11_FILE" ]; then
        info "pkcs11.txt encontrado:"
        cat "$PKCS11_FILE"

        # Verificar que apunte a la librería correcta
        if grep -q "/usr/lib/libeToken.so" "$PKCS11_FILE"; then
            ok "pkcs11.txt ya apunta a /usr/lib/libeToken.so"
        else
            info "Corrigiendo pkcs11.txt para usar libeToken.so..."

            # Cerrar Firefox si está corriendo (necesario para modificar pkcs11.txt)
            if pgrep -x firefox &>/dev/null; then
                warn "Cerrando Firefox para modificar pkcs11.txt..."
                pkill -x firefox 2>/dev/null || true
                sleep 2
            fi

            # Backup del archivo original
            cp "$PKCS11_FILE" "${PKCS11_FILE}.bak.$(date +%s)"
            ok "Backup creado: ${PKCS11_FILE}.bak.*"

            # Reemplazar OpenSC o cualquier otro módulo PKCS#11 con libeToken.so
            # Mantener la entrada interna de NSS y reemplazar/agregar la de SafeNet
            if grep -q "opensc-pkcs11.so\|libeTPkcs11.so\|libIDPrimePKCS11" "$PKCS11_FILE"; then
                # Reemplazar la línea library= que apunta a OpenSC u otro módulo
                sed -i 's|library=.*opensc-pkcs11\.so|library=/usr/lib/libeToken.so|g' "$PKCS11_FILE"
                sed -i 's|library=.*libeTPkcs11\.so|library=/usr/lib/libeToken.so|g' "$PKCS11_FILE"
                sed -i 's|library=.*libIDPrimePKCS11.*|library=/usr/lib/libeToken.so|g' "$PKCS11_FILE"
                # Reemplazar el nombre del módulo
                sed -i 's|name=OpenSC smartcard framework.*|name=SafeNet eToken PKCS#11|g' "$PKCS11_FILE"
                sed -i 's|name=eToken PKCS.*|name=SafeNet eToken PKCS#11|g' "$PKCS11_FILE"
                ok "Módulo PKCS#11 reemplazado por SafeNet eToken (/usr/lib/libeToken.so)"
            else
                # No hay módulo externo, agregar SafeNet al final
                printf '\nlibrary=/usr/lib/libeToken.so\nname=SafeNet eToken PKCS#11\n' >> "$PKCS11_FILE"
                ok "Módulo SafeNet eToken agregado a pkcs11.txt"
            fi

            # Mostrar resultado
            info "pkcs11.txt actualizado:"
            cat "$PKCS11_FILE"

            # Corregir permisos del archivo
            chown "$REAL_USER:$REAL_USER" "$PKCS11_FILE"
        fi
    else
        # No existe pkcs11.txt - crear uno con NSS interno + SafeNet
        info "Creando pkcs11.txt con módulo SafeNet eToken..."
        cat > "$PKCS11_FILE" <<'PKCS11EOF'
library=
name=NSS Internal PKCS #11 Module
NSS=Flags=internal,critical trustOrder=75 cipherOrder=100 slotParams=(1={slotFlags=[ECC,RSA,DSA,DH,RC2,RC4,DES,RANDOM,SHA1,MD5,MD2,SSL,TLS,AES,Camellia,SEED,SHA256,SHA512] askpw=any timeout=30})

library=/usr/lib/libeToken.so
name=SafeNet eToken PKCS#11
PKCS11EOF
        chown "$REAL_USER:$REAL_USER" "$PKCS11_FILE"
        ok "pkcs11.txt creado con módulo SafeNet eToken"
        cat "$PKCS11_FILE"
    fi

    # Verificar proxsign.conf si existe
    PROXSIGN_CONF=$(find "$TARGET_PROFILE" -name "proxsign.conf" 2>/dev/null | head -1)
    if [ -n "$PROXSIGN_CONF" ]; then
        info "proxsign.conf encontrado: $PROXSIGN_CONF"
        cat "$PROXSIGN_CONF"
        if grep -q "/usr/lib/libeToken.so" "$PROXSIGN_CONF"; then
            ok "proxsign.conf correctamente configurado con /usr/lib/libeToken.so"
        fi
    fi

    # Verificar cert9.db (certificados)
    if [ -f "$TARGET_PROFILE/cert9.db" ]; then
        ok "Base de datos de certificados (cert9.db) presente"
        ls -la "$TARGET_PROFILE/cert9.db"
        # Verificar certificado con certutil si disponible
        if command -v certutil &>/dev/null; then
            info "Buscando certificado CARUGATI..."
            certutil -d "sql:$TARGET_PROFILE" -L 2>/dev/null | grep -i "carugati" && \
                ok "Certificado CARUGATI encontrado en el perfil" || \
                warn "Certificado CARUGATI no encontrado. Puede necesitar reimportación."
        fi
    else
        warn "cert9.db no encontrado en el perfil"
    fi
else
    warn "No se encontró perfil Firefox para verificar configuración PKCS#11"
fi

###############################################################################
# Resumen
###############################################################################
echo ""
echo "============================================================"
echo "  RESUMEN"
echo "============================================================"
echo ""

# Estado Firefox
if command -v firefox &>/dev/null; then
    FF_BIN=$(which firefox 2>/dev/null)
    if [[ "$FF_BIN" != *"snap"* ]]; then
        ok "Firefox: .deb instalado ($FF_BIN)"
    else
        fail "Firefox: TODAVÍA es Snap"
    fi
else
    fail "Firefox: NO instalado"
fi

# Estado libeToken
if [ -f "$ETOKEN_LIB" ]; then
    ok "libeToken.so: accesible ($ETOKEN_LIB)"
else
    fail "libeToken.so: NO encontrado"
fi

# Estado proXSign
if $PROXSIGN_RUNNING && $PORT_OPEN; then
    ok "proXSign: corriendo en puerto $PROXSIGN_PORT"
elif $PROXSIGN_RUNNING; then
    warn "proXSign: corriendo pero puerto $PROXSIGN_PORT no confirmado"
else
    fail "proXSign: NO corriendo"
fi

# Estado perfil
if [ -d "$DEB_PROFILE_DIR/$SNAP_PROFILE_NAME" ]; then
    ok "Perfil: migrado a $DEB_PROFILE_DIR/$SNAP_PROFILE_NAME"
elif [ -d "$DEB_PROFILE_DIR" ] && ls "$DEB_PROFILE_DIR"/*.default* &>/dev/null; then
    ok "Perfil: existe en $DEB_PROFILE_DIR"
else
    warn "Perfil: no verificado"
fi

echo ""
info "Próximos pasos si todo está OK:"
echo "  1. Abrí Firefox (el .deb, NO el Snap)"
echo "  2. Conectá el token Gemalto eToken 5110+ FIPS"
echo "  3. Verificá en Firefox > Configuración > Privacidad > Certificados > Dispositivos de seguridad"
echo "     que el módulo SafeNet aparezca con el token detectado"
echo "  4. Asegurate que proXSign esté corriendo (ícono en la bandeja del sistema)"
echo "  5. Accedé al sitio que requiere firma digital y probá firmar"
echo ""
info "Si el error 'unshare(CLONE_NEWPID): EPERM' persiste después de instalar el .deb:"
echo "  - Verificá: ls -la \$(which firefox)  # no debe ser symlink a snap"
echo "  - Verificá: snap list firefox  # debe dar error 'not installed'"
echo "  - Si usás Flatpak, verificá: flatpak list | grep firefox"
echo "  - Reiniciá sesión o el equipo después de los cambios"
echo ""
