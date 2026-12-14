#!/bin/bash
#------------------------------------------------------------------------------
# Build OpenFAST with the C++ API (needed by SOWFA-v2412).
#
#   ./install-openfast.sh [version] [install-prefix]
#   defaults: v5.0.0, $HOME/VenturiX/openfoam/openfast-<version>
#
# Ubuntu 24.04 dependencies (workstation):
#   sudo apt install -y git gfortran cmake libhdf5-dev libyaml-cpp-dev \
#       liblapack-dev libblas-dev libopenmpi-dev openmpi-bin libxml2-dev \
#       libnetcdf-dev zlib1g-dev
# HPC: load the equivalent modules instead (gcc/gfortran, cmake, openmpi,
#   hdf5, netcdf-c, libxml2, lapack/openblas, yaml-cpp) -- use the SAME MPI
#   and compiler as your OpenFOAM v2412 build.
#------------------------------------------------------------------------------
set -e
VERSION="${1:-v5.0.0}"
PREFIX="${2:-$HOME/VenturiX/openfoam/openfast-${VERSION#v}}"
SRC="$(pwd)/openfast-src-$VERSION"
NPROC="${NPROC:-$(nproc)}"

if [ ! -d "$SRC" ]; then
    git clone --depth 1 -b "$VERSION" https://github.com/OpenFAST/openfast.git "$SRC"
fi

mkdir -p "$SRC/build" && cd "$SRC/build"
cmake .. \
    -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_OPENFAST_CPP_API=ON \
    -DBUILD_SHARED_LIBS=ON \
    -DDOUBLE_PRECISION=ON \
    -DBUILD_TESTING=OFF \
    -DCMAKE_INSTALL_PREFIX="$PREFIX"
make -j"$NPROC"
make install

echo
echo "OpenFAST $VERSION installed in $PREFIX"
"$PREFIX/bin/openfast" -v | head -5 || true
ls "$PREFIX/lib/libopenfastcpplib.so"
echo "Set OPENFAST_DIR=$PREFIX in sowfa-env.sh"
