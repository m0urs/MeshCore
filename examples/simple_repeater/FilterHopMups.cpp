// mups: hop filter (HopFilter.h, from marcelverdult/meshcore_filter) inside the DMC packet filter.
//
// Kept in its own file so updates of the Dutch filter files do not touch it. The rules live in their
// own file /hopfilter (format of the fork they come from, so a repeater changing between the two
// firmwares keeps them), never in /filter_prefs.
//
// Behaviour inside mups:
//   - active only with "filter on"; in dry-run a hit is counted but the packet is taken in
//   - ACL contacts have priority, as for every other DMC filter rule
//   - checked before the packet is marked as seen (MyMesh::filterRecvFloodPacket), so a dropped
//     packet is neither processed nor forwarded, and the same message over another path still gets in
//   - drops are counted per rule ("filter hop list", also in dry-run) and in the DMC path counter

#include "Filter.h"

#include <Arduino.h>

#define HOP_FILTER_FILE "/hopfilter"
#define HOP_FILTER_TMP  "/hopfilter.tmp"

int Filter::hopRuleSlot(const mesh::Packet* packet) {
  if (!_prefs.filter_enabled) return -1;
  int rule = _hop.findRule(packet);
  if (rule < 0 || hasPriority(packet)) return -1;
  return rule;
}

bool Filter::dropHopRule(const mesh::Packet* packet, int rule) {
  _hop.countDrop(rule, packet->getPathHashSize());
  FilterStat::recordPath(_cnt, -1);   // total only: the slot counters belong to "filter path"
  uint8_t src;
  if (srcHash(packet, &src)) FilterStat::recordSrc(_cnt, src);
  return !drop(packet);   // drop() returns true in dry-run
}

// A missing file is an empty list. A damaged file switches the hop filter off and stays as it is;
// the repeater starts anyway.
void Filter::loadHopRules(FILESYSTEM* fs) {
  _hop.begin();
  if (fs == nullptr) return;
#if defined(NRF52_PLATFORM) || defined(STM32_PLATFORM)
  fs->remove(HOP_FILTER_TMP);   // an unfinished save: never read
#endif
  if (!fs->exists(HOP_FILTER_FILE)) return;
  uint8_t buf[HPF_FILE_MAX + 1];   // one byte more than a file can hold: a longer file fails the length check
  size_t n = 0;
#if defined(RP2040_PLATFORM)
  File file = fs->open(HOP_FILTER_FILE, "r");
#else
  File file = fs->open(HOP_FILTER_FILE);
#endif
  if (file) {
    int r = file.read(buf, sizeof(buf));
    n = r > 0 ? (size_t)r : 0;
    file.close();
  }
  if (_hop.load(buf, n) != HPF_OK) Serial.println("hop filter: file damaged, hop filter off (filter hop clear)");
}

bool Filter::saveHopRules(FILESYSTEM* fs) const {
  if (fs == nullptr) return false;
  uint8_t buf[HPF_FILE_MAX];
  size_t n = _hop.save(buf);
#if defined(NRF52_PLATFORM) || defined(STM32_PLATFORM)
  // temporary file, checked, then renamed over the old one (FILE_O_WRITE appends: start empty)
  fs->remove(HOP_FILTER_TMP);
  if (fs->exists(HOP_FILTER_TMP)) return false;
  File file = fs->open(HOP_FILTER_TMP, FILE_O_WRITE);
  if (!file) return false;
  bool ok = file.write(buf, n) == n;
  file.close();
  if (ok) {
    File chk = fs->open(HOP_FILTER_TMP);
    ok = chk && (size_t)chk.size() == n;
    if (chk) chk.close();
  }
  if (ok) ok = fs->rename(HOP_FILTER_TMP, HOP_FILTER_FILE);
  if (!ok) fs->remove(HOP_FILTER_TMP);
  return ok;
#else
  #if defined(RP2040_PLATFORM)
  File file = fs->open(HOP_FILTER_FILE, "w");
  #else
  File file = fs->open(HOP_FILTER_FILE, "w", true);
  #endif
  if (!file) return false;
  bool ok = file.write(buf, n) == n;
  file.close();
  return ok;
#endif
}

bool Filter::hopCommand(FILESYSTEM* fs, const char* command, char* reply, const uint8_t* self_key,
                        HpNeighbourFn next, void* ctx) {
  static_assert(HPF_REPLY_MAX < FILTER_REPLY_SIZE, "hop filter replies no longer fit the reply buffer");
  bool changed;
  if (!_hop.command(command, reply, &changed, self_key, next, ctx)) return false;
  if (changed && !saveHopRules(fs)) {
    snprintf(reply, FILTER_REPLY_SIZE, "Err - not saved (flash write failed), the change holds until reboot");
  }
  return true;
}
