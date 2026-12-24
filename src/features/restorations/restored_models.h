/*
 * Models Legends changed, put back as their files load: --cigar's smokers and
 * --dreamcast-dancer (restored_models.c, docs/restorations.md).
 */
#ifndef SKIES_RESTORED_MODELS_H
#define SKIES_RESTORED_MODELS_H

/* The bytes a model file's block keeps past its texture table for skies_model_loaded to use:
 * 0 without the options, and in a file that holds none of the models. `file` is the file with
 * its textures registered (the table in host order), not relocated yet. */
unsigned int skies_model_room(const void *file);

/* A model file (`header`, at its relocated guest-address layout, in a block of `length`
 * bytes of which the last `room`, skies_model_room()'s answer, are free) has loaded. */
void skies_model_loaded(void *header, unsigned int length, unsigned int room);

#endif
