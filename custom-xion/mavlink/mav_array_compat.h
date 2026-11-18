// Copied into generated/xion/ by generate.sh.
//
// Newer mavgen writes message code that calls mav_array_assign_<type>(), which
// protocol.h only has from mid-2025 on. The c_library_v2 that QGroundControl
// pins is older, so the helpers are supplied here when they are missing. Once
// the pin is moved to a library that has them, this file does nothing.
#pragma once

#if !MAVLINK_NEED_BYTE_SWAP && MAVLINK_ALIGNED_FIELDS && !defined(mav_array_assign_uint8_t)
#include <string.h>

static inline void mav_array_assign_char(char *dest, const char *src, size_t n)
{
	if (src == NULL) {
		memset(dest, 0, n);
	} else {
		/* strncpy will zero pad dest array up to n bytes */
		strncpy(dest, src, n);
	}
}
#define mav_array_assign_uint8_t(DEST,SRC,N) mav_array_memcpy(DEST,SRC,N*sizeof(uint8_t))
#define mav_array_assign_int8_t(DEST,SRC,N) mav_array_memcpy(DEST,SRC,N*sizeof(int8_t))
#define mav_array_assign_uint16_t(DEST,SRC,N) mav_array_memcpy(DEST,SRC,N*sizeof(uint16_t))
#define mav_array_assign_int16_t(DEST,SRC,N) mav_array_memcpy(DEST,SRC,N*sizeof(int16_t))
#define mav_array_assign_uint32_t(DEST,SRC,N) mav_array_memcpy(DEST,SRC,N*sizeof(uint32_t))
#define mav_array_assign_int32_t(DEST,SRC,N) mav_array_memcpy(DEST,SRC,N*sizeof(int32_t))
#define mav_array_assign_uint64_t(DEST,SRC,N) mav_array_memcpy(DEST,SRC,N*sizeof(uint64_t))
#define mav_array_assign_int64_t(DEST,SRC,N) mav_array_memcpy(DEST,SRC,N*sizeof(int64_t))
#define mav_array_assign_float(DEST,SRC,N) mav_array_memcpy(DEST,SRC,N*sizeof(float))
#define mav_array_assign_double(DEST,SRC,N) mav_array_memcpy(DEST,SRC,N*sizeof(double))
#endif
