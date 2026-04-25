#include <stdint.h>

__forceinline uint64_t pow_u64(uint64_t base, uint64_t exponent)
{
	uint64_t result = 1;
	for (uint64_t i = 0; i < exponent; i++) result = result * base;
	return result;
}