/*
 * Sensor node. Samples every 5 seconds, then either sends every sample
 * (ADAPTIVE=0) or only the ones that matter (ADAPTIVE=1).
 *
 * Log lines, read by analysis/analyze_results.py:
 *   TX <seq> <type>
 *   ENERGY <cpu> <lpm> <deep lpm> <tx> <listen> <ticks per second> <samples>
 */
#include "contiki.h"
#include "net/ipv6/simple-udp.h"
#include "net/netstack.h"
#include "net/routing/routing.h"
#include "random.h"
#include "sys/energest.h"
#include "sys/node-id.h"
#include "common-header.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

static struct simple_udp_connection udp;
static report_t last_sent;
static unsigned long last_sent_at;
static uint16_t seq;
static uint32_t samples;

PROCESS(sampling_process, "Sampling");
PROCESS(energy_process, "Energy log");
AUTOSTART_PROCESSES(&sampling_process, &energy_process);
/*---------------------------------------------------------------------------*/
/* The readings are generated: a slow 3-minute cycle plus noise, and one fire. */
static void
read_sensors(report_t *r)
{
  unsigned long now = clock_seconds();
  int16_t cycle = (int16_t)(now % 180) - 90;
  int16_t noise = (int16_t)(random_rand() % 31) - 15;

  r->temp = 2400 + node_id * 35 + cycle * 2 + noise;
  r->humid = 5500 - node_id * 50 - cycle + noise * 2;
  r->light = 350 + node_id * 20 + cycle * 4 + noise;
  r->co2 = 400 + node_id * 15 + noise / 2;

  if(node_id == FIRE_NODE && now >= FIRE_START && now < FIRE_END) {
    r->temp += 2300;
    r->humid -= 1500;
    r->co2 += 850;
  }
}
/*---------------------------------------------------------------------------*/
/* Returns the message type to send, or 0 to stay silent. */
static uint8_t
decide(const report_t *r)
{
  if(r->temp >= TEMP_ALERT || r->co2 >= CO2_ALERT) {
    return MSG_ALERT;
  }
#if ADAPTIVE
  if(seq > 0
     && abs(r->temp - last_sent.temp) < TEMP_DELTA
     && abs(r->humid - last_sent.humid) < HUMID_DELTA
     && abs(r->light - last_sent.light) < LIGHT_DELTA
     && abs(r->co2 - last_sent.co2) < CO2_DELTA) {
    return clock_seconds() - last_sent_at >= HEARTBEAT_INTERVAL ? MSG_HEARTBEAT : 0;
  }
#endif
  return MSG_DATA;
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(sampling_process, ev, data)
{
  static struct etimer timer;
  static report_t report;
  uip_ipaddr_t sink;

  PROCESS_BEGIN();

  simple_udp_register(&udp, UDP_PORT, NULL, UDP_PORT, NULL);
  NETSTACK_MAC.on();

  /* Start at a random moment so the nodes do not all send together. */
  etimer_set(&timer, random_rand() % (SAMPLE_INTERVAL * CLOCK_SECOND));
  PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&timer));

  etimer_set(&timer, SAMPLE_INTERVAL * CLOCK_SECOND);
  while(1) {
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&timer));
    etimer_reset(&timer);

    samples++;
    read_sensors(&report);
    report.type = decide(&report);

    if(report.type && NETSTACK_ROUTING.node_is_reachable()
       && NETSTACK_ROUTING.get_root_ipaddr(&sink)) {
      report.node = node_id;
      report.seq = ++seq;
      simple_udp_sendto(&udp, &report, sizeof(report), &sink);
      last_sent = report;
      last_sent_at = clock_seconds();
      printf("TX %u %c\n", report.seq, report.type);
    }
  }

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(energy_process, ev, data)
{
  static struct etimer timer;

  PROCESS_BEGIN();

  etimer_set(&timer, ENERGY_INTERVAL * CLOCK_SECOND);
  while(1) {
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&timer));
    etimer_reset(&timer);

    energest_flush();
    printf("ENERGY %lu %lu %lu %lu %lu %lu %" PRIu32 "\n",
           (unsigned long)energest_type_time(ENERGEST_TYPE_CPU),
           (unsigned long)energest_type_time(ENERGEST_TYPE_LPM),
           (unsigned long)energest_type_time(ENERGEST_TYPE_DEEP_LPM),
           (unsigned long)energest_type_time(ENERGEST_TYPE_TRANSMIT),
           (unsigned long)energest_type_time(ENERGEST_TYPE_LISTEN),
           (unsigned long)ENERGEST_SECOND, samples);
  }

  PROCESS_END();
}
