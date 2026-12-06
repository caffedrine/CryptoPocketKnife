//
// Helper:
// https://cmake.org/cmake/help/latest/guide/tutorial/A%20Basic%20Starting%20Point.html#exercise-3-adding-a-version-number-and-configured-header-file
//

#ifndef _BASE_CONFIG_H_
#define _BASE_CONFIG_H_

#define PROJECT_DESC                "Crypto Pocket Knife"
#define PROJECT_APP_COMPANY         "SparkyByte"
#define PROJECT_APP_WEBSITE         "www.sparkybyte.com"
#define PROJECT_APP_PRODUCT_URL     "www.sparkybyte.com/CryptoPocketKnife"

// QBASE_CONFIG_MASKED ON: the project name, the application id and the backend URL are no plain string literals.
// CMake masks them (qbase_mask_string) and QSecParam::fromMasked() moves them straight into a protected value.
#define QBASE_CONFIG_MASKED
#ifdef QBASE_CONFIG_MASKED
#include <QGlobals/QSecParam.h>

static const unsigned char PROJECT_NAME_MASKED[]                = { 0x21, 0xc0, 0x8c, 0x1d, 0x69, 0x8a, 0x33, 0x20, 0x82, 0x52, 0x58, 0x5d, 0x7e, 0xca, 0x39, 0xb, 0xfe, 0x00 };
static const unsigned char PROJECT_NAME_MASK[]                  = { 0x62, 0xb2, 0xf5, 0x6d, 0x1d, 0xe5, 0x63, 0x4f, 0xe1, 0x39, 0x3d, 0x29, 0x35, 0xa4, 0x50, 0x6d, 0x9b, 0x00 };
static const unsigned char PROJECT_APP_ID_MASKED[]              = { 0xa6, 0xbe, 0x62, 0xc0, 0xbb, 0xc3, 0xd9, 0x9e, 0x16, 0xb7, 0xf8, 0xdc, 0xf0, 0x84, 0xab, 0xe2, 0xd, 0x00 };
static const unsigned char PROJECT_APP_ID_MASK[]                = { 0xe5, 0xcc, 0x1b, 0xb0, 0xcf, 0xac, 0x89, 0xf1, 0x75, 0xdc, 0x9d, 0xa8, 0xbb, 0xea, 0xc2, 0x84, 0x68, 0x00 };
static const unsigned char PROJECT_APP_BACKEND_API_URL_MASKED[] = { 0xbf, 0x52, 0xfa, 0x55, 0xbf, 0x85, 0x9f, 0x60, 0xd4, 0xb6, 0x4a, 0x12, 0xae, 0xb2, 0x18, 0x4b, 0x14, 0x21, 0x1f, 0x20, 0x74, 0x53, 0xc3, 0x90, 0x11, 0x52, 0x83, 0x14, 0x1c, 0x00 };
static const unsigned char PROJECT_APP_BACKEND_API_URL_MASK[]   = { 0xd7, 0x26, 0x8e, 0x25, 0xcc, 0xbf, 0xb0, 0x4f, 0xa7, 0xc6, 0x2b, 0x60, 0xc5, 0xcb, 0x7a, 0x32, 0x60, 0x44, 0x31, 0x43, 0x1b, 0x3e, 0xec, 0xf1, 0x61, 0x3b, 0xac, 0x62, 0x2d, 0x00 };

#define PROJECT_NAME                QSecParam::fromMasked(PROJECT_NAME_MASKED, PROJECT_NAME_MASK, 17)
#define PROJECT_APP_ID              QSecParam::fromMasked(PROJECT_APP_ID_MASKED, PROJECT_APP_ID_MASK, 17)
#define PROJECT_APP_BACKEND_API_URL QSecParam::fromMasked(PROJECT_APP_BACKEND_API_URL_MASKED, PROJECT_APP_BACKEND_API_URL_MASK, 29)
#else
#define PROJECT_NAME                "CryptoPocketKnife"
#define PROJECT_APP_ID              "CryptoPocketKnife"
#define PROJECT_APP_BACKEND_API_URL "https://sparkybyte.com/api/v1"
#endif
#define PROJECT_VER_MAJOR           "0"
#define PROJECT_VER_MINOR           "1"
#define PROJECT_VER_PATCH           "0"

#endif //_BASE_CONFIG_H_
