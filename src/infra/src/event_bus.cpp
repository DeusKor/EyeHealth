#include "eyehealth/infra/event_bus.h"

namespace eyehealth::infra {

std::unordered_map<std::type_index, std::vector<EventBus::SubscriberInfo>> EventBus::s_subscribers;
std::mutex EventBus::s_mutex;
size_t EventBus::s_next_id = 1;

} // namespace eyehealth::infra
