#!/bin/bash

# Extract NSIS installer to ./Overte-Windows/ directory.
7z x Overte*.exe -oOverte-Windows
cd Overte-Windows
# NSIS trash
rm -rf "\$PLUGINSDIR"  # NSIS plugins
rm "Uninstall.exe"
rm "installer.ico"

rm -rf "nitpick"  # nitpick testing tool
rm "oven.exe"  # Oven for baking assets

# Server stuff
rm "assignment-client.exe"
rm "domain-server.exe"
rm -rf "server-console"


# Itch manifests are extremely broken right now (2026-01-05):
# - If all your options are the same executable with different launch options, it always picks the first option.
# - It always removes the first argument.
# - It doesn't start on most combinations.
# We work around all these issues by creating batch files and running those instead.
cat > .itch.toml <<EOF
[[actions]]
name = "Start in desktop mode"
path = "interface-desktop.bat"

[[actions]]
name = "Start with OpenXR"
path = "interface-OpenXR.bat"

[[actions]]
name = "Start with OpenVR"
path = "interface-OpenVR.bat"
EOF

cat > interface-desktop.bat <<EOF
interface.exe --display=Desktop
EOF

cat > interface-OpenXR.bat <<EOF
interface.exe --display=OpenXR
EOF

cat > interface-OpenVR.bat <<EOF
interface.exe --display=OpenVR
EOF

# Upload to itch.io
# ~/Software/butler-linux-amd64/butler push Overte-Windows/ overte-org/overte:windows-x86_64-stable --userversion 2025.12.1 --if-changed
