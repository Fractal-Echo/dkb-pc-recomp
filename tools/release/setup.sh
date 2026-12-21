#!/bin/sh
# Setup for the DKB Recomp source package (Linux: setup.sh, macOS: setup.command; the same file under two names).
#   --check            list the missing prerequisites with the command that installs them; exit 0 when all are present
#   --fetch-tools      download uv and the .NET 10 SDK into build/tools (Linux x86-64 or AArch64), then exit
#   anything else      create .venv with uv (Python 3.12), then run: python -m installer --game bananza "$@"
# It never uses sudo and never installs a system package; when only uv and/or the .NET 10 SDK are missing on Linux
# it fetches them into build/tools of this folder (SteamOS has a read-only system; Arch Linux ARM has no dotnet-sdk). The package lists are those
# of docs/building.md in the repository.
set -eu

here=$(cd "$(dirname "$0")" && pwd)
os=$(uname -s)
missing=0
other_missing=0   # something besides uv and the .NET SDK is missing, so fetching them would not be enough

# Pinned tools for fetch_tools, with the hashes their publishers list:
#   uv:     the .sha256 file next to the tarball on https://github.com/astral-sh/uv/releases/tag/$uv_version
#   dotnet: the "hash" (SHA-512) of the linux-x64 / linux-arm64 SDK tarball in https://builds.dotnet.microsoft.com/dotnet/release-metadata/10.0/releases.json
uv_version=0.13.17
dotnet_sdk_version=10.0.405
case "$(uname -m)" in
aarch64 | arm64)
    uv_target=aarch64-unknown-linux-gnu
    uv_sha256=2eefc2d3869caf3d37b709ac7c06b5edf41fedae286a0c0d98f62ee20f8980b4
    dotnet_rid=linux-arm64
    dotnet_sdk_sha512=edd11c67120c01ca567547f5eaf018fbff6dad7f3bf09b2528b81f4e52c99aec931be3a486552578b988937ef3fabf7a097e9d9fdc91473c79503ae3cee8d7bb
    ;;
*)
    uv_target=x86_64-unknown-linux-gnu
    uv_sha256=aed32e5d7f83da8d91dc5cd266791282eb2c4d0393ae825d26786d1cf72ac55c
    dotnet_rid=linux-x64
    dotnet_sdk_sha512=04194d97c08e371b9a91fa0617ad23dc6b228d3f7c776201c01af1433d569f95f3f30c88c6617c3bbc70f54eb8b4c4333a8b02bdb3ec80fb684dce54e2a37da5
    ;;
esac

# Tools already fetched into this folder come first, so check and the build find them.
export PATH="$here/build/tools/bin:$here/build/tools/dotnet:$PATH"
if [ -x "$here/build/tools/dotnet/dotnet" ]; then
    export DOTNET_ROOT="$here/build/tools/dotnet"
fi

miss() {
    echo "missing: $1"
    missing=1
    other_missing=1
}

# miss_tool: like miss, for uv and the .NET SDK, which fetch_tools can supply.
miss_tool() {
    echo "missing: $1"
    missing=1
}

have() {
    command -v "$1" >/dev/null 2>&1
}

# A header below the usual prefixes (Homebrew's lives in /opt/homebrew on Apple silicon, /usr/local on Intel).
have_header() {
    for dir in /usr/include /usr/local/include /opt/homebrew/include; do
        [ -f "$dir/$1" ] && return 0
    done
    return 1
}

# version_ge A B: dotted version A >= B (numeric fields; sort -V is missing from old macOS).
version_ge() {
    a1=${1%%.*}
    b1=${2%%.*}
    ra=${1#*.}
    rb=${2#*.}
    a2=${ra%%.*}
    b2=${rb%%.*}
    [ "$a1" -gt "$b1" ] && return 0
    [ "$a1" -lt "$b1" ] && return 1
    [ "$a2" -ge "$b2" ]
}

check() {
    if [ "$os" = Linux ]; then
        kernel=$(uname -r | sed 's/[^0-9.].*//')
        version_ge "$kernel" 6.7 || miss "Linux 6.7 or later (userfaultfd write protection); this is $(uname -r)"
        case "$(uname -m)" in
        x86_64 | aarch64) ;;
        *) miss "an x86-64 or AArch64 machine; this is $(uname -m)" ;;
        esac
    elif [ "$os" = Darwin ]; then
        [ "$(uname -m)" = arm64 ] || miss "Apple silicon (arm64); this is $(uname -m)"
        version_ge "$(sw_vers -productVersion)" 14.4 || miss "macOS 14.4 or later; this is $(sw_vers -productVersion)"
        # A Finder or launcher start (RecompLauncher, setup.command) gets the GUI PATH, which has no Homebrew folders, so
        # without these its ninja, spirv-as, dotnet and uv look missing while its headers are found. Homebrew's LLVM is keg-only.
        PATH="/opt/homebrew/opt/llvm/bin:/opt/homebrew/bin:/opt/homebrew/sbin:/usr/local/bin:$PATH"
    else
        miss "Linux or macOS; this is $os"
    fi
    have clang || miss "clang"
    # macOS links with the system linker: docs/building.md lists no lld for it, and Homebrew's llvm does not ship one
    [ "$os" = Darwin ] || have ld.lld || have lld || miss "lld"
    have ninja || miss "ninja"
    have_header SDL3/SDL.h || miss "SDL3 development files"
    have_header opus/opus.h || miss "Opus development files"
    have_header vpx/vpx_decoder.h || miss "libvpx development files"
    have_header zstd.h || miss "zstd development files"
    have_header vulkan/vulkan.h || miss "Vulkan headers"
    have spirv-as || miss "spirv-tools"
    # the Metal back end (runtime/mtl_shader.m) links SPIRV-Cross on macOS
    if [ "$os" = Darwin ]; then have_header spirv_cross/spirv_cross_c.h || miss "spirv-cross"; fi
    if have dotnet; then
        dotnet --list-sdks | grep -q '^10\.' || miss_tool ".NET 10 SDK (dotnet is here, but no 10.x SDK)"
    else
        miss_tool ".NET 10 SDK"
    fi
    have uv || miss_tool "uv"
    have git || miss "git"
    if [ "$missing" -ne 0 ]; then
        echo
        # only uv and/or the .NET SDK: the setup fetches them, so the package hints (which SteamOS cannot follow) stay out
        if can_fetch && [ "$other_missing" -eq 0 ]; then
            echo "Only uv and/or the .NET 10 SDK are missing: the setup fetches them into build/tools in this folder."
            return 1
        fi
        echo "Install what is missing, for example:"
        if [ "$os" = Darwin ]; then
            echo "  brew install llvm ninja sdl3 molten-vk vulkan-headers vulkan-loader opus libvpx zstd spirv-tools spirv-cross dotnet uv git"
        else
            echo "  Arch:   pacman -S --needed clang lld ninja make sdl3 opus libvpx zstd vulkan-headers vulkan-icd-loader \\"
            echo "              vulkan-validation-layers shaderc spirv-tools dotnet-sdk uv git"
            echo "  Fedora: dnf install --skip-unavailable clang lld ninja-build make SDL3-devel opus-devel libvpx-devel \\"
            echo "              libzstd-devel vulkan-headers vulkan-loader-devel vulkan-validation-layers vulkan-tools spirv-tools \\"
            echo "              libstdc++-static dotnet-sdk-10.0 uv git"
            echo "  Debian/Ubuntu: apt install clang lld ninja-build make libsdl3-dev libopus-dev libvpx-dev libzstd-dev \\"
            echo "              libvulkan-dev vulkan-validation-layers spirv-tools dotnet-sdk-10.0 git   (uv: https://docs.astral.sh/uv/)"
        fi
        return 1
    fi
    echo "all prerequisites found"
}

# can_fetch: fetch_tools works on Linux x86-64 and AArch64.
can_fetch() {
    [ "$os" = Linux ] && { [ "$(uname -m)" = x86_64 ] || [ "$(uname -m)" = aarch64 ]; }
}

# download URL FILE: curl, or wget when curl is missing.
download() {
    if have curl; then
        curl -fL --retry 3 -o "$2" "$1"
    elif have wget; then
        wget -O "$2" "$1"
    else
        echo "neither curl nor wget is installed, so $1 cannot be downloaded"
        return 1
    fi
}

# verify_hash SUM FILE EXPECTED: the file's hash must equal the pinned one; a mismatch deletes the file.
verify_hash() {
    got=$("$1" "$2" | cut -d' ' -f1)
    if [ "$got" != "$3" ]; then
        rm -f "$2"
        echo "the downloaded file does not match its published $1 checksum; it was deleted, and this tool is not installed"
        return 1
    fi
}

# fetch_tools: put uv and the .NET 10 SDK under build/tools when they are missing (no root, no system package).
fetch_tools() {
    dl="$here/build/tools/download"
    mkdir -p "$dl" "$here/build/tools/bin"
    if ! have uv; then
        echo "Downloading uv $uv_version (about 20 MB) into build/tools/bin ..."
        f="$dl/uv.tar.gz"
        download "https://github.com/astral-sh/uv/releases/download/$uv_version/uv-$uv_target.tar.gz" "$f" || return 1
        verify_hash sha256sum "$f" "$uv_sha256" || return 1
        tar -xzf "$f" --strip-components=1 -C "$here/build/tools/bin" || return 1
        rm -f "$f"
    fi
    if ! { have dotnet && dotnet --list-sdks | grep -q '^10\.'; }; then
        echo "Downloading the .NET SDK $dotnet_sdk_version (about 200 MB) into build/tools/dotnet ..."
        f="$dl/dotnet-sdk.tar.gz"
        download "https://builds.dotnet.microsoft.com/dotnet/Sdk/$dotnet_sdk_version/dotnet-sdk-$dotnet_sdk_version-$dotnet_rid.tar.gz" "$f" || return 1
        verify_hash sha512sum "$f" "$dotnet_sdk_sha512" || return 1
        mkdir -p "$here/build/tools/dotnet"
        tar -xzf "$f" -C "$here/build/tools/dotnet" || return 1
        rm -f "$f"
        export DOTNET_ROOT="$here/build/tools/dotnet"
    fi
}

case "${1:-}" in
--check)
    check
    exit $?
    ;;
--fetch-tools)
    can_fetch || { echo "--fetch-tools works on Linux x86-64 and AArch64 only"; exit 1; }
    fetch_tools || exit 1
    exit 0
    ;;
"")
    echo "usage: $0 --check"
    echo "       $0 --fetch-tools"
    echo "       $0 --nup FILE --dest DIR [installer options]"
    echo "       $0 --exefs DIR --romfs DIR --dest DIR [installer options]"
    echo "       $0 --source FILE_OR_DIR --dest DIR [installer options]"
    echo "--nup is your Donkey Kong Bananza .nup file (1.0.0, or 3.2.0 when the update is inside), or --exefs and --romfs"
    echo "are the folders of a 1.0.0 or 3.2.0 dump; --source takes either as one path; --dest is where the game is built."
    echo "See README-SETUP.txt and: .venv/bin/python -m installer --help"
    exit 2
    ;;
esac

if ! check; then
    # only uv and/or the .NET SDK missing on Linux: fetch them and look again
    if can_fetch && [ "$other_missing" -eq 0 ]; then
        fetch_tools || exit 1
        missing=0
        check || exit 1
    else
        exit 1
    fi
fi
cd "$here"
if [ "${RECOMPLAUNCHER:-}" = 1 ]; then
    # RecompLauncher moves, backs up and removes the game as this folder, so nothing goes anywhere else: uv's Python
    # (by default ~/.local/share/uv/python), its cache and the dotnet and NuGet folders are set here even when the
    # player's environment names others, and uv reads no user or system uv.toml
    export UV_PYTHON_INSTALL_DIR="$here/build/uv-python"
    export UV_CACHE_DIR="$here/build/uv-cache"
    export UV_NO_CONFIG=1
    export NUGET_PACKAGES="$here/build/nuget/packages"
    export NUGET_HTTP_CACHE_PATH="$here/build/nuget/http-cache"
    export DOTNET_CLI_HOME="$here/build/dotnet-home"
fi
# uv's download cache in this folder, not ~/.cache/uv, so deleting the folder leaves nothing behind (#402)
export UV_CACHE_DIR="${UV_CACHE_DIR:-$here/build/uv-cache}"
# the same for NuGet and the dotnet CLI (the translator build), and no telemetry or banner
export NUGET_PACKAGES="${NUGET_PACKAGES:-$here/build/nuget/packages}"
export NUGET_HTTP_CACHE_PATH="${NUGET_HTTP_CACHE_PATH:-$here/build/nuget/http-cache}"
export DOTNET_CLI_HOME="${DOTNET_CLI_HOME:-$here/build/dotnet-home}"
export DOTNET_CLI_TELEMETRY_OPTOUT="${DOTNET_CLI_TELEMETRY_OPTOUT:-1}"
export DOTNET_NOLOGO="${DOTNET_NOLOGO:-1}"
[ -d .venv ] || uv venv --python 3.12 .venv
uv pip install --python .venv/bin/python -r tools/requirements-installer.txt
exec .venv/bin/python -m installer --game bananza "$@"
