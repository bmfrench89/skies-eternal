/*
 * words: the game's own block and string helpers.
 *
 * Copy (words_copy_block), clear (words_clear_block), compare (words_blocks_equal) and swap
 * (words_swap_blocks) blocks of memory, a word at a time where the alignment allows;
 * lower-case a string (string_to_lower) and compare two without case (string_compare_no_case).
 */

typedef signed int s32;
typedef unsigned int u32;
typedef signed short s16;
typedef signed char s8;
typedef unsigned char u8;
typedef unsigned short u16;

void string_to_lower(char *str);
void words_swap_blocks(u32* block_a, u32* block_b, s32 size);
int words_blocks_equal(const s8 *a, const s8 *b, u32 count);
void* words_copy_block(u8* d, u8* s, u32 count);
void* words_clear_block(void* destination, int size);
s32 string_compare_no_case(s8 *left, s8 *right);

/* --- 0x801E0D0C: lower-case a string --- */

void string_to_lower(char *str) {
    char c;

    if (str == 0) {
        return;
    }

    while ((c = *str) != 0) {
        if (c >= 'A' && c <= 'Z') {
            *str = *str + 0x20;
        }
        str++;
    }
}

/* --- 0x801E0D50: swap the words of two blocks --- */

/*
 * Swaps size / 4 words between two buffers (party_swap_with_stored_copy exchanges the
 * live party block with its saved copy). Runs at least once: size must be >= 4.
 */
void words_swap_blocks(u32* block_a, u32* block_b, s32 size) {
    u32 temp;
    s32 count = size / 4;

    do {
        temp = *block_a;
        count--;
        *block_a = *block_b;
        block_a++;
        *block_b = temp;
        block_b++;
    } while (count != 0);
}

/* --- 0x801E0D7C: whether two blocks are equal --- */

int words_blocks_equal(const s8 *a, const s8 *b, u32 count)
{
    if(((u32)(__UINTPTR_TYPE__)a&3)==0 && ((u32)(__UINTPTR_TYPE__)b&3)==0) {
    while(count>=4) {
    s32 y;
    s32 x=*(const s32 *)a;
    y=*(const s32 *)b;
    a+=4; b+=4;
    if(x!=y)return 0;
    count-=4;
    }
    }
    if(((u32)(__UINTPTR_TYPE__)a&1)==0 && ((u32)(__UINTPTR_TYPE__)b&1)==0) {
    while(count>=2) {
    s16 x=*(const s16 *)a;
    s16 y=*(const s16 *)b;
    a+=2; b+=2;
    if(x!=y)return 0;
    count-=2;
    }
    }
    while(count>=1) {
    s8 x=*a++;
    s8 y=*b++;
    if(x!=y)return 0;
    count--;
    }
    return 1;
}

/* --- 0x801E0E4C: copy a block --- */

void* words_copy_block(u8* d, u8* s, u32 count) {
    u32 offset;

    if (((u32)(__UINTPTR_TYPE__)s & 3) == (offset = (u32)(__UINTPTR_TYPE__)d & 3)) {
        count -= offset;
        if (offset & 1) {
            *d++ = *s++;
        }
        if (offset & 2) {
            *(s16*)d = *(s16*)s;
            d += 2;
            s += 2;
        }
        while (count >= 4) {
            *(u32*)d = *(u32*)s;
            s += 4;
            d += 4;
            count -= 4;
        }
        if (count & 2) {
            *(s16*)d = *(s16*)s;
            d += 2;
            s += 2;
        }
        if (count & 1) {
            *d++ = *s;
        }
        return d;
    }

    while (count--) {
        *d++ = *s++;
    }
    return d;
}

/* --- 0x801E0FD4: clear a block --- */

void* words_clear_block(void* destination, int size) {
    u8* p = destination;
    u32 count = (u32)size;
    count -= (u32)(__UINTPTR_TYPE__)p & 3;
    if ((u32)(__UINTPTR_TYPE__)p & 1) { *p++ = 0; }
    if ((u32)(__UINTPTR_TYPE__)p & 2) { *(u16*)p = 0; p += 2; }
    while (count >= 4) { *(u32*)p = 0; p += 4; count -= 4; }
    if (count & 2) { *(u16*)p = 0; p += 2; }
    if (count & 1) { *p++ = 0; }
    return p;
}

/* --- 0x801E1098: compare two strings without case --- */

s32 string_compare_no_case(s8 *left, s8 *right)
{
    s32 y;
    s32 x;
    s32 upper;
    s32 lowered;
    s8 ch;
    s8 difference;

    while (*left != 0 || *right != 0) {
        y = *right++;
        x = *left++;
        upper = 0;
        if (y >= 'A' && y <= 'Z') {
            upper = 1;
        }
        if (upper != 0) {
            y += 0x20;
        }
        upper = 0;
        ch = x;
        if (x >= 'A' && ch <= 'Z') {
            upper = 1;
        }
        lowered = x;
        if (upper != 0) {
            lowered = x + 0x20;
        }
        difference = lowered - y;
        if (difference != 0) {
            return difference;
        }
    }
    return 0;
}
