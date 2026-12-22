# Source from the repository root. A system kit also works on Debian.
prefix=${GCS_QT_PREFIX:-${QT_ROOT_DIR:-}}
if [ -z "$prefix" ] && [ -d build/Qt/6.8.2/gcc_64 ]; then
    prefix=$PWD/build/Qt/6.8.2/gcc_64
fi
if [ -n "$prefix" ]; then
    test -f "$prefix/lib/cmake/Qt6/Qt6Config.cmake" || { echo "Invalid Qt prefix $prefix" >&2; exit 1; }
    export GCS_QT_PREFIX="$prefix" PATH="$prefix/bin:$PATH"
    export CMAKE_PREFIX_PATH="$prefix${CMAKE_PREFIX_PATH:+:$CMAKE_PREFIX_PATH}"
fi
