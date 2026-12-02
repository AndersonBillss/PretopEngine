#pragma once
#include "../Core/Handle.hpp"

namespace Pretop::Asset
{
    struct UntypedReference
    {
        Core::Handle handle;
    };

    template <class T>
    struct Reference
    {
        Core::Handle handle;

        constexpr operator UntypedReference() const
        {
            return {handle};
        }
    };
}
