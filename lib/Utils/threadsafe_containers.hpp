#ifndef THREADSAFE_CONTAINERS_HPP_
#define THREADSAFE_CONTAINERS_HPP_

#include <memory>
#include <memory_resource>
#include <utility>

#include <mutex>

#include <cstddef>

#include <initializer_list>
#include <span>
#include <string>

#include <stdexcept>

#include <concepts>
#include <type_traits>

#include <cstdio>

#include <iterator>

namespace stl {
    namespace __utl {
        template < typename _Ty >
        _Ty copy (_Ty x) {
            return x;
        }

        template < typename _Ty >
        concept cv_qual = std::is_same_v<typename std::remove_cv_t<_Ty>, _Ty>;
    }

    template < __utl::cv_qual _Type, typename Alloc = std::allocator<_Type>>
    class vector final {
        mutable std::mutex m_lock;
        _Type* m_data        { nullptr };
        std::size_t m_size   { 0 };
        std::size_t m_cap    { 0 };

        using allocTraits = std::allocator_traits<Alloc>;
        public:
        using type = _Type;
        using allocator_type = Alloc;
        using pointer_type = _Type*;

        using const_pointer = typename allocTraits::const_pointer;

        using size_type = std::size_t;
        using difference_type = std::ptrdiff_t;

        template < typename container >
        struct iterator_base {
            iterator_base(
                container* _ctn = nullptr,
                size_type _i = 0
            ) : m_container(_ctn), m_idx(_i)
            {}

            iterator_base& operator+= ( size_type _i ) {
                m_idx += _i;
                return *this;
            }

            iterator_base& operator-= ( size_type _i ) {
                m_idx -= _i;
                return *this;
            }

            iterator_base& operator++ () {
                ++m_idx;
                return *this;
            }

            iterator_base& operator++ (int) {
                m_idx++;
                return *this;
            }

            iterator_base& operator-- () {
                --m_idx;
                return *this;
            }

            iterator_base& operator-- (int) {
                m_idx--;
                return *this;
            }

            difference_type operator-(const iterator_base& other) {
                return m_idx - other.m_idx;
            }

            bool operator< (const iterator_base& other) {
                return m_idx < other.m_idx;
            }

            bool operator==(const iterator_base& other) {
                return m_container == other.m_container && m_idx == other.m_idx;
            }
            protected:
            container* m_container;
            size_type m_idx;
        };

        vector() : m_cap(5)
        {
            #ifdef NOC_DEBUG
            std::puts("Default constructed vector.");
            #endif
            m_data = allocTraits::allocate(
                m_attr, m_cap
            );
        }

        vector(
            std::size_t _cap
        ) : m_cap(_cap)
        {
            #ifdef NOC_DEBUG
            std::puts("Constructed Vector.");
            #endif
            if (
                _cap != 0
            ) {
                m_data = allocTraits::allocate(
                    m_attr, m_cap
                );
            }
        }

        vector(
            std::initializer_list<_Type> _list
        ) noexcept(
            noexcept(
                vector(
                    std::declval<
                    std::initializer_list<_Type>
                    >(),
                    std::declval<
                    Alloc
                    >()
                )
            )
        ) : m_size(_list.size()), m_cap(_list.size() * 2)
        {
            #ifdef NOC_DEBUG
            std::puts("Initializer List constructed Vector.");
            #endif
            m_data = allocTraits::allocate(
                m_attr, m_cap
            );

            std::size_t index{};
            for (
                typename std::initializer_list<_Type>::iterator It = _list.begin();
                It != _list.end();
                It++, index++
            ) {
                allocTraits::construct(m_attr, m_data + index, *It);
            }
        }

        vector(
            std::span<_Type> _list
        ) noexcept(
            noexcept(
                vector(
                    std::declval<std::span<_Type>>(),
                    std::declval<Alloc>()
                )
            )
        ) : m_size(_list.size()), m_cap(_list.size() * 2)
        {
            #ifdef NOC_DEBUG
            std::puts("Span constructed Vector.");
            #endif
            m_data = allocTraits::allocate(
                m_attr, m_cap
            );

            std::size_t index{};
            for (
                typename std::span<_Type>::iterator It = _list.begin();
                It != _list.end();
                It++, index++
            ) {
                allocTraits::construct(m_attr, m_data + index, *It);
            }
        }

        vector(
            const vector& other
        ) noexcept(
            noexcept(
                vector(
                    std::declval<const vector&>()
                )
            )
        ) : m_data(other.m_data), m_cap(other.m_cap), m_size(other.m_size)
        { 
            #ifdef NOC_DEBUG
            std::puts("Copy constructed Vector.");
            #endif
        }

        vector(
            vector&& other
        ) noexcept(
            noexcept(
                vector(
                    std::declval<vector&&>()
                )
            )
        ) : m_data(other.m_data), m_cap(other.m_cap), m_size(other.m_size)
        {
            #ifdef NOC_DEBUG
            std::puts("Move constructed Vector.");
            #endif
            other.m_data = nullptr;
            other.m_cap = 0;
            other.m_size = 0;
        }

        ~vector() {
            #ifdef NOC_DEBUG
            std::puts("Destructor of Vector.");
            #endif
            clear();
            allocTraits::deallocate(m_attr, m_data, m_cap);
        }

        vector& operator= ( const vector& other ) noexcept(
            allocTraits::propagate_on_copy_assignment::value == std::is_nothrow_copy_assignable_v<Alloc>
        )
        {
            std::lock_guard<std::mutex> _cpy(m_lock);
            #ifdef NOC_DEBUG
            std::puts("Copy Assignment of Vector.");
            #endif
            if ( this != &other ) {
                m_data = other.m_data;
                m_cap = other.m_cap;
                m_size = other.m_size;
            }

            return *this;
        }

        vector& operator= ( vector&& other ) noexcept(
            allocTraits::propagate_on_move_assignment::value == std::is_nothrow_move_assignable_v<Alloc>
        )
        {
            std::lock_guard<std::mutex> _mov(m_lock);
            #ifdef NOC_DEBUG
            std::puts("Move Assignment of Vector.");
            #endif
            if ( this != &other ) {
                m_data = other.m_data;
                m_cap = other.m_cap;
                m_size = other.m_size;

                other.m_data = nullptr;
                other.m_cap = 0;
                other.m_size = 0;
            }

            return *this;
        }

        _Type& operator[] ( const std::size_t index ) const noexcept
        {
            std::lock_guard<std::mutex> _dang_check(m_lock);

            return m_data[index];
        }

        _Type& at ( const std::size_t index ) const
        {
            std::lock_guard<std::mutex> _throw_check(m_lock);

            if (
                index >= m_size
            ) {
                throw std::out_of_range("Input index for vector is out of the array's range.");
            } else {
                return m_data[index];
            }
        }

        void push_back(_Type _payload) {
            std::lock_guard<std::mutex> _psh_bck(m_lock);
            #ifdef NOC_DEBUG
            std::puts("Start of Push_Back: Vector");
            #endif
            if ( m_size == m_cap ) {
                #ifdef NOC_DEBUG
                std::puts("REALLOC CAP: Vector");
                #endif
                realloc_cap(
                    m_cap * 2
                );
                m_size += 1;
                allocTraits::construct(m_attr, m_data + m_size, _payload);
            } else {
                #ifdef NOC_DEBUG
                std::puts("NO REALLOC: Vector");
                
                if constexpr (
                    std::is_arithmetic_v<_Type> ||
                    std::is_pointer_v<_Type>
                ) {
                    std::puts(std::to_string(_payload).c_str());
                }
                #endif
                m_size += 1;
                allocTraits::construct(m_attr, m_data + (m_size - 1), _payload);
            }
        }

        template < typename... _Params >
        void emplace_back(_Params&&... _input)
        {
            std::lock_guard<std::mutex> _emp_back(m_lock);
            #ifdef NOC_DEBUG
            std::puts("START OF EMPLACE_BACK: Vector");
            #endif
            if ( m_size == m_cap ) {
                #ifdef NOC_DEBUG
                std::puts("M_SIZE == M_CAP: Vector");
                #endif
                realloc_cap(
                    m_cap * 2
                );
                m_size += 1;
                if constexpr (
                    std::is_trivially_copyable_v<_Type>
                ) {
                    allocTraits::construct(
                        m_attr,
                        m_data + (m_size - 1),
                        _input...
                    );
                } else if constexpr (
                    std::is_trivially_move_constructible_v<_Type>
                ) {
                    allocTraits::construct(
                        m_attr,
                        m_data + (m_size - 1),
                        std::move_if_noexcept(
                            _input...
                        )
                    );
                } else {
                    allocTraits::construct(
                        m_attr,
                        m_data + (m_size - 1),
                        std::forward<_Params>(_input)...
                    );
                }
            } else {
                m_size += 1;
                #ifdef NOC_DEBUG
                std::puts("NO REALLOC: Vector");
                #endif
                if constexpr (
                    std::is_trivially_copyable_v<_Type> 
                ) {
                    allocTraits::construct(
                        m_attr,
                        m_data + (m_size - 1),
                        _input...
                    );
                } else if constexpr (
                    std::is_trivially_move_constructible_v<_Type>
                ) {
                    allocTraits::construct(
                        m_attr,
                        m_data + (m_size - 1),
                        std::move_if_noexcept(
                            _input...
                        )
                    );
                } else {
                    allocTraits::construct(
                        m_attr,
                        m_data + (m_size - 1),
                        std::forward<_Params>(_input)...
                    );
                }
            }
        }

        void resize ( const std::size_t _new_cap )
        {
            std::lock_guard<std::mutex> _resize(m_lock);
            #ifdef NOC_DEBUG
            std::puts("Resizing Vector.");
            #endif
            if ( _new_cap == m_cap ) {
                return;
            } else {
                realloc_cap(_new_cap);
            }
        }

        void reserve ( const std::size_t _requested_space )
        {
            std::lock_guard<std::mutex> _res(m_lock);
            #ifdef NOC_DEBUG
            std::puts("Reserving space for Vector.");
            #endif
            realloc_cap(m_cap + _requested_space);
        }

        void clear(void) noexcept {
            std::lock_guard<std::mutex> _clr(m_lock);
            #ifdef NOC_DEBUG
            std::puts("Clearing Vector.");
            #endif
            if (
                m_size != 0
            ) {
                for (
                    std::size_t index{};
                    index < m_size;
                    index++
                ) {
                    allocTraits::destroy(
                        m_attr,
                        m_data + index
                    );
                }
                m_size = 0;
            }
        }

        void swap(
            const std::size_t elemIdx1,
            const std::size_t elemIdx2
        ) {
            std::lock_guard<std::mutex> _swp(m_lock);
            _Type& elem1 = at(elemIdx1);
            _Type& elem2 = at(elemIdx2);

            elem1 = __utl::copy(elem2);
            elem2 = __utl::copy(elem1);
        }

        void insert(
            _Type _elem,
            const std::size_t _req_idx
        ) {
            if (
                _req_idx >= m_cap
            ) { return; } else {
                allocTraits::construct(m_attr, m_data + _req_idx, _elem);
            }
        }

        std::size_t size(void) {
            return m_size;
        }

        std::size_t capacity(void) {
            return m_cap;
        }

        const _Type* pbegin(void) {
            return m_data;
        }

        const _Type* pend(void) {
            return m_data + (m_cap - 1);
        }

        #ifdef NOC_DEBUG
        using allocator_traits = std::allocator_traits<Alloc>;

        std::size_t get_max_alloc_size() {
            return allocTraits::max_size(m_attr);
        }
        #endif
        private:
        [[no_unique_address]] Alloc m_attr;

        vector(
            std::initializer_list<_Type>,
            Alloc
        ) {}

        vector(
            std::span<_Type>,
            Alloc
        ) {}

        void realloc_cap(
            const std::size_t _new_cap
        ) {
            if (
                m_size == 0 &&
                m_cap == 0
            ) {
                m_data = allocTraits::allocate(m_attr, _new_cap);
                m_cap = _new_cap;
            } else if (
                m_size == 0 &&
                m_cap != 0
            ) {
                allocTraits::deallocate(m_attr, m_data, m_cap);
                m_data = allocTraits::allocate(m_attr, _new_cap);
                m_cap = _new_cap;
            } else if (
                m_size != 0 &&
                m_cap != 0
            ) {
                if ( _new_cap > m_cap ) {
                    _Type* _buffer = allocTraits::allocate(m_attr, m_cap);
                    for (
                        std::size_t index{};
                        index < m_cap;
                        index++
                    ) {
                        allocTraits::construct(m_attr, _buffer + index, *(m_data + index));
                        allocTraits::destroy(m_attr, m_data + index);
                    }

                    allocTraits::deallocate(m_attr, m_data, m_cap);
                    m_data = allocTraits::allocate(m_attr, _new_cap);
                
                    for (
                        std::size_t index{};
                        index < m_cap;
                        index++
                    ) {
                        allocTraits::construct(m_attr, m_data + index, *(_buffer + index));
                        allocTraits::destroy(m_attr, _buffer + index);
                    }

                    allocTraits::deallocate(m_attr, _buffer, m_cap);
                    m_cap = _new_cap;
                } else {
                    _Type* _buffer = allocTraits::allocate(m_attr, _new_cap);
                    for (
                        std::size_t index{};
                        index < m_cap;
                        index++
                    ) {
                        if ( index < _new_cap ) {
                            allocTraits::construct(m_attr, _buffer + index, *(m_data + index));
                            allocTraits::destroy(m_attr, m_data + index);
                        } else {
                            allocTraits::destroy(m_attr, m_data + index);
                        }
                    }

                    allocTraits::deallocate(m_attr, m_data, m_cap);
                    m_data = allocTraits::allocate(m_attr, _new_cap);

                    for (
                        std::size_t index{};
                        index < _new_cap;
                        index++
                    ) {
                        allocTraits::construct(m_attr, m_data + index, *(_buffer + index));
                        allocTraits::destroy(m_attr, _buffer + index);
                    }

                    allocTraits::deallocate(m_attr, _buffer, _new_cap);
                    m_cap = _new_cap;
                }
            }
        }

        void realloc_cap_only(
            const std::size_t _new_cap
        ) {
            if (
                m_size == 0 &&
                m_cap == 0
            )  {
                m_data = allocTraits::allocate(m_attr, _new_cap);
                m_cap = _new_cap;
            } else if (
                m_size == 0 &&
                m_cap != 0
            ) {
                allocTraits::deallocate(m_attr, m_data, m_cap);
                m_data = allocTraits::allocate(m_attr, _new_cap);
                m_cap = _new_cap;
            } else if (
                m_size != 0 && 
                m_cap != 0
            ) {
                for (
                    std::size_t index{};
                    index < m_size;
                    index++
                ) {
                    allocTraits::destroy(m_attr, m_data + index);
                }

                allocTraits::deallocate(m_attr, m_data, m_cap);
                m_data = allocTraits::allocate(m_attr, _new_cap);
                m_cap = _new_cap;
            }
        }

        void realloc_data(
            const std::size_t _new_cap,
            std::span<_Type> _new_data
        ) {
            realloc_cap_only(_new_cap);

            std::size_t index{};
            for (
                typename std::span<_Type>::iterator It = _new_data.begin();
                It != _new_data.end();
                It++, index++
            ) {
                allocTraits::construct(m_attr, m_data + index, *It);
            }
        }
    };
}

#endif
