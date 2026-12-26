/* 认证超时、挑战与重试接口。 */
#ifndef FIRMWARE_APP_AUTH_H
#define FIRMWARE_APP_AUTH_H

#include <stdint.h>

uint32_t auth_set_timeout(void);
uint32_t auth_challenge(void);
uint32_t auth_verify_loop(void);

#endif /* FIRMWARE_APP_AUTH_H */
