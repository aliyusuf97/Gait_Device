// Cadence.h
// Gait cadence (steps per minute) estimation for the Sapien Tech gait device.
//
// Cadence is one of the most important spatiotemporal gait parameters used in
// clinical gait analysis. It is derived here from the time elapsed between
// consecutive foot strikes that are already detected by the FSR step state
// machine in FSR.h. A short rolling window of step-to-step intervals is averaged
// so the reported value tracks changes in walking speed without being too noisy.

#ifndef CADENCE_H
#define CADENCE_H

#define CADENCE_WINDOW 4          // number of recent step intervals averaged
#define CADENCE_TIMEOUT_MS 3000   // reset cadence if no step within this period

float cadence = 0;  // steps per minute

static unsigned long cadence_last_step_time = 0;
static float cadence_intervals[CADENCE_WINDOW];
static uint8_t cadence_interval_count = 0;
static uint8_t cadence_interval_index = 0;

// Call once for every detected foot strike, passing the strike timestamp (millis()).
void update_cadence(unsigned long step_time_ms) {
  // The very first strike has nothing to compare against, just record the time.
  if (cadence_last_step_time == 0) {
    cadence_last_step_time = step_time_ms;
    return;
  }

  unsigned long interval = step_time_ms - cadence_last_step_time;
  cadence_last_step_time = step_time_ms;

  // Ignore implausible intervals: a zero interval (debounce) or a long pause
  // means the previous walking bout has ended, so start the window over.
  if (interval == 0 || interval > CADENCE_TIMEOUT_MS) {
    cadence_interval_count = 0;
    cadence_interval_index = 0;
    cadence = 0;
    return;
  }

  // Store the latest interval in the circular buffer.
  cadence_intervals[cadence_interval_index] = interval;
  cadence_interval_index = (cadence_interval_index + 1) % CADENCE_WINDOW;
  if (cadence_interval_count < CADENCE_WINDOW) {
    cadence_interval_count++;
  }

  // Average the recent intervals and convert to steps per minute.
  float average_interval = 0;
  for (uint8_t i = 0; i < cadence_interval_count; i++) {
    average_interval += cadence_intervals[i];
  }
  average_interval /= cadence_interval_count;

  // steps per minute = 60000 ms-per-minute / average interval (ms-per-step)
  cadence = 60000.0 / average_interval;
}

// Call every loop iteration so cadence falls back to zero once the user has
// stopped walking (no further strikes arrive to update it otherwise).
void decay_cadence(unsigned long now_ms) {
  if (cadence_last_step_time != 0 && (now_ms - cadence_last_step_time) > CADENCE_TIMEOUT_MS) {
    cadence = 0;
    cadence_interval_count = 0;
    cadence_interval_index = 0;
  }
}

#endif
