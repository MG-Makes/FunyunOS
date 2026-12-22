/* What the tests can see of the stand-in platform. */
#ifndef FUNYUN_PLATFORM_STUB_H
#define FUNYUN_PLATFORM_STUB_H

extern double stub_now;  /* the time platform_time() returns */
extern long stub_rects;  /* rectangles drawn so far */
extern long stub_texts;  /* texts made so far */

extern int stub_jobs;    /* pictures being loaded */

#endif
