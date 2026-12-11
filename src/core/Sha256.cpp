#include "Sha256.h"
#include <cstdlib>
#include <cstring>

// SHA-256 con le istruzioni SHA-NI (Intel dal 2017 circa / Ice Lake, AMD Zen): 5-8 volte più
// veloce del codice portabile. Si usano solo se la CPU le ha; altrimenti il codice portabile.
#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
#define TF_SHA_X86 1
#include <immintrin.h>
#ifdef _MSC_VER
#include <intrin.h>
#else
#include <cpuid.h>
#endif
#endif

namespace tf {

static const uint32_t K[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};

static inline uint32_t rotr(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }

void Sha256::reset() {
    static const uint32_t init[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,
                                     0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    std::memcpy(h_, init, sizeof(h_));
    bufLen_ = 0;
    total_ = 0;
}

static void blockScalar(uint32_t* h_, const uint8_t* p) {
    uint32_t w[64];
    for (int i = 0; i < 16; ++i)
        w[i] = (uint32_t)p[i*4] << 24 | (uint32_t)p[i*4+1] << 16 | (uint32_t)p[i*4+2] << 8 | p[i*4+3];
    for (int i = 16; i < 64; ++i) {
        uint32_t s0 = rotr(w[i-15], 7) ^ rotr(w[i-15], 18) ^ (w[i-15] >> 3);
        uint32_t s1 = rotr(w[i-2], 17) ^ rotr(w[i-2], 19) ^ (w[i-2] >> 10);
        w[i] = w[i-16] + s0 + w[i-7] + s1;
    }
    uint32_t a=h_[0],b=h_[1],c=h_[2],d=h_[3],e=h_[4],f=h_[5],g=h_[6],h=h_[7];
    for (int i = 0; i < 64; ++i) {
        uint32_t S1 = rotr(e,6) ^ rotr(e,11) ^ rotr(e,25);
        uint32_t ch = (e & f) ^ (~e & g);
        uint32_t t1 = h + S1 + ch + K[i] + w[i];
        uint32_t S0 = rotr(a,2) ^ rotr(a,13) ^ rotr(a,22);
        uint32_t mj = (a & b) ^ (a & c) ^ (b & c);
        uint32_t t2 = S0 + mj;
        h=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
    }
    h_[0]+=a; h_[1]+=b; h_[2]+=c; h_[3]+=d; h_[4]+=e; h_[5]+=f; h_[6]+=g; h_[7]+=h;
}


#ifdef TF_SHA_X86

#if defined(__GNUC__) || defined(__clang__)
#define TF_SHA_TARGET __attribute__((target("sha,sse4.1,ssse3")))
#else
#define TF_SHA_TARGET
#endif

// Implementazione classica con SHA-NI (schema di Intel): 4 round per istruzione sha256rnds2 x2.
TF_SHA_TARGET static void blocksShaNi(uint32_t* state, const uint8_t* data, size_t n) {
    const __m128i MASK = _mm_set_epi64x(0x0c0d0e0f08090a0bULL, 0x0405060700010203ULL);
    __m128i tmp = _mm_loadu_si128((const __m128i*)&state[0]);
    __m128i st1 = _mm_loadu_si128((const __m128i*)&state[4]);
    tmp = _mm_shuffle_epi32(tmp, 0xB1);          // CDAB
    st1 = _mm_shuffle_epi32(st1, 0x1B);          // EFGH
    __m128i st0 = _mm_alignr_epi8(tmp, st1, 8);  // ABEF
    st1 = _mm_blend_epi16(st1, tmp, 0xF0);       // CDGH

    while (n--) {
        const __m128i abef = st0, cdgh = st1;
        __m128i msg, m0, m1, m2, m3, t;

#define TF_K(i) _mm_loadu_si128((const __m128i*)&K[i])
#define TF_RND(m, i)                                         \
        msg = _mm_add_epi32(m, TF_K(i));                     \
        st1 = _mm_sha256rnds2_epu32(st1, st0, msg);          \
        msg = _mm_shuffle_epi32(msg, 0x0E);                  \
        st0 = _mm_sha256rnds2_epu32(st0, st1, msg);

        m0 = _mm_shuffle_epi8(_mm_loadu_si128((const __m128i*)(data + 0)), MASK);
        TF_RND(m0, 0)
        m1 = _mm_shuffle_epi8(_mm_loadu_si128((const __m128i*)(data + 16)), MASK);
        TF_RND(m1, 4)
        m0 = _mm_sha256msg1_epu32(m0, m1);
        m2 = _mm_shuffle_epi8(_mm_loadu_si128((const __m128i*)(data + 32)), MASK);
        TF_RND(m2, 8)
        m1 = _mm_sha256msg1_epu32(m1, m2);
        m3 = _mm_shuffle_epi8(_mm_loadu_si128((const __m128i*)(data + 48)), MASK);

        // round 12-59: schema ripetuto con la pianificazione dei messaggi
#define TF_STEP(a, b, c, d, i)                               \
        msg = _mm_add_epi32(d, TF_K(i));                     \
        st1 = _mm_sha256rnds2_epu32(st1, st0, msg);          \
        t = _mm_alignr_epi8(d, c, 4);                        \
        a = _mm_add_epi32(a, t);                             \
        a = _mm_sha256msg2_epu32(a, d);                      \
        msg = _mm_shuffle_epi32(msg, 0x0E);                  \
        st0 = _mm_sha256rnds2_epu32(st0, st1, msg);          \
        c = _mm_sha256msg1_epu32(c, d);

        TF_STEP(m0, m1, m2, m3, 12)
        TF_STEP(m1, m2, m3, m0, 16)
        TF_STEP(m2, m3, m0, m1, 20)
        TF_STEP(m3, m0, m1, m2, 24)
        TF_STEP(m0, m1, m2, m3, 28)
        TF_STEP(m1, m2, m3, m0, 32)
        TF_STEP(m2, m3, m0, m1, 36)
        TF_STEP(m3, m0, m1, m2, 40)
        TF_STEP(m0, m1, m2, m3, 44)
        TF_STEP(m1, m2, m3, m0, 48)
        // round 52-63: niente più msg1
        msg = _mm_add_epi32(m1, TF_K(52));
        st1 = _mm_sha256rnds2_epu32(st1, st0, msg);
        t = _mm_alignr_epi8(m1, m0, 4);
        m2 = _mm_add_epi32(m2, t);
        m2 = _mm_sha256msg2_epu32(m2, m1);
        msg = _mm_shuffle_epi32(msg, 0x0E);
        st0 = _mm_sha256rnds2_epu32(st0, st1, msg);

        msg = _mm_add_epi32(m2, TF_K(56));
        st1 = _mm_sha256rnds2_epu32(st1, st0, msg);
        t = _mm_alignr_epi8(m2, m1, 4);
        m3 = _mm_add_epi32(m3, t);
        m3 = _mm_sha256msg2_epu32(m3, m2);
        msg = _mm_shuffle_epi32(msg, 0x0E);
        st0 = _mm_sha256rnds2_epu32(st0, st1, msg);

        TF_RND(m3, 60)
#undef TF_STEP
#undef TF_RND
#undef TF_K
        st0 = _mm_add_epi32(st0, abef);
        st1 = _mm_add_epi32(st1, cdgh);
        data += 64;
    }

    tmp = _mm_shuffle_epi32(st0, 0x1B);          // FEBA
    st1 = _mm_shuffle_epi32(st1, 0xB1);          // DCHG
    st0 = _mm_blend_epi16(tmp, st1, 0xF0);       // DCBA
    st1 = _mm_alignr_epi8(st1, tmp, 8);          // ABEF -> HGFE
    _mm_storeu_si128((__m128i*)&state[0], st0);
    _mm_storeu_si128((__m128i*)&state[4], st1);
}

static bool cpuHasShaNi() {
#ifdef _MSC_VER
    unsigned b = 0, c = 0;
    int r[4];
    __cpuid(r, 0);
    if (r[0] < 7) return false;
    __cpuid(r, 1);
    c = (unsigned)r[2];
    bool sse41 = (c >> 19) & 1, ssse3 = (c >> 9) & 1;
    __cpuidex(r, 7, 0);
    b = (unsigned)r[1];
#else
    unsigned a = 0, b = 0, c = 0, d = 0;
    if (__get_cpuid_max(0, nullptr) < 7) return false;
    __cpuid(1, a, b, c, d);
    bool sse41 = (c >> 19) & 1, ssse3 = (c >> 9) & 1;
    __cpuid_count(7, 0, a, b, c, d);
#endif
    return sse41 && ssse3 && ((b >> 29) & 1);
}

#endif  // TF_SHA_X86

// Scelta fatta una volta sola; TF_SHA_PORTABLE=1 nell'ambiente forza il codice portabile (test).
static bool useShaNi() {
#ifdef TF_SHA_X86
    static const bool on = [] {
        bool forcePortable = false;
#ifdef _MSC_VER
        char* e = nullptr;
        size_t n = 0;
        if (_dupenv_s(&e, &n, "TF_SHA_PORTABLE") == 0 && e) {
            forcePortable = *e == '1';
            free(e);
        }
#else
        const char* e = std::getenv("TF_SHA_PORTABLE");
        forcePortable = e && *e == '1';
#endif
        return !forcePortable && cpuHasShaNi();
    }();
    return on;
#else
    return false;
#endif
}

bool Sha256::hardwareAccelerated() { return useShaNi(); }

void Sha256::blocks(const uint8_t* p, size_t n) {
#ifdef TF_SHA_X86
    if (useShaNi()) { blocksShaNi(h_, p, n); return; }
#endif
    for (; n; --n, p += 64) blockScalar(h_, p);
}

void Sha256::update(const void* data, size_t len) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    total_ += len;
    if (bufLen_) {
        size_t take = 64 - bufLen_ < len ? 64 - bufLen_ : len;
        std::memcpy(buf_ + bufLen_, p, take);
        bufLen_ += take; p += take; len -= take;
        if (bufLen_ == 64) { blocks(buf_, 1); bufLen_ = 0; }
    }
    if (len >= 64) {
        size_t n = len / 64;
        blocks(p, n);
        p += n * 64;
        len -= n * 64;
    }
    if (len) { std::memcpy(buf_, p, len); bufLen_ = len; }
}

std::array<uint8_t, 32> Sha256::digest() {
    Sha256 c = *this;
    uint64_t bits = c.total_ * 8;
    uint8_t pad = 0x80, zero = 0;
    c.update(&pad, 1);
    while (c.bufLen_ != 56) c.update(&zero, 1);
    uint8_t lenb[8];
    for (int i = 0; i < 8; ++i) lenb[i] = (uint8_t)(bits >> (56 - 8 * i));
    c.update(lenb, 8);
    std::array<uint8_t, 32> out{};
    for (int i = 0; i < 8; ++i) {
        out[i*4] = (uint8_t)(c.h_[i] >> 24); out[i*4+1] = (uint8_t)(c.h_[i] >> 16);
        out[i*4+2] = (uint8_t)(c.h_[i] >> 8); out[i*4+3] = (uint8_t)c.h_[i];
    }
    return out;
}

std::string Sha256::hex() {
    static const char* hx = "0123456789abcdef";
    auto d = digest();
    std::string s;
    s.reserve(64);
    for (uint8_t b : d) { s += hx[b >> 4]; s += hx[b & 15]; }
    return s;
}

} // namespace tf
