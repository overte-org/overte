//
//  ScriptPermissions.cpp
//  libraries/script-engine/src/ScriptPermissions.cpp
//
//  Created by dr Karol Suprynowicz on 2024/03/24.
//  Copyright 2024 Overte e.V.
//
//  Distributed under the Apache License, Version 2.0.
//  See the accompanying file LICENSE or http://www.apache.org/licenses/LICENSE-2.0.html
//

#include "ScriptPermissions.h"

#include <array>
#include <QJsonArray>

#include "ScriptEngine.h"
#include "ScriptManager.h"
#include "Scriptable.h"

static const bool PERMISSIONS_DEBUG_ENABLED = false;


bool ScriptPermissions::isCurrentScriptAllowed(const ScriptPermissions::Permission& permission) {

    // Check if the permission checking is active
    Setting::Handle<bool> isCheckingEnabled(QString::fromUtf8(permission.getEnabledSetting().data(), permission.getEnabledSetting().size()), permission.getDefaultAllowed());
    if (!isCheckingEnabled.get()) {
        return true;
    }
    // Get the script manager:
    auto engine = Scriptable::engine();
    if (!engine) {
        // When this happens it means that function was called from QML or C++ and should always be allowed
        if (PERMISSIONS_DEBUG_ENABLED) {
            qDebug() << "ScriptPermissions::isCurrentScriptAllowed called outside script engine for permission: "
                     << permission;
        }
        return true;
    }
    auto manager = engine->manager();
    if (!manager) {
        qDebug() << "ScriptPermissions::isCurrentScriptAllowed called from script engine with no script manager for permission: " << permission;
        return false;
    }
    std::vector<QString> urlsToCheck;
    QString scriptURL = manager->getAbsoluteFilename();

    // If this is an entity script manager, we need to find the file name of the current script instead
    if (!scriptURL.startsWith("about:Entities")) {
        urlsToCheck.push_back(scriptURL);
    }

    auto currentURL = Scriptable::context()->currentFileName();
    if (!currentURL.isEmpty() && currentURL != scriptURL) {
        urlsToCheck.push_back(currentURL);
    }

    if (PERMISSIONS_DEBUG_ENABLED) {
        qDebug() << "ScriptPermissions::isCurrentScriptAllowed: filename: " << scriptURL;
    }
    auto parentContext = Scriptable::context()->parentContext();
    while (parentContext) {
        QString parentFilename = parentContext->currentFileName();
        if (!parentFilename.isEmpty()) {
            urlsToCheck.push_back(parentContext->currentFileName());
            if (PERMISSIONS_DEBUG_ENABLED) {
                qDebug() << "ScriptPermissions::isCurrentScriptAllowed: parent filename: " << parentContext->currentFileName();
            }
        }
        parentContext = parentContext->parentContext();
    }

    // Check if the script is allowed:
    QList<QString> safeURLPrefixes = { "file:///", "qrc:/", NetworkingConstants::OVERTE_COMMUNITY_APPLICATIONS,
                                       NetworkingConstants::OVERTE_TUTORIAL_SCRIPTS, "about:console"};
    Setting::Handle<QString> allowedURLsSetting(QString::fromUtf8(permission.getAllowedOnUrlsSetting().data(), permission.getAllowedOnUrlsSetting().size()));
    QList<QString> allowedURLs = allowedURLsSetting.get().split("\n");

    for (auto entry : allowedURLs) {
        safeURLPrefixes.push_back(entry);
    }

    for (auto urlToCheck : urlsToCheck) {
        bool urlIsAllowed = false;
        for (const auto& str : safeURLPrefixes) {
            if (!str.isEmpty() && urlToCheck.startsWith(str)) {
                urlIsAllowed = true;
                if (PERMISSIONS_DEBUG_ENABLED) {
                    qDebug() << "ScriptPermissions::isCurrentScriptAllowed: " << permission
                             << " for script " << urlToCheck << " accepted with rule: " << str;
                }
            }
        }

        if (!urlIsAllowed) {
            if (PERMISSIONS_DEBUG_ENABLED) {
                qDebug() << "ScriptPermissions::isCurrentScriptAllowed: " << permission
                         << " for script " << urlToCheck << " rejected.";
            }
            return false;
        }
    }

    return true;
}
