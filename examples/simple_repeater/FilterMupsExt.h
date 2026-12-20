#pragma once

// mups: extensions of the DMC packet filter, kept out of the Dutch-MeshCore files.
//
// 1. Hop limit per blocked channel
//    "filter channel add <#name> hops <N>" forwards that channel only while the
//    packet has made fewer than N hops; without "hops" the channel is never
//    forwarded (the Dutch behaviour). The channel list covers GRP_TXT and,
//    with this extension, GRP_DATA as well.
//
// 2. Path block on the last hop only ("filter path mode last")
//    The Dutch path block drops a flood when ANY entry of its path matches a
//    blocked prefix, and it runs in allowPacketForward(), after the packet has
//    been marked as seen. A copy of the same message that arrives later through
//    another neighbour is then thrown away as a duplicate.
//    In mode "last" only the last path entry is compared, which is the
//    neighbour this repeater heard the packet from, and the check runs before
//    the packet is marked as seen (MyMesh::filterRecvFloodPacket -> Filter::lastHopSlot). The same
//    message via a different neighbour is still taken in and forwarded.
//    Mode "any" (default) keeps the Dutch behaviour unchanged.
//
// 3. Channel given by its hash byte ("filter channel add hash 0xNN")
//    For a channel whose name and key are unknown, e.g. a private one that only
//    shows up as its hash byte. The entry is stored in the Dutch channel list
//    under the name "0xnn"; Filter::getChannelHash() takes the hash byte from
//    such a name instead of deriving it, so /filter_prefs keeps its format and
//    the hop limit works as for any other slot. Only valid together with "hash"
//    (there is no key to match). Firmware without this extension reads the entry
//    as an ordinary channel name and matches a different hash byte.
//
// Storage
//    The settings live in their own file /filter_mups, never in /filter_prefs.
//    /filter_prefs is a raw struct that Dutch-MeshCore extends by appending
//    fields; bytes of our own appended there would be read as their future
//    fields after an update. /filter_mups carries a magic number, a version and
//    a fixed size; a file that does not match is ignored and the defaults apply.
//
//    The channel hop limits are stored per slot of the Dutch channel list,
//    together with the first 4 bytes of that channel's key as a tag. If the two
//    files ever get out of step (e.g. /filter_prefs replaced), a slot whose tag
//    does not match falls back to hop limit 0, i.e. "never forwarded", which
//    is exactly what the Dutch filter does for a listed channel.
//
// Header-only and free of Arduino types except FILESYSTEM/File in load/save.

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "FilterStats.h"   // FILTER_CHANNEL_COUNT
#include "PathBlock.h"     // PathPrefix, FILTER_PATH_COUNT

#define FILTER_MUPS_FILE      "/filter_mups"
#define FILTER_MUPS_MAGIC     0x4650554Du   // "MUPF" little-endian
#define FILTER_MUPS_VERSION   1
#define FILTER_MUPS_TAG_LEN   4             // bytes of the channel key kept as a tag
#define FILTER_MUPS_HOPS_MAX  64

struct FilterMupsChannel {
  uint8_t tag[FILTER_MUPS_TAG_LEN];   // first bytes of the channel key this slot belongs to
  uint8_t hops;                       // 0 = never forwarded, 1-64 = forwarded while hops < N
};

struct FilterMupsPrefs {
  uint32_t magic;
  uint8_t version;
  uint8_t path_last;                  // 0 = path block on any entry (Dutch), 1 = last entry before markSeen
  uint8_t reserved[2];
  FilterMupsChannel channels[FILTER_CHANNEL_COUNT];
};

class FilterMupsExt {
  FilterMupsPrefs _p;

public:
  FilterMupsExt() { reset(); }

  // defaults: path mode "any", no channel hop limits
  void reset() {
    memset(&_p, 0, sizeof(_p));
    _p.magic = FILTER_MUPS_MAGIC;
    _p.version = FILTER_MUPS_VERSION;
  }

  bool pathLast() const { return _p.path_last != 0; }
  void setPathLast(bool on) { _p.path_last = on ? 1 : 0; }

  // Hop limit of a channel slot; 0 when the slot holds no limit or belongs to another key.
  uint8_t channelHops(int slot, const uint8_t* secret) const {
    if (slot < 0 || slot >= FILTER_CHANNEL_COUNT || secret == nullptr) return 0;
    const FilterMupsChannel& c = _p.channels[slot];
    if (memcmp(c.tag, secret, FILTER_MUPS_TAG_LEN) != 0) return 0;
    return c.hops;
  }

  void setChannel(int slot, const uint8_t* secret, uint8_t hops) {
    if (slot < 0 || slot >= FILTER_CHANNEL_COUNT || secret == nullptr) return;
    if (hops > FILTER_MUPS_HOPS_MAX) hops = FILTER_MUPS_HOPS_MAX;
    memcpy(_p.channels[slot].tag, secret, FILTER_MUPS_TAG_LEN);
    _p.channels[slot].hops = hops;
  }

  void clearChannel(int slot) {
    if (slot < 0 || slot >= FILTER_CHANNEL_COUNT) return;
    memset(&_p.channels[slot], 0, sizeof(FilterMupsChannel));
  }

  // True if a packet on the channel of this slot must not be forwarded.
  bool channelDrops(int slot, const uint8_t* secret, uint8_t hop_count) const {
    uint8_t limit = channelHops(slot, secret);
    return limit == 0 || hop_count >= limit;
  }

  // Index of the first blocked prefix that matches the LAST path entry, or -1.
  // Same matching rules as FilterPath::findMatch(): a prefix is compared with the
  // start of a whole entry, and a prefix longer than the packet's hash size never matches.
  static int findLastHop(const uint8_t* path, uint8_t hash_size, uint8_t hash_count,
                         const PathPrefix* list, int count) {
    if (path == nullptr || list == nullptr || hash_size == 0 || hash_count == 0) return -1;
    const uint8_t* last = path + (size_t)(hash_count - 1) * hash_size;
    for (int s = 0; s < count; s++) {
      const PathPrefix& p = list[s];
      if (p.len == 0 || p.len > hash_size) continue;
      if (memcmp(last, p.bytes, p.len) == 0) return s;
    }
    return -1;
  }

  // A channel name starting with "0x" is meant as a hash byte, valid or not.
  static bool isHashName(const char* s) {
    return s != nullptr && s[0] == '0' && (s[1] == 'x' || s[1] == 'X');
  }

  // Parses exactly "0xNN". 'canonical' (5 bytes, optional) receives the lower-case
  // spelling used as the stored name, so "0xE6" and "0xe6" are the same entry.
  static bool parseHashName(const char* s, uint8_t* hash, char* canonical = nullptr) {
    if (!isHashName(s) || strlen(s) != 4) return false;
    int v = 0;
    char low[5] = "0x";
    for (int i = 2; i < 4; i++) {
      char c = s[i];
      if (c >= 'A' && c <= 'F') c = (char)(c - 'A' + 'a');
      if (c >= '0' && c <= '9') v = v * 16 + (c - '0');
      else if (c >= 'a' && c <= 'f') v = v * 16 + (c - 'a' + 10);
      else return false;
      low[i] = c;
    }
    low[4] = '\0';
    if (hash != nullptr) *hash = (uint8_t)v;
    if (canonical != nullptr) memcpy(canonical, low, sizeof(low));
    return true;
  }

  // Parses "<N>" for "hops <N>": 1-64. Returns false for anything else.
  static bool parseHops(const char* s, uint8_t* out) {
    if (s == nullptr || s[0] == '\0') return false;
    int v = 0;
    for (const char* d = s; *d; d++) {
      if (*d < '0' || *d > '9') return false;
      v = v * 10 + (*d - '0');
      if (v > FILTER_MUPS_HOPS_MAX) return false;
    }
    if (v < 1) return false;
    *out = (uint8_t)v;
    return true;
  }

#ifdef FILTER_MUPS_WITH_FS
  // Missing or damaged file: defaults stay. Never keeps the repeater from starting.
  bool load(FILESYSTEM* fs) {
    reset();
    if (fs == nullptr || !fs->exists(FILTER_MUPS_FILE)) return true;
  #if defined(RP2040_PLATFORM)
    File file = fs->open(FILTER_MUPS_FILE, "r");
  #else
    File file = fs->open(FILTER_MUPS_FILE);
  #endif
    if (!file) return false;
    FilterMupsPrefs tmp;
    size_t got = file.read(reinterpret_cast<uint8_t*>(&tmp), sizeof(tmp));
    file.close();
    if (got != sizeof(tmp) || tmp.magic != FILTER_MUPS_MAGIC || tmp.version != FILTER_MUPS_VERSION) {
      return false;   // unknown layout: keep the defaults
    }
    tmp.path_last = tmp.path_last ? 1 : 0;
    for (int i = 0; i < FILTER_CHANNEL_COUNT; i++) {
      if (tmp.channels[i].hops > FILTER_MUPS_HOPS_MAX) tmp.channels[i].hops = 0;
    }
    _p = tmp;
    return true;
  }

  // Written the same way as /filter_prefs (Filter::save).
  bool save(FILESYSTEM* fs) const {
    if (fs == nullptr) return false;
  #if defined(NRF52_PLATFORM) || defined(STM32_PLATFORM)
    fs->remove(FILTER_MUPS_FILE);
    File file = fs->open(FILTER_MUPS_FILE, FILE_O_WRITE);
  #elif defined(RP2040_PLATFORM)
    File file = fs->open(FILTER_MUPS_FILE, "w");
  #else
    File file = fs->open(FILTER_MUPS_FILE, "w", true);
  #endif
    if (!file) return false;
    file.write(reinterpret_cast<const uint8_t*>(&_p), sizeof(_p));
    file.close();
    return true;
  }
#endif
};
