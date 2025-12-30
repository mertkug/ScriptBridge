#include "OutfitHelper.h"

#include <Globals.h>
#include <Logging.h>
#include <algorithm>
#include <cctype>

bool OutfitHelper::IsAvailable() {
    return Globals::ContentKitManager != nullptr;
}

bool OutfitHelper::FindByRepositoryId(
    const std::string& outfitId,
    ZRepositoryID& outRepoId,
    TEntityRef<ZGlobalOutfitKit>& outOutfitKit
) {
    if (!IsAvailable()) {
        Logger::Error("[OutfitHelper] ContentKitManager not available");
        return false;
    }

    ZRepositoryID targetId(ZString::AllocateFromCStr(outfitId.c_str()));
    
    auto it = Globals::ContentKitManager->m_repositoryGlobalOutfitKits.find(targetId);
    if (it == Globals::ContentKitManager->m_repositoryGlobalOutfitKits.end()) {
        Logger::Warn("[OutfitHelper] Outfit ID '{}' not found", outfitId);
        return false;
    }

    if (!it->second.m_pInterfaceRef) {
        Logger::Warn("[OutfitHelper] Outfit ID '{}' has null interface", outfitId);
        return false;
    }

    outRepoId = it->first;
    outOutfitKit = it->second;
    return true;
}

bool OutfitHelper::FindByName(
    const std::string& outfitName,
    ZRepositoryID& outRepoId,
    TEntityRef<ZGlobalOutfitKit>& outOutfitKit
) {
    if (!IsAvailable()) {
        Logger::Error("[OutfitHelper] ContentKitManager not available");
        return false;
    }

    auto& repo = Globals::ContentKitManager->m_repositoryGlobalOutfitKits;

    std::string searchLower = outfitName;
    std::transform(searchLower.begin(), searchLower.end(), searchLower.begin(),
        [](unsigned char c) { return std::tolower(c); });

    for (const auto& pair : repo) {
        if (!pair.second.m_pInterfaceRef) continue;

        std::string commonName = pair.second.m_pInterfaceRef->m_sCommonName.c_str();
        std::string nameLower = commonName;
        std::transform(nameLower.begin(), nameLower.end(), nameLower.begin(),
            [](unsigned char c) { return std::tolower(c); });

        if (nameLower == searchLower || nameLower.find(searchLower) != std::string::npos) {
            outRepoId = pair.first;
            outOutfitKit = pair.second;
            Logger::Debug("[OutfitHelper] Found outfit '{}' for search '{}'", commonName, outfitName);
            return true;
        }
    }

    Logger::Warn("[OutfitHelper] Outfit name '{}' not found", outfitName);
    return false;
}

std::vector<OutfitHelper::OutfitInfo> OutfitHelper::GetAllOutfits() {
    std::vector<OutfitInfo> outfits;

    if (!IsAvailable()) return outfits;

    auto& repo = Globals::ContentKitManager->m_repositoryGlobalOutfitKits;

    for (const auto& pair : repo) {
        if (!pair.second.m_pInterfaceRef) continue;

        OutfitInfo info;
        info.name = pair.second.m_pInterfaceRef->m_sCommonName.c_str();
        info.id = pair.first.ToString();
        outfits.push_back(info);
    }

    return outfits;
}
