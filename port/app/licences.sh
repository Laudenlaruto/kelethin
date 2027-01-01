#!/bin/sh
# What has to come along with a finished program: port/app/licences.sh FOLDER SDL-LICENCE
set -e
cd "$(dirname "$0")/../.."
mkdir -p "$1"
cp "$2" "$1/SDL3 licence.txt"
cp NOTICE.md LICENSE LICENSES/*.txt port/app/fonts/*-OFL.txt "$1/"
