#ifndef LEONIDA_TELEPORT_H
#define LEONIDA_TELEPORT_H

void teleport_tick(void);
/* Map-only mode: just the teleport state machine the map bridge's teleport needs (tp_update). */
void teleport_map_tick(void);

#endif
