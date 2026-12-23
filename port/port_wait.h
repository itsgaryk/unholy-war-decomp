#ifndef PORT_WAIT_H
#define PORT_WAIT_H

/*
 * Nothing interrupts the game in the port. Time goes on only in these two, which count the ticks that are
 * due and do what the original did in interrupts. They are called where the game waits or asks if
 * something is done, and by Sony's functions that do so.
 */
void Port_Wait(void);   /* there is nothing to do but wait: sleeps for a moment */
void Port_Update(void); /* there is more to do */

#endif
