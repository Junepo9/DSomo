#ifndef DSOMO_SAVESTATE_H
#define DSOMO_SAVESTATE_H

#include <stdint.h>

#define NDS_SAVESTATE_SCHEMA_VERSION 1u

/* Versioned savestate schema introduced in Phase 5. */
uint32_t nds_savestate_schema_version(void);

#endif
