#!/usr/bin/env bash
##
## This file is part of the SmuView project.
##
## Copyright (C) 2026 Frank Stettner <frank-stettner@gmx.net>
##
## This program is free software: you can redistribute it and/or modify
## it under the terms of the GNU General Public License as published by
## the Free Software Foundation, either version 3 of the License, or
## (at your option) any later version.
##
## This program is distributed in the hope that it will be useful,
## but WITHOUT ANY WARRANTY; without even the implied warranty of
## MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
## GNU General Public License for more details.
##
## You should have received a copy of the GNU General Public License
## along with this program.  If not, see <http://www.gnu.org/licenses/>.
##

# Builds PNGs, smuview.ico and smuview.icns from the four SVGs next to this
# script. PNGs and the master svg are optimized for distribution.
# All images are first compiled into ./build and then installed into ../icons
#
# Also generates an overview of the icons into the scripts directory.
#
# Dependencies:
# - librsvg2-bin
# - imagemagick
# - oxipng
# - node-svgo
# - fonts-dejavu
# - uv
#
# Install dependencies for Debian, except uv which must be installed the uv way:
#
#   sudo apt install librsvg2-bin imagemagick oxipng node-svgo fonts-dejavu
#

set -e

cd "$(dirname "$0")"

build_dir=./build
rm -rf "${build_dir}"
mkdir -p "${build_dir}"

resource_dir=../icons
hicolor_dir="${resource_dir}"/hicolor


# Generate PNGs for all needed resolutions
echo "Generating PNGs ..."
rsvg-convert -w 16 -h 16 -o "${build_dir}"/smuview-16x16.png smuview-tiny.svg
rsvg-convert -w 20 -h 20 -o "${build_dir}"/smuview-20x20.png smuview-tiny.svg
rsvg-convert -w 22 -h 22 -o "${build_dir}"/smuview-22x22.png smuview-tiny.svg
rsvg-convert -w 24 -h 24 -o "${build_dir}"/smuview-24x24.png smuview-tiny.svg
rsvg-convert -w 32 -h 32 -o "${build_dir}"/smuview-32x32.png smuview-small.svg
rsvg-convert -w 36 -h 36 -o "${build_dir}"/smuview-36x36.png smuview-small.svg
rsvg-convert -w 40 -h 40 -o "${build_dir}"/smuview-40x40.png smuview-small.svg
rsvg-convert -w 44 -h 44 -o "${build_dir}"/smuview-44x44.png smuview-medium.svg
rsvg-convert -w 48 -h 48 -o "${build_dir}"/smuview-48x48.png smuview-medium.svg
rsvg-convert -w 64 -h 64 -o "${build_dir}"/smuview-64x64.png smuview-medium.svg
rsvg-convert -w 72 -h 72 -o "${build_dir}"/smuview-72x72.png smuview-medium.svg
rsvg-convert -w 96 -h 96 -o "${build_dir}"/smuview-96x96.png smuview-medium.svg
rsvg-convert -w 128 -h 128 -o "${build_dir}"/smuview-128x128.png smuview-master.svg
rsvg-convert -w 144 -h 144 -o "${build_dir}"/smuview-144x144.png smuview-master.svg
rsvg-convert -w 192 -h 192 -o "${build_dir}"/smuview-192x192.png smuview-master.svg
rsvg-convert -w 256 -h 256 -o "${build_dir}"/smuview-256x256.png smuview-master.svg
rsvg-convert -w 384 -h 384 -o "${build_dir}"/smuview-384x384.png smuview-master.svg
rsvg-convert -w 512 -h 512 -o "${build_dir}"/smuview-512x512.png smuview-master.svg
rsvg-convert -w 1024 -h 1024 -o "${build_dir}"/smuview-1024x1024.png smuview-master.svg
echo "Optimizing PNGs ..."
oxipng --quiet --opt 4 --strip safe "${build_dir}"/smuview-96x96.png
oxipng --quiet --opt 4 --strip safe "${build_dir}"/smuview-128x128.png
oxipng --quiet --opt 4 --strip safe "${build_dir}"/smuview-144x144.png
oxipng --quiet --opt 4 --strip safe "${build_dir}"/smuview-192x192.png
oxipng --quiet --opt 4 --strip safe "${build_dir}"/smuview-256x256.png
oxipng --quiet --opt 4 --strip safe "${build_dir}"/smuview-384x384.png
oxipng --quiet --opt 4 --strip safe "${build_dir}"/smuview-512x512.png
oxipng --quiet --opt 4 --strip safe "${build_dir}"/smuview-1024x1024.png
cp "${build_dir}"/smuview-32x32.png "${build_dir}"/smuview-16x16@2x.png
cp "${build_dir}"/smuview-64x64.png "${build_dir}"/smuview-32x32@2x.png
cp "${build_dir}"/smuview-256x256.png "${build_dir}"/smuview-128x128@2x.png
cp "${build_dir}"/smuview-512x512.png "${build_dir}"/smuview-256x256@2x.png
cp "${build_dir}"/smuview-1024x1024.png "${build_dir}"/smuview-512x512@2x.png


# Generate folder structure and icons for freedesktop.org specification
echo "Copying PNGs to hicolor dir ..."
mkdir -p "${hicolor_dir}"/{16x16,22x22,24x24,32x32,36x36,48x48,64x64,72x72,96x96,128x128,192x192,256x256,512x512}/apps
cp "${build_dir}"/smuview-16x16.png "${hicolor_dir}"/16x16/apps/smuview.png
cp "${build_dir}"/smuview-22x22.png "${hicolor_dir}"/22x22/apps/smuview.png
cp "${build_dir}"/smuview-24x24.png "${hicolor_dir}"/24x24/apps/smuview.png
cp "${build_dir}"/smuview-32x32.png "${hicolor_dir}"/32x32/apps/smuview.png
cp "${build_dir}"/smuview-36x36.png "${hicolor_dir}"/36x36/apps/smuview.png
cp "${build_dir}"/smuview-48x48.png "${hicolor_dir}"/48x48/apps/smuview.png
cp "${build_dir}"/smuview-64x64.png "${hicolor_dir}"/64x64/apps/smuview.png
cp "${build_dir}"/smuview-72x72.png "${hicolor_dir}"/72x72/apps/smuview.png
cp "${build_dir}"/smuview-96x96.png "${hicolor_dir}"/96x96/apps/smuview.png
cp "${build_dir}"/smuview-128x128.png "${hicolor_dir}"/128x128/apps/smuview.png
cp "${build_dir}"/smuview-192x192.png "${hicolor_dir}"/192x192/apps/smuview.png
cp "${build_dir}"/smuview-256x256.png "${hicolor_dir}"/256x256/apps/smuview.png
cp "${build_dir}"/smuview-512x512.png "${hicolor_dir}"/512x512/apps/smuview.png
mkdir -p "${hicolor_dir}"/{16x16@2,22x22@2,24x24@2,32x32@2,36x36@2,48x48@2,64x64@2,72x72@2,96x96@2,128x128@2,192x192@2,256x256@2,512x512@2}/apps
cp "${build_dir}"/smuview-32x32.png "${hicolor_dir}"/16x16@2/apps/smuview.png
cp "${build_dir}"/smuview-44x44.png "${hicolor_dir}"/22x22@2/apps/smuview.png
cp "${build_dir}"/smuview-48x48.png "${hicolor_dir}"/24x24@2/apps/smuview.png
cp "${build_dir}"/smuview-64x64.png "${hicolor_dir}"/32x32@2/apps/smuview.png
cp "${build_dir}"/smuview-72x72.png "${hicolor_dir}"/36x36@2/apps/smuview.png
cp "${build_dir}"/smuview-96x96.png "${hicolor_dir}"/48x48@2/apps/smuview.png
cp "${build_dir}"/smuview-128x128.png "${hicolor_dir}"/64x64@2/apps/smuview.png
cp "${build_dir}"/smuview-144x144.png "${hicolor_dir}"/72x72@2/apps/smuview.png
cp "${build_dir}"/smuview-192x192.png "${hicolor_dir}"/96x96@2/apps/smuview.png
cp "${build_dir}"/smuview-256x256.png "${hicolor_dir}"/128x128@2/apps/smuview.png
cp "${build_dir}"/smuview-384x384.png "${hicolor_dir}"/192x192@2/apps/smuview.png
cp "${build_dir}"/smuview-512x512.png "${hicolor_dir}"/256x256@2/apps/smuview.png
cp "${build_dir}"/smuview-1024x1024.png "${hicolor_dir}"/512x512@2/apps/smuview.png
echo "Optimizing and copying SVG to hicolor dir ..."
mkdir -p "${hicolor_dir}"/scalable/apps
svgo --config svgo.config.cjs -i smuview-master.svg -o "${hicolor_dir}"/scalable/apps/smuview.svg


# Generate Windows icon
echo "Generating Windows ICO ..."
convert \
  "${build_dir}"/smuview-16x16.png \
  "${build_dir}"/smuview-20x20.png \
  "${build_dir}"/smuview-24x24.png \
  "${build_dir}"/smuview-32x32.png \
  "${build_dir}"/smuview-40x40.png \
  "${build_dir}"/smuview-48x48.png \
  "${build_dir}"/smuview-64x64.png \
  "${build_dir}"/smuview-128x128.png \
  "${build_dir}"/smuview-256x256.png \
  "${resource_dir}"/smuview.ico


# Generate macOS icon
echo "Generating macOS ICNS ..."
uvx --from 'icnsutil==1.1.0' \
  icnsutil compose -f \
  "${resource_dir}"/smuview.icns \
  "${build_dir}"/smuview-16x16.png \
  "${build_dir}"/smuview-16x16@2x.png \
  "${build_dir}"/smuview-32x32.png \
  "${build_dir}"/smuview-32x32@2x.png \
  "${build_dir}"/smuview-128x128.png \
  "${build_dir}"/smuview-128x128@2x.png \
  "${build_dir}"/smuview-256x256.png \
  "${build_dir}"/smuview-256x256@2x.png \
  "${build_dir}"/smuview-512x512.png \
  "${build_dir}"/smuview-512x512@2x.png \
  --toc

echo "Validating macOS ICNS ..."
uvx --from 'icnsutil==1.1.0' icnsutil info "${resource_dir}"/smuview.icns
uvx --from 'icnsutil==1.1.0' icnsutil test "${resource_dir}"/smuview.icns


# Generate icon overview (all resolutions)
echo "Generating overview PNGs ..."
band() {
  local scale=$1 bg=$2 fg=$3 out=$4 suffix=
  (( scale == 2 )) && suffix=@2

  convert \
    \( "${hicolor_dir}/16x16$suffix/apps/smuview.png" -background "$bg" -fill "$fg" -font DejaVu-Sans -pointsize 14 -gravity center label:"16x16${suffix}" -append -bordercolor "$bg" -border 14x10 \) \
    \( "${hicolor_dir}/22x22$suffix/apps/smuview.png" -background "$bg" -fill "$fg" -font DejaVu-Sans -pointsize 14 -gravity center label:"22x22${suffix}" -append -bordercolor "$bg" -border 14x10 \) \
    \( "${hicolor_dir}/24x24$suffix/apps/smuview.png" -background "$bg" -fill "$fg" -font DejaVu-Sans -pointsize 14 -gravity center label:"24x24${suffix}" -append -bordercolor "$bg" -border 14x10 \) \
    \( "${hicolor_dir}/32x32$suffix/apps/smuview.png" -background "$bg" -fill "$fg" -font DejaVu-Sans -pointsize 14 -gravity center label:"32x32${suffix}" -append -bordercolor "$bg" -border 14x10 \) \
    \( "${hicolor_dir}/36x36$suffix/apps/smuview.png" -background "$bg" -fill "$fg" -font DejaVu-Sans -pointsize 14 -gravity center label:"36x36${suffix}" -append -bordercolor "$bg" -border 14x10 \) \
    \( "${hicolor_dir}/48x48$suffix/apps/smuview.png" -background "$bg" -fill "$fg" -font DejaVu-Sans -pointsize 14 -gravity center label:"48x48${suffix}" -append -bordercolor "$bg" -border 14x10 \) \
    \( "${hicolor_dir}/64x64$suffix/apps/smuview.png" -background "$bg" -fill "$fg" -font DejaVu-Sans -pointsize 14 -gravity center label:"64x64${suffix}" -append -bordercolor "$bg" -border 14x10 \) \
    \( "${hicolor_dir}/72x72$suffix/apps/smuview.png" -background "$bg" -fill "$fg" -font DejaVu-Sans -pointsize 14 -gravity center label:"72x72${suffix}" -append -bordercolor "$bg" -border 14x10 \) \
    \( "${hicolor_dir}/96x96$suffix/apps/smuview.png" -background "$bg" -fill "$fg" -font DejaVu-Sans -pointsize 14 -gravity center label:"96x96${suffix}" -append -bordercolor "$bg" -border 14x10 \) \
    \( "${hicolor_dir}/128x128$suffix/apps/smuview.png" -background "$bg" -fill "$fg" -font DejaVu-Sans -pointsize 14 -gravity center label:"128x128${suffix}" -append -bordercolor "$bg" -border 14x10 \) \
    \( "${hicolor_dir}/192x192$suffix/apps/smuview.png" -background "$bg" -fill "$fg" -font DejaVu-Sans -pointsize 14 -gravity center label:"192x192${suffix}" -append -bordercolor "$bg" -border 14x10 \) \
    \( "${hicolor_dir}/256x256$suffix/apps/smuview.png" -background "$bg" -fill "$fg" -font DejaVu-Sans -pointsize 14 -gravity center label:"256x256${suffix}" -append -bordercolor "$bg" -border 14x10 \) \
    \( "${hicolor_dir}/512x512$suffix/apps/smuview.png" -background "$bg" -fill "$fg" -font DejaVu-Sans -pointsize 14 -gravity center label:"512x512${suffix}" -append -bordercolor "$bg" -border 14x10 \) \
    -background "$bg" -gravity south +append "$out"
}

band 1 white '#222222' "${build_dir}"/white.png
band 1 '#2b2b2b' '#dddddd' "${build_dir}"/dark.png
convert \
  "${build_dir}"/white.png \
  "${build_dir}"/dark.png \
  -gravity center \
  -append \
  ./smuview-overview.png

band 2 white '#222222' "${build_dir}"/white@2.png
band 2 '#2b2b2b' '#dddddd' "${build_dir}"/dark@2.png
convert \
  "${build_dir}"/white@2.png \
  "${build_dir}"/dark@2.png \
  -gravity center \
  -append \
  ./smuview-overview@2.png
