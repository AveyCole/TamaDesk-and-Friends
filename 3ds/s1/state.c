#include "emu.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#define STATE_MAGIC "TAMASTAT"
#define STATE_VERSION 1u

typedef struct StateHeader {
    char magic[8], build[32], device[32];
    uint32_t version, emu_size, rom_size, flash_crc;
} StateHeader;

static void state_why(char *why, size_t whysz, const char *fmt, ...)
{
    va_list ap;
    if (!why || !whysz) return;
    va_start(ap, fmt);
    vsnprintf(why, whysz, fmt, ap);
    va_end(ap);
}

static uint32_t state_crc32(const uint8_t *p, uint32_t n)
{
    static uint32_t table[256];
    if(!table[1])for(unsigned i=0;i<256;i++){uint32_t v=i;for(int j=0;j<8;j++)v=(v>>1)^((v&1)?0xedb88320u:0);table[i]=v;}
    uint32_t c=~0u;while(n--)c=table[(c^*p++)&255]^(c>>8);return ~c;
}
static int state_name(char dst[32], const char *src)
{
    size_t n = src ? strlen(src) : 0;
    if (n >= 32) return 0;
    memset(dst, 0, 32);
    if (n) memcpy(dst, src, n);
    return 1;
}

/* A save belongs to one Tamagotchi. Lock it while this window is open so a
 * second window cannot share its identity or overwrite its save/state files.
 * On Windows, the lock file disappears automatically if the emulator crashes. */
StateResult state_decode(Emu *e, const uint8_t *blob, size_t blob_len,
                         const char *build_id, char *why, size_t whysz)
{
    char want_build[32], want_device[32];
    StateHeader h;
    static Emu saved;

    if (!e || !e->rom || !blob || !build_id || !e->dev.name) {
        state_why(why, whysz, "invalid state decode arguments");
        return STATE_IO_ERROR;
    }
    if (!state_name(want_build, build_id) || !state_name(want_device, e->dev.name)) {
        state_why(why, whysz, "state build or device identifier too long");
        return STATE_IO_ERROR;
    }
    if (blob_len < sizeof h) { state_why(why, whysz, "truncated state header"); return STATE_REJECTED; }
    memcpy(&h, blob, sizeof h);
    if (memcmp(h.magic, STATE_MAGIC, 8)) {
        state_why(why, whysz, "state magic does not match"); return STATE_REJECTED;
    }
    if (h.version != STATE_VERSION) {
        state_why(why, whysz, "state version does not match"); return STATE_REJECTED;
    }
    if (h.emu_size != sizeof(Emu)) {
        state_why(why, whysz, "state Emu size does not match"); return STATE_REJECTED;
    }
    if (h.rom_size != e->dev.rom_size) {
        state_why(why, whysz, "state ROM size does not match"); return STATE_REJECTED;
    }
    if (memcmp(h.build, want_build, sizeof h.build)) {
        state_why(why, whysz, "state build identifier does not match"); return STATE_REJECTED;
    }
    if (memcmp(h.device, want_device, sizeof h.device)) {
        state_why(why, whysz, "state device name does not match"); return STATE_REJECTED;
    }
    if (h.flash_crc != state_crc32(e->rom, e->dev.rom_size)) {
        state_why(why, whysz, "state flash checksum does not match save"); return STATE_REJECTED;
    }
    if (blob_len < sizeof h + sizeof saved) { state_why(why, whysz, "truncated state payload"); return STATE_REJECTED; }
    if (blob_len != sizeof h + sizeof saved) { state_why(why, whysz, "state file has trailing data"); return STATE_REJECTED; }
    memcpy(&saved, blob + sizeof h, sizeof saved);

    {
        uint8_t *rom = e->rom;
        DeviceProfile dev = e->dev;
        bool trace = e->trace, io_log = e->io_log, ir_log = e->ir_log, tone_log = e->tone_log;
        bool debug_strap = e->debug_strap, stay_awake = e->stay_awake, no_sleep = e->no_sleep;
        bool btn_log = e->btn_log, nfc_log = e->nfc_log, nfc_log_rf = e->nfc_log_rf;
        bool auto_touch = e->auto_touch, ir_fast = e->ir_fast;
        bool lcd_log = e->lcd.log;
        bool auto_link = e->auto_link;
        int rtc_mult = e->rtc_mult, touch_type = e->touch_type, auto_link_port = e->auto_link_port;
        Link *link = e->link;
        Emu *nfc_peer = e->nfc_peer;
        NfcPeer *nfc_vpeer = e->nfc_vpeer;
        static Link auto_link_storage; auto_link_storage = e->auto_link_storage;
        uint32_t watch_lo = e->watch_lo, watch_hi = e->watch_hi, fwatch_lo = e->fwatch_lo, fwatch_hi = e->fwatch_hi;
        int rwatch_n = e->rwatch_n, rwatch_budget = e->rwatch_budget, fwatch_budget = e->fwatch_budget;
        uint32_t rwatch_lo[4], rwatch_hi[4];
        uint32_t pc_hook[PC_HOOKS], call_lo[CALL_RANGES], call_hi[CALL_RANGES];
        const char *pc_hook_name[PC_HOOKS];
        uint8_t pc_hook_ring[PC_HOOKS];
        int n_pc_hook = e->n_pc_hook, call_nranges = e->call_nranges;
        memcpy(rwatch_lo, e->rwatch_lo, sizeof rwatch_lo); memcpy(rwatch_hi, e->rwatch_hi, sizeof rwatch_hi);
        memcpy(pc_hook, e->pc_hook, sizeof pc_hook); memcpy(pc_hook_name, e->pc_hook_name, sizeof pc_hook_name);
        memcpy(pc_hook_ring, e->pc_hook_ring, sizeof pc_hook_ring);
        memcpy(call_lo, e->call_lo, sizeof call_lo); memcpy(call_hi, e->call_hi, sizeof call_hi);
        *e = saved;
        e->rom = rom; e->dev = dev;
        e->trace = trace; e->io_log = io_log; e->ir_log = ir_log; e->tone_log = tone_log;
        e->debug_strap = debug_strap; e->stay_awake = stay_awake; e->no_sleep = no_sleep;
        e->btn_log = btn_log; e->nfc_log = nfc_log; e->nfc_log_rf = nfc_log_rf;
        e->auto_touch = auto_touch; e->ir_fast = ir_fast; e->rtc_mult = rtc_mult;
        e->lcd.log = lcd_log;
        e->touch_type = touch_type; e->auto_link = auto_link; e->auto_link_port = auto_link_port;
        e->link = link; e->nfc_peer = nfc_peer; e->nfc_vpeer = nfc_vpeer;
        e->auto_link_storage = auto_link_storage;
        e->watch_lo = watch_lo; e->watch_hi = watch_hi; e->fwatch_lo = fwatch_lo; e->fwatch_hi = fwatch_hi;
        e->rwatch_n = rwatch_n; e->rwatch_budget = rwatch_budget; e->fwatch_budget = fwatch_budget;
        memcpy(e->rwatch_lo, rwatch_lo, sizeof rwatch_lo); memcpy(e->rwatch_hi, rwatch_hi, sizeof rwatch_hi);
        e->n_pc_hook = n_pc_hook; e->call_nranges = call_nranges;
        memcpy(e->pc_hook, pc_hook, sizeof pc_hook); memcpy(e->pc_hook_name, pc_hook_name, sizeof pc_hook_name);
        memcpy(e->pc_hook_ring, pc_hook_ring, sizeof pc_hook_ring);
        memcpy(e->call_lo, call_lo, sizeof call_lo); memcpy(e->call_hi, call_hi, sizeof call_hi);
    }
    e->tracef = NULL;
    e->lcd.logf = NULL;
    state_why(why, whysz, "loaded");
    return STATE_LOADED;
}

int state_encode(const Emu *e, const char *build_id, uint8_t **blob, size_t *blob_len,
                 char *why, size_t whysz)
{
    StateHeader h;
    uint8_t *out;
    if (!e || !e->rom || !build_id || !blob || !blob_len || !e->dev.name ||
        !state_name(h.build, build_id) || !state_name(h.device, e->dev.name)) {
        state_why(why, whysz, "invalid state encode arguments"); return 0;
    }
    out = malloc(sizeof h + sizeof *e);
    if (!out) { state_why(why, whysz, "out of memory"); return 0; }
    memcpy(h.magic, STATE_MAGIC, 8); h.version = STATE_VERSION;
    h.emu_size = sizeof(Emu); h.rom_size = e->dev.rom_size;
    h.flash_crc = state_crc32(e->rom, e->dev.rom_size);
    memcpy(out, &h, sizeof h); memcpy(out + sizeof h, e, sizeof *e);
    *blob = out; *blob_len = sizeof h + sizeof *e; state_why(why, whysz, "encoded");
    return 1;
}

