#ifndef EVENT_H
#define EVENT_H
#include <functional>
#include <vector>

template<typename... Args>
class Event
{
public:
    using Handler = std::function<void(Args...)>;

    void Subscribe(const Handler& handler)
    {
        m_handlers.push_back(handler);
    }

    void Invoke(Args... args)
    {
        for (auto& h : m_handlers)
            h(args...);
    }

private:
    std::vector<Handler> m_handlers;
};

#endif //EVENT_H
