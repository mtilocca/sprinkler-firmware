#include "leds/LedBlinker.hpp"

namespace leds {

int LedBlinker::start()
{
	for (Led *led : leds_) {
		int ret = led->init();
		if (ret) {
			return ret;
		}
	}
	k_work_init_delayable(&work_, on_work);
	started_ = true;
	k_work_schedule(&work_, K_MSEC(step_ms_));
	return 0;
}

void LedBlinker::stop()
{
	if (!started_) {
		return;
	}
	started_ = false;
	struct k_work_sync sync;

	k_work_cancel_delayable_sync(&work_, &sync);
}

void LedBlinker::on_work(struct k_work *work)
{
	struct k_work_delayable *dwork = k_work_delayable_from_work(work);
	auto *self = CONTAINER_OF(dwork, LedBlinker, work_);

	self->step();
}

void LedBlinker::step()
{
	for (Led *led : leds_) {
		led->set(false);
	}
	leds_[index_]->set(true);
	index_ = (index_ + 1) % 3;
	k_work_schedule(&work_, K_MSEC(step_ms_));
}

} // namespace leds
