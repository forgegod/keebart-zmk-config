/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 Keebart */

#pragma once

#if defined(KEEBART_RGB_GEOMETRY_SOFLE)
#include "coordinates_sofle_bt.h"
#elif defined(KEEBART_RGB_GEOMETRY_PIANTOR)
#include "coordinates_piantor_bt.h"
#else
#include "coordinates_corne.h"
#endif
