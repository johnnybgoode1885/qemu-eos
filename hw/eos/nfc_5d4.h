#ifndef EOS_NFC_5D4_H
#define EOS_NFC_5D4_H

/* 1.3.3 FE742F40 selects I2C0, slave A8 and IRQ 4A.
 * Model just the local tag. No RF interface or host persistence. */
typedef struct {
    uint8_t memory[1024];
    uint8_t request[1 + 4 + 255];
    uint8_t response[1 + 255];
    unsigned used, length, next;
} EOS5D4NFC;

static inline void nfc_5d4_init(EOS5D4NFC *tag)
{
    /* FE7976DC attribute block and a synthetic camera URI. The firmware
     * expects a URI with a product type at FE6CBFEA, even at first boot. */
    static const char uri[] = "canon-a01://?vsn=1.1&_rev=01.03&pdt=dslr";
    static const uint8_t initial[] = {
        0x11, 12, 8, 0, 48, 0, 0, 0, 0, 0, 1, 0, 0, sizeof(uri) + 4, 0, 0,
        0xd1, 1, sizeof(uri), 'U', 0
    };
    memset(tag, 0, sizeof(*tag));
    memcpy(tag->memory, initial, sizeof(initial));
    memcpy(tag->memory + sizeof(initial), uri, sizeof(uri) - 1);
    unsigned sum = 0;
    for (unsigned i = 0; i < 14; i++) {
        sum += tag->memory[i];
    }
    tag->memory[14] = sum >> 8;
    tag->memory[15] = sum;
}

static inline bool nfc_5d4_complete(EOS5D4NFC *tag)
{
    const uint8_t *p = tag->request;
    if (tag->used < 2 || p[0] != 0xa8) {
        return false;
    }
    tag->next = 0;
    tag->length = 1;
    tag->response[0] = 0; /* malformed command */
    switch (p[1]) {
    case 0x78: /* FE7974BC, reset or select system area */
        if (tag->used != 3 || (p[2] != 1 && p[2] != 8)) {
            return true;
        }
        break;
    case 0x68: /* FE797506, idle with reset complete */
        if (tag->used != 2) {
            return true;
        }
        tag->response[1] = 0;
        tag->length++;
        break;
    case 0x08: /* FE79744C, read */
    case 0x18: /* FE7973F4, write */
    {
        if (tag->used < 5) {
            return true;
        }
        unsigned offset = (p[2] << 8) | p[3];
        unsigned size = p[4];
        bool write = p[1] == 0x18;
        if (!size || offset + size > sizeof(tag->memory) ||
            tag->used != 5 + (write ? size : 0)) {
            return true;
        }
        if (write) {
            memcpy(tag->memory + offset, p + 5, size);
        } else {
            memcpy(tag->response + 1, tag->memory + offset, size);
            tag->length += size;
        }
        break;
    }
    default:
        return true;
    }
    tag->response[0] = 5; /* FE3EFC66 command complete */
    return true;
}
#endif
