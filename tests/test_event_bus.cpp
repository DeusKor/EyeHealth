#include <gtest/gtest.h>
#include "eyehealth/infra/event_bus.h"
#include <thread>
#include <chrono>
#include <atomic>

using namespace eyehealth::infra;

// Test event types
struct SimpleEvent {
    int value;
    std::string message;
};

struct AnotherEvent {
    double data;
};

class EventBusTest : public ::testing::Test {
protected:
    void SetUp() override {
        received_events_.clear();
        event_count_ = 0;
    }
    
    std::vector<SimpleEvent> received_events_;
    std::atomic<int> event_count_{0};
};

TEST_F(EventBusTest, SubscribeAndPublish) {
    auto subscription = EventBus::Subscribe<SimpleEvent>([this](const SimpleEvent& event) {
        received_events_.push_back(event);
        event_count_++;
    });
    
    SimpleEvent test_event{42, "hello"};
    EventBus::Publish(test_event);
    
    EXPECT_EQ(received_events_.size(), 1);
    EXPECT_EQ(received_events_[0].value, 42);
    EXPECT_EQ(received_events_[0].message, "hello");
    EXPECT_EQ(event_count_.load(), 1);
}

TEST_F(EventBusTest, MultipleSubscribers) {
    std::atomic<int> subscriber1_count{0};
    std::atomic<int> subscriber2_count{0};
    
    auto sub1 = EventBus::Subscribe<SimpleEvent>([&subscriber1_count](const SimpleEvent&) {
        subscriber1_count++;
    });
    
    auto sub2 = EventBus::Subscribe<SimpleEvent>([&subscriber2_count](const SimpleEvent&) {
        subscriber2_count++;
    });
    
    SimpleEvent event{1, "test"};
    EventBus::Publish(event);
    
    EXPECT_EQ(subscriber1_count.load(), 1);
    EXPECT_EQ(subscriber2_count.load(), 1);
    EXPECT_EQ(EventBus::GetSubscriptionCount<SimpleEvent>(), 2);
}

TEST_F(EventBusTest, SubscriptionCleanupOnDestruction) {
    EXPECT_EQ(EventBus::GetSubscriptionCount<SimpleEvent>(), 0);
    
    {
        auto subscription = EventBus::Subscribe<SimpleEvent>([](const SimpleEvent&) {});
        EXPECT_EQ(EventBus::GetSubscriptionCount<SimpleEvent>(), 1);
    }  // subscription goes out of scope
    
    EXPECT_EQ(EventBus::GetSubscriptionCount<SimpleEvent>(), 0);
}

TEST_F(EventBusTest, TypeSafety) {
    std::atomic<int> simple_count{0};
    std::atomic<int> another_count{0};
    
    auto simple_sub = EventBus::Subscribe<SimpleEvent>([&simple_count](const SimpleEvent&) {
        simple_count++;
    });
    
    auto another_sub = EventBus::Subscribe<AnotherEvent>([&another_count](const AnotherEvent&) {
        another_count++;
    });
    
    // Publish SimpleEvent
    EventBus::Publish(SimpleEvent{1, "test"});
    EXPECT_EQ(simple_count.load(), 1);
    EXPECT_EQ(another_count.load(), 0);
    
    // Publish AnotherEvent
    EventBus::Publish(AnotherEvent{3.14});
    EXPECT_EQ(simple_count.load(), 1);
    EXPECT_EQ(another_count.load(), 1);
}

TEST_F(EventBusTest, SubscriptionMoveSemantic) {
    std::atomic<int> count{0};
    
    auto createSubscription = [&count]() {
        return EventBus::Subscribe<SimpleEvent>([&count](const SimpleEvent&) {
            count++;
        });
    };
    
    auto subscription = createSubscription();
    EXPECT_EQ(EventBus::GetSubscriptionCount<SimpleEvent>(), 1);
    
    EventBus::Publish(SimpleEvent{1, "test"});
    EXPECT_EQ(count.load(), 1);
    
    // Move subscription
    auto moved_subscription = std::move(subscription);
    EXPECT_EQ(EventBus::GetSubscriptionCount<SimpleEvent>(), 1);
    
    EventBus::Publish(SimpleEvent{2, "test2"});
    EXPECT_EQ(count.load(), 2);
}

TEST_F(EventBusTest, NoSubscribersHandling) {
    // Publishing to event type with no subscribers should not crash
    EventBus::Publish(SimpleEvent{42, "no subscribers"});
    EXPECT_EQ(EventBus::GetSubscriptionCount<SimpleEvent>(), 0);
    SUCCEED();  // If we reach here, no crash occurred
}
