/*
 * --cigar's other smoker: Gilder's parrot (parrot_cigar.c, docs/restorations.md).
 */
#ifndef SKIES_PARROT_CIGAR_H
#define SKIES_PARROT_CIGAR_H

/* The bytes a model file's block keeps past its texture table for skies_model_loaded to
 * use: 0 without --cigar. */
unsigned int skies_model_room(void);

/* A model file (`header`, at its relocated guest-address layout, in a block of `length`
 * bytes of which the last skies_model_room() are free) has loaded. Nothing without --cigar. */
void skies_model_loaded(void *header, unsigned int length);

#endif
