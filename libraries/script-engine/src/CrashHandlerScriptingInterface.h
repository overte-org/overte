
#include <QObject>
#include "crash-handler/CrashHandler.h"
#include "ScriptPermissions.h"

#ifndef overte_CrashHandlerScriptingInterface_h
#define overte_CrashHandlerScriptingInterface_h

/*@jsdoc
 * <p>The <code>CrashHandler</code> provides access to the Crash Handler's state.</p>
 * @namespace CrashHandler
  */

namespace Permissions {
      inline static constexpr ScriptPermissions::Permission CRASH_HANDLER(
        "CrashHandler",
        "private/scriptPermissionCrashHandlerSafeURLs",
        "private/scriptPermissionCrashHandlerEnable",
        true,
        "Permission to access crash handler"
    );
}

class CrashHandlerScriptingInterface : public QObject {
    Q_OBJECT
    public:

        Q_PROPERTY(QString supportTag READ getSupportTag CONSTANT);
        Q_PROPERTY(QString crashHandlerName READ getCrashHandlerName CONSTANT);
        Q_PROPERTY(bool crashReportingEnabled READ isCrashReportingEnabled NOTIFY crashReportingEnabledChanged);
        Q_PROPERTY(bool logStreamingEnabled READ isLogStreamingEnabled NOTIFY logStreamingEnabledChanged);
        Q_PROPERTY(bool statsStreamingEnabled READ isStatsStreamingEnabled NOTIFY statsStreamingEnabledChanged);



        static CrashHandlerScriptingInterface* getInstance() {
            static CrashHandlerScriptingInterface instance;
            return &instance;
        }



        /*@jsdoc
         * Gets the support tag for the crash handler.
         *
         * The support tag is a randomly generated string that is used to identify crash reports.
         * It is randomly generated on every application start.
         * @function CrashHandler.getSupportTag
         * @returns {string} The support tag.
         */
        QString getSupportTag() {
            if (!ScriptPermissions::isCurrentScriptAllowed(Permissions::CRASH_HANDLER)) {
                return {};
            }

            auto& crashHandler = CrashHandler::getInstance();
            return crashHandler.getSupportTag();
        }

        /*@jsdoc
         * Returns the name of the crash handler implementation.
         * @function CrashHandler.getCrashHandlerName
         * @returns {string} The name of the crash handler implementation.
         */
         QString getCrashHandlerName() {
            if (!ScriptPermissions::isCurrentScriptAllowed(Permissions::CRASH_HANDLER)) {
                return {};
            }
            auto& crashHandler = CrashHandler::getInstance();
            return crashHandler.metaObject()->className();
         }


        /*@jsdoc
         * Whether crash reporting is enabled.
         * @function CrashHandler.isCrashReportingEnabled
         * @returns {boolean} <code>true</code> if crash reporting is enabled, <code>false</code> if it isn't.
         */
        bool isCrashReportingEnabled() {
            if (!ScriptPermissions::isCurrentScriptAllowed(Permissions::CRASH_HANDLER)) {
                return false;
            }
            auto& crashHandler = CrashHandler::getInstance();
            return crashHandler.isEnabled();
        }

        /*@jsdoc
         * Whether log streaming is enabled.
         * @function CrashHandler.isLogStreamingEnabled
         * @returns {boolean} <code>true</code> if log streaming is enabled, <code>false</code> if it isn't.
         */
        bool isLogStreamingEnabled() {
            if (!ScriptPermissions::isCurrentScriptAllowed(Permissions::CRASH_HANDLER)) {
                return false;
            }
            auto& crashHandler = CrashHandler::getInstance();
            return crashHandler.isLogStreamingEnabled();
        }

        /*@jsdoc
         * Whether stats streaming is enabled.
         * @function CrashHandler.isStatsStreamingEnabled
         * @returns {boolean} <code>true</code> if stats streaming is enabled, <code>false</code> if it isn't.
         */
        bool isStatsStreamingEnabled() {
            if (!ScriptPermissions::isCurrentScriptAllowed(Permissions::CRASH_HANDLER)) {
                return false;
            }
            auto& crashHandler = CrashHandler::getInstance();
            return crashHandler.isStatsStreamingEnabled();
        }


        virtual ~CrashHandlerScriptingInterface() = default;

    signals:
        void crashReportingEnabledChanged();
        void logStreamingEnabledChanged();
        void statsStreamingEnabledChanged();
    private:

        CrashHandlerScriptingInterface(QObject* parent = nullptr) : QObject(parent) {
            auto& crashHandler = CrashHandler::getInstance();
            connect(&crashHandler, &CrashHandler::enabledChanged, this, &CrashHandlerScriptingInterface::crashReportingEnabledChanged);
            connect(&crashHandler, &CrashHandler::logStreamingChanged, this, &CrashHandlerScriptingInterface::logStreamingEnabledChanged);
            connect(&crashHandler, &CrashHandler::statsStreamingChanged, this, &CrashHandlerScriptingInterface::statsStreamingEnabledChanged);
        }



};

#endif
