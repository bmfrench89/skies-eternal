/*
 * light_beams.hpp: the beams of lamps under the real clouds (light_beams.cpp).
 */

#ifndef SKIES_LIGHT_BEAMS_HPP
#define SKIES_LIGHT_BEAMS_HPP

/* Game thread, as a frame opens: whether lamps' beams are drawn after the clouds. */
void skies_light_beams_frame_begin(bool on);

/* Game thread, right after the clouds of the tick: the tick's beams over them. */
void skies_light_beams_scene();

#endif /* SKIES_LIGHT_BEAMS_HPP */
