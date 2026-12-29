# mups19 – MU PowerSaving firmware (based on PowerSaving v19)

Custom MeshCore firmware maintained by Michael Urspringer.
Branch `mups19` is **generated** by `build-mups19.sh` and force-pushed on every
rebuild – never commit to it directly. Releases are git tags `mups19-<n>`, pre-releases
`mups19-<n>-rc<m>`; the firmware reports them as `v1.19.0.mups<n>` / `v1.19.0.mups<n>-rc<m>`
(test builds: `v1.19.0.dev-<hash>`).

> **Status:** latest stable release `mups19-1`; `mups19-2` is in preparation (see [Release history](#release-history)).
> mups18 (MeshCore v1.18.0) is no longer developed; its documents are in the tag `mups18-6`.

**Further documents:**
[packet filter reference](docs/packet_filter_reference.md) ·
[additional CLI commands](MUPS19-COMMANDS.md) ·
[diagnosing receive errors and resends](MUPS19-DIAGNOSTICS.md)

## Contents

1. [What is included](#what-is-included)
   - [PR #2670](#pr-2670--repeated-sending-of-direct-packets)
   - [DMC packet filter](#dmc-packet-filter)
   - [Mesh clock sync](#mesh-clock-sync)
   - [Airtime reserve for scoped floods](#airtime-reserve-for-scoped-floods)
   - [Core features and optional features](#core-features-and-optional-features)
   - [Credits](#credits)
2. [CLI commands and diagnostics](#cli-commands-and-diagnostics)
3. [Changed behaviour](#changed-behaviour)
4. [Changed default settings](#changed-default-settings)
5. [Release history](#release-history)

---

## What is included

| Layer | Source | How it gets in | Notes |
|---|---|---|---|
| Base | [IoTThinks/MeshCore `Dev-PS19`](https://github.com/IoTThinks/MeshCore/tree/Dev-PS19), pinned to `ecae0793` | branch base | RX duty-cycle power saving for all roles, based on MeshCore v1.19.0. This commit has the same code as the release branch `PowerSaving-v19` (`373bb2f6`) plus the LR1110 airtime fix for the T1000-E (IoTThinks PR #54), which the release branch does not contain yet |
| PR #1349 | [Allow setting RTC clock backwards, fix elapsed-time underflow](https://github.com/meshcore-dev/MeshCore/pull/1349) | squashed cherry-pick | – |
| PR #2834 | [Separate replay counters for login and messages](https://github.com/meshcore-dev/MeshCore/pull/2834) | squashed cherry-pick | repeater / room server / sensor |
| PR #3260 | [Send flood ACK on DM retries](https://github.com/meshcore-dev/MeshCore/pull/3260) | squashed cherry-pick | – |
| PR #3536 | [Beeps for silence and unsilence](https://github.com/meshcore-dev/MeshCore/pull/3536) | squashed cherry-pick | companion UI only; T1000-E button debounce 20 ms |
| PR #3938 | [nRF52: reboot straight into the GDFU bootloader on `start ota`](https://github.com/meshcore-dev/MeshCore/pull/3938) (commit `a90341d9`) | cherry-pick | **new in mups19**, nRF52 boards with a GDFU bootloader only, see [Changed behaviour](#changed-behaviour) |
| PR #3503 | [Fix flash corruption with more locking](https://github.com/meshcore-dev/MeshCore/pull/3503) | cherry-pick | **new in mups19-2**, nRF52 companions |
| PR #3871 | [Fix flood path hash count wrapping at 64 hops](https://github.com/meshcore-dev/MeshCore/pull/3871) | cherry-pick | **new in mups19-2** |
| PR #3960 | [Return the packet to the pool when sendFlood() refuses it](https://github.com/meshcore-dev/MeshCore/pull/3960) | cherry-pick | **new in mups19-2** |
| PR #3990 | [Carry the TX budget's fractional refill over](https://github.com/meshcore-dev/MeshCore/pull/3990) | cherry-pick | **new in mups19-2** |
| PR #3999 | [Fix lost packet when RxDone fires during recvRaw()](https://github.com/meshcore-dev/MeshCore/pull/3999) | squashed cherry-pick | **new in mups19-2** |
| PR #4131 | [nRF52 BLE: enlarge the receive queue to 48 frames](https://github.com/meshcore-dev/MeshCore/pull/4131) | cherry-pick | **new in mups19-2**, nRF52 BLE companions |
| T1000-E charge LED | [IoTThinks `Dev-PS19`](https://github.com/IoTThinks/MeshCore/tree/Dev-PS19) (commit `5f872343`) | cherry-pick | **new in mups19-2**, [#42](https://github.com/m0urs/MeshCore/issues/42) |
| PR #2670 | [Repeated sending of direct packets](https://github.com/meshcore-dev/MeshCore/pull/2670) | port branch `mu/pr-2670-ps19` | PR state `4dbec471`, see [below](#pr-2670--repeated-sending-of-direct-packets) |
| PR #3595 | [nRF52: fix clock / uptime jump every 48.5 days](https://github.com/meshcore-dev/MeshCore/pull/3595) (author AkkerKid) | port branch `mu/pr-3595-ps19` | hand port |
| DMC packet filter | [Dutch-MeshCore `dmc-dev`](https://github.com/Dutch-MeshCore/MeshCore/tree/dmc-dev) (`26f5c08e`) | port branch `mu/dmc-filter-ps19` | **repeater only, off by default and in dry-run mode**; mups additions: hop limit per channel, `filter path mode`, blocking by channel hash byte, hop filter `filter hop …` ([marcelverdult/meshcore_filter](https://github.com/marcelverdult/meshcore_filter)) |
| Mesh clock sync | [Dutch-MeshCore `dmc-dev`](https://github.com/Dutch-MeshCore/MeshCore/tree/dmc-dev) (author ElektroVodka) | port branch `mu/dmc-filter-ps19` | repeater only, **off by default**, see [Mesh clock sync](#mesh-clock-sync) |
| Airtime reserve for scoped floods | idea and design from [ACETyr/MeshCore](https://github.com/ACETyr/MeshCore) | port branch `mu/scoped-reserve-ps19` | **repeater only, off by default**, see [below](#airtime-reserve-for-scoped-floods) |
| Own changes | branch `mu/mups19-own` | merge | default settings (radio preset, 10 % duty cycle, repeater values), diagnostics (`get rx.errors`, `get cad` counters, `get resend.*`), `get uptime`, `clear guest.password`, these documents |

No longer separate parts, because MeshCore v1.19.0 or the PowerSaving base now contain them: the fixes
mups18 took ahead from MeshCore `dev` (#3950, #3926, #3903, sec patch, #3835, #3945, #3807, #3849), the
noise-floor fix (IoTThinks PR #36) and the T1000-E airtime fix of `mups18-6` (IoTThinks PR #54).

### PR #2670 – repeated sending of direct packets

mups includes [PR #2670](https://github.com/meshcore-dev/MeshCore/pull/2670) (state `4dbec471`). It is
**on by default** (`max.resend 2`); `set max.resend 0` switches it off. Own changes: the channel check
before a resend respects RX power saving, and the repeater has two extra diagnostic commands
(`get resend.hops`, `get resend.late`, see
[MUPS19-DIAGNOSTICS.md](MUPS19-DIAGNOSTICS.md#resend-diagnostics-get-resendhops-get-resendlate)).

### DMC packet filter

The packet filter of [Dutch-MeshCore](https://github.com/Dutch-MeshCore/MeshCore) (state `26f5c08e`),
repeater only. It is **off by default and in dry-run**: after `filter on` it only counts until
`filter dryrun off`. mups adds own defaults, a hop limit per channel, blocking by channel hash byte,
`filter path mode` and the hop filter `filter hop`
([marcelverdult/meshcore_filter](https://github.com/marcelverdult/meshcore_filter)). The packet filter of
PowerSaving is switched off.

New from Dutch-MeshCore in mups19: channel whitelist with a daily limit for unlisted channels
(`filter whitelist …`), per-flow limits (`filter flow …`), full-key rules (`filter key …`), advert
timestamp check (`filter advert time`), loop check (`filter loop`), `filter path first`, un-scoped hop
limits, `filter multipart`, and `filter help <group>` (the help is split into groups). New in mups:
`filter channel list` and `filter stats channel` are shown in pages when the list does not fit one reply.

Commands, defaults and examples: [packet filter reference](docs/packet_filter_reference.md).

### Mesh clock sync

Taken over from Dutch-MeshCore (author ElektroVodka). A repeater
without GPS, NTP or a battery-backed clock starts after a power loss with a fixed
date in the past (1 March 2026 on nRF52 and ESP32); `filter age`
and the malformed timestamp check stay inactive until the clock is set. With
`clock mesh on` the repeater sets such an unset clock from the timestamps of the
signed adverts it hears. **Off by default.**

| Command | Meaning |
|---|---|
| `clock mesh` | status |
| `clock mesh on` / `clock mesh off` | switch |
| `clock mesh quorum <3-16>` | origins that must agree (default `5`) |
| `clock mesh window <10-3600>` | agreement window in seconds (default `300`) |
| `clock mesh timeout <10-1440>` | minutes after which a sample is dropped (default `360`) |

**What it needs:** no support from others – ordinary signed adverts of any node count
(not shared contacts), one per node. At least `quorum` different nodes must agree
within the window, and they must be the majority of those collected.

**Reading the status:**

```text
> on, waiting, src 2/5 w300s t360m, last never, now 00:05 1/3/2026 UTC
> on, synced, src 16/5 w300s t360m, last 05:05 5/12/2026 +278d22h, now 10:11 5/12/2026 UTC
> on, standby (clock already set), now ...
```

`src` is the number of nodes collected so far / needed (at most 16 are kept; the
collection is emptied after setting or checking the clock). After a first sync the
clock is checked every 6 hours and corrected for drift (30 s to 10 min). `last` is
the time of the last sync **or check**; the step behind it is the last real
correction, which may be much older. `standby` means the clock was set by someone
else and is left alone.

A clock already set at boot, by an admin (`time`, `clock sync`) or by GPS is not
touched. Anyone can sign adverts with any timestamp, so the result is a plausible
time, not an authoritative one. Difference to Dutch-MeshCore: GPS only takes over
if it has a valid fix at the moment of the check (once a minute). Details:
[`docs/cli_commands.md`](docs/cli_commands.md).

### Airtime reserve for scoped floods

Repeater only, **off by default**. Idea and design from
[ACETyr/MeshCore](https://github.com/ACETyr/MeshCore), implemented separately.

- `set fwd.scoped.reserve <0-100>` keeps this percentage of the repeater's **own TX allowance per 60 s**
  free for **scoped** floods (packets with a region / transport code). At 10 % duty cycle the allowance
  is 6000 ms; with `40`, 2400 ms of it are reserved.
- An **unscoped** flood is dropped only if forwarding it would eat into the reserve. Scoped floods and
  direct traffic always pass. It runs after the packet filter and complements `flood.max.unscoped`.
- `get fwd.scoped.reserve`, `get fwd.scoped.stats` (counters in RAM, reset by `clear stats` and reboot).
- Worth it only if the repeater actually gets near its duty-cycle limit.

### Core features and optional features

**Core features – on by default:**

| Feature | Default | Switch off |
|---|---|---|
| RX power saving (PowerSaving; all roles) | on | `set radio.rxps off`; companion additionally `powersaving off` |
| Repeated sending of direct packets (PR #2670, all roles) | on, `max.resend 2` | `set max.resend 0` |

**Optional features – off by default:**

| Feature | Default | Switch on |
|---|---|---|
| DMC packet filter (repeater) | off, **dry-run on** | `filter on` (it then only counts), `filter dryrun off` (it then really drops) |
| Airtime reserve for scoped floods (repeater) | off | `set fwd.scoped.reserve <1-100>` |
| Mesh clock sync (repeater) | off | `clock mesh on` |
| Battery-controlled forwarding (repeater, PowerSaving) | off | `batcontrol <suspend-mV> <resume-mV>` |

Always active (bug fixes / small behaviour changes, not switchable):
PR #1349, PR #2834, PR #3260, PR #3503, PR #3536, PR #3595, PR #3871, PR #3960, PR #3990, PR #3999,
PR #4131, PR #3938 (only with a GDFU bootloader).
The internal parts of PR #2670 (separate ACK de-duplication table, packet
hash cache) are always compiled in; with `max.resend 0` no resend is ever
scheduled.

### Credits

mups is mostly the work of others:

| From | What |
|---|---|
| [MeshCore](https://github.com/meshcore-dev/MeshCore) | the firmware itself |
| [IoTThinks](https://github.com/IoTThinks/MeshCore) | PowerSaving, the base |
| [Dutch-MeshCore](https://github.com/Dutch-MeshCore/MeshCore) | the DMC packet filter |
| ElektroVodka (Dutch-MeshCore) | mesh clock sync (`clock mesh`) |
| [marcelverdult](https://github.com/marcelverdult/meshcore_filter) (MIT) | the hop filter (`filter hop`); the ideas for `filter path mode` and the hop limit per channel |
| [PR #2670](https://github.com/meshcore-dev/MeshCore/pull/2670), Florian Sager (usrflo) | repeated sending of direct packets |
| Sebastian van de Meer | TRACE resend fixes ([#25](https://github.com/m0urs/MeshCore/pull/25), [#26](https://github.com/m0urs/MeshCore/pull/26)) |
| [PR #3595](https://github.com/meshcore-dev/MeshCore/pull/3595), AkkerKid | nRF52 clock / uptime fix |
| [ACETyr](https://github.com/ACETyr/MeshCore) | idea and design of the airtime reserve for scoped floods |

The authors of the other pull requests are listed with the links in the table above.

---

## CLI commands and diagnostics

- [MUPS19-COMMANDS.md](MUPS19-COMMANDS.md) – all commands mups adds or changes, in brief
- [MUPS19-DIAGNOSTICS.md](MUPS19-DIAGNOSTICS.md) – receive errors (`get rx.errors`), channel access (`get cad`), resends (`get resend.hops`, `get resend.late`)
- [packet filter reference](docs/packet_filter_reference.md) – all `filter` commands
- [`docs/cli_commands.md`](docs/cli_commands.md) – official commands and full syntax

---

## Changed behaviour

**New in mups19-2:**

- **nRF52 companions, flash corruption (PR #3503):** file system accesses from the Bluetooth task and the main
  loop are now locked against each other. Without the lock, stored data such as the Bluetooth pairing could get
  damaged. Affects companions that keep their contacts in the internal flash (T1000-E, RAK WisMesh Tag, GAT562 30S).
- **nRF52 companions, Bluetooth sync (PR #4131):** the receive queue holds 48 instead of 12 frames, so a sync with
  many channels no longer stalls. Costs about 6 KB of RAM.
- **T1000-E ([#42](https://github.com/m0urs/MeshCore/issues/42)):** the red LED lights up again while charging.
- **Small fixes for all roles:** a flood packet with 1-byte path hashes stops at 63 hops instead of starting over
  (PR #3871), refused flood packets no longer use up the packet pool (PR #3960), the duty cycle budget refills at
  the configured rate (PR #3990), and a packet that arrives at the wrong moment of the receive loop is no longer
  lost (PR #3999).
- **`region clear` ([#49](https://github.com/m0urs/MeshCore/issues/49)):** removes all regions with one command
  (repeater, room server, sensor); store the result with `region save`.
- **New builds:** LilyGo T-Echo repeater ([#44](https://github.com/m0urs/MeshCore/issues/44)) and Elecrow
  ThinkNode M8 companion ([#43](https://github.com/m0urs/MeshCore/issues/43)).

**New in mups19:**

- **Base MeshCore v1.19.0** with the PowerSaving changes of IoTThinks `Dev-PS19` (see the
  [IoTThinks repository](https://github.com/IoTThinks/MeshCore/tree/Dev-PS19)). Battery-controlled
  forwarding is now called `batcontrol` ([docs/battery_control.md](docs/battery_control.md)).
- **Settings survive the update from mups18.** mups18 and mups19 store their settings in the same
  format (`/prefs.json`); mups19 only adds new entries. As always: back up the private key first.
- **Power saving after an update:** stored settings win over the new defaults, also when you come from another
  firmware. Check `powersaving`, `get radio.rxps` and, with a GPS, `gps period`. `gps period 24h` (repeater) or
  `gps period 15m` (companion) lets the GPS sleep between fixes; the command also switches the GPS on.
- **`get uptime` (all roles, [#37](https://github.com/m0urs/MeshCore/issues/37)):** shows the uptime,
  for example `> 3d 4h 12m 5s (274325 s)`. Repeater and room server use the wrap-safe counter of
  PR #3595; the companion shows the same value as its display.
- **`clear guest.password` (repeater, room server, sensor, [#31](https://github.com/m0urs/MeshCore/issues/31)):**
  empties the guest password. `set guest.password` with an empty value stays as it was, so a typo
  never removes the password by accident. Careful on a room server: without a guest password anyone
  can log in with read/write access.
- **SenseCAP Solar P1 repeater ([#30](https://github.com/m0urs/MeshCore/issues/30)):** the white LED
  heartbeat (and its steady light during `start ota`) is off. OTA itself is not affected.
- **`start ota` with a GDFU bootloader (nRF52, PR #3938):** if the bootloader version starts with
  `gdfu-`, the device replies with the GDFU target id and reboots straight into the bootloader after
  2 s instead of starting the BLE DFU service. Other bootloaders behave as before.
- **Receive errors (repeater):** MeshCore v1.19.0 treats a frame whose header says "no CRC" as damaged
  (all MeshCore packets carry a CRC). mups counts such frames as header errors (`hdr` in
  `get rx.errors`).
- **Packet filter** updated to Dutch-MeshCore `26f5c08e`, see [DMC packet filter](#dmc-packet-filter).
  Stored filter settings are kept; new options start off.
- **`filter path` rules longer than 2 bytes hit more than in mups18
  ([#39](https://github.com/m0urs/MeshCore/issues/39)):** path entries in packets are 1 to 3 bytes long. A longer
  rule now also matches 2-byte and 3-byte entries equal to its first bytes (`a1b2c3` also hits `a1b2`), in both
  path modes. A fourth byte in a rule has no effect. 1-byte entries are never matched by a longer rule. Check
  stored rules with `filter path list` after the update.

**Pull requests included:**

| Affects | Source | Change |
|---|---|---|
| Companion: buzzer on / off | PR #3536 | on plays a rising tone, off a falling tone and then mutes. T1000-E button debounce 20 ms instead of 50 ms |
| ACKs for message retries (companion, repeater, room server as receiver) | PR #3260 | when the sender retries, the ACK is sent as flood instead of over the stored direct path |
| Login to repeater / room server / sensor | PR #2834 | separate replay counters, so a login and CLI commands no longer reject each other when the clocks differ |
| Setting the clock | PR #1349 | the clock may be set backwards; elapsed-time displays no longer jump to huge values |
| nRF52 clock and uptime (repeater, room server) | PR #3595 | on nRF52 the clock jumped about 27.96 hours ahead every 48.5 days; clock and uptime now use a 64-bit counter. A clock that already jumped is not corrected: set it once with `clock sync` from the app or `time <epoch>` |
| `start ota` on nRF52 with GDFU bootloader | PR #3938 | see above |

**Packet filter: `filter age` also applies to the future (since mups18-2).** A group text whose timestamp
is more than the limit away from the repeater's clock is dropped in **either** direction (Dutch-MeshCore
`47d3d2de`). Only relevant once the filter is on and `filter dryrun` is off.

---

## Changed default settings

Apply to **new installs / after erasing the settings** only – devices keep
their stored settings when flashed.

### Radio preset (all roles)

| Setting | MeshCore default | mups19 |
|---|---|---|
| Frequency | 915.0 MHz | **869.618 MHz** |
| Bandwidth | 250 kHz | **62.5 kHz** |
| Spreading factor | 10 | **8** |
| Coding rate | 5 | **8** |

### Duty cycle (Companion, Repeater, Room Server, Sensor)

| Setting | MeshCore default | mups19 |
|---|---|---|
| Airtime factor (`af`) | 1.0 (= 50 % duty cycle) | **9.0** (= **10 %** duty cycle, EU 869.4–869.65 MHz sub-band) |

On existing companions: `set dutycycle 10` in the companion CLI or rescue CLI.

### Companion: CAD

| Setting | MeshCore default | mups19 |
|---|---|---|
| `cad` (hardware channel activity detection before TX) | off | **on** (same as the mups repeater default) |

Applies when the stored settings contain no `cad` value (new install); a companion
that already saved its settings keeps its stored value. Switch with `set cad on|off` in the companion CLI or rescue CLI.

### Repeater

Set in `examples/simple_repeater/MyMesh.cpp`, block `// ---- mups: own defaults`.

| Setting (CLI name) | MeshCore v1.19.0 default | mups19 |
|---|---|---|
| `rxdelay` | 0 | **2** |
| `txdelay` | 0.5 | **1.0** |
| `direct.txdelay` | 0.3 | **0.4** |
| `advert.interval` | 2 min | **238 min** |
| `flood.advert.interval` | 47 h | **167 h** |
| `flood.max` | 64 | **12** |
| `flood.max.unscoped` | 64 | **3** |
| `flood.max.advert` | 8 | **3** |
| `multi.acks` | 0 | **1** |
| `path.hash.mode` | 0 | **2** |
| `loop.detect` | minimal | **moderate** |
| `cad` | off | **on** |

---

## Release history

| Tag | Date | Base / changes |
|---|---|---|
| `mups19-2-rc3` | 2026-12-29 | Changes since `mups19-2-rc2`: `region clear` removes all regions with one command ([#49](https://github.com/m0urs/MeshCore/issues/49)). Built for RAK4631 and Heltec V3 repeater and for Wio Tracker L1, T1000-E and Heltec V3 companion only. |
| `mups19-2-rc2` | 2026-12-26 | Changes since `mups19-2-rc1`: the T1000-E no longer keeps the PWM for the charge LED running on battery ([#46](https://github.com/m0urs/MeshCore/issues/46)); on nRF52 companions a command from the app can no longer be overwritten in the Bluetooth receive queue ([#47](https://github.com/m0urs/MeshCore/issues/47)); filter reference: note on delayed adverts. |
| `mups19-2-rc1` | 2026-12-26 | Same base as `mups19-1`. New: PR #3503 (flash corruption on nRF52 companions), #4131 (Bluetooth receive queue), #3871, #3960, #3990, #3999; T1000-E charge LED works again ([#42](https://github.com/m0urs/MeshCore/issues/42)); builds for T-Echo repeater ([#44](https://github.com/m0urs/MeshCore/issues/44)) and ThinkNode M8 companion ([#43](https://github.com/m0urs/MeshCore/issues/43)). |
| `mups19-1` | 2026-12-23 | First stable mups19. Changes since `mups19-1-rc1`: `filter reset` no longer overflows the stack on nRF52 repeaters ([#38](https://github.com/m0urs/MeshCore/issues/38)); `filter path mode last` matches prefixes like mode `any` ([#39](https://github.com/m0urs/MeshCore/issues/39)); documentation corrected. |
| `mups19-1-rc1` | 2026-12-20 | IoTThinks `Dev-PS19` `ecae0793` (MeshCore v1.19.0) + PR #1349, #2834, #3260, #3536, #3938 + PR #2670 + PR #3595 + DMC packet filter `26f5c08e` + mesh clock sync + airtime reserve + own defaults and diagnostics. New: `get uptime`, `clear guest.password`, filter lists in pages, SenseCAP Solar repeater without white LED heartbeat. |

mups18 releases (`mups18-1` to `mups18-6`, MeshCore v1.18.0): see `MUPS18.md` in the tag `mups18-6`.
