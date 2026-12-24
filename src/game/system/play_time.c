/*
 * play_time: the play-time counter: seconds counted by a one-second OS alarm
 * (play_time_alarm, started by play_time_start_alarm) in main modes 6 and 7 while not paused.
 */

typedef unsigned int u32;
typedef unsigned long long u64;

typedef struct OSAlarm OSAlarm;

typedef void (*OSAlarmHandler)(OSAlarm *alarm, void *context);

extern unsigned char play_time_os_alarm[];
extern int play_time_seconds;
extern int play_time_total_seconds;
extern int main_mode;
extern int play_time_counting_paused;
extern u64 play_time_alarm_start;

extern void OSCreateAlarm(OSAlarm *alarm);
extern u64 OSGetTime(void);
extern void fn_8023272C(OSAlarm *alarm, u64 start, u64 period, OSAlarmHandler handler);
extern void fn_802327A8(void* arg0);

void play_time_reset(void);
void play_time_set(int seconds);
int play_time_read(void);
void play_time_resume(void);
void play_time_pause(void);
void play_time_alarm(void);
void play_time_cancel_alarm(void);
void play_time_start_alarm(void);

/* --- 0x80228914: reset the play time --- */

/* Resets the play-time seconds counter (new game). */
void play_time_reset(void) {
    play_time_seconds = 0;
}

/* --- 0x80228920: set the play time --- */

/* Sets the play-time seconds counter (restored from a save). */
void play_time_set(int seconds) {
    play_time_seconds = seconds;
}

/* --- 0x80228928: read the play time --- */

/* Returns the play-time seconds counter. */
int play_time_read(void) {
    return play_time_seconds;
}

/* --- 0x80228930: resume counting --- */

/* Resumes play-time counting (clears the pause flag). */
void play_time_resume(void) {
    play_time_counting_paused = 0;
}

/* --- 0x8022893C: pause counting --- */

/* Pauses play-time counting (field menu open). */
void play_time_pause(void) {
    play_time_counting_paused = 1;
}

/* --- 0x80228948: one-second play-time alarm --- */

/*
 * Once-per-second alarm handler (installed by play_time_start_alarm): counts total
 * seconds and, in main modes 6/7 while not paused, play-time seconds.
 */
void play_time_alarm(void) {
    play_time_total_seconds++;

    if (main_mode != 6 && main_mode != 7) {
        return;
    }

    if (play_time_counting_paused != 1) {
        play_time_seconds++;
    }
}

/* --- 0x80228984: cancel the alarm --- */

/* Cancels the one-second play-time alarm (fn_802327A8 = OSCancelAlarm). */
void play_time_cancel_alarm(void) {
    fn_802327A8(play_time_os_alarm);
}

/* --- 0x802289AC: start the one-second alarm --- */

void play_time_start_alarm(void)
{
    OSCreateAlarm(&(*(OSAlarm *)&play_time_os_alarm));
    play_time_alarm_start = OSGetTime();
    fn_8023272C(&(*(OSAlarm *)&play_time_os_alarm), play_time_alarm_start, SKIES_BUS_CLOCK >> 2,
                (OSAlarmHandler)play_time_alarm);
    play_time_total_seconds = 0;
    play_time_seconds = 0;
    play_time_counting_paused = 0;
}
