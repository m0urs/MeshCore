# mups18 – MU PowerSaving firmware (based on PowerSaving-v18)

Custom MeshCore firmware maintained by Michael Urspringer.
Branch `mups18` is **generated** by `build-mups18.sh` and force-pushed on every
rebuild – never commit to it directly. Releases are git tags `mups18-<n>`;
the firmware reports them as `v1.18.0.mups<n>` (test builds: `v1.18.0.dev-<hash>`).

> **Status:** latest release is `mups18-4` (first release: `mups18-1`; see [Release history](#release-history)).
> When updating from mups17, note that WiFi credentials have to be set again
> (`set wifi.ssid` / `set wifi.pwd`, see below).

## Contents

1. [What is included](#what-is-included)
   - [Path filters: which one for what](#path-filters-which-one-for-what)
   - [Mesh clock sync](#mesh-clock-sync)
   - [Credits](#credits)
   - [Core features and optional features](#core-features-and-optional-features)
   - [Changes compared to mups17](#changes-compared-to-mups17)
2. [Additional and changed CLI commands](#additional-and-changed-cli-commands-compared-to-meshcore-main)
   - [Diagnosing receive errors and channel access (Repeater)](#diagnosing-receive-errors-and-channel-access-repeater)
3. [Changed default settings](#changed-default-settings)
4. [Release history](#release-history)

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
| PR #2670 | [Repeated sending of direct packets](https://github.com/meshcore-dev/MeshCore/pull/2670) | port branch `mu/pr-2670-ps18` | port of PR head `4dbec471`, see below |
| PR #3595 | [nRF52: fix clock / uptime jump every 48.5 days](https://github.com/meshcore-dev/MeshCore/pull/3595) (author AkkerKid) | port branch `mu/pr-3595-ps18` | **new in mups18-4**, hand port, see [Changed behaviour](#changed-behaviour) |
| Fixes from MeshCore `dev` | [meshcore-dev/MeshCore `dev`](https://github.com/meshcore-dev/MeshCore/tree/dev): `d6045b57` (#3950), `a751b4c3` (#3926), `d27a8bc1` (#3903), `e4f89eb9` ("sec patch"), `909cb38d` (#3835), `e296494d` (#3945, hand port) | branch `mu/upstream-fixes-ps18` | **new in mups18-4**, taken ahead of an official release, see [Changed behaviour](#changed-behaviour); merge conflict with PR #2834 resolved once, then automatic (rerere) |
| Noise-floor fix | [IoTThinks PR #36](https://github.com/IoTThinks/MeshCore/pull/36) (Kernel-Error), part of PowerSaving-v18 since mups18-5 | with the base | **new in mups18-4**, where it was taken ahead from IoTThinks `Dev-PS18` (`82be93f1`); the separate branch is no longer merged |
| DMC packet filter | [Dutch-MeshCore `dmc-dev`](https://github.com/Dutch-MeshCore/MeshCore/tree/dmc-dev) (`e10bd6e3`) | port branch `mu/dmc-filter-ps18` | **repeater only, off by default and in dry-run mode** (after `filter on` it only counts until `filter dryrun off`), own fixes and defaults as in mups17; since mups18-5: advert limiter for 2048 origins, private watch channels, allow rules, minimum SNR; since mups18-4: hop limit per channel, group data (GRP_DATA) in the channel list, `filter path mode` (idea: [marcelverdult/meshcore_filter](https://github.com/marcelverdult/meshcore_filter)); new in mups18-5: hop filter `filter hop …` (taken over from the same project) |
| Mesh clock sync | [Dutch-MeshCore `dmc-dev`](https://github.com/Dutch-MeshCore/MeshCore/tree/dmc-dev) (commit `88871376`, author ElektroVodka) | port branch `mu/dmc-filter-ps18` | **new in mups18-5**, repeater only, **off by default**, see [Mesh clock sync](#mesh-clock-sync) |
| Airtime reserve for scoped floods | idea and design from [ACETyr/MeshCore](https://github.com/ACETyr/MeshCore) | port branch `mu/scoped-reserve-ps18` | same as mups17: **repeater only, off by default** |
| Own changes | branch `mu/mups18-own` | merge | default settings (radio preset, 10 % duty cycle, repeater values), this document; since mups18-4 also the cherry-picks from MeshCore `dev` `35379365` (CLI reply buffer, #3807) and `483b310a` (CC310 mutex, #3849 – no effect in mups, see below) |

### PR #2670 – partial port

Since mups18-5 the port follows PR head `4dbec471` (mups18-4: `9ef20a07`, mups18-1 to mups18-3: `33e17bbd`): resend of direct packets
(Dispatcher/Mesh/Packet), `max.resend` setting and statistics, non-invasive
channel check before a resend. **On by default** with `max.resend 2`, as in the PR
(`mups18-1` to `mups18-4`: `3`; existing devices keep their stored value);
switch off with `set max.resend 0`.

Left out on purpose up to mups18-3, because they conflict with RX power saving
(since PR head `9ef20a07` the PR itself no longer contains them; they moved to PR #2933):

- noise-floor median estimator (needs continuous RX sampling every 50 ms)
- RX-desync watchdog (the radio is legitimately not in RX mode while duty-cycling)

**Aligned with PR head `9ef20a07` (new in mups18-4):** the leftovers of the RX-desync watchdog in
`Dispatcher.cpp/.h` (dead code in mups) are removed, and `get max.resend` on the companion now also
shows the resend ratio, as in the PR. Since mups18-5 the default `max.resend` is the PR's `2`
again; the port differs from the PR only by the RX power saving guard described below and a
diagnostic hook for `get resend.hops`.

**Changes of the PR since `9ef20a07` (new in mups18-5):**

- The extra resend on the final hop is also cancelled by an ACK that the destination sends as a
  **flood** (no return path to the sender); before, only a direct ACK cancelled it. Only the first
  copy of an ACK cancels. The ACK cannot be matched to the message.
- The 4 s limit for a busy channel now belongs to the one waiting packet: it ends when that packet
  leaves the queue, so the next one does not inherit the wait.

- A queued resend is cancelled only by a copy heard **further down the path**; a copy from upstream
  no longer cancels it.
- A resend is **never forced** onto a busy channel: after 4 s it gets the check of a first
  transmission and is sent if that is clear, otherwise it is dropped.
- A next hop whose forward was not overheard for 3 packets in a row (counted at the second resend)
  gets only **one** resend per packet until a forward of it is overheard again.
- ACK duplicates are detected by CRC plus attempt byte, so a late retry of a message is not
  mistaken for a duplicate.

**Resend diagnostics (repeater):** `get resend.hops` shows per next hop how many resend sequences
were started, cancelled and ended (all resends sent, nothing heard); a fourth figure appears when
resends were dropped because the channel stayed busy, e.g. `6ABCAD 38/30/7/1`. `get resend.late` shows how
many of the ended ones were answered within 60 s after all, with average and maximum delay, e.g.
`89D343 3/4 2.4/5.1s`. `dest` is the final hop; its late ACKs cannot be tied to a message and are
approximate. Both are reset by `clear stats` or a reboot and do not change how packets are resent.

Differences to the mups17 port:

- **`Mesh.cpp`:** merged with v1.18.0 change #3573 – the direct retransmit
  delay is computed before the node removes itself from the path (as in
  v1.18.0), so relayed ACKs get the direct TX delay too.
- **RX power saving guard (new):** the resend channel check of repeater and
  room server skips the RSSI read while RX power saving has the chip in its
  sleep phase – the same condition the PowerSaving code uses for its own SPI
  probes (`isRxPowerSavingSleeping()` in `RadioLibWrappers.h`). A packet being
  received still blocks the resend.
- **Companion:** `get/set max.resend` is part of the official command handler,
  so it works in the rescue CLI and the companion CLI.
- **Busy-wait timer reset (`Dispatcher::checkSend()`):** own fix since mups18-2, part of the PR
  itself since mups18-5 (`fcd40e7a`, see above): a queued resend that is removed while it waits
  for a free channel no longer leaves its start time behind.
- **TRACE packets (new in mups18-3, contributed by Sebastian van de Meer in
  [#25](https://github.com/m0urs/MeshCore/pull/25) and [#26](https://github.com/m0urs/MeshCore/pull/26)):**
  a queued resend of a TRACE forward is now cancelled when the downstream forward
  is overheard. Before, the TRACE branch never reached the cancel check, so every
  relay in the middle of a trace path re-sent each trace up to `max.resend` times.
  The last forwarding hop before the trace destination now sends once through the
  normal channel check; before, it was treated as a resend (resend channel check,
  counted in `get max.resend`). Both issues are in upstream PR #2670 as well and
  were reported there.

### DMC packet filter

Updated to the Dutch-MeshCore state `e10bd6e3` (mups18-4: `7df3767c`, mups18-1: `ecfb2d41`, mups17: `34d1c16f`): the Dutch
refactoring (shared `MessageContent.h`, rule and path list editing) and their
fix that builds the rate limiters from the active prefs are included. Same own
changes as in mups17: channel block by key, limiters in sync (now via the Dutch
`initLimiters()`), own defaults in `examples/simple_repeater/FilterDefaultsMups.h`. See
[MUPS17.md](https://github.com/m0urs/MeshCore/blob/mups17-release/MUPS17.md#dmc-packet-filter)
and [`docs/packet_filter_reference.md`](docs/packet_filter_reference.md).

**Two defaults protect a new install:** the filter is switched **off**, and **dry-run is on**.
After `filter on` the repeater therefore only *counts* what it would drop (`filter stats` marks
this with `(dry-run)`) and still forwards everything. Look at the statistics first, then switch
to real filtering with `filter dryrun off`. `filter reset` restores these defaults, including
dry-run on. A repeater that already has a stored `/filter_prefs` keeps its current settings.

**Channel list defaults (new install / `filter reset`):** `#bot`, `#bots` (new in mups18-5), `#test`,
`#ping` and `#wetter` are forwarded below 3 hops, `#wardriving` is never forwarded. A repeater with
stored filter settings keeps its list; add the new entry there with `filter channel add #bots hops 3`.

**Hop limit defaults (new install / `filter reset`):** REQ (00), RESPONSE (01) and ANON_REQ (07) are limited to
**5** hops (6 in mups18-1); all other packet types have no filter hop limit (`flood.max` applies). The filter
stays off and in dry-run until you switch it on.

**Other filter defaults (new install / `filter reset`):** advert window `filter advert` **120** hours (new in
mups18-5, before: 24), message age `filter age` **30** minutes, malformed scan **on**, no rate limits, minimum
path hash size 1, no minimum SNR. The full list is in
[`docs/packet_filter_reference.md`](docs/packet_filter_reference.md#mups-default-configuration). A repeater with
stored filter settings keeps its window; set it there with `filter advert 120`. With 120 hours a changed advert
(new name or position) of a node that already passed is not forwarded again until its window has run out.

**What the hop limit for 00, 01 and 07 affects.** These types are what the app sends as flood whenever no
path is known: path discovery (always a flooded `REQ` with a telemetry request), status, telemetry and other
requests (`REQ`), and the login (`ANON_REQ`). This applies to every contact, not only to repeaters. With the
filter on and `filter dryrun off`, a repeater does not forward these floods once they have passed 5 repeaters;
messages (`TXT_MSG`) and other types are forwarded up to `flood.max`. Replies to flooded requests come back
as path return (`PATH`, type 08), which has no filter hop limit. The limit only matters if it is lower than
`flood.max` (checked first); for floods without region, `flood.max.unscoped` applies before the filter anyway.
The value 5 is deliberate: requests and responses are a large share of the forwarded traffic, and repeaters
more than 5 hops away cannot be administered reliably anyway. To allow more, set `filter hops 0 <n>`,
`filter hops 1 <n>` and `filter hops 7 <n>` on the repeater.

**Advert limiter (new in mups18-5, from Dutch-MeshCore):** instead of a list of origins (mups18-4: 1024
entries) the limiter now keeps compact bit patterns in 8 time slices: fixed 4 KB RAM, sized for **2048**
origins per window (`filter advert <h>`). A repeat inside the window is always caught; rarely (about 2 in
100 at 2048 origins, according to the author) a node that never passed is held back too. An origin is held
back for at least the window and at most 1/7 of it longer. Changing the window or rebooting forgets all
origins. `filter stats advert` shows `cache x/2048`.

**Further filter additions (new in mups18-5, from Dutch-MeshCore, all unused until configured):**

| Command | Effect |
|---|---|
| `filter watch add <name> <32\|64 hex>` | private channel for the sender/text rules and `filter age` (not for `filter channel`); the key is stored in `/filter_prefs` and never shown |
| `filter allow add\|remove <sender> [channel]` / `filter allow list` / `filter stats allow` | senders the sender and text rules let through (8 entries) |
| `filter snr <dB>\|off` / `filter stats snr` | do not forward floods heard below this SNR; default off |
| rule patterns | `[a-z]`, `{n,m}`, `a\|b`, `$`, `\` in sender and text rules. A stored rule containing one of these characters changes its meaning |

**Extensions (new in mups18-4, own code in `examples/simple_repeater/FilterMupsExt.h`; idea from
[marcelverdult/meshcore_filter](https://github.com/marcelverdult/meshcore_filter)):**

- **Hop limit per channel:** `filter channel add <#name> hops <N>` (N = 1-64) forwards a listed channel
  only while the packet has made fewer than N hops; without `hops` the channel is blocked as before.
  Adding a listed channel again changes its setting; `filter channel list` marks a limit as `<3h`.
- **Group data:** the channel list now also covers group data (`GRP_DATA`), not only group texts.
  A channel that is already blocked therefore blocks its group data too.
- **Channel by hash byte (new in mups18-5):** `filter channel add hash 0xNN [hops <N>]` blocks a channel
  whose name and key are unknown, e.g. `0xe6`. It drops every channel with that byte; `0x11` (Public)
  is refused. Remove such entries before going back to older firmware.
- **`filter path mode any|last`:** `any` (default, behaviour as before) compares every path entry when
  the packet is about to be forwarded, after it was marked as seen. `last` compares only the last path
  entry, i.e. the neighbour the packet was heard from, when the packet arrives and **before** it is
  marked as seen: the same message through another neighbour is still received and forwarded. A packet
  dropped in mode `last` is not processed by the repeater at all; ACL contacts stay exempt, dry-run
  counts instead of dropping. One setting for all `filter path` entries.
- **Storage:** hop limits and path mode are kept in the new file `/filter_mups` (magic, version, fixed
  size), so `/filter_prefs` stays exactly in the Dutch layout. A missing or damaged `/filter_mups` gives
  the previous behaviour (path mode `any`, every listed channel fully blocked). `filter reset` resets both
  files.

**Hop filter (new in mups18-5):**

> **Careful, two similar commands:** `filter hop …` (**without s**) blocks floods by **which repeaters**
> are in their path. `filter hops <type> <n>` (**with s**) limits **how far** a packet type may travel.
> The name `filter hop` was kept so that it matches the firmware it comes from. Typing
> `filter hops add|del|remove|list|clear` replies with a hint to the right command.

Taken over from [marcelverdult/meshcore_filter](https://github.com/marcelverdult/meshcore_filter)
(`27f72aaf`, MIT; rule logic in `examples/simple_repeater/HopFilter.h`, mups integration in
`FilterHopMups.cpp`). Up to 8 rules, each naming one repeater or two neighbouring ones (first 3 bytes of
the public key):

| Command | Effect |
|---|---|
| `filter hop add <A>` or `add <A>,<B>` | block floods whose path **ends** with `A` (or `A`, `B`) = heard from that repeater (default `end`) |
| `filter hop add start <A>[,<B>]` | block floods whose path begins with it |
| `filter hop add path <A>,<B>` | block floods in which `A` is directly followed by `B` anywhere |
| `filter hop list [page]` | rules with drops, split by path hash size 1/2/3 bytes |
| `filter hop del [end\|start\|path] <A>[,<B>]` / `filter hop clear` | delete one rule / all rules |

A blocked flood is not taken in at all (neither processed nor forwarded, not marked as seen), so a copy
over another path still gets through. Only as many bytes are compared as the packet uses per path entry:
in 1-byte paths other repeaters with the same first byte are hit too. `start` and `path` rules can be
dodged or forged by a sender, the last path entry cannot. Differences to the original: switched by
`filter on|off` and `filter dryrun`, ACL contacts exempt, `filter hop clear` added, `filter reset` empties
the list. Rules are stored in `/hopfilter` (same file format).

Details: [`docs/packet_filter_reference.md`](docs/packet_filter_reference.md) (Hop filter, Path mode, Hop limit per channel).

**The packet filter of PowerSaving-v18 is switched off.** Since 2026-12-04 PowerSaving-v18 ships its own
packet filter (IoTThinks PR #40). mups keeps the DMC filter described here, because both use the CLI
command `filter`: the repeaters are built with `-D PACKET_FILTER=0` (`platformio.ini`).
[`docs/packet_filter.md`](docs/packet_filter.md) and `docs/packet_filter_builder.html` therefore do **not**
apply to mups.

Not taken over from `dmc-dev`: `dc.gate` / true TX duty window, the region fix for
transport code 0, the companion receive filter, companion SNMP / OTA – they are
outside the repeater packet filter. Also not taken over: fleet jobs, `radio2`,
`cpu.freq`, the LoRa firmware update design, and Dutch's battery gate and receive
duty cycle – PowerSaving-v18 has its own commands for those two (`battery`,
`radio.rxps`).

**Private watch channels – think before you add one.** `filter watch add <name> <key>`
stores the channel key on the repeater (`/filter_prefs`). No command shows the key,
but every admin of the repeater can see the channel name and hash byte, can add
sender and text rules for it and read their drop counters, and thereby learn
something about its content. Whoever can install other firmware on the repeater
(`start ota`) or has the device in hand must be assumed to be able to get the key.
Add a private channel only to a repeater where you trust everyone with that access.

### Path filters: which one for what

Three commands look at the path of a flood packet. They answer different questions:

| | `filter path` | `filter hop` | `filter hops` |
|---|---|---|---|
| Question | Is repeater X in the path? | Is repeater X (or the pair X, Y) at a certain **place** in the path? | **How far** has a packet of this type travelled? |
| Example | `filter path add a1b2c3` | `filter hop add a1b2c3` | `filter hops 00 5` |
| A rule names | 1–4 bytes of a key (2–8 hex digits) | one or two repeaters, at least 3 bytes each (6 hex digits) | a packet type and a number (0–64, 64 = no limit) |
| Number of rules | 8 prefixes | 8 rules | one limit per packet type |
| Place in the path | anywhere (mode `any`) or last entry (mode `last`) | `end` (default), `start`, `path` (pair anywhere) | – |
| What a hit does | mode `any`: not forwarded, but marked as seen. Mode `last`: not taken in at all | not taken in at all | not forwarded (the repeater still processes it) |
| Same message over another path | `any`: lost as a duplicate. `last`: accepted | accepted | lost as a duplicate |
| Drop counters | `filter stats path` | `filter hop list` | `filter stats hops` |
| Origin | Dutch-MeshCore; `path mode` is a mups addition (idea: marcelverdult) | marcelverdult/meshcore_filter | Dutch-MeshCore |

All three only act on **flood** packets, only with `filter on`, and only count while
`filter dryrun on`. Direct-routed packets are never dropped. Requests, responses,
messages, logins and path returns to or from a contact in the repeater's ACL are
exempt.

#### Which one to use

| You want to | Use |
|---|---|
| ignore a **neighbour** | `filter hop add <A>` |
| ignore floods that **start** at a repeater, or that passed a **pair** of repeaters | `filter hop add start …` / `filter hop add [path] <A>,<B>` |
| not forward anything that passed **one repeater, wherever** it is in the path | `filter path add <hex>` (mode `any`) |
| block by a **1 or 2 byte** ID, or hit **only** paths wide enough for the whole prefix | `filter path add <hex>` (mode `any`) |
| limit **how far** packets of a type travel | `filter hops <type> <n>` |

**`filter path mode last` is not needed for new rules.** `filter hop add <A>` does the
same job, and also catches 1 and 2 byte paths. The mode stays for setups made with
`mups18-4`. It applies to **all** `filter path` rules at once.

To move a 3-byte rule from `mode last` to the hop filter:

```text
filter hop add a1b2c3
filter path remove a1b2c3
```

Note that the new rule also hits shorter paths (see the table below). Switch back with
`filter path mode any` only when the remaining `filter path` rules may match
**anywhere** in a path, because from then on they block more than before.

#### Reading a path

Each repeater appends its own ID to the path. The first entry is the repeater nearest
to the sender, the **last entry is the neighbour your repeater heard the packet from**:

```text
sender -> C (0d0e0f) -> B (d4e5f6) -> A (a1b2c3) -> your repeater
path:     0d0e0f,       d4e5f6,       a1b2c3
          ^ start                     ^ end
```

The keys here and below are made up. Take the real ones from the contact details in
your app (or from `neighbors` for repeaters heard directly).

The **sender** of a flood decides whether each entry has 1, 2 or 3 bytes. This matters:

| Rule | 3-byte path | 2-byte path | 1-byte path |
|---|---|---|---|
| `filter path add a1b2c3` | hits A | never hits | never hits |
| `filter path add a1` | hits A **and every other repeater starting with `a1`** | same | same |
| `filter hop add a1b2c3` | hits A | compares `a1b2` | compares `a1` (hits others starting with `a1` too) |

#### Examples

**1. One neighbour keeps feeding unwanted floods into your area**, but you also hear
the rest of the mesh through other repeaters:

```text
filter hop add a1b2c3
```

Floods heard from A are ignored. The same message arriving through another neighbour
is still received and forwarded.

**2. Nothing that went through one repeater shall be forwarded**, wherever it is in
the path:

```text
filter path mode any
filter path add a1b2c3
```

With a 3-byte prefix this only catches 3-byte floods. `filter path add a1` catches all
path sizes, but also every other repeater whose key starts with `a1`. `filter hop`
cannot do this for a single repeater (`path` needs two).

**3. Floods that enter the mesh at one repeater** (C is the first one that relayed them):

```text
filter hop add start 0d0e0f
```

**4. Only the connection from B to A** shall be cut, because B is fine on other routes.
The first value is the one nearer to the sender:

```text
filter hop add d4e5f6,a1b2c3          floods you hear from A which A got from B
filter hop add path d4e5f6,a1b2c3     floods that went B -> A anywhere on their way
```

**5. Requests from far away shall not be repeated** (this is the mups default):

```text
filter hops 00 5
```

Requests (type `00`) are forwarded only while they have made fewer than 5 hops. This
is independent of which repeaters they passed. The general `flood.max…` settings of
MeshCore are checked first, so for adverts the mups default `flood.max.advert 3`
already is the tighter limit.

#### Try it first

The filter of a new install is off and in dry-run. For a configured repeater:

```text
filter dryrun on            nothing is dropped now - by ANY filter rule, not only the new one
filter hop add a1b2c3
filter hop list             wait a while, then look at the counters (1/2/3-byte paths)
filter dryrun off           drop for real
filter hop del a1b2c3       remove the rule again if it hits the wrong traffic
```

#### Pitfalls

- `filter hop` (rules about repeaters) and `filter hops` (distance per type) differ
  by one letter.
- `filter hop clear` removes **all** hop rules, `filter reset` resets the whole filter.
- `filter hop del` needs the same place and the same number of repeaters as the rule
  (`filter hop del start 0d0e0f`).
- `start` and `path` rules rely on entries a sender can forge or avoid. Only the last
  entry is added by the neighbour you actually heard.
- A rule on your only link to a part of the mesh cuts off the floods from there,
  which can include logins and path discovery (unless exempt through the ACL).
  Direct-routed packets are not affected.
- Two rules on neighbouring repeaters can remove every route for some packets. Add
  one rule at a time and watch the counters.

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
| [PR #3595](https://github.com/meshcore-dev/MeshCore/pull/3595), AkkerKid | nRF52 clock / uptime fix |
| [ACETyr](https://github.com/ACETyr/MeshCore) | idea and design of the airtime reserve for scoped floods |

The authors of the other pull requests are listed with the links in the table above.

### Airtime reserve for scoped floods

Unchanged from mups17 (`set fwd.scoped.reserve <0-100>`, default `0` = off,
`get fwd.scoped.stats`). See
[MUPS17.md](https://github.com/m0urs/MeshCore/blob/mups17-release/MUPS17.md#airtime-reserve-for-scoped-floods).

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
PR #1349, PR #2834, PR #3260, PR #3536, `outpath` (only when set), PR #3595, the fixes from MeshCore `dev`
and the noise-floor fix (IoTThinks PR #36).
The internal parts of PR #2670 (separate ACK de-duplication table, packet
hash cache) are always compiled in; with `max.resend 0` no resend is ever
scheduled.

### Changes compared to mups17

| Topic | mups17 | mups18 |
|---|---|---|
| Base | PowerSaving-v17, MeshCore v1.17.1 | PowerSaving-v18, MeshCore v1.18.0 |
| Companion power saving | yes (fixed `balanced` profile) | from PowerSaving-v18: `powersaving on\|off` (default on), RX duty cycle default `balanced` (level 6, preamble 16) with the full `radio.rxps` commands; ESP32 BLE builds: BLE sleep and CPU 10–80 MHz without light sleep; nRF52: sleeps when idle |
| `outpath` (repeater) | from PowerSaving-v17 | mups18-1 to mups18-3: from PR #2586; since mups18-4: from PowerSaving-v18 again (IoTThinks PR #28, same code as PR #2586) |
| WiFi credentials (WiFi companion) | own: `/wifi_config` via rescue CLI (PR #2706 / #2720 adapted) | **official** v1.18.0 commands `set wifi.ssid` / `set wifi.pwd` etc. (see below); own solution dropped |
| `af` / `dutycycle` on the companion | own rescue CLI commands | **official**: shared radio command set in v1.18.0, available in the rescue CLI **and** the companion CLI (see below); own code dropped |
| `get cad` channel busy counter | own fix (#24) | counted by PowerSaving-v18 itself; own fix dropped |
| Companion rescue CLI CRLF / LF fix | own fix | not taken over yet – to be tested with the v1.18.0 rescue CLI first |
| `get pin` (companion) | own rescue CLI command | dropped (`set pin` exists) |
| `max.resend` on the companion | own rescue CLI command | in the official command handler (rescue CLI **and** companion CLI) |
| Resend channel check in the RXPS sleep phase | reads RSSI without guard | RSSI read skipped in the sleep phase (see PR #2670 above) |

---

## Additional and changed CLI commands (compared to MeshCore `main`)

Full syntax and details: [`docs/cli_commands.md`](docs/cli_commands.md).

### New commands

| Command | Applies to | Source | Description |
|---|---|---|---|
| `get radio.rxps` / `set radio.rxps …` | all roles | PowerSaving-v18 | RX duty-cycle power saving (companions since PowerSaving-v18) |
| `powersaving` / `powersaving on\|off` | Companion | PowerSaving-v18 | Shows / switches the companion power management (default `on`), saved in the preferences. ESP32 BLE builds: BLE sleep and CPU frequency 10–80 MHz (no light sleep), applied immediately; switched off: fixed CPU frequency. nRF52: sleep when idle. Independent of `set radio.rxps`. |
| `get reboot.interval` / `set reboot.interval <hours>` | Repeater, Sensor | PowerSaving-v18 | Periodic reboot, `0` = off (default) |
| `battery` / `battery off` / `battery <suspend-mV> <resume-mV>` | Repeater | PowerSaving-v18 | Battery-controlled forwarding, off by default, see [`docs/battery-forwarding.md`](docs/battery-forwarding.md) |
| `get radio.fem.rxps` / `set radio.fem.rxps on\|off` | Repeater, Room Server (Heltec V4.3, V4.3 R8, Wireless Tracker V2) | PowerSaving-v18 | LNA bypass while the radio sleeps in RX power saving, default `on`, see [`docs/cli_commands.md`](docs/cli_commands.md) |
| `powerlog` | Repeater, Room Server, Sensor | PowerSaving-v18 | Last reset reason; on nRF52 also last shutdown reason and boot voltage |
| `sensor` | Repeater, Room Server, Sensor | PowerSaving-v18 | Shows the I2C and GPS pins of the board and whether GPS is configured |
| `get cad` | all roles | PowerSaving-v18 | Shows `on`/`off` and the channel-busy counter (`channel busy` = CAD scans that detected activity, so one waiting packet can add several). **Repeater, mups:** the reply also shows `blocked <n>` (send attempts that found the channel busy and had to wait = busy episodes) and `forced <n>` (first transmissions started anyway after the 4 s busy limit; resends are never forced, see `get resend.hops`). Example: `> on; channel busy: 812, blocked 57, forced 2`. Counted since boot / `clear stats`. |
| `get rx.errors` / `get rx.errors snr\|rssi\|len\|last` | Repeater | own | Receive errors by cause (`ok`, `crc` split into `pay`/`hdr`/`unk`, `other`, `err share`), histograms by SNR, RSSI and frame length, and the latest damaged frames; usable remotely. Example: `> ok 2745, crc 377 (pay 372, hdr 5, unk 0), other 0 (last 0), err share 12%`. Counted since boot / `clear stats`. Explanation of every option and how to read the results: [Diagnosing receive errors](#diagnosing-receive-errors-and-channel-access-repeater). |
| `get outpath [path]` / `set outpath <hop1,hop2,…\|path\|direct\|clear\|flood>` | Repeater (remote admin only) | PowerSaving-v18 (= PR #2586) | Override the direct reply path to the logged-in client; `get/set outpath path` uses the path observed after the client's latest flood login |
| `clock mesh …` | Repeater | Dutch-MeshCore | Set an unset clock from signed adverts, off by default, see [Mesh clock sync](#mesh-clock-sync) |
| `filter …` | Repeater | DMC packet filter | see `docs/packet_filter_reference.md` |
| `filter hop add\|del\|list\|clear` | Repeater | meshcore_filter | Block floods by the repeaters in their path; **not** the same as `filter hops` (see [DMC packet filter](#dmc-packet-filter)) |
| `get max.resend` / `set max.resend <0-3>` | all roles | PR #2670 | Max. resend attempts for direct packets, `0` = off, default `2`. `get` also shows the resend ratio (repeater; companion since mups18-4). |
| `set fwd.scoped.reserve <0-100>` / `get fwd.scoped.reserve` / `get fwd.scoped.stats` | Repeater | own (idea: ACETyr) | Airtime reserve for scoped floods |

### Diagnosing receive errors and channel access (Repeater)

These commands exist only in the repeater firmware and also work remotely
(from the app's command line); the `stats-*` commands are serial only. They
help to find out **why** a repeater shows many "Received Packet Errors" in the
app. They do not change any radio behaviour.

#### What is counted

Every time the radio chip reports "a frame was received" the driver reads it.
Frames that arrive correctly are counted as `ok` (this is the "received
packets" figure of the statistics, duplicates included). Frames for which the
read failed are errors:

| Counter | Meaning |
|---|---|
| `ok` | Frames received correctly |
| `crc` | Frames the driver reported as CRC mismatch. Split into `pay`, `hdr`, `unk` (see below) |
| `pay` | **Payload CRC error**: the LoRa header was valid, the data part was damaged. Typical for weak signals, collisions with other transmitters and interference during the frame |
| `hdr` | **Header error**: the chip could not decode a valid LoRa header. Rare (a few per thousand) because the chip usually does not report such frames at all |
| `unk` | The chip could not say whether it was payload or header (chips without interrupt flags). Stays `0` on SX126x |
| `other` | Other read errors (for example `-705` = SPI timeout); `(last <code>)` shows the RadioLib code of the latest one, `0` = none. A value above 0 points to a hardware or wiring problem and not to radio interference |
| `err share` | `(crc + other) * 100 / (ok + crc + other)`, rounded **down** to whole percent (11.9 % is shown as 11 %) |

All counters start at 0 at boot and are reset by `clear stats`. Not reset by
`clear stats`: the airtime counters (TX/RX) on the statistics page; they run
since boot. Frames of length 0 and frames the chip never reported (for example
a preamble without a valid header) are not counted anywhere.

#### Command reference

| Command | Output | How to use it |
|---|---|---|
| `get rx.errors` | `> ok 2745, crc 377 (pay 372, hdr 5, unk 0), other 0 (last 0), err share 12%` | Overall picture. One look tells whether errors are a rare effect or the majority |
| `get rx.errors snr` | `> snr ok 528,739,724,480,275 pay 163,78,90,41,0 hdr 3,1,0,0,1 [<=-10,<=-5,<=0,<=5,>5 dB]` | Frames sorted by signal-to-noise ratio of the frame. Five buckets; the limits are printed at the end of the reply |
| `get rx.errors rssi` | `> rssi ok … pay … hdr … [<=-120,<=-110,<=-100,<=-90,>-90 dBm]` | Same, sorted by signal strength (packet RSSI, averaged over the frame) |
| `get rx.errors len` | `> len ok … pay … hdr … [<=30,<=60,<=100,<=160,>160 B]` | Same, sorted by the frame length in bytes (including header and path) |
| `get rx.errors last` | `> last 61s/-121/-7.5/49/011B567A 81s/-108/5.0/121/11073223 …` | The latest damaged frames, newest first (up to 6 are kept, as many as fit into the 150-character reply are shown). Each entry: `<age in s>/<RSSI dBm>/<SNR dB>/<length B>/<first 4 bytes in hex>`. Prefix `h` = header error, `u` = unknown, no prefix = payload error. `> last: none since boot / clear stats` if there is nothing yet |
| `get cad` | `> on; channel busy: 137, blocked 134, forced 1` | Channel access, see the end of this section |
| `clear stats` | `(OK - stats reset)` | Starts a new measurement: resets all counters above and the channel counters. Note the time |

Each histogram line has three groups of five numbers (buckets 1 to 5, in the
order of the limits printed at the end): `ok` = good frames, `pay` = payload
errors, `hdr` = header errors.

#### How to read the histograms

For every bucket calculate the **error rate = pay / (ok + pay)**. A single bucket with
few frames means little; look at buckets with several hundred frames.

| What you see | What it usually means |
|---|---|
| High error rate only in the weakest SNR bucket (`<= -10 dB`, around the SF8 demodulation limit of about -10 dB), falling steadily to almost 0 at `> 5 dB` | Normal weak-signal errors on a clean channel |
| High error rate (clearly above 40 %) even in good buckets (SNR `> -5 dB`, RSSI `> -110 dBm`) | The frame was strong enough but still damaged: interference or collisions, not just weak signals |
| Error rate rises strongly with the frame length (for example 10 % at `<= 60 B` but 90 % or more at `> 160 B`) | The damage happens somewhere **during** the frame (longer frames have more chances to be hit): bursts of interference or colliding transmitters |
| One RSSI bucket with many errors and almost no good frames | A foreign signal at that level; compare the same bucket at another place or time |
| `hdr` consistently 0 | Normal: the chip rarely reports header errors |

These are hints and not proofs: the same pattern can have more than one cause.
SNR and RSSI of a damaged frame are the values the chip stored for that frame;
on an SX1262 they behave plausibly (on a clean channel the error rate falls
with the SNR), but this was not verified against a reference measurement.

#### How to read `get rx.errors last`

The 4 bytes are the (possibly damaged) **start of the frame** and show what the
sender looks like.

- **Byte 1 = header.** Bits 0-1 = route: `0` transport flood, `1` flood, `2` direct,
  `3` transport direct. Bits 2-5 = payload type: `0` REQ, `1` RESPONSE, `2` TXT_MSG,
  `3` ACK, `4` ADVERT, `5` GRP_TXT, `6` GRP_DATA, `7` ANON_REQ, `8` PATH, `9` TRACE,
  `A` MULTIPART, `B` CONTROL, `F` RAW_CUSTOM. Bits 6-7 = version: only `0` is valid.
  Examples: `01` = flood REQ, `11` = flood ADVERT, `21` = flood PATH, `14` = transport-flood GRP_TXT.
  A first byte such as `41`, `54` or `C5` (version bits not 0) shows that the start of this frame itself is damaged.
- **Transport routes** (`0` and `3`) have 4 transport-code bytes after byte 1; the path byte follows after them.
- **Path byte** (byte 2 for plain flood/direct routes): bits 6-7 = hash size minus 1, bits 0-5 = number of hops. `86` = 3-byte hashes, 6 hops (18 path bytes); `4A` = 2-byte hashes, 10 hops.
  Expected frame length = 1 (+ 4 for transport routes) + 1 + hops x hash size + payload.
- **Path bytes** (after the path byte) start with the hash of the first relay. The same start in several entries means the same packet was heard several times, usually from different relays.
- **Reading the values:** an entry with a valid first byte and weak signal (RSSI around -120 dBm, SNR at or below -10 dB) is an ordinary weak-signal error. An entry that is strong (SNR above 0 dB) and still damaged hints at interference or a collision.

#### Channel access (`get cad`)

| Field | Meaning |
|---|---|
| `on` / `off` | Hardware CAD (channel activity detection) before sending |
| `channel busy` | CAD scans that detected activity (one waiting packet can add several) |
| `blocked` | Send attempts that found the channel busy (a packet in reception, a CAD hit or the RSSI gate) and had to wait = busy episodes |
| `forced` | Transmissions started anyway after the 4 s busy limit (not resends: those are sent only if the channel is then clear, otherwise dropped and counted in `get resend.hops`). A few per day were seen on a repeater with a clean channel; many forced sends mean the channel was often busy for 4 s or longer |

Counted since boot or `clear stats`.

#### Recommended measurement

1. `clear stats`; note the time on **one** clock (for example your phone). The repeater clock (`clock`) shows UTC.
2. Wait until at least 1000 good frames have arrived (about one to two hours on a busy repeater).
3. Run `get rx.errors`, `get rx.errors snr`, `get rx.errors rssi`, `get rx.errors len`, `get rx.errors last`, `get cad`, and note the time again.
4. Per hour = counter / hours. Compare periods only with the same settings (power saving, rxgain, CAD, antenna and place unchanged); repeat at another time of day, because errors follow the traffic.

#### Example (one RAK4631 repeater, EU 62.5 kHz SF8)

| | disturbed period | clean period |
|---|---|---|
| `err share` | 58 % (ok 3087, crc 4367) | 11 % (ok 11959, crc 1588) |
| error rate by length, `<= 30 B` … `> 160 B` | 30 %, 47 %, 73 %, 96 %, 98 % | 9 %, 10 %, 12 %, 16 %, 20 % |
| error rate by SNR, `<= -10 dB` … `> 5 dB` | 81 %, 56 %, 53 %, 48 %, 32 % | 25 %, 10 %, 13 %, 7 %, 2 % |
| good / damaged frames per hour | about 330 / 470 | about 800 / 110 |

In the disturbed period frames with good SNR were still damaged and long frames
almost never survived; in the clean period the errors are concentrated in the
weakest SNR bucket. The cause of the disturbed period was not identified.

### Companion: official v1.18.0 commands used instead of own ones

In v1.18.0 the companion handles CLI commands in one place. The same
commands work in the **rescue CLI** (serial console) and in the **companion
CLI** (protocol command `CMD_RUN_CLI_COMMAND`, protocol V14+).

| Command | Description |
|---|---|
| `get af` / `set af <0-9>` | Airtime factor |
| `get dutycycle` / `set dutycycle <1-100>` | Duty cycle in percent (sets `af = 100/dc - 1`); EU: `set dutycycle 10` |
| `get cad` / `set cad on\|off` | Hardware CAD before TX |
| `get max.resend` / `set max.resend <0-3>` | Resend attempts for direct packets (PR #2670, added by mups), `0` = off |
| `set pin <pin>` | BLE PIN |
| `set wifi.ssid <ssid>` / `get wifi.ssid` | WiFi SSID (WiFi-capable builds, e.g. Heltec V3); reboot to apply |
| `set wifi.pwd <pwd>` / `get wifi.pwd` | WiFi password; **`get wifi.pwd` shows it in plain text** |
| `set wifi.enabled 0\|1` / `get wifi.enabled` | Switch the WiFi interface off/on; reboot to apply |
| `set wifi.clear` | Delete stored SSID and password (back to the compiled-in values) |
| `get wifi.status` / `get wifi.ip` | Connection state / IP address |

Without stored credentials the compiled-in `WIFI_SSID` / `WIFI_PWD` from
`platformio.ini` are used. WiFi starts only if `wifi.enabled` is `1` (default)
and an SSID is known – builds without a compiled-in SSID (e.g. the Heltec V3
BLE companion) keep WiFi off until `set wifi.ssid` is used. The mups17 commands `wifi_ssid`, `wifi_pwd`,
`wifi_commit`, `wifi_show`, `wifi_clear` and the file `/wifi_config` no
longer exist; credentials have to be set again with `set wifi.ssid` /
`set wifi.pwd` after switching from mups17.

### Changed behaviour

Same as mups17 for PR #3536, PR #3260, PR #2834 and PR #1349 – see
[MUPS17.md](https://github.com/m0urs/MeshCore/blob/mups17-release/MUPS17.md#changed-behaviour).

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
- **CLI reply buffers (#3807):** stack-buffer overflow in the CLI reply buffers fixed (Repeater, Room
  Server, Sensor, Companion).
- **Packet filter: group data (Repeater):** channels on the `filter channel` list now also block group
  data (`GRP_DATA`). Only relevant with the filter on and `filter dryrun off`. New options: hop limit
  per channel and `filter path mode` (see [DMC packet filter](#dmc-packet-filter)).
- **CC310 mutex (#3849):** taken over as in MeshCore `dev`, but without effect in mups: PowerSaving-v18
  has the CC310 hardware crypto (`USE_CC310_HW_CRYPTO`) switched off.

**Packet filter: `filter age` also applies to the future (Repeater, since mups18-2).** Taken over from Dutch-MeshCore (`47d3d2de`). Up to mups18-1 the age limit only dropped group texts stamped *before* the limit; a stamp in the future was never counted as old. Now a group text whose timestamp is more than the limit away from the repeater's clock is dropped in **either** direction. Example with `filter age 30` (the mups default): a message from a phone whose clock runs 40 minutes ahead is now dropped (and counted under `filter stats age`), before it was forwarded. Reason given by the Dutch project: a stamp set days into the future would otherwise never age out. Only relevant once the filter is on and `filter dryrun` is off; with the defaults (filter off, dry-run on) nothing is dropped. Code: `MessageAge::outsideLimit()` (was `tooOld()`), `docs/packet_filter_reference.md` describes it.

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

Applies when the stored settings contain no `cad` value (new install, or settings
written by mups17); a companion that already saved its settings with mups18 keeps
its stored value. Switch with `set cad on|off` in the companion CLI or rescue CLI.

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
| `mups18-4` | 2026-11-30 | [PowerSaving-v18](https://github.com/IoTThinks/MeshCore/tree/PowerSaving-v18) as of `3957b6f4`: `outpath` now from the base (PR #2586 removed from the list), BLE tuning and light sleep for ESP32 companions, companion CLI `buzzer`, RXPS timer fix, board changes. New: PR #3595 (nRF52 clock/uptime jump), fixes from MeshCore `dev` (#3950, #3926, #3903, sec patch, #3835, #3945), noise-floor fix IoTThinks PR #36 (ahead of PowerSaving-v18), CLI reply buffer fix #3807, CC310 cherry-pick (no effect). PR #2670 port aligned with PR head `9ef20a07` (companion resend ratio). Packet filter: advert cache 1024 (was 256), hop limit per channel (`filter channel add <#name> hops <N>`), group data in the channel list, `filter path mode any|last`, new file `/filter_mups`. Docs: what the filter hop limit for REQ/RESPONSE/ANON_REQ affects. |
