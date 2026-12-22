/*
 * stream: the stream reader, one disc file read through a cache of sectors.
 *
 * stream_file_open opens the file (file-info block stream_file_info) and stream_file_close closes
 * it. stream_file_read_step copies bytes out of the sector cache, starting a DVD read for the
 * next chunk when it runs out and returning 0 until stream_file_poll_transfer has seen that read
 * finish; stream_file_read_waiting calls it until it is done. The texture loader reads .gvr files
 * this way (texture_load.c).
 */

typedef signed int s32;
typedef unsigned int u32;
typedef unsigned char u8;

typedef struct StreamFile {
    u8 pad0[0x34];
    u32 value34;
} StreamFile;

extern u8 stream_file_dvd_record[];
extern u8 stream_cache_storage[];
extern s32 texture_cache_error[];
extern s32 stream_cache_chunk_sectors;
extern s32 stream_file_size;
extern s32 stream_file_sector_count;
extern s32 stream_file_sector_offset;
extern s32 stream_transfer_direct;
extern s32 stream_file_state;
extern s32 stream_file_sector;
extern s32 stream_file_position;
extern s32 stream_read_remaining;
extern u8 *stream_read_destination;
extern s32 stream_cache_bytes;
extern s32 stream_cache_sector_count;
extern s32 stream_cache_first_sector;
extern u8 *stream_cache_buffer;
extern StreamFile *stream_file_info;

extern void DCFlushRange(void *, u32);
extern s32 fn_8023A818(char *file_name, StreamFile *file_info);
extern void fn_8023A8E0(void* object);
extern s32 fn_8023AB88(void *, void *, s32, s32, void *, s32);
extern s32 fn_8023AC78(void *file_info);
extern s32 fn_8023CD10(void *file_info);
extern void *block_copy_bytes(void *, const void *, u32);

s32 stream_file_read_step(void *destination, u32 size);
void stream_file_poll_transfer(void);
s32 stream_file_read_cache_chunk(s32 sector);
s32 stream_file_read_waiting(void *destination, u32 size);
void stream_file_close(void);
s32 stream_file_open(char *file_name);
s32 stream_file_length(u32* out_value);

/* --- 0x80007BFC: read bytes from the stream file, a step per call --- */

static inline s32 cached_sector(s32 sector) {
    s32 first = stream_cache_first_sector;
    s32 last = first + (stream_cache_sector_count - 1);
    if (first < 0) return -1;
    if (first <= sector && sector <= last) return 1;
    return -1;
}

s32 stream_file_read_step(void *destination, u32 size) {
    s32 pending;
    if (size == 0) return 1;
    stream_file_poll_transfer();
    switch (stream_file_state) {
    case 2:
        return 0;
    case 3:
        stream_read_remaining = size;
        stream_read_destination = destination;
        stream_file_state = 1;
    case 1:
        while (stream_file_state != 3) {
            if (stream_file_size < stream_file_position + stream_read_remaining)
                stream_read_remaining = stream_file_size - stream_file_position;
            stream_file_sector = stream_file_position >> 11;
            stream_file_sector_offset = stream_file_position & 0x7FF;
            if (stream_file_sector > stream_file_sector_count) {
                texture_cache_error[2] = 5;
                return -1;
            }
            if (cached_sector(stream_file_sector) > 0) {
                s32 available = stream_cache_bytes - stream_file_sector_offset;
                if (stream_read_remaining <= available) {
                    block_copy_bytes(stream_read_destination, stream_cache_buffer + stream_file_sector_offset, stream_read_remaining);
                    DCFlushRange(stream_read_destination, stream_read_remaining);
                    stream_read_destination = 0;
                    stream_file_position += stream_read_remaining;
                    stream_read_remaining = 0;
                    stream_file_state = 3;
                    stream_file_sector = stream_file_position >> 11;
                    stream_file_sector_offset = stream_file_position & 0x7FF;
                    if (stream_file_sector_offset == 0 && stream_file_sector < stream_file_sector_count) {
                        stream_file_read_cache_chunk(stream_file_sector);
                        stream_file_state = 0;
                    }
                    return 1;
                } else {
                    block_copy_bytes(stream_read_destination, stream_cache_buffer + stream_file_sector_offset, available);
                    DCFlushRange(stream_read_destination, available);
                    stream_file_position += available;
                    stream_read_remaining -= available;
                    stream_read_destination += available;
                }
            } else {
                pending = stream_read_remaining;
                if (pending >= 0x81F && ((u32)(__UINTPTR_TYPE__)stream_read_destination & 31) == 0) {
                    s32 sector = stream_file_sector;
                    if (sector >= stream_file_sector_count || sector < 0) return -1;
                    stream_file_sector = sector;
                    if (fn_8023AB88(stream_file_info, stream_read_destination, pending & ~0x7FF, sector << 11, 0, 2) == 0) {
                        texture_cache_error[2] = 5;
                        return -1;
                    }
                    stream_file_state = 2;
                    stream_transfer_direct = 1;
                } else {
                    return stream_file_read_cache_chunk(stream_file_sector);
                }
                return 0;
            }
        }
        break;
    case 0:
        return 0;
    case 4:
        texture_cache_error[2] = 5;
        return -1;
    }
    return 1;
}

/* --- 0x80007EC0: poll the stream reader's DVD transfer --- */

/*
 * Departure from the decomp: the destination cursor stream_read_destination is a pointer global (stream_file_read_step declares it
 * `u8 *`; host layout), so it is advanced as a pointer instead of through the low
 * half of an s32.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * While a direct read is in flight (state 2) it polls the transfer; on completion it
 * advances the file position and the destination by the bytes read and moves to
 * state 3 (done) or 1 (continue); errors set state 4. In state 0 (priming) a finished
 * transfer moves to state 3.
 */

void stream_file_poll_transfer(void) {
    s32 result;

    if (stream_file_state == 2) {
        result = fn_8023CD10(stream_file_info);
        switch (result) {
        case 0:
            if (stream_transfer_direct == 1) {
                result = fn_8023AC78(stream_file_info);
                stream_read_remaining -= result;
                stream_file_position += result;
                stream_read_destination += result;
                if (stream_file_position == 0) {
                    stream_file_state = 3;
                } else {
                    stream_file_state = 1;
                }
            } else {
                stream_file_state = 1;
                stream_file_sector_offset = 0;
            }
            break;
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 9:
        case -1:
            stream_file_state = 4;
            break;
        }
    } else if (stream_file_state == 0) {
        result = fn_8023CD10(stream_file_info);
        switch (result) {
        case 0:
            stream_file_state = 3;
            stream_file_sector_offset = 0;
            break;
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 9:
        case -1:
            stream_file_state = 4;
            break;
        }
    }
}

/* --- 0x80008000: read the cache chunk that holds a sector --- */

s32 stream_file_read_cache_chunk(s32 sector) {
    s32 chunk;
    s32 quotient;
    s32 start;

    if (sector >= stream_file_sector_count || sector < 0) {
        return -1;
    }

    chunk = stream_cache_chunk_sectors;
    quotient = sector / chunk;
    start = quotient * chunk;
    if (start == stream_cache_first_sector) {
        goto done;
    }

    stream_cache_first_sector = start;
    if (stream_file_sector_count > start + chunk) {
        stream_file_sector = sector;
        stream_cache_sector_count = chunk;
        stream_cache_bytes = chunk << 11;
        if (fn_8023AB88(stream_file_info, stream_cache_buffer,
                        chunk << 11, start << 11, 0, 2) == 0) {
            texture_cache_error[2] = 5;
            return -1;
        }
    } else {
        stream_file_sector = sector;
        stream_cache_sector_count = stream_file_sector_count - start;
        stream_cache_bytes = stream_file_size - (start << 11);
        if (fn_8023AB88(stream_file_info, stream_cache_buffer,
                        stream_cache_bytes, start << 11, 0, 2) == 0) {
            texture_cache_error[2] = 5;
            return -1;
        }
    }

    stream_file_state = 2;
    stream_transfer_direct = 0;

done:
    return 0;
}

/* --- 0x8000810C: read bytes from the stream file, waiting --- */

s32 stream_file_read_waiting(void *destination, u32 size) {
    s32 result = 0;

    while (result == 0) {
        result = stream_file_read_step(destination, size);

        if (result < 0) {
            return -1;
        }
    }

    return 1;
}

/* --- 0x80008170: close the stream file --- */

/* Closes the shared DVD stream file (file-info block stream_file_info). */
void stream_file_close(void) {
    fn_8023A8E0(stream_file_info);
}

/* --- 0x80008194: open a file for the sector-cached stream reader --- */

/*
 * Departure from the decomp: the cache buffer pointer stream_cache_buffer is a pointer global (stream_file_read_step
 * declares it `u8 *`; host layout), so it is stored as the 32-byte aligned host
 * address of stream_cache_storage instead of being cut to 32 bits through a u32.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Points the cache at stream_cache_storage (aligned up to 32) and the file info at
 * stream_file_dvd_record, opens the file (error 2 when it fails), rounds its length up to 32,
 * resets the cursor and the cache window and primes block 0 (stream_file_read_cache_chunk).
 */

s32 stream_file_open(char *file_name)
{
    s32 zero;
    s32 length;

    stream_cache_buffer = (u8 *)((__UINTPTR_TYPE__)(stream_cache_storage + 0x1F) & ~(__UINTPTR_TYPE__)0x1F);
    stream_file_info = (StreamFile*)stream_file_dvd_record;

    if (fn_8023A818(file_name, stream_file_info) == 0) {
        texture_cache_error[2] = 2;
        return -1;
    }

    zero = 0;
    length = (stream_file_info->value34 + 0x1F) & ~0x1F;
    stream_file_size = length;
    stream_file_sector_count = (stream_file_size + 0x7FF) >> 11;
    stream_file_sector_offset = zero;
    stream_file_position = zero;
    stream_file_sector = zero;
    stream_cache_first_sector = -1;
    stream_cache_sector_count = zero;
    stream_cache_bytes = zero;

    if (stream_file_read_cache_chunk(0) < 0) {
        return -1;
    }

    stream_file_state = 0;
    return 0;
}

/* --- 0x80008258: the stream file's length, rounded up to 32 bytes --- */

/* Reports the open stream file's length (DVDFileInfo +0x34) rounded up
   to 32 bytes. Always returns 1. */
s32 stream_file_length(u32* out_value) {
    *out_value = (stream_file_info->value34 + 0x1F) & ~0x1F;
    return 1;
}
