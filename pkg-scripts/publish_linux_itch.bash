#!/bin/bash

# Extract AppImage.
./Overte*.AppImage --appimage-extract
cd squashfs-root

# Itch manifests are extremely broken right now (2026-01-05):
# - If all your options are the same executable with different launch options, it always picks the first option.
# - It always removes the first argument.
# - It doesn't start on most combinations.
# We work around all these issues by creating bash files and running those instead.
cat > .itch.toml <<EOF
[[actions]]
name = "Start in desktop mode"
path = "interface-desktop.sh"

[[actions]]
name = "Start with OpenXR"
path = "interface-OpenXR.sh"

[[actions]]
name = "Start with OpenVR"
path = "interface-OpenVR.sh"
EOF

cat > interface-desktop.sh <<EOF
#!/bin/bash
./AppRun --display=Desktop
EOF
chmod +x interface-desktop.sh

cat > interface-OpenXR.sh <<EOF
#!/bin/bash
./AppRun --display=OpenXR
EOF
chmod +x interface-OpenXR.sh

cat > interface-OpenVR.sh <<EOF
#!/bin/bash
./AppRun --display=OpenVR
EOF
chmod +x interface-OpenVR.sh

# Upload to itch.io
# ~/Software/butler-linux-amd64/butler push squashfs-root/ overte-org/overte:linux-x86_64-stable --userversion 2025.12.1 --if-changed
