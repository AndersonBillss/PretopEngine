#pragma once

namespace Pretop::Asset
{
    enum class AssetResult
    {
        Success,
        InvalidReference,
        WrongType,
        NotReady,
        Failed,
    };
}