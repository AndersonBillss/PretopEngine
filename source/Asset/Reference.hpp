#pragma once

#include "UntypedReference.hpp"

#include "LoadGlb.hpp"
#include "AssetType.hpp"
#include "AssetResult.hpp"
#include "../RHI/Shader.hpp"
#include "../Rendering/GpuMesh.hpp"

#include <webgpu/webgpu.h>
#include <utility>

namespace Pretop::Asset
{
    class AssetManager;

    namespace Detail
    {
        template <class T>
        struct AssetTraits;

        template <>
        struct AssetTraits<ParsedData>
        {
            static constexpr AssetType Type = AssetType::GLB;
        };

        template <>
        struct AssetTraits<RHI::Shader>
        {
            static constexpr AssetType Type = AssetType::Shader;
        };

        template <>
        struct AssetTraits<WGPUTexture>
        {
            static constexpr AssetType Type = AssetType::Texture;
        };

        template <>
        struct AssetTraits<Rendering::GpuMesh>
        {
            static constexpr AssetType Type = AssetType::GpuMesh;
        };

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

        template <class Manager>
        AssetResult getAsset(Manager *manager, UntypedReference reference, AssetType type, void **data)
        {
            return manager->GetAsset(reference, type, data);
        }

        template <class Manager>
        AssetResult getResult(Manager *manager, UntypedReference reference)
        {
            return manager->GetResult(reference);
        }

        template <class Manager>
        std::string getError(Manager *manager, UntypedReference reference)
        {
            return manager->GetError(reference);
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

        AssetResult GetData(T **data)
        {
            return Detail::getAsset(this->_owner, {this->_handle}, Detail::AssetTraits<T>::Type, reinterpret_cast<void **>(data));
        }

        AssetResult GetStatus()
        {
            return Detail::getAsset(this->_owner, {this->_handle}, AssetType::Undefined, nullptr);
        }

        std::string GetError()
        {
            return Detail::getError(this->_owner, {this->_handle});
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
}
