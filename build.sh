#!/usr/bin/env bash
set -u

echo "Cmake Build..."
if cmake --build build; then
    echo "Build Correctly Run Project..."
    echo "----------------------------------------"
    echo "          Turquoise Data File           "
    echo "----------------------------------------"
    echo "Project starting..."

    pushd build > /dev/null || exit 1
    ./TURQUOISE2DENGINE
    APP_EXIT=$?
    popd > /dev/null || exit 1

    echo ""
    echo "----------------------------------------"
    echo "Project closed with exit code: $APP_EXIT"
    read -rp "Press Enter to continue..."
else
    echo "Build error!"
    read -rp "Press Enter to continue..."
    exit 1
fi