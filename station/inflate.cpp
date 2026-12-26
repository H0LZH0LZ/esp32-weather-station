#include "inflate.h"
#include <string.h>

namespace {
struct Reader {
  const uint8_t* p; const uint8_t* end;
  uint32_t bits = 0; int have = 0; bool bad = false;
  int bit() {
    if (!have) {
      if (p == end) { bad = true; return 0; }
      bits = *p++;
      have = 8;
    }
    const int b = bits & 1;
    bits >>= 1;
    have--;
    return b;
  }
  int get(int n) {
    int v = 0;
    for (int i = 0; i < n; i++) v |= bit() << i;
    return v;
  }
};

struct Tree {
  uint16_t count[16], symbol[288];
  bool build(const uint8_t* lengths, int n) {
    memset(count, 0, sizeof count);
    for (int i = 0; i < n; i++) count[lengths[i]]++;
    count[0] = 0;
    int left = 1;
    for (int l = 1; l < 16; l++) if ((left = left * 2 - count[l]) < 0) return false;   // überbelegt
    uint16_t at[16] = {};
    for (int l = 1; l < 15; l++) at[l + 1] = at[l] + count[l];
    for (int i = 0; i < n; i++) if (lengths[i]) symbol[at[lengths[i]]++] = uint16_t(i);
    return true;
  }
  int read(Reader& r) const {
    int code = 0, first = 0, index = 0;
    for (int l = 1; l < 16 && !r.bad; l++) {
      code |= r.bit();
      if (code - count[l] < first) return symbol[index + code - first];
      index += count[l];
      first = (first + count[l]) << 1;
      code <<= 1;
    }
    r.bad = true;
    return -1;
  }
};

const uint16_t LEN_BASE[]  = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
const uint8_t  LEN_EXTRA[] = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
const uint16_t DIST_BASE[]  = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
const uint8_t  DIST_EXTRA[] = {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
}  // namespace

bool zlibInflate(const uint8_t* in, size_t length, uint8_t* out, size_t size) {
  if (length < 2 || (in[0] & 15) != 8 || (in[0] * 256 + in[1]) % 31 || in[1] & 32) return false;
  Reader r{in + 2, in + length};
  size_t n = 0;
  for (bool last = false; !last;) {
    last = r.get(1);
    const int type = r.get(2);
    if (type == 0) {                                         // unverpackt
      r.have = 0;
      const int len = r.get(16), inverse = r.get(16);
      if (r.bad || (len ^ inverse) != 0xFFFF || r.end - r.p < len || size - n < size_t(len)) return false;
      memcpy(out + n, r.p, size_t(len));
      r.p += len;
      n += size_t(len);
      continue;
    }
    if (type == 3) return false;
    Tree lit, dist;                                          // zusammen 1,3 KB auf dem Stack
    uint8_t lengths[320] = {};
    if (type == 1) {
      for (int i = 0; i < 288; i++) lengths[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
      lit.build(lengths, 288);
      memset(lengths, 5, 30);
      dist.build(lengths, 30);
    } else {
      static const uint8_t ORDER[] = {16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
      const int nl = r.get(5) + 257, nd = r.get(5) + 1, nc = r.get(4) + 4;
      if (nl > 286 || nd > 30) return false;
      for (int i = 0; i < nc; i++) lengths[ORDER[i]] = uint8_t(r.get(3));
      if (!lit.build(lengths, 19)) return false;
      memset(lengths, 0, sizeof lengths);
      for (int i = 0; i < nl + nd;) {
        const int s = lit.read(r);
        if (r.bad) return false;
        if (s < 16) { lengths[i++] = uint8_t(s); continue; }
        if (s == 16 && !i) return false;
        const uint8_t v = s == 16 ? lengths[i - 1] : 0;
        int repeat = s == 16 ? 3 + r.get(2) : s == 17 ? 3 + r.get(3) : 11 + r.get(7);
        if (i + repeat > nl + nd) return false;
        while (repeat--) lengths[i++] = v;
      }
      if (!lit.build(lengths, nl) || !dist.build(lengths + nl, nd)) return false;
    }
    for (;;) {
      const int s = lit.read(r);
      if (r.bad) return false;
      if (s < 256) { if (n == size) return false; out[n++] = uint8_t(s); continue; }
      if (s == 256) break;
      if (s > 285) return false;
      size_t len = LEN_BASE[s - 257] + size_t(r.get(LEN_EXTRA[s - 257]));
      const int d = dist.read(r);
      if (r.bad || d > 29) return false;
      const size_t back = DIST_BASE[d] + size_t(r.get(DIST_EXTRA[d]));
      if (r.bad || back > n || len > size - n) return false;
      for (; len--; n++) out[n] = out[n - back];
    }
  }
  return !r.bad && n == size;
}
