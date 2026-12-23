#ifndef COMMON_HEADER_H_
#define COMMON_HEADER_H_

#include <stdint.h>

#define UDP_PORT 5678

#define SAMPLE_INTERVAL 5    /* seconds between sensor samples */
#define HEARTBEAT_INTERVAL 60 /* longest silence, in seconds */
#define ENERGY_INTERVAL 60   /* seconds between energy log lines */

/* Simulated fire at one node, in seconds since that node started. */
#define FIRE_NODE 4
#define FIRE_START 600
#define FIRE_END 760

/* Alert levels: temperature in 0.01 C, CO2 in ppm. */
#define TEMP_ALERT 4500
#define CO2_ALERT 1200

/* The adaptive mode sends when a reading has moved this far since the last one sent. */
#define TEMP_DELTA 100
#define HUMID_DELTA 250
#define LIGHT_DELTA 80
#define CO2_DELTA 60

enum { MSG_DATA = 'D', MSG_ALERT = 'A', MSG_HEARTBEAT = 'H' };

typedef struct {
  uint16_t node;
  uint16_t seq;
  int16_t temp;   /* 0.01 C */
  int16_t humid;  /* 0.01 % */
  int16_t light;  /* lux */
  int16_t co2;    /* ppm */
  uint8_t type;
  uint8_t padding;
} report_t;

#endif /* COMMON_HEADER_H_ */
