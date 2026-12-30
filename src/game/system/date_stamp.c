/*
 * date_stamp: the date stamp a save carries: made from the OS time
 * (date_stamp_now) and compared (date_stamp_compare) by the save menus.
 */

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;

typedef struct CalendarTime {
    u32 seconds;
    u32 minutes;
    u32 hours;
    u32 day_of_month;
    u32 month;
    u32 year;
    u32 day_of_week;
    u32 padding[4];
} CalendarTime;

typedef struct DateStamp {
    u16 year;
    u8 month;
    u8 day;
    u8 hours;
    u8 minutes;
    u8 seconds;
    u8 day_of_week;
    u8 reserved;
} DateStamp;

extern u64 skies_os_get_date_time(void); /* skies: src/host/os.c */
extern void fn_8023877C(u64 time, CalendarTime* out);

int date_stamp_now(DateStamp* out);
int date_stamp_compare(DateStamp* a, DateStamp* b);

/* --- 0x800073C0: the current time as a date stamp --- */

/* Stores the current OS time as a compact date stamp (year, 1-based month,
   day, h:m:s, weekday). Always returns 1.
   skies: retail reads OSGetTime, which a loaded save state sets back to its own moment; the
   stamp is the host's date, or Continue would take later saves for older ones. */
int date_stamp_now(DateStamp* out) {
    CalendarTime time;

    fn_8023877C(skies_os_get_date_time(), &time);
    out->year = time.year;
    /* Calendar months are 0-based. */
    out->month = time.month + 1;
    out->day = time.day_of_month;
    out->hours = time.hours;
    out->minutes = time.minutes;
    out->seconds = time.seconds;
    out->day_of_week = time.day_of_week;
    out->reserved = 0;
    return 1;
}

/* --- 0x8000743C: compare two date stamps --- */

/* Compares two date stamps from year down to seconds: 1 if a is later,
   -1 if earlier, 0 if equal. Weekday is ignored. */
int date_stamp_compare(DateStamp* a, DateStamp* b) {
    if (a->year > b->year) {
        return 1;
    }
    if (a->year < b->year) {
        return -1;
    }
    if (a->month > b->month) {
        return 1;
    }
    if (a->month < b->month) {
        return -1;
    }
    if (a->day > b->day) {
        return 1;
    }
    if (a->day < b->day) {
        return -1;
    }
    if (a->hours > b->hours) {
        return 1;
    }
    if (a->hours < b->hours) {
        return -1;
    }
    if (a->minutes > b->minutes) {
        return 1;
    }
    if (a->minutes < b->minutes) {
        return -1;
    }
    if (a->seconds > b->seconds) {
        return 1;
    }
    if (a->seconds < b->seconds) {
        return -1;
    }
    return 0;
}
