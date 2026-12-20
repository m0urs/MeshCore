# mups18 – MU PowerSaving firmware (based on PowerSaving-v18)

Custom MeshCore firmware maintained by Michael Urspringer.
Branch `mups18` is **generated** by `build-mups18.sh` and force-pushed on every
rebuild – never commit to it directly. Releases are git tags `mups18-<n>`;
the firmware reports them as `v1.18.0.mups<n>` (test builds: `v1.18.0.dev-<hash>`).

> **Status:** latest release is `mups18-6` (first release: `mups18-1`; see [Release history](#release-history)).

**Further documents:**
[packet filter reference](docs/packet_filter_reference.md) ·
[additional CLI commands](MUPS18-COMMANDS.md) ·
[diagnosing receive errors and resends](MUPS18-DIAGNOSTICS.md)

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
| Base | [IoTThinks/MeshCore `PowerSaving-v18`](https://github.com/IoTThinks/MeshCore/tree/PowerSaving-v18) | branch base | RX duty-cycle power saving for repeater, room server, sensor and (new in PowerSaving-v18) companion, based on MeshCore `main` v1.18.0; since `mups18-4` it also contains the repeater `outpath` command (IoTThinks PR #28 = PR #2586) |
| Release fixes | [meshcore-dev/MeshCore `main`](https://github.com/meshcore-dev/MeshCore/tree/main), pinned to v1.18.0 (`81dbae59`) | merge | pinned so later `main` commits only come in deliberately |
| PR #1349 | [Allow setting RTC clock backwards, fix elapsed-time underflow](https://github.com/meshcore-dev/MeshCore/pull/1349) | squashed cherry-pick | conflict in `ArduinoHelpers.h` resolved automatically (rerere) |
| PR #2834 | [Separate replay counters for login and messages](https://github.com/meshcore-dev/MeshCore/pull/2834) | squashed cherry-pick | repeater / room server / sensor |
| PR #3260 | [Send flood ACK on DM retries](https://github.com/meshcore-dev/MeshCore/pull/3260) | squashed cherry-pick | – |
| PR #3536 | [Beeps for silence and unsilence](https://github.com/meshcore-dev/MeshCore/pull/3536) | squashed cherry-pick | companion UI only; T1000-E button debounce 20 ms |
| PR #2670 | [Repeated sending of direct packets](https://github.com/meshcore-dev/MeshCore/pull/2670) | port branch `mu/pr-2670-ps18` | PR state `4dbec471`, see [below](#pr-2670--repeated-sending-of-direct-packets) |
| PR #3595 | [nRF52: fix clock / uptime jump every 48.5 days](https://github.com/meshcore-dev/MeshCore/pull/3595) (author AkkerKid) | port branch `mu/pr-3595-ps18` | **new in mups18-4**, hand port, see [Changed behaviour](#changed-behaviour) |
| Fixes taken from MeshCore 1.19.0 | [MeshCore](https://github.com/meshcore-dev/MeshCore) 1.19.0: `d6045b57` (#3950), `a751b4c3` (#3926), `d27a8bc1` (#3903), `e4f89eb9` ("sec patch"), `909cb38d` (#3835), `e296494d` (#3945, hand port) | branch `mu/upstream-fixes-ps18` | **new in mups18-4**, taken from `dev` before 1.19.0 was released; mups is still based on v1.18.0, see [Changed behaviour](#changed-behaviour) |
| Noise-floor fix | [IoTThinks PR #36](https://github.com/IoTThinks/MeshCore/pull/36) (Kernel-Error), part of PowerSaving-v18 since mups18-5 | with the base | **new in mups18-4**, where it was taken ahead from IoTThinks `Dev-PS18` (`82be93f1`); the separate branch is no longer merged |
| DMC packet filter | [Dutch-MeshCore `dmc-dev`](https://github.com/Dutch-MeshCore/MeshCore/tree/dmc-dev) (`e10bd6e3`) | port branch `mu/dmc-filter-ps18` | **repeater only, off by default and in dry-run mode**; since mups18-4: hop limit per channel and `filter path mode` (idea: [marcelverdult/meshcore_filter](https://github.com/marcelverdult/meshcore_filter)); new in mups18-5: hop filter `filter hop …` (idea and code: [marcelverdult/meshcore_filter](https://github.com/marcelverdult/meshcore_filter)) |
| Mesh clock sync | [Dutch-MeshCore `dmc-dev`](https://github.com/Dutch-MeshCore/MeshCore/tree/dmc-dev) (commit `88871376`, author ElektroVodka) | port branch `mu/dmc-filter-ps18` | **new in mups18-5**, repeater only, **off by default**, see [Mesh clock sync](#mesh-clock-sync) |
| Airtime reserve for scoped floods | idea and design from [ACETyr/MeshCore](https://github.com/ACETyr/MeshCore) | port branch `mu/scoped-reserve-ps18` | **repeater only, off by default**, see [below](#airtime-reserve-for-scoped-floods) |
| Own changes | branch `mu/mups18-own` | merge | default settings (radio preset, 10 % duty cycle, repeater values), this document; since mups18-4 also two fixes that are part of MeshCore 1.19.0: `35379365` (CLI reply buffer, #3807) and `483b310a` (CC310 mutex, #3849 – no effect in mups, see below) |

### PR #2670 – repeated sending of direct packets

mups includes [PR #2670](https://github.com/meshcore-dev/MeshCore/pull/2670) (state `4dbec471`). It is
**on by default** (`max.resend 2`); `set max.resend 0` switches it off. Own changes: the channel check
before a resend respects RX power saving, and the repeater has two extra diagnostic commands
(`get resend.hops`, `get resend.late`, see
[MUPS18-DIAGNOSTICS.md](MUPS18-DIAGNOSTICS.md#resend-diagnostics-get-resendhops-get-resendlate)).

### DMC packet filter

The packet filter of [Dutch-MeshCore](https://github.com/Dutch-MeshCore/MeshCore) (state `e10bd6e3`),
repeater only. It is **off by default and in dry-run**: after `filter on` it only counts until
`filter dryrun off`. mups adds own defaults, a hop limit per channel, blocking by channel hash byte,
`filter path mode` and the hop filter `filter hop`
([marcelverdult/meshcore_filter](https://github.com/marcelverdult/meshcore_filter)). The packet filter of
PowerSaving-v18 is switched off.

Commands, defaults and examples: [packet filter reference](docs/packet_filter_reference.md).

### Mesh clock sync

Taken over from Dutch-MeshCore (`88871376`, author ElektroVodka). A repeater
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
| RX power saving (PowerSaving-v18; all roles) | on | `set radio.rxps off`; companion additionally `powersaving off` (see below) |
| Repeated sending of direct packets (PR #2670, all roles) | on, `max.resend 2` | `set max.resend 0` |

**Optional features – off by default:**

| Feature | Default | Switch on |
|---|---|---|
| DMC packet filter (repeater) | off, **dry-run on** | `filter on` (it then only counts), `filter dryrun off` (it then really drops) |
| Airtime reserve for scoped floods (repeater) | off | `set fwd.scoped.reserve <1-100>` |
| Mesh clock sync (repeater) | off | `clock mesh on` |

Always active (bug fixes / small behaviour changes, not switchable):
PR #1349, PR #2834, PR #3260, PR #3536, `outpath` (only when set), PR #3595, the fixes taken from MeshCore 1.19.0
and the noise-floor fix (IoTThinks PR #36).
The internal parts of PR #2670 (separate ACK de-duplication table, packet
hash cache) are always compiled in; with `max.resend 0` no resend is ever
scheduled.

### Credits

mups is mostly the work of others:

| From | What |
|---|---|
| [MeshCore](https://github.com/meshcore-dev/MeshCore) | the firmware itself |
| [IoTThinks](https://github.com/IoTThinks/MeshCore) | PowerSaving-v18, the base |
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

- [MUPS18-COMMANDS.md](MUPS18-COMMANDS.md) – all commands mups adds or changes, in brief
- [MUPS18-DIAGNOSTICS.md](MUPS18-DIAGNOSTICS.md) – receive errors (`get rx.errors`), channel access (`get cad`), resends (`get resend.hops`, `get resend.late`)
- [packet filter reference](docs/packet_filter_reference.md) – all `filter` commands
- [`docs/cli_commands.md`](docs/cli_commands.md) – official commands and full syntax

---

## Changed behaviour

**New in mups18-5:**

- `max.resend` default `2`, as in PR #2670 (`3` up to mups18-4).
- Packet filter defaults: `filter advert` 120 hours (was 24), `filter age` 60 minutes (was 30).

Both apply to new installs (the filter values also after `filter reset`). Existing devices keep their
stored values: `set max.resend 2`, `filter advert 120`, `filter age 60`.

**Pull requests included since mups18-1:**

| Affects | Source | Change |
|---|---|---|
| Companion: buzzer on / off | PR #3536 | on plays a rising tone, off a falling tone and then mutes. T1000-E button debounce 20 ms instead of 50 ms |
| ACKs for message retries (companion, repeater, room server as receiver) | PR #3260 | when the sender retries, the ACK is sent as flood instead of over the stored direct path |
| Login to repeater / room server / sensor | PR #2834 | separate replay counters, so a login and CLI commands no longer reject each other when the clocks differ |
| Setting the clock | PR #1349 | the clock may be set backwards; elapsed-time displays no longer jump to huge values |

**New in mups18-4** (bug fixes, not switchable):

- **nRF52 clock and uptime (Repeater, Room Server; PR #3595):** on nRF52 the clock jumped about
  27.96 hours ahead every 48.5 days (overflow of the millisecond counter). The clock and the uptime
  now use a 64-bit counter (`MonotonicMillis` in `ArduinoHelpers.h`). The PowerSaving block that
  keeps the time across a soft reset stays. The uptime on the companion display is not changed.
  A clock that already jumped is not corrected by the fix: set it once with `clock sync` from the app
  (setting backwards is allowed by PR #1349) or with `time <epoch>`; on the serial console only
  `time <epoch>` works (`clock sync` there has no sender time and sets 1970).
- **Admin is no longer dropped from the ACL (Repeater, Room Server, Sensor; #3950):** a login from a
  new identity with a full client table no longer removes an admin silently; if all entries are
  admins, the new client is not stored.
- **ACK route (all roles using `BaseChatMesh`; #3903):** the route of a received flood ACK is tested
  before the packet is marked as not to be re-sent. Before, the test was always false, so the
  reciprocal path was never re-sent to a node that was still flooding. Complements PR #3260.
- **"sec patch" (`e4f89eb9`):** Repeater, Room Server and Sensor ignore a CLI command that is an echo
  of their own last replies (`ReplyEchoGuard`); CLI and text messages with invalid UTF-8 are ignored
  and reported in the error flags of the next statistics (`ERR_EVENT_DIAG1`); companions ignore
  text messages with invalid UTF-8. Requests (`REQ`) get their own replay counter. Together with
  PR #2834 there are now three separate counters: login, requests and text messages. The stored
  ACL format (`/s_contacts`) does not change.
- **Contact names from the app (Companion; #3945):** a contact name received from the app is now always
  terminated (before, an app or a corrupt frame could store a 32-byte name without end marker, which
  the display code then copied into fixed-size buffers).
- **Heltec T096 (#3835):** `SX126X_REGISTER_PATCH` is now set for the T096, as for Heltec V4 / V4.3.
- **ThinkNode M6 (#3926):** the I2C bus is freed before the RTC is probed.
- **Noise floor (IoTThinks PR #36):** after every start of continuous receive, noise-floor samples wait
  for the settle time. Before, samples taken right after a restart of RX (after sending, after CAD)
  could pull the noise floor down to -120 dBm with `radio.rxps off`
  ([m0urs/MeshCore#27](https://github.com/m0urs/MeshCore/issues/27)).
- **CLI reply buffers (#3807, part of MeshCore 1.19.0):** stack-buffer overflow in the CLI reply buffers fixed (Repeater, Room
  Server, Sensor, Companion).
- **Packet filter: group data (Repeater):** channels on the `filter channel` list now also block group
  data (`GRP_DATA`). Only relevant with the filter on and `filter dryrun off`. New options: hop limit
  per channel and `filter path mode` (see the [packet filter reference](docs/packet_filter_reference.md#hop-limit-per-channel-mups)).
- **CC310 mutex (#3849):** taken over as in MeshCore 1.19.0, but without effect in mups: PowerSaving-v18
  has the CC310 hardware crypto (`USE_CC310_HW_CRYPTO`) switched off.

**Packet filter: `filter age` also applies to the future (Repeater, since mups18-2).** Taken over from Dutch-MeshCore (`47d3d2de`). Up to mups18-1 the age limit only dropped group texts stamped *before* the limit; a stamp in the future was never counted as old. Now a group text whose timestamp is more than the limit away from the repeater's clock is dropped in **either** direction. Example with `filter age 60` (the mups default): a message from a phone whose clock runs 90 minutes ahead is now dropped (and counted under `filter stats age`), before it was forwarded. Reason given by the Dutch project: a stamp set days into the future would otherwise never age out. Only relevant once the filter is on and `filter dryrun` is off; with the defaults (filter off, dry-run on) nothing is dropped. Code: `MessageAge::outsideLimit()` (was `tooOld()`), `docs/packet_filter_reference.md` describes it.

---

## Changed default settings

Apply to **new installs / after erasing the settings** only – devices keep
their stored settings when flashed.

### Radio preset (all roles)

| Setting | MeshCore default | mups18 |
|---|---|---|
| Frequency | 915.0 MHz | **869.618 MHz** |
| Bandwidth | 250 kHz | **62.5 kHz** |
| Spreading factor | 10 | **8** |
| Coding rate | 5 | **8** |

### Duty cycle (Companion, Repeater, Room Server, Sensor)

| Setting | MeshCore default | mups18 |
|---|---|---|
| Airtime factor (`af`) | 1.0 (= 50 % duty cycle) | **9.0** (= **10 %** duty cycle, EU 869.4–869.65 MHz sub-band) |

On existing companions: `set dutycycle 10` in the companion CLI or rescue CLI.

### Companion: CAD

| Setting | MeshCore default | mups18 |
|---|---|---|
| `cad` (hardware channel activity detection before TX) | off | **on** (same as the mups repeater default) |

Applies when the stored settings contain no `cad` value (new install); a companion
that already saved its settings with mups18 keeps its stored value. Switch with `set cad on|off` in the companion CLI or rescue CLI.

### Repeater

Set in `examples/simple_repeater/MyMesh.cpp`, block `// ---- mups: own defaults`.

| Setting (CLI name) | MeshCore v1.18.0 default | mups18 |
|---|---|---|
| `rxdelay` | 0 | **2** |
| `txdelay` | 0.5 | **1.0** |
| `direct.txdelay` | 0.3 | **0.4** |
| `advert.interval` | 2 min | **238 min** |
| `flood.advert.interval` | 47 h | **167 h** |
| `flood.max` | 64 | **12** (15 up to mups18-4) |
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
| `mups18-1` | 2026-10-28 | PowerSaving-v18 (MeshCore v1.18.0) + PR #1349, #2834, #3260, #3536, #2586 + PR #2670 (partial) + DMC packet filter + airtime reserve + own defaults |
| `mups18-2` | 2026-11-06 | Same base and PRs as `mups18-1`, with PowerSaving-v18 as of 2026-11-04. New in the repeater: `get rx.errors` (`snr`, `rssi`, `len`, `last`), `get cad` with blocked and forced counters, fix of the busy-wait timer in the channel check (PR #2670 interplay), trailing blanks in CLI commands are ignored (Repeater, Room Server, Sensor). Changed defaults (new install only): `advert.interval` 238 min (was 240), `agc.reset.interval` 0 = off (official default; was 12 s), filter hop limit for REQ, RESPONSE and ANON_REQ 5 (was 6). Packet filter: `filter age` now also drops messages stamped in the future (Dutch-MeshCore `47d3d2de`, see Changed behaviour). Docs: `MUPS18-HOWTO.md`, notes on diagnosing receive errors. |
| `mups18-3` | 2026-11-15 | Same PRs as `mups18-2`, with [PowerSaving-v18](https://github.com/IoTThinks/MeshCore/tree/PowerSaving-v18) as of 2026-11-14 (companion GPS follows `powersaving`, companion CLI `gps` commands, GPS fix for GAT562 30S, INA228 support). **Removed:** the trailing-blank trim of `mups18-2` – it broke official commands that need a trailing blank ("Remove all neighbours" in the app = `neighbor.remove `, `set owner.info ` with an empty value). PR #2670 port: TRACE resends are cancelled when the downstream forward is overheard, the last TRACE hop sends once through the normal channel check (contributed by Sebastian van de Meer). |
| `mups18-4` | 2026-11-30 | [PowerSaving-v18](https://github.com/IoTThinks/MeshCore/tree/PowerSaving-v18) as of `3957b6f4`: `outpath` now from the base (PR #2586 removed from the list), BLE tuning and light sleep for ESP32 companions, companion CLI `buzzer`, RXPS timer fix, board changes. New: PR #3595 (nRF52 clock/uptime jump), fixes from MeshCore `dev` (#3950, #3926, #3903, sec patch, #3835, #3945; all part of MeshCore 1.19.0), noise-floor fix IoTThinks PR #36 (ahead of PowerSaving-v18), CLI reply buffer fix #3807, CC310 cherry-pick (no effect). PR #2670 port aligned with PR head `9ef20a07` (companion resend ratio). Packet filter: advert cache 1024 (was 256), hop limit per channel (`filter channel add <#name> hops <N>`), group data in the channel list, `filter path mode any|last`, new file `/filter_mups`. Docs: what the filter hop limit for REQ/RESPONSE/ANON_REQ affects. |
| `mups18-5` | 2026-12-05 | [PowerSaving-v18](https://github.com/IoTThinks/MeshCore/tree/PowerSaving-v18) as of `3f3df500` (new from the base: battery-controlled forwarding, `radio.fem.rxps`, RX power saving changes; its packet filter is switched off in mups). PR #2670 port updated to PR head `4dbec471`, `max.resend` default 2, new `get resend.hops` / `get resend.late`. Packet filter updated to Dutch-MeshCore `e10bd6e3` (channels matched by key, `filter channel add hash`, advert limiter for 2048 origins, private watch channels, allow rules, minimum SNR), new hop filter `filter hop` (marcelverdult/meshcore_filter), channel block by hash byte. New: mesh clock sync `clock mesh` (Dutch-MeshCore), off by default. Defaults (new install): `flood.max` 12, `filter advert` 120 h, `filter age` 60 min, default channel list. Docs: separate command and diagnostics documents. |
| `mups18-6` | 2026-12-09 | Same as `mups18-5`, plus one fix for the T1000-E (companion and repeater, LR1110 radio): the airtime estimate before a send no longer asks the radio chip over SPI. With RX power saving on, that request could stall the radio, so that the T1000-E companion stopped sending and receiving after a few messages. All other devices contain no code change, only the version string. |
