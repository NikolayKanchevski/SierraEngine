//
// Created by Nikolay Kanchevski on 25.12.24.
//

#include "AssetImporter.h"

namespace SierraEngine
{

    AssetSignature AssetImporter::GetSignature() const
    {
        return { .format = GetFormatSignature(), .type = GetTypeSignature() };
    }

}