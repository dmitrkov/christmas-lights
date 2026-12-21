// Umbrella header in place of FastLED.h 3.2.1: the same math files in the same order, without strip drivers,
// controllers and SPI. The vendored fl_* files include this header, as the original includes FastLED.h.
#ifndef NOTAMESH_FL_FASTLED_H
#define NOTAMESH_FL_FASTLED_H

#include "fl_platform.h"

#include "fl_cpp_compat.h"
#include "fl_fastled_progmem.h"
#include "fl_lib8tion.h"
#include "fl_pixeltypes.h"
#include "fl_hsv2rgb.h"
#include "fl_colorutils.h"
#include "fl_noise.h"

#endif  // NOTAMESH_FL_FASTLED_H
