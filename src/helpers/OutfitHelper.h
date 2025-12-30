#pragma once

#include <Glacier/ZMath.h>
#include <Glacier/ZPrimitives.h>
#include <Glacier/ZEntity.h>
#include <Glacier/ZActor.h>
#include <Glacier/ZOutfit.h>
#include <Glacier/ZContentKitManager.h>
#include <string>
#include <vector>
#include <optional>

class OutfitHelper {
public:
    struct OutfitInfo {
        std::string name;
        std::string id;
    };

    static bool FindByRepositoryId(
        const std::string& outfitId,
        ZRepositoryID& outRepoId,
        TEntityRef<ZGlobalOutfitKit>& outOutfitKit
    );

    static bool FindByName(
        const std::string& outfitName,
        ZRepositoryID& outRepoId,
        TEntityRef<ZGlobalOutfitKit>& outOutfitKit
    );

    static std::vector<OutfitInfo> GetAllOutfits();
    static bool IsAvailable();

private:
    OutfitHelper() = delete;
};
