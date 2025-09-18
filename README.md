# Yocto Raspberry Pi LED App

This repository documents building a Yocto image for Raspberry Pi 4 that contains a small C++ LED control application (`led_on`) and an optional `systemd` service. It includes: recipes, source code, service units, wiring guidance, build & test steps, troubleshooting and recommended fixes.

---

## Project overview

* **Goal:** Build an image that includes an app to turn on an LED connected to a Raspberry Pi GPIO pin and optionally manage it with `systemd`.
* **Target hardware:** Raspberry Pi 4 (raspberrypi4-64 / raspberrypi4)
* **Approach:** Provide two Yocto recipes:

  * `my-image.bb` — the base image recipe that includes `led-control` in `IMAGE_INSTALL`
  * `led-control.bb` — the application recipe that builds and installs `led_on` (optionally the `.service` file)

---

## Repository layout (recommended)

```
meta-yourlayer/
├─ recipes-apps/
│  └─ led-control/
│     ├─ files/
│     │  ├─ led_on.cpp
│     │  ├─ led_on.service    # optional
│     │  └─ LICENSE
│     └─ led-control.bb
└─ recipes-core/
   └─ images/
      └─ my-image.bb
```

---

# Files & contents

## `led_on.cpp`

A minimal C++ program that exports a GPIO pin (BCM) via sysfs, sets it as output and writes `1`.

```cpp
#include <fstream>
#include <iostream>
#include <unistd.h>

using namespace std;

#define GPIO_PIN "17"

int main() {
    // Export GPIO
    ofstream exportFile("/sys/class/gpio/export");
    if (exportFile.is_open()) {
        exportFile << GPIO_PIN;
        exportFile.close();
    } else {
        cerr << "Error: Cannot export GPIO" << endl;
        return 1;
    }
    usleep(100000); // wait 0.1s

    // Set direction to out
    ofstream dirFile(std::string("/sys/class/gpio/gpio") + GPIO_PIN + "/direction");
    if (dirFile.is_open()) {
        dirFile << "out";
        dirFile.close();
    } else {
        cerr << "Error: Cannot set direction" << endl;
        return 1;
    }

    // Turn LED on
    ofstream valFile(std::string("/sys/class/gpio/gpio") + GPIO_PIN + "/value");
    if (valFile.is_open()) {
        valFile << "1";   // write "0" to turn off (or sink current if wired active-low)
        valFile.close();
    } else {
        cerr << "Error: Cannot set value" << endl;
        return 1;
    }

    cout << "LED on GPIO" << GPIO_PIN << " is ON" << endl;
    return 0;
}
```

> Note: This program uses the sysfs GPIO interface (`/sys/class/gpio`). If your kernel disables GPIO sysfs, you will need to use `libgpiod` (recommended for newer kernels).

## Optional: `led_on.service` (oneshot / remain after exit)

Use this `systemd` unit if you want the service to run once at boot and keep a record of being active.

```ini
[Unit]
Description=LED On at Startup
DefaultDependencies=no
After=basic.target
Wants=basic.target

[Service]
Type=oneshot
ExecStart=/usr/bin/led_on
RemainAfterExit=yes
User=root

[Install]
WantedBy=multi-user.target
```

* `Type=oneshot` means the service runs a short process and exits.
* `RemainAfterExit=yes` keeps the service state as "active (exited)" instead of `inactive (dead)`.

## `led-control.bb` (recipe without systemd)

If you want to include only the binary and no service unit:

```bitbake
SUMMARY = "LED control app"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://LICENSE;md5=bc79fff2fb25be656d5a280e837b9fd3"

SRC_URI = "file://led_on.cpp \
           file://LICENSE"

S = "${WORKDIR}"

do_compile() {
    ${CXX} ${CXXFLAGS} ${LDFLAGS} -o led_on led_on.cpp
}

do_install() {
    install -d ${D}${bindir}
    install -m 0755 led_on ${D}${bindir}/led_on
}
```

## `led-control.bb` (with systemd)

If you want to install and enable the unit via Yocto's `systemd` helper:

```bitbake
SUMMARY = "LED control app"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://LICENSE;md5=bc79fff2fb25be656d5a280e837b9fd3"

SRC_URI = "file://led_on.cpp \
           file://led_on.service \
           file://LICENSE"

S = "${WORKDIR}"

inherit systemd

do_compile() {
    ${CXX} ${CXXFLAGS} ${LDFLAGS} -o led_on led_on.cpp
}

do_install() {
    install -d ${D}${bindir}
    install -m 0755 led_on ${D}${bindir}/led_on

    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${WORKDIR}/led_on.service ${D}${systemd_system_unitdir}/
}

SYSTEMD_AUTO_ENABLE = "enable"
SYSTEMD_SERVICE:${PN} = "led_on.service"
```

## `my-image.bb` (image recipe)

```bitbake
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
```

---

# Build & flash steps

1. Add your layer to `bblayers.conf` (or use `bitbake-layers add-layer`):

```bash
bitbake-layers add-layer ../meta-yourlayer
```

2. Clean previous builds for the app/image (optional but recommended):

```bash
bitbake -c cleanall led-control
bitbake -c cleanall my-image
```

3. Build the image:

```bash
bitbake my-image
```

4. Flash the produced image artifact (`.wic`, `.sdimg`, or `.img`) to the SD card. Example with `dd`:

```bash
sudo dd if=tmp/deploy/images/raspberrypi4/my-image-raspberrypi4.wic of=/dev/sdX bs=4M status=progress conv=fsync
```

> Replace `/dev/sdX` with your SD device. Always double-check that device.

5. Insert SD card and boot the Raspberry Pi.

---

# Manual test on target (no service)

After login:

```bash
# Run the installed program
/usr/bin/led_on

# Confirm GPIO state
cat /sys/class/gpio/gpio17/value
```

Manual sysfs commands:

```bash
echo 17 > /sys/class/gpio/export
echo out > /sys/class/gpio/gpio17/direction
echo 1 > /sys/class/gpio/gpio17/value   # set HIGH
echo 0 > /sys/class/gpio/gpio17/value   # set LOW
```

---

# systemd behavior & recommended unit

* If your program **exits immediately** after setting the GPIO, systemd will show the service as `inactive (dead)` unless you use `Type=oneshot` and `RemainAfterExit=yes`.
* If you want a long-running daemon (blinking, monitoring), modify the C++ program to loop and do not use `oneshot`.

Recommended unit (oneshot):

```ini
[Unit]
Description=LED On at Startup
DefaultDependencies=no
After=basic.target
Wants=basic.target

[Service]
Type=oneshot
ExecStart=/usr/bin/led_on
RemainAfterExit=yes
User=root

[Install]
WantedBy=multi-user.target
```

---

# Wiring & electronics

**Common mistakes**:

* Using GPIO pin numbering vs physical header numbering mismatch. The program assumes **BCM** numbering (GPIO17 = physical pin 11).
* Wiring reversed: cathode and anode swapped.
* No series resistor.

**Correct wiring (active-high)**:

```
GPIO17 (pin 11) ---> resistor (220Ω) ---> LED anode (+)
LED cathode (-) ---> GND (pin 6)
```

**Correct wiring (active-low)**:

```
3.3V (pin 1) ---> resistor ---> LED anode (+)
LED cathode (-) ---> GPIO17 (pin 11)
```

If the LED lights when writing `0` to `/sys/class/gpio/gpio17/value`, it is wired active-low.

**Pi pin quick reference (partial):**

* Physical pin 11 = BCM GPIO17
* Physical pin 1 = 3.3V
* Physical pin 6 = GND

---

# Troubleshooting

1. **`Cannot export GPIO`**

   * Check `/sys/class/gpio` exists. If not, your kernel may not have GPIO sysfs enabled. Consider using `libgpiod`.

2. **LED does not light but sysfs values change**

   * Re-check wiring polarity and resistor. Use a multimeter.
   * Verify correct GPIO number (BCM vs physical).

3. **Service shows `inactive (dead)`**

   * This is normal for a oneshot program unless you set `RemainAfterExit=yes`. Use `systemctl status` + `journalctl -u led_on.service -b` to inspect logs.

4. **Permission denied when writing to sysfs**

   * Ensure service runs as `root` or has proper permissions.

---

# Alternatives & Notes

* **libgpiod**: Modern kernels prefer `libgpiod` (character device API). If your kernel disables `/sys/class/gpio`, port the code to `libgpiod`.
* **Safety**: Never connect an LED directly to 3.3V or GPIO without a resistor.

---

# License

This project uses the MIT license. See `LICENSE` for details.

---

# Contributing

* Open issues for build problems or wiring questions.
* When submitting patches to recipes, include `lic_files_chksum` and avoid indentation mistakes (Yocto bitbake is sensitive to formatting in some contexts).

---

# Example changelog

* `2025-09-18` — Initial documentation and recipes

---

# Quick checklist before build

* [ ] Recipe files in correct directories and layer added
* [ ] `led_on.cpp` compiles locally
* [ ] `bitbake` target machine set to Raspberry Pi 4
* [ ] Flash image to SD and test wiring

---

If you want, I can also:

* Produce a version of `led_on` that blinks the LED on boot for visual confirmation.
* Create a `libgpiod`-based sample if your kernel lacks sysfs GPIO.
* Add a small wiring SVG or PNG and attach it to this repo.

