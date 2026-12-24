#!/usr/bin/env bash
# ===========================================================================
# Startskript fuer Das Schwarze Auge: Die Schicksalsklinge (Nativer Linux/macOS-Port)
# ===========================================================================
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PORT_EXE_NAME="${PORT_EXE_NAME:-SCHICK_PORT}"
PROBENLOG="${PROBENLOG:-0}"

# Bibliotheken: siehe Abschnitt "Starten" am Ende (K117, Paket 1.0.1). Kein LD_LIBRARY_PATH, damit Python/Tk
# (Probenlog-Fenster) weiter die Bibliotheken des Systems nimmt.

if [[ $# -ge 1 && ( "$1" == "--probenlog" || "$1" == "log" ) ]]; then
    PROBENLOG=1
    shift
fi

# Nur die bekannten Einstellungen lesen, keinen Dateiinhalt als Shellcode ausfuehren.
config_dir="${XDG_CONFIG_HOME:-$HOME/.config}/schicksalsklinge"
config="$config_dir/einstellungen.ini"
musik=cd
cue=
wsad=1
if [[ -r "$config" ]]; then
    while IFS= read -r line; do
        case "$line" in
            musik=cd|musik=gm|musik=off) musik="${line#*=}" ;;
            cue=*) cue="${line#*=}" ;;
            wsad=0|wsad=1) wsad="${line#*=}" ;;
        esac
    done < "$config"
fi

speichern=0
args=()
for arg in "$@"; do
    case "$arg" in
        --optionen)
            printf 'Musik (cd = CD-Audio/OGG/CUE, gm = Synth, off = Aus) [%s]: ' "$musik"
            read -r eingabe
            musik="${eingabe:-$musik}"
            printf 'WSAD in Stadt und Dungeon (1 = an, 0 = aus) [%s]: ' "$wsad"
            read -r eingabe
            wsad="${eingabe:-$wsad}"
            printf 'CUE-Datei (Pfad, - zum Abwaehlen) [%s]: ' "$cue"
            IFS= read -r eingabe || eingabe=
            cue="${eingabe:-$cue}"
            if [[ "$cue" == - ]]; then cue=; fi
            speichern=1 ;;
        --cue=*) cue="${arg#*=}"; speichern=1 ;;
        --musik=*) musik="${arg#*=}"; speichern=1 ;;
        --wsad=*) wsad="${arg#*=}"; speichern=1 ;;
        *) args+=("$arg") ;;
    esac
done
set -- "${args[@]}"
if [[ "$speichern" == 1 ]]; then
    if [[ ! "$musik" =~ ^(cd|gm|off)$ || ! "$wsad" =~ ^[01]$ || "$cue" == *$'\n'* ]]; then
        echo 'Bitte --musik=cd|gm|off und --wsad=1|0 verwenden.' >&2
        exit 2
    fi
    if [[ -n "$cue" && "$cue" != /* ]]; then cue="$PWD/$cue"; fi
    mkdir -p "$config_dir"
    printf 'musik=%s\nwsad=%s\ncue=%s\n' "$musik" "$wsad" "$cue" > "$config"
    echo "Optionen gespeichert in $config"
fi
export DSA_CUE="${DSA_CUE:-$cue}"
export DSA_MUSIC="${DSA_MUSIC:-$musik}" DSA_WSAD="${DSA_WSAD:-$wsad}"

has_schick_dat() {
    local d="$1"
    [[ -d "$d" ]] && ( find "$d" -maxdepth 1 -iname "SCHICK.DAT" -print -quit 2>/dev/null | grep -q . || \
                       find "$d/DATA" -maxdepth 1 -iname "SCHICK.DAT" -print -quit 2>/dev/null | grep -q . )
}

# 1. SPIELPFAD aus erstem Parameter, SPIELPFAD.txt oder Umgebungsvariable uebernehmen
if [[ $# -ge 1 ]] && has_schick_dat "$1"; then
    SPIELPFAD="$(cd "$1" && pwd)"
    shift
fi

for sp_file in "$SCRIPT_DIR/SPIELPFAD.txt" "$SCRIPT_DIR/../SPIELPFAD.txt" "$PWD/SPIELPFAD.txt"; do
    if [[ -z "${SPIELPFAD:-}" && -f "$sp_file" ]]; then
        CAND_FILE="$(tr -d '\r\n' < "$sp_file")"
        if [[ "$CAND_FILE" =~ ^([A-Za-z]):[\\/](.*)$ ]]; then
            DRV="$(echo "${BASH_REMATCH[1]}" | tr 'A-Z' 'a-z')"
            REL="${BASH_REMATCH[2]//\\//}"
            CAND_FILE="/mnt/$DRV/$REL"
        fi
        if [[ -n "$CAND_FILE" ]] && has_schick_dat "$CAND_FILE"; then
            SPIELPFAD="$CAND_FILE"
            break
        fi
    fi
done

# 2. Automatische Erkennung (GOG, Steam, Lutris, Heroic, lokal)
if [[ -z "${SPIELPFAD:-}" ]] || ! has_schick_dat "${SPIELPFAD:-}"; then
    for cand in \
        "$PWD" \
        "$SCRIPT_DIR" \
        "$SCRIPT_DIR/.." \
        "$SCRIPT_DIR/../../Original/V3.02de_GOG" \
        "$SCRIPT_DIR/../../../Original/V3.02de_GOG" \
        "$HOME/GOG Games/Realms of Arkania - Blade of Destiny German" \
        "$HOME/GOG Games/Realms of Arkania" \
        "$HOME/GOG Games/Realms of Arkania 1" \
        "$HOME/GOG Games/Das Schwarze Auge - Die Schicksalsklinge" \
        "$HOME/GOG Games/Schicksalsklinge" \
        "$HOME/.local/share/Steam/steamapps/common/Realms of Arkania - Blade of Destiny Classic" \
        "$HOME/.local/share/Steam/steamapps/common/Realms of Arkania 1" \
        "$HOME/Games/gog/realms-of-arkania-blade-of-destiny" \
        "$HOME/Games/Heroic/Realms of Arkania 1" \
        "$HOME/.local/share/schicksalsklinge"; do
        if has_schick_dat "$cand"; then
            SPIELPFAD="$(cd "$cand" && pwd)"
            break
        fi
    done
fi

if [[ -z "${SPIELPFAD:-}" ]] || ! has_schick_dat "$SPIELPFAD"; then
    echo "[FEHLER] SCHICK.DAT wurde nicht gefunden!" >&2
    echo "Bitte Pfad in $SCRIPT_DIR/SPIELPFAD.txt eintragen oder als ersten Parameter uebergeben:" >&2
    echo "  ./start_schicksalsklinge.sh \"/pfad/zu/Schicksalsklinge\"" >&2
    exit 1
fi

# 3. Port-Binary suchen (4 Stufen: SCHICK_PORT_ORIG, SCHICK_PORT_WICHTIG, SCHICK_PORT_ALLES, SCHICK_PORT)
PORT_BIN=""
BASE_NAME="${PORT_EXE_NAME%.EXE}"
for bin in \
    "$SCRIPT_DIR/$BASE_NAME" \
    "$SCRIPT_DIR/build/$BASE_NAME" \
    "$SCRIPT_DIR/../build/$BASE_NAME" \
    "$SCRIPT_DIR/SCHICK_PORT" \
    "$SCRIPT_DIR/build/SCHICK_PORT" \
    "$SCRIPT_DIR/../build/SCHICK_PORT"; do
    if [[ -f "$bin" ]]; then
        PORT_BIN="$bin"
        break
    fi
done

if [[ -z "$PORT_BIN" ]]; then
    echo "[FEHLER] Port-Binary '$BASE_NAME' nicht gefunden." >&2
    exit 1
fi

# 4. Nur im Spielstandordner schreiben, auch bei beschreibbarer Installation.
SAVEDIR="$(dirname "$PORT_BIN")/Spielstaende"
export DSA_SAVE_DIR="$SAVEDIR"
mkdir -p "$SAVEDIR/TEMP" || echo "[HINWEIS] Spielstandordner nicht beschreibbar."

# 5. Probenlog: altes PROBEN.CSV mit Datum nach Probenlogs/ verschieben
if [[ -f "$SAVEDIR/PROBEN.CSV" ]]; then
    if [[ ! -s "$SAVEDIR/PROBEN.CSV" ]]; then
        rm -f "$SAVEDIR/PROBEN.CSV"
    else
        mkdir -p "$SCRIPT_DIR/Probenlogs"
        TS="$(date +%Y-%m-%d_%H-%M-%S)"
        mv -f "$SAVEDIR/PROBEN.CSV" "$SCRIPT_DIR/Probenlogs/PROBEN_${BASE_NAME}_${TS}.CSV"
    fi
fi

LOG_PID=""
cleanup_log() {
    if [[ -n "$LOG_PID" ]]; then
        kill "$LOG_PID" 2>/dev/null || true
    fi
}
trap cleanup_log EXIT

if [[ "$PROBENLOG" == "1" ]]; then
    : > "$SAVEDIR/PROBEN.CSV"
    if [[ "${DSA_NO_PROBENLOG_WINDOW:-0}" != "1" ]]; then
        if [[ -f "$SCRIPT_DIR/Probenlog/probenlog_fenster.py" ]]; then
            python3 "$SCRIPT_DIR/Probenlog/probenlog_fenster.py" "$SAVEDIR/PROBEN.CSV" &
            LOG_PID="$!"
        elif [[ -f "$SCRIPT_DIR/Probenlog/probenlog.py" ]]; then
            python3 "$SCRIPT_DIR/Probenlog/probenlog.py" --live "$SAVEDIR/PROBEN.CSV" &
            LOG_PID="$!"
        fi
    fi
fi

echo "Starte Schicksalsklinge ($BASE_NAME) mit Spieldaten aus: $SPIELPFAD"

# Starten (K117, Paket 1.0.1)
#   Standard: ueber den mitgelieferten Lader lib/glibc/ld-linux-x86-64.so.2 mit der mitgelieferten C-Bibliothek
#   (glibc). So braucht das Spiel keine Pakete des Systems und laeuft auch mit aelterer System-glibc.
#   SCHICK_SYSTEM_GLIBC=1: stattdessen direkt starten (C-Bibliothek des Systems, mindestens glibc 2.43).
#   Alle uebrigen Bibliotheken (SDL2, X11, Wayland, PulseAudio, ALSA ...) kommen in beiden Faellen aus lib/.
LIB_DIR="$SCRIPT_DIR/lib"
LADER="$LIB_DIR/glibc/ld-linux-x86-64.so.2"
# Fensterklasse fuer Taskleiste/Fensterverwaltung (sonst "ld-linux-x86-64.so.2" beim Start ueber den Lader)
export SDL_VIDEO_X11_WMCLASS="${SDL_VIDEO_X11_WMCLASS:-$BASE_NAME}"
export SDL_VIDEO_WAYLAND_WMCLASS="${SDL_VIDEO_WAYLAND_WMCLASS:-$BASE_NAME}"
if [[ "${SCHICK_SYSTEM_GLIBC:-0}" != "1" && -f "$LADER" ]]; then
    [[ -x "$LADER" ]] || chmod +x "$LADER" 2>/dev/null || true
    "$LADER" --library-path "$LIB_DIR/glibc:$LIB_DIR" "$PORT_BIN" --gamedir "$SPIELPFAD" "$@"
    exit $?
fi
"$PORT_BIN" --gamedir "$SPIELPFAD" "$@"
