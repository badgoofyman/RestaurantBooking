#include "gmock/gmock.h"
#include "booking_scheduler.cpp"

using namespace testing;
using namespace std;

const int CAPACITY_PER_HOUR = 3;

// 연도/월/일/시/분으로 tm 구조체 생성 (mktime으로 정규화)
tm getDateTime(int year, int month, int day, int hour, int minute) {
    tm dateTime = {};
    dateTime.tm_year = year - 1900;
    dateTime.tm_mon  = month - 1;
    dateTime.tm_mday = day;
    dateTime.tm_hour = hour;
    dateTime.tm_min  = minute;
    dateTime.tm_sec  = 0;
    mktime(&dateTime);
    return dateTime;
}

class MockSmsSender : public SmsSender {
public:
    MOCK_METHOD(void, send, (Schedule*), (override));
};

class MockMailSender : public MailSender {
public:
    MOCK_METHOD(void, sendMail, (Schedule*), (override));
};

class BookingSchedulerTest : public Test {
protected:
    void SetUp() override {
        bookingScheduler = new BookingScheduler(CAPACITY_PER_HOUR);
        mockSmsSender    = new NiceMock<MockSmsSender>();
        mockMailSender   = new NiceMock<MockMailSender>();
        bookingScheduler->setSmsSender(mockSmsSender);
        bookingScheduler->setMailSender(mockMailSender);
        // 기본값: 월요일(2024-01-08)로 설정 → 일요일 제한에 걸리지 않도록
        bookingScheduler->setNow(getMondayTime());
    }

    void TearDown() override {
        delete mockSmsSender;
        delete mockMailSender;
        delete bookingScheduler;
    }

    time_t getMondayTime() {
        tm monday = getDateTime(2024, 1, 8, 12, 0); // 2024-01-08 월요일
        return mktime(&monday);
    }

    time_t getSundayTime() {
        tm sunday = getDateTime(2024, 1, 7, 12, 0); // 2024-01-07 일요일
        return mktime(&sunday);
    }

    BookingScheduler*          bookingScheduler;
    NiceMock<MockSmsSender>*   mockSmsSender;
    NiceMock<MockMailSender>*  mockMailSender;
};

TEST_F(BookingSchedulerTest, 예약은정시에만가능하다정시가아닌경우예약불가) {
    Customer customer("홍길동", "010-1234-5678");
    tm notOnHour = getDateTime(2024, 1, 8, 10, 1); // 10시 01분
    Schedule schedule(notOnHour, 1, customer);

    EXPECT_THROW(bookingScheduler->addSchedule(&schedule), runtime_error);
}

TEST_F(BookingSchedulerTest, 예약은정시에만가능하다정시인경우예약가능) {
    Customer customer("홍길동", "010-1234-5678");
    tm onHour = getDateTime(2024, 1, 8, 10, 0); // 10시 정각
    Schedule schedule(onHour, 1, customer);

    EXPECT_NO_THROW(bookingScheduler->addSchedule(&schedule));
}

TEST_F(BookingSchedulerTest, 시간대별인원제한이있다같은시간대에Capacity초과할경우예외발생) {
    Customer customer1("홍길동", "010-1111-1111");
    Customer customer2("김철수", "010-2222-2222");
    tm tenOClock = getDateTime(2024, 1, 8, 10, 0);
    Schedule schedule1(tenOClock, 2, customer1); // 2명
    Schedule schedule2(tenOClock, 2, customer2); // 2명 → 합계 4명, capacity(3) 초과

    bookingScheduler->addSchedule(&schedule1);
    EXPECT_THROW(bookingScheduler->addSchedule(&schedule2), runtime_error);
}

TEST_F(BookingSchedulerTest, 시간대별인원제한이있다같은시간대가다르면Capacity차있어도스케쥴추가성공) {
    Customer customer1("홍길동", "010-1111-1111");
    Customer customer2("김철수", "010-2222-2222");
    tm tenOClock    = getDateTime(2024, 1, 8, 10, 0); // 10시
    tm elevenOClock = getDateTime(2024, 1, 8, 11, 0); // 11시
    Schedule schedule1(tenOClock,    3, customer1); // 10시에 3명(꽉 참)
    Schedule schedule2(elevenOClock, 3, customer2); // 11시에 3명

    bookingScheduler->addSchedule(&schedule1);
    EXPECT_NO_THROW(bookingScheduler->addSchedule(&schedule2));
}

TEST_F(BookingSchedulerTest, 예약완료시SMS는무조건발송) {
    EXPECT_CALL(*mockSmsSender, send(_)).Times(1);

    Customer customer("홍길동", "010-1234-5678");
    tm onHour = getDateTime(2024, 1, 8, 10, 0);
    Schedule schedule(onHour, 1, customer);

    bookingScheduler->addSchedule(&schedule);
}

TEST_F(BookingSchedulerTest, 이메일이없는경우에는이메일미발송) {
    EXPECT_CALL(*mockMailSender, sendMail(_)).Times(0);

    Customer customer("홍길동", "010-1234-5678"); // 이메일 없음
    tm onHour = getDateTime(2024, 1, 8, 10, 0);
    Schedule schedule(onHour, 1, customer);

    bookingScheduler->addSchedule(&schedule);
}

TEST_F(BookingSchedulerTest, 이메일이있는경우에는이메일발송) {
    EXPECT_CALL(*mockMailSender, sendMail(_)).Times(1);

    Customer customer("홍길동", "010-1234-5678", "hong@email.com"); // 이메일 있음
    tm onHour = getDateTime(2024, 1, 8, 10, 0);
    Schedule schedule(onHour, 1, customer);

    bookingScheduler->addSchedule(&schedule);
}

TEST_F(BookingSchedulerTest, 현재날짜가일요일인경우예약불가예외처리) {
    bookingScheduler->setNow(getSundayTime()); // 현재 시각을 일요일로 주입

    Customer customer("홍길동", "010-1234-5678");
    tm onHour = getDateTime(2024, 1, 8, 10, 0);
    Schedule schedule(onHour, 1, customer);

    EXPECT_THROW(bookingScheduler->addSchedule(&schedule), runtime_error);
}

TEST_F(BookingSchedulerTest, 현재날짜가일요일이아닌경우예약가능) {
    // SetUp에서 이미 월요일로 설정됨

    Customer customer("홍길동", "010-1234-5678");
    tm onHour = getDateTime(2024, 1, 8, 10, 0);
    Schedule schedule(onHour, 1, customer);

    EXPECT_NO_THROW(bookingScheduler->addSchedule(&schedule));
}

int main() {
    ::testing::InitGoogleMock();
    return RUN_ALL_TESTS();
}
