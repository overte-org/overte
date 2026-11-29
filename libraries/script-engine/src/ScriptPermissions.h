//
//  ScriptPermissions.h
//  libraries/script-engine/src/ScriptPermissions.h
//
//  Created by dr Karol Suprynowicz on 2024/03/24.
//  Copyright 2024 Overte e.V.
//
//  Distributed under the Apache License, Version 2.0.
//  See the accompanying file LICENSE or http://www.apache.org/licenses/LICENSE-2.0.html
//

#pragma once

#include <vector>
#include <string_view>

#include "SettingHandle.h"
#include "DependencyManager.h"




class ScriptPermissions {
public:


    /**
     * @brief This class represents a script permission.
     *
     * An instance of this class must be declared statically wherever a new permission is needed.
     *
     * Example usage:
     * inline static ScriptPermissions::Permission Permissions::GET_AVATAR_URL(
     *     "GetAvatarUrl",
     *     "private/scriptPermissionGetAvatarURLSafeURLs",
     *     "private/scriptPermissionGetAvatarURLEnable",
     *     true,
     *     "Permission to get user's avatar URL"
     * );
     *
     * Later:
     *
     * if (ScriptPermissions::isCurrentScriptAllowed(Permissions::GET_AVATAR_URL)) {
     *     // The script has the permission
     * } else {
     *     // The script does not have the permission
     * }
     *
     *
     * This avoids the need to have a global table somewhere that can create merge conflicts. New permissions
     * can be decleared in a separate header, the same that implements the functionality it relates to.
     *
     */
    class Permission {
    public:
    constexpr Permission(const std::string_view name,
                const std::string_view allowedOnUrlsSetting,
                const std::string_view enabledSetting,
                bool defaultAllowed,
                const std::string_view description)
        : _name(name),
            _allowedOnUrlsSetting(allowedOnUrlsSetting),
            _enabledSetting(enabledSetting),
            _defaultAllowed(defaultAllowed),
            _description(description) {}

    const std::string_view getName() const { return _name; }

    const std::string_view getAllowedOnUrlsSetting() const { return _allowedOnUrlsSetting; }

    const std::string_view getEnabledSetting() const { return _enabledSetting; }

    bool getDefaultAllowed() const { return _defaultAllowed; }

    const std::string_view& getDescription() const { return _description; }

    private:
        std::string_view _name;
        std::string_view _allowedOnUrlsSetting;
        std::string_view _enabledSetting;
        bool _defaultAllowed;
        std::string_view _description;

    };




    static bool isCurrentScriptAllowed(const Permission &permission);
    //TODO: add a function to request permission through a popup
};

// TODO: add ScriptPermissionsScriptingInterface, where script can check if they have permissions
// and request permissions through a tablet popup.

inline QDebug operator<<(QDebug debug, const ScriptPermissions::Permission &p)
{
    debug << "{ Permission: " << QString::fromUtf8(p.getName().data(), p.getName().size())
          << ", AllowedOnUrlsSetting: " << QString::fromUtf8(p.getAllowedOnUrlsSetting().data(), p.getAllowedOnUrlsSetting().size())
          << ", EnabledSetting: " << QString::fromUtf8(p.getEnabledSetting().data(), p.getEnabledSetting().size())
          << ", DefaultAllowed: " << p.getDefaultAllowed()
          << ", Description: " << QString::fromUtf8(p.getDescription().data(), p.getDescription().size()) << " }";
    return debug;
}


namespace Permissions {
    inline static ScriptPermissions::Permission GET_AVATAR_URL(
        "GetAvatarUrl",
        "private/scriptPermissionGetAvatarURLSafeURLs",
        "private/scriptPermissionGetAvatarURLEnable",
        true,
        "Permission to get user's avatar URL"
    );

    inline static constexpr ScriptPermissions::Permission BOOKMARKS(
        "Bookmarks",
        "private/scriptPermissionBookmarksSafeURLs",
        "private/scriptPermissionBookmarksEnable",
        true,
        "Permission to view user's bookmarked locations"
    );

    inline static constexpr ScriptPermissions::Permission KEYBOARD_EVENTS(
        "KeyboardEvents",
        "private/scriptPermissionKeyboardEventsSafeURLs",
        "private/scriptPermissionKeyboardEventsEnable",
        true,
        "Permission to emit virtual keyboard events"
    );

}
