# MeshCore Simple Repeater Packet Filter

## Overview

The filter can selectively block forwarded packets based on:

* Hop count
* Per-packet-type rate limits
* Per-origin advert window (each node's advert at most once per N hours)
* Minimum SNR of a received flood
* Blocked path prefixes (isolate one upstream repeater)
* Minimum path hash size
* Name of a group channel
* Sender name or message text of a group text (block, throttle, or dose),
  with allow exceptions for senders that must always get through
* Malformed group text messages
* Packet type

A **dry-run** mode counts every drop but still forwards, so a setting can be
sized before it is enforced. Every drop also adds the packet's estimated
time-on-air to a **saved airtime** counter.

The filter is **disabled by default**. All defaults are listed under
[mups default configuration](#mups-default-configuration).

> ## ⚠️ Dry-run is ON by default
>
> After `filter on` the repeater **only counts and drops nothing** until you enter
> `filter dryrun off`. Repeaters with stored filter settings keep their own setting
> (settings written by firmware without dry-run load with dry-run **off**):
> check with `filter dryrun`.

This is the filter of [Dutch-MeshCore](https://github.com/Dutch-MeshCore/MeshCore)
(`dmc-dev`, state `e10bd6e3`) with additions of mups, marked "(mups)". The
`filter path mode` and the hop limit per channel follow ideas of
[marcelverdult/meshcore_filter](https://github.com/marcelverdult/meshcore_filter);
the hop filter is taken over from that project. The packet filter of PowerSaving-v18
is switched off in mups (both use the command `filter`), so `docs/packet_filter.md`
and `docs/packet_filter_builder.html` do **not** apply.

Not taken over from `dmc-dev`, as they are outside the repeater packet filter:
`dc.gate` / true TX duty window, the region fix for transport code 0, the companion
receive filter, companion SNMP / OTA, fleet jobs, `radio2`, `cpu.freq`, the LoRa
firmware update design, and Dutch's battery gate and receive duty cycle
(PowerSaving-v18 has its own commands for those two: `battery`, `radio.rxps`).

Direct-routed packets bypass the filter. Priority packets involving known ACL contacts are also exempt.

Configuration and statistics are kept apart. Every `filter <setting>` command
shows and changes a setting; every `filter stats <topic>` command reports what
that setting actually dropped. See [Statistics](#statistics).

---

# Command Overview

| Command | Purpose |
| ------- | ------- |
| `filter` | Status and the drop totals per reason |
| `filter help` | List every subcommand |
| `filter on` / `filter off` | Enable or disable filtering |
| `filter reset` | Restore all settings to the [mups defaults](#mups-default-configuration) |
| `filter dryrun` | Current dry-run state |
| `filter dryrun on` / `filter dryrun off` | Count drops without dropping (see [Dry-run](#dry-run)) |
| `filter types` | List the packet type IDs |
| `filter count` | Hop and rate drops per packet type |
| `filter hops` | Current hop limits |
| `filter hops <type> <max_hops>` | Set a hop limit |
| `filter rate` | Current rate limits (incl. soft cutoff) |
| `filter rate <type> <limit> <secs> [soft]` | Set a rate limit (optional soft cutoff) |
| `filter channel list` | Blocked channels |
| `filter channel add [hash] <#name> [hops <N>]` / `filter channel remove <#name>` | Block a channel (by key, or by hash byte only), or forward it only below N hops (mups); unblock it |
| `filter hash` | Current minimum path hash size |
| `filter hash <bytes>` | Set the minimum path hash size |
| `filter malformed` | Current malformed scan state |
| `filter malformed on` / `filter malformed off` | Enable or disable the malformed scan |
| `filter advert` | Current per-origin advert window and cache fill |
| `filter advert <hours>` | Set the window (0-720 h; 0 = off) |
| `filter advert clear` | Forget every remembered advert origin |
| `filter snr` | Current minimum SNR and its drops |
| `filter snr <dB>` / `filter snr off` | Do not relay floods heard below this SNR (-30 to 20 dB; see [Minimum SNR](#minimum-snr)) |
| `filter path list` | Blocked path prefixes |
| `filter path add <hex>` / `filter path remove <hex>` | Block or unblock a path prefix |
| `filter path mode` / `filter path mode any \| last` | Match any path entry (default) or only the last hop, before the packet is marked as seen (mups) |
| `filter hop list [page]` | Hop filter rules with their drops (mups, see [Hop filter](#hop-filter-mups)) |
| `filter hop add [end \| start \| path] <hexA>[,<hexB>]` | Do not take in floods whose path shows this repeater or pair of repeaters (mups) |
| `filter hop del [end \| start \| path] <hexA>[,<hexB>]` / `filter hop clear` | Delete one rule / all rules (mups) |
| `filter sender list` | Sender rules, in evaluation order |
| `filter sender add <name> [secs] [prob]` | Block, throttle or dose a sender (see [Sender and text rules](#sender-and-text-rules)) |
| `filter sender remove <name>` | Remove a sender rule |
| `filter text list` / `filter text add <pattern> [secs] [prob]` / `filter text remove <pattern>` | The same for message text |
| `filter watch list` | Channels the rules can read (Public plus the watch list) |
| `filter watch add <#name>` / `filter watch remove <#name>` | Add or remove a channel the rules read |
| `filter watch add <name> <hex key>` | Add a private channel by its key (see [Private channels](#private-channels)) |
| `filter allow list` | Allow exceptions |
| `filter allow add <sender> [channel]` / `filter allow remove <sender> [channel]` | Let a sender past the sender/text rules (see [Allow exceptions](#allow-exceptions)) |
| `filter age` | Current message age limit and its drops |
| `filter age <minutes>` / `filter age off` | Drop group texts stamped more than this far in the past or future (1-10080 min; see [Message age limit](#message-age-limit)) |
| `filter stats <topic>` | Drops for one topic, in detail |

The same list is available on the device:

```text
filter help
> filter [help|on|off|reset|dryrun|types|count|stats|hops|hop|rate|channel|hash|malformed|advert|path|sender|text|watch|allow|age|snr]
```

Commands that change a setting reply `> Filter: OK` unless noted otherwise.

---

# Enabling the Filter

Display the current status:

```text
filter
> Filter on: Blocked [ Hops: 326 | Rate: 0 | Channel: 41 | Hash: 0 | Malformed: 2 ] (dry-run)
```

Enable filtering:

```text
filter on
> Filter: on
```

> ## ⚠️ Dry-run is ON by default
>
> After `filter on` the repeater **only counts and drops nothing** until you enter
> `filter dryrun off`. Repeaters with stored filter settings keep their own setting
> (settings written by firmware without dry-run load with dry-run **off**):
> check with `filter dryrun`.

Disable filtering:

```text
filter off
> Filter: off
```

Reset all settings to the [mups defaults](#mups-default-configuration):

```text
filter reset
> Filter: preferences reset
```

This resets the settings, not the counters. Statistics are cleared by
`clear stats` and on reboot.

mups: on a new install (no stored filter settings) and after `filter reset` the
channel list starts with `#bot`, `#bots`, `#test`, `#ping` and `#wetter` (each
forwarded below 3 hops) and `#wardriving` (never forwarded). The filter itself stays off
and in dry-run, so these entries only take effect after `filter on` and
`filter dryrun off`. A repeater that already has stored filter settings keeps
its own list.

## Dry-run

Not sure a limit is right? Turn on dry-run: every rule is evaluated and every
drop is **counted exactly as it would be**, but the packet is still forwarded.

```text
filter dryrun on
> Filter: dry-run on
```

While it is on, the status line carries a marker so the counters are not
mistaken for real drops:

```text
filter
> Filter on: Blocked [ Hops: 3 | Rate: 0 | Channel: 1 | Hash: 0 | Malformed: 2 ] (dry-run)
```

Watch `filter stats <topic>` and `filter stats air` until the numbers look
right, then switch it off to enforce:

```text
filter dryrun off
> Filter: dry-run off
```

Dry-run is persisted like every other setting, so a repeater left in dry-run
stays in dry-run across a reboot. mups default: **`on`**.

---

# Packet Types

Display the supported packet types:

```text
filter types
```

| ID | Type      |
| -- | --------- |
| 00 | REQ       |
| 01 | RESPONSE  |
| 02 | TXT_MSG   |
| 03 | ACK       |
| 04 | ADVERT    |
| 05 | GRP_TXT   |
| 06 | GRP_DATA  |
| 07 | ANON_REQ  |
| 08 | PATH      |
| 09 | TRACE     |
| 10 | MULTIPART |
| 11 | CONTROL   |

---

# Hop Count Filtering

> **`filter hops` is not `filter hop`.** `filter hops` (with **s**) limits how
> *far* a packet of a given type may have travelled. `filter hop` (without s) is
> the [Hop filter](#hop-filter-mups): it blocks floods by *which repeaters* are
> in their path.

Display current limits (shown here: the mups defaults):

```text
filter hops
[TYPE: MAX_HOPS]
00: 5
01: 5
02: 64
03: 64
04: 64
05: 64
06: 64
07: 5
08: 64
09: 64
10: 64
11: 64
```

A packet is forwarded while it has made **fewer** hops than the limit. `64` means
no filter hop limit; the general `flood.max...` settings apply in any case and are
checked first.

Set the maximum hop count for a packet type:

```text
filter hops <type> <max_hops>
```

Example (sets the mups default for REQ):

```text
filter hops 00 5
> Filter: OK
```

The drops this limit caused are reported by `filter stats hops`.

mups default limits (new install / `filter reset`):

| ID | Packet Type | Max Hops |
| -- | ----------- | -------- |
| 00 | REQ         | **5**    |
| 01 | RESPONSE    | **5**    |
| 02 | TXT_MSG     | 64 (none) |
| 03 | ACK         | 64 (none) |
| 04 | ADVERT      | 64 (none) |
| 05 | GRP_TXT     | 64 (none) |
| 06 | GRP_DATA    | 64 (none) |
| 07 | ANON_REQ    | **5**    |
| 08 | PATH        | 64 (none) |
| 09 | TRACE       | 64 (none) |
| 10 | MULTIPART   | 64 (none) |
| 11 | CONTROL     | 64 (none) |

## What the mups limit for types 00, 01 and 07 affects

These types are what the app sends as flood whenever no
path is known: path discovery (always a flooded `REQ` with a telemetry request), status, telemetry and other
requests (`REQ`), and the login (`ANON_REQ`). This applies to every contact, not only to repeaters. With the
filter on and `filter dryrun off`, a repeater does not forward these floods once they have passed 5 repeaters;
messages (`TXT_MSG`) and other types are forwarded up to `flood.max`. Replies to flooded requests come back
as path return (`PATH`, type 08), which has no filter hop limit. The limit only matters if it is lower than
`flood.max` (checked first); for floods without region, `flood.max.unscoped` applies before the filter anyway.
The value 5 is deliberate: requests and responses are a large share of the forwarded traffic, and repeaters
more than 5 hops away cannot be administered reliably anyway. To allow more, set `filter hops 0 <n>`,
`filter hops 1 <n>` and `filter hops 7 <n>` on the repeater.

---

# Rate Limiting

**mups sets no rate limits by default** (new install / `filter reset`): every
packet type has the limit `0` = off. Enable one only where you see a need for it.

Display current configuration (shown here: the mups defaults):

```text
filter rate
[TYPE: LIMIT,SECS,SOFT]
00: 0,60,0
01: 0,60,0
02: 0,60,0
03: 0,60,0
04: 0,60,0
05: 0,60,0
06: 0,60,0
07: 0,60,0
08: 0,60,0
09: 0,60,0
10: 0,60,0
11: 0,60,0
```

The third column is the **soft cutoff** (see below); `0` means it is off.

Configure a rate limit:

```text
filter rate <type> <limit> <seconds> [soft]
```

Example (not a default, only to show the syntax):

```text
filter rate 05 20 60
> Filter: OK
```

This allows up to **20 Group Text packets every 60 seconds**. The drops a limit
caused are reported by `filter stats rate`.

Setting the limit to **0** disables rate limiting for that packet type:

```text
filter rate 05 0 60
> Filter: OK
```

Group Text (type 05) is counted last: after the channel block list, the
malformed scan, the age limit and the sender/text rules. Traffic those already
drop never uses up the group-text budget that the remaining channels share.

## Soft cutoff

By default a rate limit is a hard cutoff: once a type reaches its limit inside
the window, every further packet of that type is dropped until the window rolls.
That closes the door abruptly and takes legitimate traffic down with the abuse.

The optional `[soft]` argument turns the drop into a gradual ramp. Below `soft`
every packet is forwarded; between `soft` and the hard `limit` the forward
probability falls linearly to zero; at or above `limit` nothing is forwarded.

```text
filter rate 05 20 60 15
> Filter: OK
```

Group Text now forwards normally up to 15 per minute, then tapers off, reaching
a full stop at 20. `soft` must be **less than** `limit`; `0` (the default) keeps
the hard cutoff. The setting is per packet type and is stored in `/filter_prefs`
like the rest of the rate configuration.

mups default for every packet type: limit `0` (off), window `60` s, soft cutoff `0` (off).

---

# Per-Origin Advert Window

The per-type rate limit caps the *total* advert budget, so a node that
re-advertises every few minutes eats the budget and legitimate nodes get
dropped with it. The advert window works per node instead: **each origin's
flood advert is forwarded at most once every N hours**. It still passes each
node's advert once per window, so every node stays reachable through this
repeater.

Display the current window:

```text
filter advert
> Filter: advert origin window 120h (cache 0/2048)
```

Set the window:

```text
filter advert <hours>
```

Example:

```text
filter advert 120
> Filter: OK
```

Each origin is now re-flooded at most once every 120 hours (5 days). Allowed values are
`0` to `720` hours (30 days); `0` turns the window off, and changing it
forgets every remembered origin. Origins are keyed on the advert's full
32-byte public key.

The memory used is fixed (4 KB) however many nodes advertise: the window is
cut into 8 time slices, and each slice remembers the origins that passed in it
as a compact bit pattern rather than a list. Consequences:

* A repeat inside the window is always caught, also with thousands of nodes.
* An origin is held back for at least the window and at most one slice (1/7
  of the window) longer.
* Rarely a node that never passed looks like one that did, and its advert is
  held back until the slices responsible age out. The cache is sized for
  2048 origins per window, where that happens to about 2 adverts in 100;
  beyond it the share rises gradually.
* `cache` counts the origins remembered in the current window.

The cache lives in RAM, so after a reboot every origin gets one free pass.

Forget every remembered origin without changing the window:

```text
filter advert clear
> Filter: advert cache cleared
```

The window runs *before* the per-type advert rate limit, so a repeat advert
never consumes the budget of a legitimate one. Drops are reported by
`filter stats advert`.

mups default (new install / `filter reset`):

```text
120 (hours)
```

With this window a changed advert (new name or position) of a node that already
passed is not forwarded again until its window has run out. A repeater that
already has stored filter settings keeps its value; set it there with
`filter advert 120`.

---

# Minimum SNR

A flood heard very faintly usually comes from far away, where other repeaters
are closer to it and relay it anyway. With a minimum SNR set, the repeater
does not relay a flood it heard below that signal-to-noise ratio:

```text
filter snr
> Filter: min SNR off
filter snr -7.5
> Filter: OK
```

Values run from `-30` to `20` dB, in the radio's quarter-dB steps (`-7`,
`-7.5`, `-7.25`); `off` turns the check off. Direct-routed packets and
priority packets of ACL contacts are never affected. Drops are reported by
`filter stats snr`.

Set it with care: a repeater at the edge of the mesh may be the *only* one
that hears a weak node. Try it in [dry-run](#dry-run) first.

Default:

```text
off
```

---

# Path filters: which one for what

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

## Which one to use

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

## Reading a path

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

## Examples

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

## Try it first

The filter of a new install is off and in dry-run. For a configured repeater:

```text
filter dryrun on            nothing is dropped now - by ANY filter rule, not only the new one
filter hop add a1b2c3
filter hop list             wait a while, then look at the counters (1/2/3-byte paths)
filter dryrun off           drop for real
filter hop del a1b2c3       remove the rule again if it hits the wrong traffic
```

## Pitfalls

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

---

# Blocked Path Prefixes

Every flood packet carries the IDs of the repeaters that relayed it. When one
upstream repeater keeps injecting junk, block its ID prefix and everything that
travelled through it is dropped here, without needing the key to any channel.

List the blocked prefixes:

```text
filter path list
A1B2,C3
```

With nothing blocked the reply is `None`.

Block a prefix:

```text
filter path add <hex>
```

Example:

```text
filter path add a1b2
> Filter: path A1B2 added
```

A prefix is 2 to 8 hex digits (1 to 4 bytes), case-insensitive. Up to
**8 prefixes** can be blocked. A packet is dropped when **any** entry of its
path starts with a blocked prefix.

Unblock a prefix:

```text
filter path remove A1B2
> Filter: path A1B2 removed
```

Two things to know:

* A prefix is compared against whole path entries, aligned to the packet's
  path hash size. `A1B2` is one 2-byte ID: it matches a 2-byte entry starting
  `A1B2`, never the two 1-byte entries `A1` then `B2`. A prefix **longer** than
  the packet's hash size never matches, so to catch a repeater that floods with
  1-byte hashes, block its 1-byte prefix (`A1`).
* Short prefixes collide: `A1` also drops every other repeater whose ID starts
  with `A1`. Use the longest prefix the traffic's hash size allows.

Drops per prefix are reported by `filter stats path`.

## Path mode (mups)

```text
filter path mode
> Filter: path mode any
filter path mode last
> Filter: path mode last
```

| Mode | What is compared | When |
| ---- | ---------------- | ---- |
| `any` (default) | every entry of the path | when the packet is about to be forwarded, after it was marked as seen |
| `last` | only the **last** path entry, i.e. the neighbour this repeater heard the packet from | when the packet arrives, **before** it is marked as seen |

> **For new rules about a neighbour use the [Hop filter](#hop-filter-mups):**
> `filter hop add <A>` does the same as mode `last`, and also catches paths with
> 1 and 2 byte entries. Mode `last` stays for existing setups. Use `filter path`
> (mode `any`) to stop forwarding everything that passed a repeater **anywhere**
> in the path, which the hop filter cannot do for a single repeater.

Mode `last` cuts off one neighbour (for example a repeater that feeds floods
from another area into the local mesh) without losing traffic that also reaches
you another way:

* In mode `any` the packet is marked as seen before the filter drops it. A
  copy of the same message that arrives a moment later through a different
  neighbour is then thrown away as a duplicate.
* In mode `last` the packet from the blocked neighbour is not taken in at all,
  so the copy through another neighbour is still received and forwarded.
* A packet dropped in mode `last` is not processed by this repeater either
  (it is not only kept from being forwarded). Packets to or from a contact in
  the ACL stay exempt, as everywhere in the filter.
* Only flood packets with at least one path entry are checked. Direct packets
  and packets heard straight from their originator (empty path) are never
  dropped by this check.
* Dry-run applies: in dry-run the drop is counted, the packet is taken in.
* The prefix rules above apply unchanged (aligned to the packet's hash size,
  a prefix longer than the hash size never matches).

The mode is stored in `/filter_mups` (see [Persistent Configuration](#persistent-configuration)).

---

# Hop filter (mups)

> **`filter hop` (without s) is not `filter hops` (with s).**
>
> | Command | Question it answers |
> | ------- | ------------------- |
> | `filter hop ...` | **Which repeaters** did this flood come through? |
> | `filter hops <type> <max_hops>` | **How far** has this packet travelled? |
>
> Typing `filter hops add` (or `del`, `remove`, `list`, `clear`) replies with an
> error that points to the right command.

The hop filter is taken over from
[marcelverdult/meshcore_filter](https://github.com/marcelverdult/meshcore_filter)
(MIT license). The command names follow that firmware. It holds up to **8
rules** about other repeaters. A flood that a rule hits is not taken in: it is
neither processed nor forwarded, and it is not marked as seen, so a copy of the
same message arriving over another path is still accepted.

```text
filter hop add a1b2c3
OK a1b2c3 blocked, no. 1
filter hop add start 0d0e0f
filter hop add path a1b2c3,d4e5f6
filter hop list
filter hop del a1b2c3
filter hop clear
OK hop list cleared
```

## Rules

A repeater is named by its public key: at least the first 3 bytes (6 hex
digits), or the whole key. Only the first 3 bytes are used. A rule names one
repeater `A` or two neighbouring ones `A,B` (no blank; `A` nearer to the
sender), plus the place in the path where they have to stand:

| Place | Hits when | Forgeable by a sender |
| ----- | --------- | --------------------- |
| `end` (default) | the **last** path entry is `A`, i.e. this repeater heard the packet from `A`; with two: ... `A`, `B` | no for the last entry |
| `start` | the path **begins** with `A` (or `A`, `B`) | yes |
| `path` | `A` is directly followed by `B` anywhere (two repeaters only) | yes |

Only as many bytes are compared as the packet uses per path entry (1, 2 or 3,
chosen by the sender). In a 1-byte path the rule `a1b2c3` therefore also hits
every other repeater whose key starts with `a1`. `filter hop add` warns when
another known neighbour shares that first byte.

Direct-routed packets and floods heard straight from their originator (empty
path) are never dropped.

`filter hop del` needs the same place and number of repeaters as the rule; the
hex values may be shortened as long as only one rule matches.

## How it fits into the packet filter

* Active only with `filter on`. In dry-run a hit is counted and the packet is
  taken in.
* Packets to or from a contact in the ACL are exempt.
* A packet that `filter path` in mode `last` already blocks is counted there only.

`filter hop list` shows number, rule and drops, the drops split by the path hash
size of the packet (1/2/3 bytes):

```text
filter hop list
1/1
1 a1b2c3 12/3/0
2 start:0d0e0f 0/0/0
```

The drops are also part of the filter's path total. The counters per rule live in
RAM and are cleared by `clear stats` and on reboot.

## Differences from the Hop filter of meshcore_filter

* Switched by `filter on|off` and `filter dryrun` (that firmware has its own
  `set filter on|off`).
* ACL contacts are exempt.
* `filter hop clear` is new, `remove` is accepted for `del`.
* `filter reset` empties the list too.

The rules are stored in `/hopfilter`, in the same file format. A damaged file
switches the hop filter off and is left as it is until `filter hop clear` or
`filter reset`.

---

# Sender and Text Rules

Group texts decrypt to `SenderName: message text`. A sender rule matches the
name, a text rule matches the message, and each rule either **blocks** every
match, **throttles** it (one match per N seconds slips past, the rest are
dropped), or **doses** it (the rule decides only a percentage of its matches).
This is the tool for one bot flooding a channel you would rather keep: slow it
down instead of muting the channel.

```text
filter sender add <name> [secs] [prob]
filter text add <pattern> [secs] [prob]
```

| Argument | Meaning |
| -------- | ------- |
| `name` | Sender name, exact and case-sensitive. End it with `*` for a prefix (`Bot*` matches `Bot1`, `BotXY`); a lone `*` matches every sender. Up to 15 characters. See also [Pattern syntax](#pattern-syntax). |
| `pattern` | Text to find anywhere in the message, case-sensitive. Start it with `^` to match only at the beginning, end it with `$` to match only at the end. One word, no spaces. Up to 23 characters. See also [Pattern syntax](#pattern-syntax). |
| `secs` | `0` (default) blocks. `1`–`65535` throttles: one matching message per that many seconds passes, the excess is dropped. |
| `prob` | `1`–`100` (default `100`): the share of matches the rule decides. `50` drops half. `0` is rejected: remove the rule instead. |

Examples:

```text
filter sender add SpamBot            # drop everything SpamBot says
filter sender add Bob 60             # Bob gets one message a minute; the rest is dropped
filter sender add Bot* 0 50          # every Bot… name loses half its messages
filter text add ^BEACON              # drop messages that start with BEACON
filter text add RX_in_place 600      # at most one such report per 10 minutes
filter sender remove Bob
```

How the rules are applied:

* Sender rules are evaluated top to bottom, then text rules, on every group
  text the repeater can decrypt. **The first rule that decides drops the
  packet.** A rule that *steps aside* (a failed dosing roll, or a throttle pass
  within budget) leaves the decision to the next rule, so a throttled sender
  can still be caught by a later catch-all.
* A throttle window is not extended by over-rate messages: a sender pushing
  hard still gets exactly one pass per window. Throttle state lives in RAM, so
  the first match after a reboot is a free pass.
* Dosing rolls per received packet with the same random source as the soft
  cutoff; a retransmitted copy rolls again.
* Only **plain** group texts carry a `Sender: text` shape. Binary group data,
  adverts and everything else never match a sender or text rule.
* Up to **8 sender rules** and **8 text rules**. Adding a rule that already
  exists, or beyond the limit, fails.

## Pattern syntax

Beyond the forms above, a sender name or text pattern can use:

| Syntax | Meaning | Example |
| ------ | ------- | ------- |
| `[abc]` `[a-z]` `[^0-9]` | One character from the set (with `^`: not from it) | `Bot[0-9]` matches `Bot7` |
| `x{n}` `x{n,}` `x{n,m}` | The previous character or set exactly n, at least n, or n to m times (0-64) | `Bot[0-9]{2,4}` |
| `.{n,m}` | Any characters, counted (a `.` without a count is a plain dot) | `^BEACON.{0,6}#` |
| `a\|b` | Either alternative; each one follows the sender/text rules on its own | `^ping$\|^test$` |
| `$` at the end | Text must end here (text rules) | `!!!$` |
| `\c` | The character `c` literally (a `\` at the very end is a plain backslash) | `5\$`, `Bob\*` |

A pattern without `[`, `{`, `|`, `\` or `$` is matched exactly as before.
Matching is byte by byte, so a set holds plain ASCII characters, not
multi-byte emoji. A pattern with broken syntax (`Bot[0-9`, `a{2`) is refused
with `> Filter: error bad <pattern> syntax`. The matcher works within a fixed
step budget, so no pattern can stall the repeater: one that runs out counts
as *no match* and the message is forwarded.

## Allow exceptions

An allow exception lets a sender's messages past every sender and text rule,
for example a club station that must always get through a catch-all:

```text
filter allow add <sender> [channel]
filter allow remove <sender> [channel]
filter allow list
```

`sender` takes the same patterns as a sender rule. `channel` is `Public`, a
channel on the watch list (a private one by its name), or a `#name`; leave it
out (or write `any`) for every channel the rules read. Remove an exception
with the same channel it was added with.

```text
filter sender add *                  # nobody may talk ...
filter allow add PA1XYZ Public       # ... except PA1XYZ on Public
> Filter: allow PA1XYZ on Public added
filter allow list
PA1XYZ@Public
filter stats allow
PA1XYZ@Public: 14
```

An exception only skips the sender and text rules. The rate limit, the
message age limit and channel blocking still apply. Up to **8** exceptions;
like the rules they match the name *in the message*, not a verified identity.
`filter stats allow` counts the messages each exception let past the rules.

## Which channels the rules can read

The rules only see traffic the repeater can decrypt. **Public** is always
readable. For a `#name` channel the key is derived from the name, exactly as
the companion apps do, so add it to the watch list and it becomes readable too:

```text
filter watch add #bots
> Filter: watch #bots added
filter watch list
Public (11),#bots (a3)
```

Up to **4** watched channels. A watched channel is *read*, not blocked; to block one use
`filter channel add`. A message on a watched channel is only decrypted when
at least one sender or text rule exists or the [message age limit](#message-age-limit)
is on, so the watch list costs nothing until you use it.

### Private channels

A private channel has a random key instead of one derived from a name. Add it
with that key, as 32 hex digits (128-bit) or 64 hex digits (256-bit), and a
name of your choice to refer to it:

```text
filter watch add ops 8b3387e9c5cdea6ac9e5edbaa115cd72
> Filter: watch ops added (private key)
filter watch list
Public (11),#bots (a3),ops (5f key)
```

The key is never shown again: not in the reply, the list or the statistics.
It is stored in `/filter_prefs` (like the companion apps store their channel
keys), so anyone with access to the repeater's admin CLI or its flash can read
the channel. Only add a key you are entitled to use, and remove it with
`filter watch remove ops`, which also wipes it from the file.

**Think before you add one.** No command shows the key, but every admin of the
repeater can see the channel name and hash byte, can add sender and text rules
for it and read their drop counters, and thereby learn something about its
content. Whoever can install other firmware on the repeater (`start ota`) or has
the device in hand must be assumed to be able to get the key. Add a private
channel only to a repeater where you trust everyone with that access.

Drops per rule are reported by `filter stats sender` and `filter stats text`;
throttle passes are shown alongside.

---

# Channel Blocking

List blocked channels, with the channel hash byte the filter matches on:

```text
filter channel list
#bot (a3),#test (5c hash)
```

`hash` marks an entry added with `filter channel add hash` (see below).

With nothing blocked the reply is `None`. Drops per channel are reported by
`filter stats channel`.

Add a blocked channel:

```text
filter channel add <channel_name>
```

Examples:

```text
filter channel add #bot
> Filter: channel #bot added
```

The channel hash is one byte, so about one channel in 256 shares it with
`#bot`. A packet with a matching hash byte is therefore only dropped when its
MAC also checks out under the key of `#bot` (the key the apps derive from the
name). Other channels with the same hash byte are still forwarded.

A channel name is at most 31 characters, including the `#`. A longer name is
refused with `Failed`.

Block on the hash byte alone, including every other channel that shares it:

```text
filter channel add hash <channel_name>
```

Example:

```text
filter channel add hash #test
> Filter: channel #test added (hash only)
```

Adding a channel that is already on the list switches it between the two
modes. Entries saved by older firmware load as key entries.

## Block a hash byte directly (mups)

A private channel often shows up only as its hash byte, with neither name nor
key known. That byte can be given instead of a name, together with `hash`:

```text
filter channel add hash 0xe6
> Filter: channel 0xe6 added (hash only)
filter channel list
0xe6 (E6 hash)
```

> **WARNING: there is a high risk of blocking other channels than the one you
> mean. There are only 256 possible hash bytes, so many different channels share
> the same one. Every one of them is dropped.**

* A hop limit works as usual: `filter channel add hash 0xe6 hops 3`.
* `filter channel remove 0xe6` removes the entry; upper and lower case are the same.
* `hash` is required. `0x11` is refused because it is the hash byte of Public;
  use `filter channel add Public` for that channel.
* Names starting with `0x` are reserved for this; they cannot be watched.
* Before going back to firmware without this feature, remove such entries: it
  would read `0xe6` as a channel name and block a different hash byte (or, if it
  has no `hash` mode, practically nothing).

## Remove a channel

Remove a blocked channel:

```text
filter channel remove <channel_name>
```

Example:

```text
filter channel remove #test
> Filter: channel #test removed
```

Up to **16 channels** can be blocked.

**Group Text (GRP_TXT)** and, in mups, **Group Data (GRP_DATA)** packets are
affected. In mups, group data is rate-limited after the channel list as well,
like group text, so blocked traffic does not use up the shared budget.

## Hop limit per channel (mups)

Instead of blocking a channel completely, it can be forwarded only near its
origin:

```text
filter channel add #bot hops 3
> Filter: channel #bot added, forwarded below 3 hops
filter channel list
#bot (CA) <3h,#wardriving (81)
```

Both options can be combined: `filter channel add hash #test hops 3` matches on
the hash byte alone and forwards below 3 hops (`#test (D9 hash) <3h` in the list).

* `hops N` (1-64): the channel is forwarded while the packet has made fewer
  than N hops; from N hops on it is dropped. Without `hops` the channel is
  never forwarded.
* `filter channel add` for a channel already on the list changes its setting
  (`... updated`) instead of adding it twice: match mode and hop limit are both
  set again, so `filter channel add #bot` without `hops` turns a hop limit back
  into a full block, and without `hash` back into a key match.
* `<3h` in the list marks a hop limit of 3.
* Drops count under `filter stats channel`, like full blocks.
* The hop limits are stored in `/filter_mups`. If that file is missing or
  damaged, every listed channel is blocked completely (the plain behaviour).

---

# Minimum Path Hash Size

Display the current value:

```text
filter hash
> Filter: minimal 1 bytes path hash size
```

Configure the minimum path hash size:

```text
filter hash <bytes>
```

Allowed values:

```text
1
2
3
```

Example:

```text
filter hash 2
> Filter: OK
```

Packets containing fewer path hash bytes than configured are discarded.

Be careful with this one. Nodes flood with 1-byte path hashes by default, so a
minimum of `2` discards nearly all flood traffic rather than just the abusive
part. `filter stats hash` shows exactly that.

mups default:

```text
1
```

---

# Malformed Group Message Filtering

Display the current setting:

```text
filter malformed
> Filter: malformed text scan on
```

Enable validation:

```text
filter malformed on
> Filter: malformed scan on
```

Disable validation:

```text
filter malformed off
> Filter: malformed scan off
```

When enabled, Group Text packets are checked for:

* Valid timestamp
* Timestamp within ±1 week
* Valid message structure
* Non-empty text
* Valid UTF-8 encoding

The ±1 week check is skipped while the repeater's clock has not been set (see
[Message age limit](#message-age-limit)); a zero timestamp is always rejected.
The malformed scan reads the Public channel only. A packet the Public key cannot
open (a private channel whose hash byte happens to equal Public's, `11`) is not
judged and passes.

mups default:

```text
on
```

---

# Message Age Limit

Drops group texts whose timestamp is more than a set number of minutes away
from the repeater's clock, in either direction. Old messages that are replayed
or trickle in late are not repeated again, and neither are messages stamped
ahead of time (a spammer setting the date days into the future).

```text
filter age 60
> Filter: OK
filter age
> Message age: max 60m, dropped 0
filter age off
> Filter: OK
```

* Range **1-10080 minutes** (one week). `off` or `0` turns it off. mups default:
  **60** minutes (30 up to mups18-5-rc1; repeaters with stored settings keep
  their value, set it with `filter age 60`).
* It checks the time the **sender** put in the message against the repeater's
  own clock. The same limit applies to stamps in the future: with
  `filter age 60` a message stamped more than 60 minutes ahead is dropped too.
* Only channels the repeater can read are checked: **Public**, plus any `#`
  channel on the [watch list](#which-channels-the-rules-can-read). Direct
  messages and other channels are encrypted with keys the repeater does not
  have, so their age cannot be read and they are never dropped by this.
* It works independently of `filter malformed`.

**The repeater's clock must be right.** A repeater without a battery-backed
clock or GPS starts at a default date after a reboot, until it is synced (for
example with `clock sync` from a companion app). While the clock reads earlier
than 2026, the age limit does nothing, and `filter age` shows
`(clock not set, inactive)`. A clock that is set but wrong makes the limit
wrong in the same way, so check `clock` before relying on it. A repeater that
cannot be synced by hand can take its time from the adverts it hears with
`clock mesh on` (see the CLI reference); that time is plausible, not
authoritative.

**Choose a margin for other people's clocks.** A phone or node whose clock runs
behind stamps its messages in the past, one whose clock runs ahead stamps them
in the future. With a tight limit either kind is dropped. Try it with
`filter dryrun on`, and check `filter stats age` before going below the default
of 60.

---

# Statistics

Display filter status:

```text
filter
> Filter on: Blocked [ Hops: 3 | Rate: 0 | Channel: 1 | Hash: 0 | Malformed: 2 ]
```

Display per-packet-type statistics:

```text
filter count
[TYPE: HOPS, RATE]
00: 2, 0
01: 0, 0
02: 0, 0
03: 0, 0
04: 0, 0
05: 0, 0
06: 0, 0
07: 0, 0
08: 0, 0
09: 0, 0
10: 0, 0
11: 0, 0
```

Meaning:

* Packet Type 00 (REQ)
* 2 packets blocked by hop limit
* no packets blocked by rate limiting

## Per-topic detail

`filter` answers *how much was dropped*; `filter stats <topic>` answers *why,
and against which setting*. Each topic gets its own reply, so it has room for
detail that would not fit on the summary line.

```text
filter stats
> filter stats [ hops | rate | channel | hash | malformed | top | advert | path | air | sender | text | allow | age | snr ]
```

An unknown topic returns that same list.

Until something has actually been dropped, each topic says so rather than
printing an empty table:

| Command | Reply when nothing was dropped |
| ------- | ------------------------------ |
| `filter stats hops` | `> Filter: no hop drops recorded` |
| `filter stats rate` | `> Filter: no rate drops recorded` |
| `filter stats hash` | `> Filter: no path hash drops recorded` |
| `filter stats malformed` | `> Filter: no malformed drops recorded` |
| `filter stats top` | `> Filter: no source drops recorded` |
| `filter stats channel` | `None`, when no channels are blocked |
| `filter stats advert` | `> Filter: advert origin limit off`, when the window is 0 |
| `filter stats path` | `None`, when no prefixes are blocked |
| `filter stats air` | `> Filter: no airtime saved yet` |
| `filter stats sender` / `filter stats text` | `None`, when no rule is set |
| `filter stats age` | `> Filter: message age limit off`, when no limit is set |
| `filter stats allow` | `None`, when no exception is set |
| `filter stats snr` | `> Filter: min SNR off`, when no minimum is set |

The counters live in RAM, so this is also what you see after a reboot or a
`clear stats`.

### hops and rate

Only the packet types that dropped something are listed, with the limit that
caused it in brackets:

```text
filter stats hops
[TYPE: DROPS(MAX)]
00: 326(5)
01: 97(5)

filter stats rate
> Filter: no rate drops recorded
```

Type 00 dropped 326 packets against a hop limit of 5; no rate limit is set. With
a rate limit the reply lists `type: drops(limit/secs)`. That is the whole question — *is this
limit doing work, and is it set right* — in one line.

### hash

With a minimum of 2 set (`filter hash 2`, the default is 1):

```text
filter stats hash
> Blocked 8097 [1B:8097 2B:0 3B:0]
  Top types: 04:5012 05:2100 02:985
```

The split is the path hash size the dropped packets carried. A large `1B`
figure against such a minimum means the setting is rejecting ordinary traffic
rather than abuse — nodes flood with 1-byte path hashes by default.

### channel

```text
filter stats channel
#bot (a3): 412, #test (5c): 0
```

### malformed

```text
filter stats malformed
> Blocked 12 [ short:1 time:8 empty:0 utf8:3 ]
```

The reasons match the checks in order: payload too short, timestamp zero or
outside the one-week window, plain-text message with no text, and text that is
not valid UTF-8.

### top

```text
filter stats top
> Top drops: a3:412 5c:288 11:190
```

The source identities responsible for the most drops, worst first. The value on
the left is the 1-byte identity hash, which is all a packet carries, so distinct
nodes sharing a leading byte are counted together — treat it as a lead, not as
proof of which node is responsible.

Sources can only be attributed where the payload carries an identity: adverts,
and REQ, RESPONSE, TXT\_MSG, ANON\_REQ and PATH packets. ACK and TRACE hold no
identity and group traffic is encrypted, so those drops appear only in the
totals.

### advert

```text
filter stats advert
> Advert origins: window 120h, dropped 132, cache 87/2048
```

The window in force, the adverts dropped because their origin had already
passed inside it, and how many origins the cache remembers against the number
it is sized for (more still work; see [Per-Origin Advert Window](#per-origin-advert-window)).

### snr

```text
filter stats snr
> Min SNR: -7.5dB, dropped 204
```

### age

```text
filter stats age
> Message age: max 60m, dropped 37
```

The limit in force and the group texts it dropped. While the clock is not set
the line ends in `(clock not set, inactive)`.

### path

```text
filter stats path
A1B2: 412, C3: 0
```

Drops per blocked prefix, so you can tell which entry is doing the work.

### sender and text

```text
filter sender list
Bob throttle 60s,Bot* block 50%,SpamBot block

filter stats sender
Bob: 12 (pass 3), Bot*: 40, SpamBot: 5
```

The setting view shows each rule's mode; the stats view shows the drops it
caused and, for a throttle, how many messages it let pass within budget.

### air

```text
filter stats air
> Filter: saved airtime 214500 ms (3m 34s)
```

The estimated time-on-air the dropped packets would have taken to retransmit,
using the same estimate the repeater bills its own airtime with. In dry-run it
is what the drops *would* have saved. This is usually the number that matters
on a shared channel.

## Limits

Counters saturate rather than wrap, so a busy repeater reports `4294967295`
instead of rolling back to a small number. Any reply clipped by the 160-byte
reply buffer ends in `..`.

Statistics are reset together with the repeater statistics.

---

# Persistent Configuration

Filter settings are stored in:

```text
/filter_prefs
```

The following settings persist across reboots:

* Filter enabled/disabled
* Hop limits
* Rate limits
* Blocked channels
* Minimum hash size
* Malformed message filtering
* Dry-run
* Advert window (hours)
* Blocked path prefixes
* Sender rules, text rules, allow exceptions and the watch list (including private channel keys)
* Minimum SNR
* Message age limit

Files written by older firmware are shorter; the settings they do not contain
load as off (not as the mups defaults). The advert origin cache is not persisted.

mups keeps its own additions in a second file, so that `/filter_prefs` stays
exactly in the Dutch-MeshCore layout:

```text
/filter_mups
```

* Hop limit per blocked channel
* Path mode (`any` / `last`)

The file has a magic number, a version and a fixed size. A missing or damaged
file is ignored: path mode `any`, no hop limits (every listed channel fully
blocked). `filter reset` resets both files.

The rules of the [Hop filter](#hop-filter-mups) are in a third file,
`/hopfilter` (also reset by `filter reset`).

---

# mups default configuration

These are the settings mups recommends. A new install has them, and
`filter reset` restores them. A repeater that already has stored filter settings
keeps its own values when the firmware is updated.

| Setting | mups default |
| ------- | ------------ |
| `filter on` / `off` | **off** |
| `filter dryrun` | **on** |
| `filter hops` | `00`, `01`, `07`: **5**; all other types `64` (no filter limit) |
| `filter rate` | no limits (all types `0`, window 60 s, soft cutoff `0`) |
| `filter advert` | **120** hours |
| `filter age` | **60** minutes |
| `filter malformed` | **on** |
| `filter hash` | `1` |
| `filter snr` | off |
| `filter channel list` | `#bot`, `#bots`, `#test`, `#ping`, `#wetter` below 3 hops; `#wardriving` never forwarded |
| `filter path`, `filter hop`, `filter sender`, `filter text`, `filter allow` | no entries |
| `filter path mode` | `any` |
| `filter watch list` | Public only |

To put the filter to work with these settings:

```text
filter reset                only if you want to discard your own settings
filter on                   counts only, dry-run is on
filter stats air            watch for a while
filter dryrun off           drop for real
```

`filter reset` also deletes your own channels, rules and path entries.

---

# Usage examples

## Blocking a Noisy Channel

```text
filter channel add <channel_name>
```

Monitor the output of:

```text
filter
filter stats channel
```

to understand the effect. `filter stats channel` reports the drops per blocked
channel, so you can tell which entry is doing the work. Take into account that this will prevent your repeater from forwarding the packet to other repeaters and companions, but it will still receive them.

---

## Slowing One Sender Down Instead of Muting Them

```text
filter watch add #test
filter sender add Bob 60
filter stats sender          # Bob: <drops> (pass <passes>)
```

Bob still gets one message a minute through this repeater. Like every sender
rule this matches the *name in the message*, not a verified identity: a
renamed sender evades it.

## Isolating One Upstream Repeater

For a neighbour of your repeater:

```text
filter hop add <A>
```

For everything that passed a repeater anywhere in the path:

```text
filter path add <hex prefix>
```

Monitor `filter hop list` or `filter stats path` to confirm the entry is doing the work, and
remember that a short prefix also catches every other repeater whose ID starts
the same way.

## Sizing a Setting Before Enforcing It

```text
filter dryrun on
... apply the settings you are considering ...
filter stats air
filter dryrun off
```

Nothing is dropped while dry-run is on; the counters show what *would* be.

---

# Important Notes

* Filtering is disabled by default and dry-run is on. You have to `filter on` and `filter dryrun off`.
* In dry-run every drop is counted but nothing is dropped; the status line ends in `(dry-run)`.
* Only forwarded packets are filtered.
* Direct-routed packets always bypass the filter.
* Channel blocking affects `GRP_TXT` and, in mups, `GRP_DATA` packets.
* Malformed message validation only applies to `GRP_TXT` packets.
* Rate limits are applied per packet type, not per sender. The advert window is the exception: it is per origin.
* Path prefixes are matched against whole path entries; a prefix longer than the packet's hash size never matches.
* Sender and text rules read only Public and watched channels (`#name` or private), only plain group texts, and match names as text, not verified identities.
* The minimum SNR applies to every relayed flood; direct-routed and priority packets bypass it.
* The message age limit reads the same channels and trusts the repeater's clock; it is inactive while that clock is not set.
* Statistics live in RAM only. They are cleared on reboot and by `clear stats`, and they are never written to `/filter_prefs`.
* Counters saturate at their maximum rather than wrapping around to zero.
* A reply that does not fit the 160-byte CLI buffer ends in `..`.
* `filter <setting>` shows and changes a setting; `filter stats <topic>` reports what it dropped.

---

# Error Replies

| Reply | Cause |
| ----- | ----- |
| `> Filter: command error` | Unrecognised subcommand |
| `> Filter: error <type> range is 0-11` | Packet type outside `00`–`11` |
| `> Filter: error <max_hops> range is 0-64` | Hop limit outside `0`–`64` |
| `> Filter: error <limit> and <soft> range is 0-65535` | Rate limit or soft cutoff out of range |
| `> Filter: error <secs> must not be negative` | Negative rate window |
| `> Filter: error hash bytes range is 1-3` | Minimum path hash size outside `1`–`3` |
| `> Filter: error <hours> range is 0-720` | Advert window outside `0`–`720` |
| `> Filter: error <minutes> range is 1-10080, or off` | Message age limit out of range or not a number |
| `> Filter: error path prefix is 2-8 hex digits` | Path prefix empty, odd-length, longer than 4 bytes, or not hex |
| `> Filter: error <secs> range is 0-65535, <prob> range is 1-100` | Sender/text rule argument out of range or not a number |
| `> Filter: error <pattern> max 15 chars` / `max 23 chars` | Sender name or text pattern too long |
| `> Filter: error bad <pattern> syntax` | Unclosed `[` or `{`, a bad count or an empty alternative |
| `> Filter: error <sender> max 15 chars` | Allow exception sender pattern too long |
| `> Filter: error <hex key> is 32 or 64 hex digits` | Private channel key of the wrong length or not hex |
| `> Filter: error <dB> range is -30 to 20, or off` | Minimum SNR out of range or not a number |
| `> Filter: syntax error 'filter malformed <on \| off>'` | Wrong argument |
| `> Filter: syntax error 'filter dryrun <on \| off>'` | Wrong argument |
| `> Filter: syntax error 'filter hops <type> <max_hops>'` | Wrong number of arguments |
| `> Filter: syntax error 'filter rate <type> <limit> <secs>'` | Wrong number of arguments |
| `> Filter: syntax error 'filter channel [list \| add [hash] \| remove] <#name \| Public>'` | Wrong number of arguments |
| `Failed` | `filter channel add` with the list full or a name over 31 characters, or `remove` with no such channel; `filter path add` with the list full or the prefix already blocked, or `remove` with no such prefix; the same for `filter sender`, `filter text`, `filter watch` and `filter allow` (`watch add Public` also fails: it is always watched; `allow add` fails for a channel that is not Public, watched or a `#name`, and `allow remove` needs the channel the exception was added with) |

An unknown `filter stats` topic is not an error: it returns the list of topics.
