/* errno.h for ZIA Studio programs. Copyright (c) 2026 ZIA TECHNOLOGIES LTD.
 * SPDX-License-Identifier: MIT (see LICENSE). Copied from ZIA Studio's run-time library.
 */
#ifndef ZIA_ERRNO_H
#define ZIA_ERRNO_H
#ifdef __cplusplus
extern "C" {
#endif
extern int errno;
#define ENOMEM 12
#define EINVAL 22
#define EDOM 33
#define ERANGE 34
#ifdef __cplusplus
}
#endif
#endif
