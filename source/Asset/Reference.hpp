#pragma once

#include "UntypedReference.hpp"

#include <utility>

namespace Pretop::Asset
{
    class AssetManager;

    namespace Detail
    {
        template <class Manager>
        UntypedReference copyReference(Manager *manager, UntypedReference reference)
        {
            return manager->CopyReference(reference);
        }

        template <class Manager>
        void releaseReference(Manager *manager, UntypedReference reference)
        {
            manager->Release(reference);
        }
    }

    template <class T>
    class Reference
    {
    public:
        Reference() = default;

        Reference(UntypedReference reference, AssetManager *owner) noexcept
            : _handle(reference.handle), _owner(owner)
        {
        }

        constexpr operator UntypedReference() const noexcept
        {
            return {_handle};
        }

        Reference(const Reference &other)
            : _handle(other._handle), _owner(other._owner)
        {
            if (_owner != nullptr)
            {
                _handle = Detail::copyReference(_owner, other._getUntyped()).handle;
            }
        }

        Reference(Reference &&other) noexcept
            : _handle(other._handle), _owner(other._owner)
        {
            other._handle = {};
            other._owner = nullptr;
        }

        Reference &operator=(const Reference &other)
        {
            if (this != &other)
            {
                Reference copy(other);
                *this = std::move(copy);
            }
            return *this;
        }

        Reference &operator=(Reference &&other) noexcept
        {
            if (this != &other)
            {
                _release();
                _handle = other._handle;
                _owner = other._owner;
                other._handle = {};
                other._owner = nullptr;
            }
            return *this;
        }

        ~Reference()
        {
            _release();
        }

    private:
        UntypedReference _getUntyped() const noexcept
        {
            return {_handle};
        }

        void _release() noexcept
        {
            if (_owner != nullptr)
            {
                Detail::releaseReference(_owner, _getUntyped());
                _owner = nullptr;
                _handle = {};
            }
        }

        Core::Handle _handle{};
        AssetManager *_owner = nullptr;
    };

    template <class T>
    Reference<T> CastReference(UntypedReference assetReference, AssetManager *assets)
    {
        return {assetReference, assets};
    }

    // template <class T>
    // Reference<T> castReference(UntypedReference assetReference, AssetManager *assets)
    // {
    //     return CastReference<T>(assetReference, assets);
    // }
}
