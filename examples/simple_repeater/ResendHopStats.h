#pragma once

// mups: diagnostics for repeated sending (PR #2670), shown with the CLI command "get resend.hops".
//
// Why: a relay cancels a queued resend only when it overhears the next hop forwarding the packet.
// If it can never hear that neighbour (asymmetric link, hidden node), every packet through that hop
// is resent the maximum number of times. These counters show how often that happens, per next hop,
// so a decision about limiting resends can be based on numbers.
//
// What is counted (events come from Dispatcher::onResendEvent(), see src/Dispatcher.h):
//   started   - a first resend was queued for a packet (a resend sequence begins)
//   cancelled - a queued resend was dropped: the next hop's forward was overheard, or on the final
//               hop the destination's ACK
//   ended     - the last resend of a sequence was transmitted and nothing had cancelled it before
// A high share of "ended" for one next hop means resends to it are sent blindly. The numbers do NOT
// tell whether that neighbour received the packet, only that this node did not hear it forwarding.
//
// Key: the first path entry of the packet = the next hop (1..3 bytes, as used by the packet).
// Packets on the final hop (empty path; the destination follows from the payload) are counted in one
// separate entry shown as "dest". TRACE packets are ignored, because their path holds SNR values.
// The table holds RESEND_HOP_SLOTS neighbours; when it is full, the entry with the oldest event is
// reused (its counters start again from 0). Counters live in RAM only: reset by "clear stats" or reboot.

#include <Mesh.h>
#include <stdio.h>
#include <string.h>

#ifndef RESEND_HOP_SLOTS
  #define RESEND_HOP_SLOTS 16
#endif

class ResendHopStats {
  struct Entry {
    uint8_t  hash[3];
    uint8_t  hash_len;    // 0 = slot unused (always 0 for the "dest" entry)
    uint32_t started, cancelled, ended;
    uint32_t last_event;  // millis of the latest event, used to pick a slot for reuse
  };

  Entry _hops[RESEND_HOP_SLOTS];
  Entry _dest;            // final hop

  // Returns the entry for this next-hop hash; creates one (free slot, else oldest) if missing.
  Entry* lookup(const uint8_t* hash, uint8_t len, uint32_t now) {
    for (int i = 0; i < RESEND_HOP_SLOTS; i++) {
      if (_hops[i].hash_len == len && memcmp(_hops[i].hash, hash, len) == 0) return &_hops[i];
    }
    Entry* pick = NULL;
    for (int i = 0; i < RESEND_HOP_SLOTS && pick == NULL; i++) {
      if (_hops[i].hash_len == 0) pick = &_hops[i];
    }
    if (pick == NULL) {
      pick = &_hops[0];
      for (int i = 1; i < RESEND_HOP_SLOTS; i++) {
        if (now - _hops[i].last_event > now - pick->last_event) pick = &_hops[i];
      }
    }
    memset(pick, 0, sizeof(*pick));
    memcpy(pick->hash, hash, len);
    pick->hash_len = len;
    return pick;
  }

  static int formatEntry(char* dest, size_t room, const Entry* e) {
    char name[8];
    if (e->hash_len == 0) {
      strcpy(name, "dest");
    } else {
      for (int i = 0; i < e->hash_len; i++) sprintf(&name[i * 2], "%02X", e->hash[i]);
    }
    return snprintf(dest, room, "%s %u/%u/%u", name,
                    (unsigned)e->started, (unsigned)e->cancelled, (unsigned)e->ended);
  }

public:
  ResendHopStats() { reset(); }

  void reset() {
    memset(_hops, 0, sizeof(_hops));
    memset(&_dest, 0, sizeof(_dest));
  }

  // Called from the repeater's onResendEvent() override. 'event' is one of RESEND_EV_*.
  void note(const mesh::Packet* pkt, uint8_t event, uint32_t now) {
    if (pkt->getPayloadType() == PAYLOAD_TYPE_TRACE) return;

    Entry* e;
    if (pkt->getPathHashCount() == 0) {
      e = &_dest;
    } else {
      uint8_t len = pkt->getPathHashSize();
      if (len > sizeof(e->hash)) len = sizeof(e->hash);
      e = lookup(pkt->path, len, now);
    }
    e->last_event = now;
    if (event == RESEND_EV_START) e->started++;
    else if (event == RESEND_EV_CANCEL) e->cancelled++;
    else if (event == RESEND_EV_END) e->ended++;
  }

  // Writes "> <hop> started/cancelled/ended, ..." into 'reply' (at most 'max_len' chars incl. NUL).
  // Entries are sorted by "ended" (highest first); entries that do not fit are summarised as "+N".
  void format(char* reply, size_t max_len) const {
    const Entry* list[RESEND_HOP_SLOTS + 1];
    int n = 0;
    if (_dest.started || _dest.cancelled || _dest.ended) list[n++] = &_dest;
    for (int i = 0; i < RESEND_HOP_SLOTS; i++) {
      if (_hops[i].hash_len != 0) list[n++] = &_hops[i];
    }
    if (n == 0) {
      snprintf(reply, max_len, "> no resends recorded");
      return;
    }
    // simple selection sort: ended desc, then started desc
    for (int i = 0; i < n - 1; i++) {
      int best = i;
      for (int j = i + 1; j < n; j++) {
        if (list[j]->ended > list[best]->ended ||
            (list[j]->ended == list[best]->ended && list[j]->started > list[best]->started)) best = j;
      }
      const Entry* t = list[i]; list[i] = list[best]; list[best] = t;
    }

    size_t len = snprintf(reply, max_len, "> s/c/e:");
    int shown = 0;
    for (; shown < n; shown++) {
      char item[40];
      int k = formatEntry(item, sizeof(item), list[shown]);
      // keep room for a trailing " +NN" in case not everything fits
      if (len + 1 + k + 5 >= max_len) break;
      len += snprintf(reply + len, max_len - len, " %s", item);
    }
    if (shown < n) snprintf(reply + len, max_len - len, " +%d", n - shown);
  }
};
