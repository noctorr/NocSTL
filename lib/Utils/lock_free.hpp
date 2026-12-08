#ifndef STL_LOCK_FREE_HPP_
#define STL_LOCK_FREE_HPP_

#include <concepts>
#include <atomic>
#include <memory>
#include <thread>
#include <functional>
#include <vector>

namespace stl {
template < std::regular_invocable Head_Invocable, std::regular_invocable Tail_Invocable >
class ring_instruction_buffer final {
    public:
    explicit ring_instruction_buffer() {
        head_thread = std::make_unique<std::jthread>(
            [this](
            std::stop_token jthr_token
        ) {
            while ( !jthr_token.stop_requested() ) {
                if ( m_gate.load() && !m_head_instructions.empty() ) {
                    std::this_thread::yield(); 
                    continue;
                } else {
                    for ( const auto& item : m_head_instructions ) {
                        item();
                    }

                    m_head_instructions.clear();
                    m_gate = true;
                }
            }
        }
        );

        tail_thread = std::make_unique<std::jthread>(
            [this](
            std::stop_token jthr_token
        ) {
            while ( !jthr_token.stop_requested() ) {
                if ( !m_gate.load() && !m_tail_instructions.empty() ) {
                    std::this_thread::yield();
                    continue;
                } else {
                    for ( const auto& item : m_tail_instructions ) {
                        item();
                    }
                    m_tail_instructions.clear();
                    m_gate = false;
                }
            }
        }
        );
    }

    explicit ring_instruction_buffer(
        std::initializer_list<Head_Invocable> _head_list,
        std::initializer_list<Tail_Invocable> _tail_list
    ) {
        head_thread = std::make_unique<std::jthread>(
            [this](
            std::stop_token jthr_token
        ) {
            while ( !jthr_token.stop_requested() ) {
                if ( m_gate.load() && !m_head_instructions.empty() ) {
                    std::this_thread::yield(); 
                    continue;
                } else {
                    for ( const auto& item : m_head_instructions ) {
                        item();
                    }

                    m_head_instructions.clear();
                    m_gate = true;
                }
            }
        }
        );

        tail_thread = std::make_unique<std::jthread>(
            [this](
            std::stop_token jthr_token
        ) {
            while ( !jthr_token.stop_requested() ) {
                if ( !m_gate.load() && !m_tail_instructions.empty() ) {
                    std::this_thread::yield();
                    continue;
                } else {
                    for ( const auto& item : m_tail_instructions ) {
                        item();
                    }
                    m_tail_instructions.clear();
                    m_gate = false;
                }
            }
        }
        );
    }

    void push_head(
        const std::function<Head_Invocable>& x
    ) {
        m_head_instructions.emplace_back(std::move(x));
    }

    void push_tail(
        const std::function<Tail_Invocable>& x
    ) {
        m_tail_instructions.emplace_back(std::move(x));
    }

    void stop() {
        head_thread->request_stop();
        tail_thread->request_stop();
    }

    private:
    alignas(std::hardware_destructive_interference_size) std::atomic_bool m_gate { true };

    std::vector<std::function<Head_Invocable>> m_head_instructions;
    std::vector<std::function<Tail_Invocable>> m_tail_instructions;

    std::unique_ptr<std::jthread> head_thread;
    std::unique_ptr<std::jthread> tail_thread;
};
}

#endif
