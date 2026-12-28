#include "../../outputs/mux_client.c"
_Static_assert(sizeof(PACKET) == 1032, "expected complete packet size");
_Static_assert(offsetof(PACKET, buf) == 4, "expected command width");
_Static_assert(sizeof(((PACKET *)0)->buf) == 1025, "expected buffer size");
