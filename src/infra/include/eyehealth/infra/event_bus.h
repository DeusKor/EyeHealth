/**
 * @file event_bus.h
 * @brief Thread-safe event system for loose coupling between modules
 * 
 * Provides publish/subscribe pattern with type-safe events and
 * automatic subscription management via RAII.
 */

#pragma once

#include <functional>
#include <unordered_map>
#include <vector>
#include <memory>
#include <mutex>
#include <typeindex>
#include <any>
#include <algorithm>

namespace eyehealth::infra {

/**
 * @brief RAII subscription handle for automatic cleanup
 */
class EventSubscription {
public:
    EventSubscription() = default;
    EventSubscription(std::function<void()> cleanup) : cleanup_(std::move(cleanup)) {}
    
    ~EventSubscription() {
        if (cleanup_) {
            cleanup_();
        }
    }
    
    EventSubscription(const EventSubscription&) = delete;
    EventSubscription& operator=(const EventSubscription&) = delete;
    
    EventSubscription(EventSubscription&& other) noexcept : cleanup_(std::move(other.cleanup_)) {
        other.cleanup_ = nullptr;
    }
    
    EventSubscription& operator=(EventSubscription&& other) noexcept {
        if (this != &other) {
            if (cleanup_) cleanup_();
            cleanup_ = std::move(other.cleanup_);
            other.cleanup_ = nullptr;
        }
        return *this;
    }

private:
    std::function<void()> cleanup_;
};

/**
 * @brief Thread-safe event bus for decoupled communication
 * 
 * Supports type-safe event publishing and subscription with automatic
 * cleanup on subscriber destruction. Events are delivered synchronously
 * on the publishing thread.
 */
class EventBus {
public:
    /**
     * @brief Subscribe to events of a specific type
     * @tparam EventType Type of event to subscribe to
     * @param handler Function to call when event is published
     * @return RAII subscription handle
     */
    template<typename EventType>
    static EventSubscription Subscribe(std::function<void(const EventType&)> handler);
    
    /**
     * @brief Publish an event to all subscribers
     * @tparam EventType Type of event being published
     * @param event Event instance to publish
     */
    template<typename EventType>
    static void Publish(const EventType& event);
    
    /**
     * @brief Get number of active subscriptions for debugging
     * @tparam EventType Event type to check
     * @return Number of active subscriptions
     */
    template<typename EventType>
    static size_t GetSubscriptionCount();

private:
    struct SubscriberInfo {
        std::any handler;
        size_t id;
    };
    
    static std::unordered_map<std::type_index, std::vector<SubscriberInfo>> s_subscribers;
    static std::mutex s_mutex;
    static size_t s_next_id;
};

// Template implementations
template<typename EventType>
EventSubscription EventBus::Subscribe(std::function<void(const EventType&)> handler) {
    std::lock_guard<std::mutex> lock(s_mutex);
    
    const auto event_type = std::type_index(typeid(EventType));
    const size_t subscriber_id = s_next_id++;
    
    s_subscribers[event_type].push_back({handler, subscriber_id});
    
    return EventSubscription([event_type, subscriber_id]() {
        std::lock_guard<std::mutex> lock(s_mutex);
        auto it = s_subscribers.find(event_type);
        if (it != s_subscribers.end()) {
            auto& subscribers = it->second;
            subscribers.erase(
                std::remove_if(subscribers.begin(), subscribers.end(),
                    [subscriber_id](const SubscriberInfo& info) {
                        return info.id == subscriber_id;
                    }),
                subscribers.end());
            
            if (subscribers.empty()) {
                s_subscribers.erase(it);
            }
        }
    });
}

template<typename EventType>
void EventBus::Publish(const EventType& event) {
    std::lock_guard<std::mutex> lock(s_mutex);
    
    const auto event_type = std::type_index(typeid(EventType));
    auto it = s_subscribers.find(event_type);
    
    if (it != s_subscribers.end()) {
        for (const auto& subscriber : it->second) {
            try {
                auto handler = std::any_cast<std::function<void(const EventType&)>>(subscriber.handler);
                handler(event);
            } catch (const std::bad_any_cast&) {
                // Should not happen with type safety, but handle gracefully
            }
        }
    }
}

template<typename EventType>
size_t EventBus::GetSubscriptionCount() {
    std::lock_guard<std::mutex> lock(s_mutex);
    const auto event_type = std::type_index(typeid(EventType));
    auto it = s_subscribers.find(event_type);
    return it != s_subscribers.end() ? it->second.size() : 0;
}

} // namespace eyehealth::infra
