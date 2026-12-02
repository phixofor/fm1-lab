/* Tests for the Takelink module: cc -std=c99 -Wall -Wextra test_takelink.c takelink.c && ./a.out */
#include <stdio.h>
#include <string.h>
#include "takelink.h"

static int fails, checks;
#define CHECK(c, what) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, what); } } while (0)

typedef struct {
    TLinkEv ev[32];
    int n;
} Buf;

static void collect(const TLinkEv *e, void *ctx)
{
    Buf *b = ctx;
    if (b->n < 32)
        b->ev[b->n] = *e;
    b->n++;
}

int main(void)
{
    static const TLinkEv src[6] = {
        {0,   60, 1, 100, 1},
        {48,  60, 0,   0, 1},
        {96,  64, 1,  90, 1},
        {144, 64, 0,   0, 1},
        {400, 67, 1, 110, 2},
        {700, 67, 0,   0, 2},
    };
    char url[256];
    size_t len;
    uint16_t bpm = 0, tpqn = 0;
    Buf out;
    int n, i, match;

    len = tlink_encode(120, 96, src, 6, url, sizeof url);
    CHECK(len > 0 && len < 48, "6 events encode to a short URL token");

    out.n = 0;
    n = tlink_decode(url, len, &bpm, &tpqn, collect, &out);
    CHECK(n == 6 && out.n == 6 && bpm == 120 && tpqn == 96, "round-trip decodes header and count");

    match = 1;
    for (i = 0; i < 6; i++) {
        if (out.ev[i].t != src[i].t || out.ev[i].note != src[i].note ||
            out.ev[i].on != src[i].on || out.ev[i].vel != src[i].vel ||
            out.ev[i].part != src[i].part)
            match = 0;
    }
    CHECK(match, "every event matches after round-trip");

    /* Empty take round-trip */
    len = tlink_encode(128, 96, 0, 0, url, sizeof url);
    CHECK(len > 0 && tlink_decode(url, len, &bpm, &tpqn, 0, 0) == 0 && bpm == 128 && tpqn == 96,
          "empty take encodes and decodes");

    /* Buffer too small fails cleanly */
    CHECK(tlink_encode(120, 96, src, 6, url, 8) == 0, "small output buffer returns 0");

    /* Invalid / truncated inputs rejected */
    CHECK(tlink_decode("", 0, 0, 0, 0, 0) == -1, "empty string rejected");
    CHECK(tlink_decode("!!!", 3, 0, 0, 0, 0) == -1, "invalid base64url chars rejected");
    len = tlink_encode(120, 96, src, 6, url, sizeof url);
    CHECK(tlink_decode(url, len - 2, 0, 0, 0, 0) == -1, "truncated payload rejected");

    printf("takelink module: %d checks, %d failed (6-event token=%u chars)\n",
           checks, fails, (unsigned)len);
    return fails ? 1 : 0;
}
