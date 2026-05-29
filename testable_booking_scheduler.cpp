#include "gmock/gmock.h"
#include "booking_scheduler.cpp"

class TestableBookingScheduler : public BookingScheduler {
public:
	TestableBookingScheduler(int caparityPerHour) : BookingScheduler(caparityPerHour) {}

	MOCK_METHOD(time_t, getNow, (), (override));
};