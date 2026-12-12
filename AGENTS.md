# Unreal Engine

- Prefer an existing delegate (Blueprint Event Dispatcher) for reacting to state changes and an interface for communication across types when either fits. Avoid polling with Event Tick or using Cast for those cases.
- Use timers for periodic work that can run at a lower frequency than the frame rate.
