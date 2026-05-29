#include "booking_scheduler.cpp"

class TestableBookingScheduler : public BookingScheduler {
public:
	TestableBookingScheduler(int caparityPerHour, time_t now) : BookingScheduler(caparityPerHour), now_(now) {}

	time_t getNow() override {
		return now_;
	}

private:
	time_t now_;
};