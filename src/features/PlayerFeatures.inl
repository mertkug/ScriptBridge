#pragma once

template <bool ZHM5CrippleBox::*Member>
bool PlayerFeatures::ToggleCrippleBoxFeature(
    const CrippleBoxFeature feature,
    const bool disabled,
    const char* logName
) {
    auto& helper = CrippleBoxHelper::Get();

    if (disabled) {
        helper.EnableFeature(feature);

        const bool success = helper.ApplyProperty([](ZHM5CrippleBox* box) {
            box->*Member = false;
        });

        if (success) {
            Logger::Info("[PlayerFeatures] {}: DISABLED", logName);
        }
        return success;
    }

    helper.DisableFeature(feature);

    if (helper.HasActiveFeatures()) {
        helper.ApplyProperty([](ZHM5CrippleBox* box) {
            box->*Member = true;
        });
    } else {
        helper.TryDestroyEntity();
    }

    Logger::Info("[PlayerFeatures] {}: ENABLED", logName);
    return true;
}
