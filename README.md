<p align="center">
  <img src="screenshots/icon.png" width="110" alt="Power Monitor Icon"/>
</p>

<h1 align="center">Power Monitor for AsteroidOS</h1>

<p align="center">
  Battery intelligence, interactive 24-hour drain curve, live CPU/RAM monitor, and Smart Alerts for <strong>AsteroidOS 2.x</strong> smartwatches — auto-detects your watch's battery capacity from sysfs and runs a lightweight 30-minute background sampler.
</p>

<p align="center">
  <img src="screenshots/main.png" width="190" alt="Power Intelligence"/>
  &nbsp;
  <img src="screenshots/battery-curve.png" width="190" alt="24H Battery Curve"/>
  <br/><br/>
  <img src="screenshots/long-term-live.png" width="190" alt="Long-Term & Live CPU/RAM"/>
  &nbsp;
  <img src="screenshots/smart-alerts.png" width="190" alt="Smart Alerts"/>
</p>

---

## Features
- **Power Intelligence:** Live battery %, estimated time left, `% / hr` drain rate, time since last charge, predicted next charge time, plus live mW, temperature, and voltage.
- **Interactive 24H Battery Curve:** Tap anywhere on the chart to inspect historical battery % and power draw sampled every 30 minutes.
- **Long-Term & Live Monitor:** 7-day average drain, estimated full life, average time between charges, and live top CPU processes + RAM usage.
- **Smart Alerts:** Configurable Low Battery Alert (`50% / 20% / 10% / Off`), High Drain Spike alert (`>15%/hr`), and 2 Hours Left warning.
- **Universal AsteroidOS Support:** Automatically reads your watch's `POWER_SUPPLY_CHARGE_FULL_DESIGN` from `/sys/class/power_supply/battery/uevent`.

---

## Install

### Option 1 — AsteroidSync+ Watch Store *(Recommended)*
Open **AsteroidSync+ → Watch Store → Apps → Tools & Utilities → Power Monitor** and tap **Install** (automatically sets up the 30-minute background logger timer!).

### Option 2 — Manual Install (ARMv7 AsteroidOS 2.x)
Download `asteroid-power-armv7.tar.gz` from [Releases](https://github.com/KeyDouCom/asteroid-power/releases) and extract onto your watch:
```bash
tar -xzf asteroid-power-armv7.tar.gz
cp asteroid-power /usr/bin/asteroid-power
chmod 755 /usr/bin/asteroid-power
cp asteroid-power.desktop /usr/share/applications/asteroid-power.desktop
mkdir -p /home/ceres/.config/systemd/user
cp asteroid-power-logger.service asteroid-power-logger.timer /home/ceres/.config/systemd/user/
su - ceres -c "XDG_RUNTIME_DIR=/run/user/1000 systemctl --user daemon-reload && XDG_RUNTIME_DIR=/run/user/1000 systemctl --user enable --now asteroid-power-logger.timer"
```

---

## Building from Source
Requires the **AsteroidOS 2.x cross-compilation SDK** (`qml-asteroid`):
```bash
source /path/to/asteroidos-sdk/environment-setup-armv7vehf-neon-oe-linux-gnueabi
mkdir build && cd build
cmake .. && make -j$(nproc)
```

---

## Credits
- Inspired by **Muninn**, created by [pebble-dev](https://github.com/C-D-Lewis/pebble-dev).

---

## License
Released under the **GNU General Public License v3.0 (GPL-3.0)** — see [LICENSE](LICENSE).
