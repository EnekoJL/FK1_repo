/**
 * @file    AMS_Version.h
 * @brief   Firmware version, Semantic Versioning (MAJOR.MINOR.PATCH).
 *
 *          The four FW_VERSION_* lines are written by
 *          `python3 tools/version/version.py bump major|minor|patch` when dev
 *          is released into main: do not edit them by hand. Rules (what is a
 *          major / minor / patch change, release steps):
 *          docs/guides/Versioning.md. History: CHANGELOG.md.
 *
 *          Shown in the SD file header and the LiveLink hello (record 0x01)
 *          and, in the Debug build, on the boot console line.
 */
#ifndef AMS_VERSION_H_
#define AMS_VERSION_H_

#define FW_VERSION_MAJOR   0u
#define FW_VERSION_MINOR   1u
#define FW_VERSION_PATCH   0u
#define FW_VERSION_STRING  "0.1.0"

/** Build flags carried next to the version (record 0x01, ui8_build_flags). */
#define FW_BUILD_FLAG_DEBUG  0x01u   /**< Debug build (DEBUG defined, -O0, AMS_LOG on) */

#if defined(DEBUG)
#define FW_BUILD_FLAGS  FW_BUILD_FLAG_DEBUG
#else
#define FW_BUILD_FLAGS  0u
#endif

_Static_assert(FW_VERSION_MAJOR <= 255u, "FW_VERSION_MAJOR travels as uint8");
_Static_assert(FW_VERSION_MINOR <= 255u, "FW_VERSION_MINOR travels as uint8");
_Static_assert(FW_VERSION_PATCH <= 255u, "FW_VERSION_PATCH travels as uint8");

#endif /* AMS_VERSION_H_ */
