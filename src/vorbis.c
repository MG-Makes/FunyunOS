/* The Ogg Vorbis decoder (stb_vorbis, public domain), compiled on its own so
 * its macros and warnings stay out of the rest of the game. music.c uses it. */
#define STB_VORBIS_NO_PUSHDATA_API
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wunused-value"
#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
#pragma GCC diagnostic ignored "-Wmisleading-indentation"
#pragma GCC diagnostic ignored "-Wimplicit-fallthrough"
#pragma GCC diagnostic ignored "-Wunused-function"
#include "../third-party/stb_vorbis/stb_vorbis.c"
