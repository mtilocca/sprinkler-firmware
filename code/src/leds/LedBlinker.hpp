#pragma once

#include <zephyr/kernel.h>

#include "leds/Led.hpp"

namespace leds {

/**
 * Bring-up pattern: green, yellow and blue blink one after the other (chase).
 * Red (ERR) is left off: it is reserved for faults. Runs on the system work queue.
 */
class LedBlinker {
public:
	LedBlinker(Led &green, Led &yellow, Led &blue, uint32_t step_ms)
		: leds_{&green, &yellow, &blue}, step_ms_(step_ms)
	{
	}

	~LedBlinker() { stop(); }
	LedBlinker(const LedBlinker &) = delete;
	LedBlinker &operator=(const LedBlinker &) = delete;

	/** Initialise the LEDs and start blinking. Returns 0 or a negative errno. */
	int start();
	/** Stop blinking and wait for a running step to finish. Safe if never started. */
	void stop();

private:
	static void on_work(struct k_work *work);
	void step();

	Led *leds_[3];
	uint32_t step_ms_;
	uint8_t index_ = 0;
	struct k_work_delayable work_;
	bool started_ = false;
};

} // namespace leds
