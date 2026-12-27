#pragma once

#include <stdbool.h>

#include <ddv_types.h>
#include <ddv_debug.h>

#define CLEANUP(fn) __attribute__((cleanup(fn)))
