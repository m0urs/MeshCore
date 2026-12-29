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
//   dropped   - a queued resend was given up unsent because the channel stayed busy (PR #2670 never
//               forces a resend). Shown as a 4th figure only when it is not 0. Such a sequence is
//               neither cancelled nor ended and is not watched for a late answer.
// A high share of "ended" for one next hop means resends to it are sent blindly. The numbers do NOT
// tell whether that neighbour received the packet, only that this node did not hear it forwarding.
//
// Late answers (CLI "get resend.late"): nothing listens for an echo any more once the last resend has
// been sent. So every "ended" sequence is remembered for RESEND_LATE_WINDOW_MS, and received packets
// are checked against that list (observe(), called for every received packet):
//   relay hop - the same packet (same hash) heard with fewer path entries than we sent it with, i.e.
//               forwarded further down the route. Copies from upstream have more entries and do not count.
//   dest      - an ACK on the final hop: a direct one, or the flood ACK of a destination without a
//               return path (no path entries yet). An ACK cannot be tied to one message, so, like the
//               resend cancel of PR #2670, it is credited to the oldest remembered one, and only while
//               no final-hop resend is still pending. Treat the "dest" figure as approximate.
// The time shown is measured from the end of the last resend. A short delay can simply be the answer
// to that last transmission; it shows that the neighbour can be heard, not that earlier copies were lost.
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
#ifndef RESEND_LATE_SLOTS
  #define RESEND_LATE_SLOTS 8             // "ended" sequences watched at the same time; oldest is dropped
#endif
#ifndef RESEND_LATE_WINDOW_MS
  #define RESEND_LATE_WINDOW_MS 60000
#endif

class ResendHopStats {
  struct Entry {
    uint8_t  hash[3];
    uint8_t  hash_len;    // 0 = slot unused (always 0 for the "dest" entry)
    uint32_t started, cancelled, ended, dropped;
    uint32_t last_event;  // millis of the latest event, used to pick a slot for reuse
    uint32_t late, late_sum_ms, late_max_ms;   // ended sequences answered after all
  };

  // an ended sequence that is still watched for a late answer
  struct Watch {
    uint8_t  pkt_hash[MAX_HASH_SIZE];
    uint8_t  hop[3];
    uint8_t  hop_len;     // 0 = final hop ("dest")
    uint8_t  type;        // payload type
    uint8_t  path_count;  // path entries of the packet as we sent it
    bool     active;
    uint32_t ended_at;    // millis
  };

  Entry _hops[RESEND_HOP_SLOTS];
  Entry _dest;            // final hop
  Watch _watch[RESEND_LATE_SLOTS];

  Entry* find(const uint8_t* hash, uint8_t len) {
    if (len == 0) return &_dest;
    for (int i = 0; i < RESEND_HOP_SLOTS; i++) {
      if (_hops[i].hash_len == len && memcmp(_hops[i].hash, hash, len) == 0) return &_hops[i];
    }
    return NULL;
  }

  void watch(const mesh::Packet* pkt, const Entry* e, uint32_t now) {
    Watch* pick = &_watch[0];
    for (int i = 0; i < RESEND_LATE_SLOTS; i++) {
      if (!_watch[i].active) { pick = &_watch[i]; break; }
      if (now - _watch[i].ended_at > now - pick->ended_at) pick = &_watch[i];
    }
    memcpy(pick->pkt_hash, pkt->calculatePacketHash(), MAX_HASH_SIZE);
    memcpy(pick->hop, e->hash, sizeof(pick->hop));
    pick->hop_len = e->hash_len;
    pick->type = pkt->getPayloadType();
    pick->path_count = pkt->getPathHashCount();
    pick->ended_at = now;
    pick->active = true;
  }

  void countLate(Watch& w, uint32_t now) {
    w.active = false;                          // count each sequence once
    Entry* e = find(w.hop, w.hop_len);
    if (e == NULL) return;                     // table slot was reused meanwhile
    uint32_t delay = now - w.ended_at;
    e->late++;
    e->late_sum_ms += delay;
    if (delay > e->late_max_ms) e->late_max_ms = delay;
  }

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

  static void formatName(char* name, const Entry* e) {
    if (e->hash_len == 0) {
      strcpy(name, "dest");
    } else {
      for (int i = 0; i < e->hash_len; i++) sprintf(&name[i * 2], "%02X", e->hash[i]);
    }
  }

  // "<hop> started/cancelled/ended[/dropped]", or with 'late': "<hop> late/ended [avg/max s]"
  static int formatEntry(char* dest, size_t room, const Entry* e, bool late) {
    char name[8];
    formatName(name, e);
    if (!late) {
      int k = snprintf(dest, room, "%s %u/%u/%u", name,
                       (unsigned)e->started, (unsigned)e->cancelled, (unsigned)e->ended);
      if (e->dropped > 0 && k > 0 && (size_t)k < room) {
        k += snprintf(dest + k, room - k, "/%u", (unsigned)e->dropped);
      }
      return k;
    }
    if (e->late == 0) return snprintf(dest, room, "%s 0/%u", name, (unsigned)e->ended);
    unsigned avg = (e->late_sum_ms / e->late + 50) / 100;   // tenths of a second
    unsigned max = (e->late_max_ms + 50) / 100;
    return snprintf(dest, room, "%s %u/%u %u.%u/%u.%us", name, (unsigned)e->late, (unsigned)e->ended,
                    avg / 10, avg % 10, max / 10, max % 10);
  }

public:
  ResendHopStats() { reset(); }

  void reset() {
    memset(_hops, 0, sizeof(_hops));
    memset(&_dest, 0, sizeof(_dest));
    memset(_watch, 0, sizeof(_watch));
  }

  // Called for every received packet. 'we_are_next_hop': the first path entry is this node.
  void observe(const mesh::Packet* pkt, bool we_are_next_hop, uint32_t now) {
    // an ACK sent as flood and heard straight from its sender only counts for the final hop
    bool flood_ack = pkt->isRouteFlood() && pkt->getPayloadType() == PAYLOAD_TYPE_ACK &&
                     pkt->getPathHashCount() == 0;
    if ((!pkt->isRouteDirect() && !flood_ack) || pkt->getPayloadType() == PAYLOAD_TYPE_TRACE) return;

    Watch* oldest_dest = NULL;
    for (int i = 0; i < RESEND_LATE_SLOTS; i++) {
      Watch& w = _watch[i];
      if (!w.active) continue;
      if (now - w.ended_at > RESEND_LATE_WINDOW_MS) { w.active = false; continue; }
      if (w.hop_len == 0) {
        if (oldest_dest == NULL || now - w.ended_at > now - oldest_dest->ended_at) oldest_dest = &w;
      } else if (!flood_ack && w.type == pkt->getPayloadType() && pkt->getPathHashCount() < w.path_count &&
                 memcmp(w.pkt_hash, pkt->calculatePacketHash(), MAX_HASH_SIZE) == 0) {
        countLate(w, now);
        return;
      }
    }

    bool final_hop_ack = pkt->getPayloadType() == PAYLOAD_TYPE_ACK &&
                         (pkt->getPathHashCount() == 0 || we_are_next_hop);
    bool dest_pending = _dest.started > _dest.cancelled + _dest.ended + _dest.dropped;
    if (final_hop_ack && !dest_pending && oldest_dest != NULL) countLate(*oldest_dest, now);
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
    else if (event == RESEND_EV_DROP) e->dropped++;
    else if (event == RESEND_EV_END) {
      e->ended++;
      watch(pkt, e, now);
    }
  }

  // Writes "> s/c/e: <hop> started/cancelled/ended[/dropped] ..." into 'reply' (at most 'max_len' chars incl.
  // NUL), or with 'late' "> late/ended: <hop> late/ended avg/max ..." for hops with ended sequences.
  // Entries are sorted by "ended" (highest first); entries that do not fit are summarised as "+N".
  void format(char* reply, size_t max_len, bool late = false) const {
    const Entry* list[RESEND_HOP_SLOTS + 1];
    int n = 0;
    if (late ? _dest.ended > 0 : (_dest.started || _dest.cancelled || _dest.ended)) list[n++] = &_dest;
    for (int i = 0; i < RESEND_HOP_SLOTS; i++) {
      if (_hops[i].hash_len != 0 && (!late || _hops[i].ended > 0)) list[n++] = &_hops[i];
    }
    if (n == 0) {
      snprintf(reply, max_len, late ? "> no ended resends" : "> no resends recorded");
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

    size_t len = snprintf(reply, max_len, late ? "> late/ended:" : "> s/c/e:");
    int shown = 0;
    for (; shown < n; shown++) {
      char item[40];
      int k = formatEntry(item, sizeof(item), list[shown], late);
      // keep room for a trailing " +NN" in case not everything fits
      if (len + 1 + k + 5 >= max_len) break;
      len += snprintf(reply + len, max_len - len, " %s", item);
    }
    if (shown < n) snprintf(reply + len, max_len - len, " +%d", n - shown);
  }
};
