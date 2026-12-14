#!/bin/bash
#------------------------------------------------------------------------------
# SOWFA-v2412 environment.  Source AFTER the OpenFOAM v2412 bashrc:
#
#   source <OpenFOAM-v2412>/etc/bashrc
#   source <SOWFA-v2412>/sowfa-env.sh
#
# Edit OPENFAST_DIR below (or export it before sourcing this file).
#------------------------------------------------------------------------------

# Where OpenFAST (>= 4, built with the C++ API and shared libs) is installed
export OPENFAST_DIR="${OPENFAST_DIR:-$HOME/VenturiX/openfoam/openfast-5.0.0}"

# SOWFA location = directory of this script
export SOWFA_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

if [ -z "$WM_OPTIONS" ]; then
    echo "sowfa-env.sh: source the OpenFOAM v2412 bashrc first" >&2
    return 1 2>/dev/null || exit 1
fi

export SOWFA_APPBIN="$SOWFA_DIR/platforms/$WM_OPTIONS/bin"
export SOWFA_LIBBIN="$SOWFA_DIR/platforms/$WM_OPTIONS/lib"

export PATH="$SOWFA_APPBIN:$OPENFAST_DIR/bin:$PATH"
export LD_LIBRARY_PATH="$SOWFA_LIBBIN:$OPENFAST_DIR/lib:$LD_LIBRARY_PATH"

if [ ! -f "$OPENFAST_DIR/lib/libopenfastcpplib.so" ]; then
    echo "sowfa-env.sh: WARNING: $OPENFAST_DIR/lib/libopenfastcpplib.so not found" >&2
fi
#------------------------------------------------------------------------------
