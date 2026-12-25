/* Standalone check: cc -std=c99 tests/eos-5d4-nfc.c -o /tmp/nfc-test */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "../hw/eos/nfc_5d4.h"

int main(void)
{
    EOS5D4NFC tag;
    nfc_5d4_init(&tag);
    unsigned sum = 0;
    for (unsigned i = 0; i < 14; ++i) {
        sum += tag.memory[i];
    }
    assert(sum == tag.memory[14] * 256u + tag.memory[15]);
    assert(tag.memory[13] == tag.memory[18] + 4);

    uint8_t *p = tag.request;
    p[0] = 0xa8;
    p[1] = 0x78;
    p[2] = 1;
    tag.used = 3;
    assert(nfc_5d4_complete(&tag) && tag.response[0] == 5);
    p[1] = 0x68;
    tag.used = 2;
    assert(nfc_5d4_complete(&tag) && tag.length == 2 && !tag.response[1]);

    /* Maximum write ending exactly at the boundary, then read back. */
    p[1] = 0x18;
    p[2] = 3;
    p[3] = 1;
    p[4] = 255;
    memset(p + 5, 0x53, 255);
    tag.used = sizeof(tag.request);
    assert(nfc_5d4_complete(&tag) && tag.response[0] == 5);
    p[5] = 0x54;
    tag.used++;
    assert(nfc_5d4_complete(&tag) && !tag.response[0]);
    p[1] = 0x08;
    tag.used = 5;
    assert(nfc_5d4_complete(&tag) && tag.length == 256);
    assert(tag.response[1] == 0x53 && tag.response[255] == 0x53);
    p[3]++;
    assert(nfc_5d4_complete(&tag) && !tag.response[0]);
    p[0] = 0xa9;
    assert(!nfc_5d4_complete(&tag));
    return 0;
}
