/*
 * Sink node: the root of the RPL network, which logs every report it receives.
 *
 * Log line, read by analysis/analyze_results.py:
 *   RX <node> <seq> <type> <hops> <temp> <humid> <light> <co2>
 */
#include "contiki.h"
#include "net/ipv6/simple-udp.h"
#include "net/ipv6/uip-ds6.h"
#include "net/ipv6/uipbuf.h"
#include "net/netstack.h"
#include "net/routing/routing.h"
#include "common-header.h"

#include <stdio.h>
#include <string.h>

static struct simple_udp_connection udp;

PROCESS(sink_process, "Sink");
AUTOSTART_PROCESSES(&sink_process);
/*---------------------------------------------------------------------------*/
static void
on_report(struct simple_udp_connection *c,
          const uip_ipaddr_t *sender, uint16_t sender_port,
          const uip_ipaddr_t *receiver, uint16_t receiver_port,
          const uint8_t *data, uint16_t length)
{
  report_t r;

  if(length != sizeof(r)) {
    return;
  }
  memcpy(&r, data, sizeof(r));
  /* Each forwarding node lowers the hop limit by one. */
  printf("RX %u %u %c %u %d %d %d %d\n", r.node, r.seq, r.type,
         uip_ds6_if.cur_hop_limit - UIP_IP_BUF->ttl + 1,
         r.temp, r.humid, r.light, r.co2);
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(sink_process, ev, data)
{
  PROCESS_BEGIN();

  NETSTACK_ROUTING.root_start();
  NETSTACK_MAC.on();
  simple_udp_register(&udp, UDP_PORT, NULL, UDP_PORT, on_report);
  printf("SINK ready\n");

  PROCESS_END();
}
