#!/bin/sh
# install_libraries.sh - link the bundled Arduino libraries into the
# Arduino IDE sketchbook. macOS and Linux; no Python or other runtime needed.
#
#   git submodule update --init --recursive
#   sh arduino-sketch/install_libraries.sh
#
# Options:
#   --sketchbook PATH   Arduino sketchbook folder (default: auto-detect)
#   --copy              copy the libraries instead of linking them
#   --remove            remove the links this script created
#   --force             replace an existing library of the same name
#   --dry-run           show what would happen
#
# Restart the Arduino IDE after installing or removing libraries.

set -eu

HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
LIB_SRC=$HERE/libraries
SKETCHBOOK=
MODE=install
COPY=0
FORCE=0
DRYRUN=0

usage() {
    cat <<EOF
Usage: install_libraries.sh [--sketchbook PATH] [--copy] [--remove] [--force] [--dry-run]
EOF
}

while [ $# -gt 0 ]; do
    case "$1" in
        --sketchbook)
            if [ $# -lt 2 ]; then
                echo "--sketchbook needs a path" >&2
                exit 2
            fi
            SKETCHBOOK=$2
            shift 2
            ;;
        --remove) MODE=remove; shift ;;
        --copy) COPY=1; shift ;;
        --force) FORCE=1; shift ;;
        --dry-run) DRYRUN=1; shift ;;
        --help|-h) usage; exit 0 ;;
        *)
            echo "Unknown option: $1" >&2
            usage >&2
            exit 2
            ;;
    esac
done

prop() {
    # prop <library.properties> <key>
    sed -n "s/^$2=//p" "$1" | head -n 1 | tr -d '\r'
}

count=0
missing=
for dir in "$LIB_SRC"/*; do
    [ -d "$dir" ] || continue
    count=$((count + 1))
    if [ ! -f "$dir/library.properties" ]; then
        missing="$missing $(basename "$dir")"
    fi
done
if [ "$count" -eq 0 ]; then
    echo "No libraries found in $LIB_SRC" >&2
    exit 1
fi
if [ -n "$missing" ]; then
    echo "Library submodules are not checked out:$missing" >&2
    echo "Run: git submodule update --init --recursive" >&2
    exit 1
fi

if [ -z "$SKETCHBOOK" ] && [ -n "${ARDUINO_SKETCHBOOK:-}" ]; then
    SKETCHBOOK=$ARDUINO_SKETCHBOOK
fi
if [ -z "$SKETCHBOOK" ] && command -v arduino-cli >/dev/null 2>&1; then
    SKETCHBOOK=$(arduino-cli config get directories.user 2>/dev/null || true)
fi
if [ -z "$SKETCHBOOK" ]; then
    if [ -d "$HOME/Documents/Arduino" ]; then
        SKETCHBOOK=$HOME/Documents/Arduino
    elif [ -d "$HOME/Arduino" ]; then
        SKETCHBOOK=$HOME/Arduino
    fi
fi
if [ -z "$SKETCHBOOK" ] || [ ! -d "$SKETCHBOOK" ]; then
    echo "Could not find the Arduino sketchbook." >&2
    echo "Pass it explicitly: $0 --sketchbook \"\$HOME/Documents/Arduino\"" >&2
    exit 1
fi
DEST=$SKETCHBOOK/libraries

find_installed() {
    # find_installed <name> -> prints the first matching library folder
    for dir in "$DEST"/*; do
        [ -d "$dir" ] || continue
        [ -f "$dir/library.properties" ] || continue
        if [ "$(prop "$dir/library.properties" name)" = "$1" ]; then
            printf '%s\n' "$dir"
            return 0
        fi
    done
    return 1
}

install_one() {
    src=$1
    folder=$(basename "$src")
    name=$(prop "$src/library.properties" name)
    version=$(prop "$src/library.properties" version)
    [ -n "$name" ] || name=$folder
    [ -n "$version" ] || version=?

    existing=$(find_installed "$name" || true)
    if [ -n "$existing" ]; then
        existing_version=$(prop "$existing/library.properties" version)
        if [ "$existing_version" = "$version" ]; then
            printf '  %-28s v%-8s already present\n' "$folder" "$version"
            return 0
        fi
        if [ "$FORCE" -eq 0 ]; then
            printf '  %-28s v%-8s version mismatch: %s is v%s; use --force\n' \
                "$folder" "$version" "$existing" "$existing_version"
            return 0
        fi
        target=$existing
    else
        target=$DEST/$folder
    fi

    if [ "$DRYRUN" -eq 1 ]; then
        if [ "$COPY" -eq 1 ]; then
            printf '  %-28s v%-8s would copy\n' "$folder" "$version"
        else
            printf '  %-28s v%-8s would link\n' "$folder" "$version"
        fi
        return 0
    fi

    if [ -e "$target" ] || [ -L "$target" ]; then
        rm -rf -- "$target"
    fi
    if [ "$COPY" -eq 1 ]; then
        cp -R "$src" "$target"
        printf '  %-28s v%-8s copied\n' "$folder" "$version"
    else
        ln -s "$src" "$target"
        printf '  %-28s v%-8s linked\n' "$folder" "$version"
    fi
}

remove_one() {
    src=$1
    folder=$(basename "$src")
    target=$DEST/$folder
    if [ ! -e "$target" ] && [ ! -L "$target" ]; then
        printf '  %-28s not present\n' "$folder"
        return 0
    fi
    if [ ! -L "$target" ]; then
        printf '  %-28s not a link; leaving it alone\n' "$folder"
        return 0
    fi
    resolved=$(readlink "$target" 2>/dev/null || true)
    if [ "$resolved" != "$src" ]; then
        printf '  %-28s not a link to this repo; leaving it alone\n' "$folder"
        return 0
    fi
    if [ "$DRYRUN" -eq 1 ]; then
        printf '  %-28s would remove\n' "$folder"
        return 0
    fi
    rm -- "$target"
    printf '  %-28s removed\n' "$folder"
}

printf 'Sketchbook: %s\n' "$SKETCHBOOK"
printf 'Libraries:  %s\n\n' "$LIB_SRC"

if [ "$MODE" = remove ]; then
    for dir in "$LIB_SRC"/*; do
        if [ -d "$dir" ]; then
            remove_one "$dir"
        fi
    done
    printf '\nRestart the Arduino IDE.\n'
    exit 0
fi

if [ "$DRYRUN" -eq 0 ]; then
    mkdir -p "$DEST"
fi
for dir in "$LIB_SRC"/*; do
    if [ -d "$dir" ]; then
        install_one "$dir"
    fi
done
printf '\nRestart the Arduino IDE, then open a sketch from arduino-sketch/.\n'
