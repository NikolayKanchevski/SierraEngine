//
// Created by Nikolay Kanchevski on 25.12.24.
//

#include "AssetSerializer.h"

#include "AssetHeader.h"

namespace SierraEngine
{

    AssetSignature AssetSerializer::GetSignature() const noexcept
    {
        return { .format = GetFormatSignature(), .type = GetTypeSignature() };
    }

    /* --- POLLING METHODS --- */

    Sierra::StreamResult AssetSerializer::SerializeHeader(Sierra::Stream& stream) const
    {
        const AssetHeader header
        {
            .signature = GetSignature(),
            .version = GetVersion()
        };

        return stream.WriteAs(header);
    }

}