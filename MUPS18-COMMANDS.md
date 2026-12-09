# mups18 – additional and changed CLI commands

All commands that [mups18](MUPS18.md) adds or changes compared to the official MeshCore v1.18.0, in brief.
Official commands and the full syntax of many commands below: [`docs/cli_commands.md`](docs/cli_commands.md).

## Packet filter and forwarding (Repeater)

| Command | Source | Description |
|---|---|---|
| `filter …` | DMC packet filter | all filter commands: [`docs/packet_filter_reference.md`](docs/packet_filter_reference.md) |
| `filter hop add\|del\|list\|clear` | meshcore_filter | block floods by the repeaters in their path; **not** the same as `filter hops` ([Hop filter](docs/packet_filter_reference.md#hop-filter-mups)) |
| `set fwd.scoped.reserve <0-100>` / `get fwd.scoped.reserve` / `get fwd.scoped.stats` | own (idea: ACETyr) | [airtime reserve for scoped floods](MUPS18.md#airtime-reserve-for-scoped-floods), `0` = off (default) |
| `battery` / `battery off` / `battery <suspend-mV> <resume-mV>` | PowerSaving-v18 | battery-controlled forwarding, off by default ([details](docs/battery-forwarding.md)) |
| `get outpath [path]` / `set outpath <hop1,hop2,…\|path\|direct\|clear\|flood>` | PowerSaving-v18 (= PR #2586) | override the direct reply path to the logged-in client (remote admin only) |

## Resending and diagnostics

| Command | Applies to | Source | Description |
|---|---|---|---|
| `get max.resend` / `set max.resend <0-3>` | all roles | PR #2670 | resend attempts for direct packets, `0` = off, default `2`; `get` also shows the resend ratio (repeater, companion) |
| `get resend.hops` / `get resend.late` | Repeater | own | resends per next hop ([diagnostics](MUPS18-DIAGNOSTICS.md#resend-diagnostics-get-resendhops-get-resendlate)) |
| `get rx.errors` / `get rx.errors snr\|rssi\|len\|last` | Repeater | own | receive errors by cause, signal and length ([diagnostics](MUPS18-DIAGNOSTICS.md)) |
| `get cad` | all roles | PowerSaving-v18, extended by mups | CAD `on`/`off` and channel busy counter; the repeater also shows `blocked` and `forced` ([diagnostics](MUPS18-DIAGNOSTICS.md#channel-access-get-cad)) |

## Power saving, clock and hardware

| Command | Applies to | Source | Description |
|---|---|---|---|
| `get radio.rxps` / `set radio.rxps …` | all roles | PowerSaving-v18 | RX duty-cycle power saving |
| `get radio.fem.rxps` / `set radio.fem.rxps on\|off` | Repeater, Room Server (Heltec V4.3, V4.3 R8, Wireless Tracker V2) | PowerSaving-v18 | LNA bypass while the radio sleeps, default `on` |
| `get reboot.interval` / `set reboot.interval <hours>` | Repeater, Room Server, Sensor | PowerSaving-v18 | periodic reboot, `0` = off (default) |
| `powerlog` | Repeater, Room Server, Sensor | PowerSaving-v18 | last reset reason; on nRF52 also last shutdown reason and boot voltage |
| `sensor` | Repeater, Room Server, Sensor | PowerSaving-v18 | I2C and GPS pins of the board (the official `sensor get\|set\|list` stay) |
| `clock mesh …` | Repeater | Dutch-MeshCore | set an unset clock from signed adverts, off by default ([Mesh clock sync](MUPS18.md#mesh-clock-sync)) |
| `time <epoch>` / `clock sync` | all with a CLI | PR #1349 | **changed:** the clock may be set backwards. On the serial console use `time <epoch>` (`clock sync` has no sender time there) |

## Companion

These work in the **rescue CLI** (serial console) and in the **companion CLI**.

| Command | Source | Description |
|---|---|---|
| `powersaving` / `powersaving on\|off` | PowerSaving-v18 | shows / switches the power management (default `on`), independent of `set radio.rxps`. ESP32 BLE builds: BLE sleep and CPU 10–80 MHz (no light sleep); nRF52: sleep when idle |
| `get buzzer` / `set buzzer on\|off` | PowerSaving-v18 | buzzer |
| `gps` / `gps on` / `gps off` / `gps sync` | PowerSaving-v18 | GPS status and control |
| `get max.resend` / `set max.resend <0-3>` | PR #2670 | see above |

### Official v1.18.0 commands

Part of MeshCore v1.18.0, listed here because they are needed to set up a mups companion
(companion CLI = protocol command `CMD_RUN_CLI_COMMAND`, protocol V14+). On existing companions
set the EU duty cycle with `set dutycycle 10`.

| Command | Description |
|---|---|
| `get af` / `set af <0-9>` | Airtime factor |
| `get dutycycle` / `set dutycycle <1-100>` | Duty cycle in percent (sets `af = 100/dc - 1`); EU: `set dutycycle 10` |
| `get cad` / `set cad on\|off` | Hardware CAD before TX |
| `set pin <pin>` | BLE PIN |
| `set wifi.ssid <ssid>` / `get wifi.ssid` | WiFi SSID (WiFi-capable builds, e.g. Heltec V3); reboot to apply |
| `set wifi.pwd <pwd>` / `get wifi.pwd` | WiFi password; **`get wifi.pwd` shows it in plain text** |
| `set wifi.enabled 0\|1` / `get wifi.enabled` | Switch the WiFi interface off/on; reboot to apply |
| `set wifi.clear` | Delete stored SSID and password (back to the compiled-in values) |
| `get wifi.status` / `get wifi.ip` | Connection state / IP address |

Without stored credentials the compiled-in `WIFI_SSID` / `WIFI_PWD` from
`platformio.ini` are used. WiFi starts only if `wifi.enabled` is `1` (default)
and an SSID is known – builds without a compiled-in SSID (e.g. the Heltec V3
BLE companion) keep WiFi off until `set wifi.ssid` is used.
