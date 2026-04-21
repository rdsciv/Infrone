#include "core/event_bus.h"

namespace sentinel {

EventBus& EventBus::Instance() {
    static EventBus instance;
    return instance;
}

}  // namespace sentinel
