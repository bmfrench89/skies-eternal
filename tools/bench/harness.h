#ifndef HARNESS_H
#define HARNESS_H
#include "platform.h"
#include "guest.h"
#include <aurora/aurora.h>
#include <dolphin/gx.h>
#include <dolphin/os.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef u32 GuestPtr;

void harness_stand_ins(void);
extern void *arena_allocate_list0(u32 size);
extern void deferred_frame_reset(int);
void harness_watch_start(void);
void harness_watch_stop(const char *path);
void harness_field_data(void);
void harness_field_enter(int route, char letter);
void harness_field_frame(void);
const char *option(int argc, char **argv, const char *name);
float number(int argc, char **argv, const char *name, float fallback);
#endif
