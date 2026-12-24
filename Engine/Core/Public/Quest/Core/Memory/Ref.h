#pragma once

#include <atomic>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace Quest
{
    class RefCounted
    {
    public:
        RefCounted(const RefCounted&) = delete;
        RefCounted& operator=(const RefCounted&) = delete;

        void AddRef() const noexcept
        {
            m_RefCount.fetch_add(1, std::memory_order_relaxed);
        }

        void Release() const noexcept
        {
            if (m_RefCount.fetch_sub(1, std::memory_order_acq_rel) == 1)
                delete this;
        }
    protected:
        RefCounted() = default;
        virtual ~RefCounted() = default;
    private:
        mutable std::atomic<uint32_t> m_RefCount{0};
    };

    template <typename T>
    class Ref
    {
    public:
        Ref() = default;
        Ref(std::nullptr_t) noexcept {}
        Ref(T* ptr) noexcept
            : m_Ptr(ptr)
        {
           if (m_Ptr)
               m_Ptr->AddRef();
        }
        ~Ref()
        {
            if (m_Ptr)
                m_Ptr->Release();
        }

        Ref(const Ref& other) noexcept
            : Ref(other.m_Ptr)
        {}
        Ref(Ref&& other) noexcept
            : m_Ptr(std::exchange(other.m_Ptr, nullptr))
        {}

        // Ref<Derived> to Ref<Base>
        template <typename U>
            requires std::convertible_to<U*, T*>
        Ref(const Ref<U>& other) noexcept
            : Ref(other.m_Ptr)
        {}

        template <typename U>
            requires std::convertible_to<U*, T*>
        Ref(Ref<U>&& other) noexcept
            : m_Ptr(std::exchange(other.m_Ptr, nullptr))
        {}

        Ref& operator=(Ref other) noexcept
        {
            std::swap(m_Ptr, other.m_Ptr);
            return *this;
        }

        void Reset() noexcept
        {
            *this = nullptr;
        }

        T* Get() const noexcept { return m_Ptr; }
        T* operator->() const noexcept { return m_Ptr; }
        T& operator*() const noexcept { return *m_Ptr; }
        explicit operator bool() const noexcept { return (m_Ptr != nullptr); }

        bool operator==(const Ref&) const = default;

    private:
        // Lets Ref<Base> read Ref<Derived>::m_Ptr
        template <typename U>
        friend class Ref;

        T* m_Ptr = nullptr;
    };

    template <typename T, typename... Args>
    Ref<T> MakeRef(Args&&... args)
    {
        return Ref<T>(new T(std::forward<Args>(args)...));
    }
}