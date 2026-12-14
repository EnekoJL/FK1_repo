/**
 * @file    AMS_Version.h
 * @brief   Firmware version, Semantic Versioning (MAJOR.MINOR.PATCH).
 *
 *          The four FW_VERSION_* lines are written by
 *          `python3 tools/version/version.py bump major|minor|patch` when dev
 *          is released into main: do not edit them by hand. Rules (what is a
 *          major / minor / patch change, release steps):
 *          docs/guides/Versioning.md. History: CHANGELOG.md.
 *          Testing_FK1: mirror of the AMS_GitHub `dev` version this
 *          image is built from (no version.py here: change the four lines
 *          by hand when FK1 takes a newer AMS release).
 *
 *          Shown in the SD file header and the LiveLink hello (record 0x01)
 *          and, in the Debug build, on the boot console line.
 */
#ifndef AMS_VERSION_H_
#define AMS_VERSION_H_

#define FW_VERSION_MAJOR   0u
#define FW_VERSION_MINOR   3u
#define FW_VERSION_PATCH   1u
#define FW_VERSION_STRING  "0.3.1"

#include "AMS_task_config.h"   /* FEATURE_SIM_DATA_ENABLE */

/** Build flags carried next to the version (record 0x01, ui8_build_flags). */
#define FW_BUILD_FLAG_DEBUG     0x01u   /**< Debug build (DEBUG defined, -O0, AMS_LOG on) */
#define FW_BUILD_FLAG_SIM_DATA  0x02u   /**< FEATURE_SIM_DATA_ENABLE: the file holds INVENTED data */

#if defined(DEBUG)
#define FW_BUILD_FLAG_DEBUG_VALUE  FW_BUILD_FLAG_DEBUG
#else
#define FW_BUILD_FLAG_DEBUG_VALUE  0u
#endif
#if FEATURE_SIM_DATA_ENABLE
#define FW_BUILD_FLAG_SIM_VALUE    FW_BUILD_FLAG_SIM_DATA
#else
#define FW_BUILD_FLAG_SIM_VALUE    0u
#endif
#define FW_BUILD_FLAGS  (FW_BUILD_FLAG_DEBUG_VALUE | FW_BUILD_FLAG_SIM_VALUE)

/* C and C++: the TouchGFX GUI includes this header for the splash version. */
#ifdef __cplusplus
#define AMS_VERSION_STATIC_ASSERT static_assert
#else
#define AMS_VERSION_STATIC_ASSERT _Static_assert
#endif
AMS_VERSION_STATIC_ASSERT(FW_VERSION_MAJOR <= 255u, "FW_VERSION_MAJOR travels as uint8");
AMS_VERSION_STATIC_ASSERT(FW_VERSION_MINOR <= 255u, "FW_VERSION_MINOR travels as uint8");
AMS_VERSION_STATIC_ASSERT(FW_VERSION_PATCH <= 255u, "FW_VERSION_PATCH travels as uint8");

#endif /* AMS_VERSION_H_ */
