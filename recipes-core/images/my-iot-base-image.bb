SUMMARY = "My IoT base image for Raspberry Pi 4"
LICENSE = "MIT"
inherit core-image

IMAGE_INSTALL += "\
    packagegroup-core-boot \
    openssh-sftp-server \
    openssh \
    python3 \
    busybox \
    iproute2 \
    networkmanager \
    led-control \
"

IMAGE_FEATURES += "ssh-server-openssh"

