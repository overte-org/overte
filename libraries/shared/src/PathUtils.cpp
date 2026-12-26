//
//  PathUtils.cpp
//  libraries/shared/src
//
//  Created by Brad Hefta-Gaub on 12/15/14.
//  Copyright 2014 High Fidelity, Inc.
//
//  Distributed under the Apache License, Version 2.0.
//  See the accompanying file LICENSE or http://www.apache.org/licenses/LICENSE-2.0.html
//

#include "PathUtils.h"

#include <mutex> // std::once

#include <QtCore/QCoreApplication>
#include <QtCore/QDateTime>
#include <QtCore/QDir>
#include <QtCore/QDirIterator>
#include <QtCore/QFileInfo>
#include <QtCore/QProcessEnvironment>
#include <QtCore/QRegularExpression>
#include <QtCore/QStandardPaths>
#include <QtCore/QString>
#include <QtCore/QUrl>
#include <QtCore/QVector>

#if defined(Q_OS_OSX)
#include <mach-o/dyld.h>
#endif

#ifdef Q_OS_LINUX
#include <unistd.h>
#include <sys/types.h>
#endif

#include "shared/GlobalAppProperties.h"
#include "SharedUtil.h"

Q_LOGGING_CATEGORY(pathutils_log, "pathutils")

// These are the default, system paths.
//
// The default values are only defined on Linux. On Windows and OSX the correct
// procedure is to calculate the paths relative to where the binary is located.
#ifdef Q_OS_LINUX
#  ifndef OVERTE_DEFAULT_RESOURCES_PATH
#    define OVERTE_DEFAULT_RESOURCES_PATH "/usr/share/overte/resources"
#  endif
#  ifndef OVERTE_DEFAULT_CONFIG_PATH
#    define OVERTE_DEFAULT_CONFIG_PATH "/etc/overte"
#  endif
#  ifndef OVERTE_DEFAULT_APPDATA_PATH
#    define OVERTE_DEFAULT_APPDATA_PATH "/var/lib/overte"
#  endif
#  ifndef OVERTE_DEFAULT_LOCAL_APPDATA_PATH
#    define OVERTE_DEFAULT_LOCAL_APPDATA_PATH "/var/lib/overte"
#  endif
#  ifndef OVERTE_DEFAULT_PLUGINS_PATH
#    define OVERTE_DEFAULT_PLUGINS_PATH "/usr/lib/overte/plugins"
#  endif
#endif


QString PathUtils::_server_resources_path{""};
QString PathUtils::_static_resources_path{""};
QString PathUtils::_config_path{""};
QString PathUtils::_appdata_path{""};
QString PathUtils::_local_appdata_path{""};
QString PathUtils::_plugins_path{""};
QString PathUtils::_instance_name{"main"};
QString PathUtils::_default_scripts_path{""};

bool PathUtils::_initialized{false};
std::mutex PathUtils::_lock{};



// Format: AppName-PID-Timestamp
// Example: ...
QString TEMP_DIR_FORMAT { "%1-%2-%3" };

#if !defined(Q_OS_ANDROID) && defined(DEV_BUILD)
static bool USE_SOURCE_TREE_RESOURCES() {
    static bool result = false;
    static std::once_flag once;
    std::call_once(once, [&] {
        const QString USE_SOURCE_TREE_RESOURCES_FLAG("HIFI_USE_SOURCE_TREE_RESOURCES");
        result = QProcessEnvironment::systemEnvironment().contains(USE_SOURCE_TREE_RESOURCES_FLAG);
    });
    return result;
}
#endif

/**
 * @brief Whether the user we're running under is a system user
 *
 * This only applies on Linux systems. When running under a system account (uid < 1000),
 * we're assuming the server is installed server-wide as a package. In that case we'll be
 * looking for files in system paths like /usr/share/overte.
 *
 * When running as a normal user account we look for data relative to the binary's location,
 * and storing data in user-local directories like ~/.local/share.
 *
 * @return true If it's a system user
 * @return false Non-system user on Linux, or not a Linux system.
 */
static bool isSystemUser() {
    if ( qgetenv("OVERTE_FORCE_SYSTEM_PATHS").length() > 0 ) {
        // This is here to make debugging easier -- not intended as an useful setting for end-users.
        qWarning() << "Forced usage of system paths through OVERTE_FORCE_SYSTEM_PATHS";
        return true;
    }

#ifdef Q_OS_LINUX
    // There doesn't appear to be an API to easily fetch SYS_UID_MAX from /etc/login.defs other than
    // actually parsing it.
    //
    // systemd appears to have resulted in things having standardized on 1000 being the minimum UID
    // that can be given to a normal user account. This applies both on Red Hat and Debian based
    // distros. So it seems we can avoid doing any parsing and just make this assumption here.

    return getuid() < 1000;
#else
    return false;
#endif
}

/**
 * @brief Whether our program is installed system-wide
 *
 * This only applies on Linux system. When running from a system location (/usr/bin or /usr/sbin),
 * we're assuming the program is installing system-wide as a package. We'll be looking for static files
 * in system paths like /usr/share/overte.
 *
 * @return true If system install
 * @return false Non-system install on Linux, or not Linux
 */
static bool isSystemInstall() {
    if ( qgetenv("OVERTE_FORCE_SYSTEM_INSTALL").length() > 0 ) {
        // This is here to make debugging easier -- not intended as an useful setting for end-users.
        qWarning() << "Forced usage of system install mode through OVERTE_FORCE_SYSTEM_INSTALL";
        return true;
    }
#ifdef Q_OS_LINUX
    QString app_dir = QCoreApplication::applicationDirPath();
    return app_dir.startsWith("/usr/bin") || app_dir.startsWith("/usr/sbin");
#else
    return false;
#endif
}

const QString& PathUtils::getRccPath() {
    static QString rccLocation;
    static std::once_flag once;
    std::call_once(once, [&] {
        rccLocation = PathUtils::makePath(QStringList{_static_resources_path, "resources.rcc"}, false);
    });
    return rccLocation;
}

#ifdef DEV_BUILD
const QString& PathUtils::projectRootPath() {
    static QString sourceFolder;
    static std::once_flag once;
    std::call_once(once, [&] {
        QDir thisDir = QFileInfo(__FILE__).absoluteDir();
        sourceFolder = QDir::cleanPath(thisDir.absoluteFilePath("../../../"));
    });
    return sourceFolder;
}
#endif

const QString& PathUtils::resourcesPath() {
    static QString staticResourcePath{ ":/" };
    static std::once_flag once;
    std::call_once(once, [&]{
#if !defined(Q_OS_ANDROID) && defined(DEV_BUILD)
        if (USE_SOURCE_TREE_RESOURCES()) {
            // For dev builds, optionally load content from the Git source tree
            staticResourcePath = projectRootPath() + "/interface/resources/";
        }
#endif
    });
    return staticResourcePath;
}

const QString& PathUtils::resourcesUrl() {
    static QString staticResourcePath{ "qrc:///" };
    static std::once_flag once;
    std::call_once(once, [&]{
#if !defined(Q_OS_ANDROID) && defined(DEV_BUILD)
        if (USE_SOURCE_TREE_RESOURCES()) {
            // For dev builds, optionally load content from the Git source tree
            staticResourcePath = QUrl::fromLocalFile(projectRootPath() + "/interface/resources/").toString();
        }
#endif
    });
    return staticResourcePath;
}


QUrl PathUtils::resourcesUrl(const QString& relativeUrl) {
    return QUrl(resourcesUrl() + relativeUrl);
}

QUrl PathUtils::expandToLocalDataAbsolutePath(const QUrl& fileUrl) {
    QString path = fileUrl.path();

    if (path.startsWith("/~/")) {
        // this results in a qrc:// url...
        // return resourcesUrl(path.mid(3));

#ifdef Q_OS_MAC
        static const QString staticResourcePath = QCoreApplication::applicationDirPath() + "/../Resources/";
#elif defined (ANDROID)
        static const QString staticResourcePath =
            QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + "/resources/";
#else
        static const QString staticResourcePath = QCoreApplication::applicationDirPath() + "/resources/";
#endif
        path.replace(0, 3, staticResourcePath);
        QUrl expandedURL = QUrl::fromLocalFile(path);
        return expandedURL;
    }

    return fileUrl;
}

const QString& PathUtils::qmlBaseUrl() {
    static const QString staticResourcePath = resourcesUrl() + "qml/";
    return staticResourcePath;
}

QUrl PathUtils::qmlUrl(const QString& relativeUrl) {
    return QUrl(qmlBaseUrl() + relativeUrl);
}

QString PathUtils::getAppDataPath() {
    std::lock_guard<std::mutex> guard(_lock);
    return _appdata_path + "/" + _instance_name + "/";
    //return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/";
}

QString PathUtils::getAppLocalDataPath() {
    QString overriddenPath = qApp->property(hifi::properties::APP_LOCAL_DATA_PATH).toString();
    // return overridden path if set
    if (!overriddenPath.isEmpty()) {
        return overriddenPath;
    }

    // otherwise return standard path
#ifdef Q_OS_ANDROID
    return QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + "/";
#else
    return QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/";
#endif
}

QString PathUtils::getAppDataFilePath(const QString& filename) {
    return QDir(getAppDataPath()).absoluteFilePath(filename);
}

QString PathUtils::getAppLocalDataFilePath(const QString& filename) {
    return QDir(getAppLocalDataPath()).absoluteFilePath(filename);
}

QString PathUtils::generateTemporaryDir() {
    QDir rootTempDir = QDir::tempPath();
    QString appName = qApp->applicationName();
    for (auto i = 0; i < 64; ++i) {
        auto now = std::chrono::system_clock::now().time_since_epoch().count();
        auto dirName = TEMP_DIR_FORMAT.arg(appName).arg(qApp->applicationPid()).arg(now);
        QDir tempDir = rootTempDir.filePath(dirName);
        if (tempDir.mkpath(".")) {
            return tempDir.absolutePath();
        }
    }
    return "";
}

bool PathUtils::deleteMyTemporaryDir(QString dirName) {
    QDir rootTempDir = QDir::tempPath();

    QString appName = qApp->applicationName();
    QRegularExpression re { "^" + QRegularExpression::escape(appName) + "\\-(?<pid>\\d+)\\-(?<timestamp>\\d+)$" };

    auto match = re.match(dirName);
    auto pid = match.capturedRef("pid").toLongLong();

    if (match.hasMatch() && rootTempDir.exists(dirName) && pid == qApp->applicationPid()) {
        auto absoluteDirPath = QDir(rootTempDir.absoluteFilePath(dirName));

        bool success = absoluteDirPath.removeRecursively();
        if (success) {
            qDebug() << "  Removing temporary directory: " << absoluteDirPath.absolutePath();
        } else {
            qDebug() << "  Failed to remove temporary directory: " << absoluteDirPath.absolutePath();
        }
        return success;
    }

    return false;
}

// Delete all temporary directories for an application
int PathUtils::removeTemporaryApplicationDirs(QString appName) {
    if (appName.isNull()) {
        appName = qApp->applicationName();
    }

    auto dirName = TEMP_DIR_FORMAT.arg(appName).arg("*").arg("*");

    QDir rootTempDir = QDir::tempPath();
    auto dirs = rootTempDir.entryInfoList({ dirName }, QDir::Dirs);
    int removed = 0;
    for (auto& dir : dirs) {
        auto dirName = dir.fileName();
        auto absoluteDirPath = QDir(dir.absoluteFilePath());
        QRegularExpression re { "^" + QRegularExpression::escape(appName) + "\\-(?<pid>\\d+)\\-(?<timestamp>\\d+)$" };

        auto match = re.match(dirName);
        if (match.hasMatch()) {
            auto pid = match.capturedRef("pid").toLongLong();
            auto timestamp = match.capturedRef("timestamp");
            if (!processIsRunning(pid)) {
                qDebug() << "  Removing old temporary directory: " << dir.absoluteFilePath();
                absoluteDirPath.removeRecursively();
                removed++;
            } else {
                qDebug() << "  Not removing (process is running): " << dir.absoluteFilePath();
            }
        }
    }

    return removed;
}

QString fileNameWithoutExtension(const QString& fileName, const QVector<QString> possibleExtensions) {
    QString fileNameLowered = fileName.toLower();
    foreach (const QString possibleExtension, possibleExtensions) {
        if (fileNameLowered.endsWith(possibleExtension.toLower())) {
            return fileName.left(fileName.count() - possibleExtension.count() - 1);
        }
    }
    return fileName;
}

QString findMostRecentFileExtension(const QString& originalFileName, QVector<QString> possibleExtensions) {
    QString sansExt = fileNameWithoutExtension(originalFileName, possibleExtensions);
    QString newestFileName = originalFileName;
    QDateTime newestTime = QDateTime::fromMSecsSinceEpoch(0);
    foreach (QString possibleExtension, possibleExtensions) {
        QString fileName = sansExt + "." + possibleExtension;
        QFileInfo fileInfo(fileName);
        if (fileInfo.exists() && fileInfo.lastModified() > newestTime) {
            newestFileName = fileName;
            newestTime = fileInfo.lastModified();
        }
    }
    return newestFileName;
}

QUrl PathUtils::defaultScriptsLocation(const QString& newDefaultPath) {
    // turn the string into a legit QUrl
    return QUrl::fromLocalFile(_default_scripts_path);
}

QString PathUtils::stripFilename(const QUrl& url) {
    // Guard against meaningless query and fragment parts.
    // Do NOT use PreferLocalFile as its behavior is unpredictable (e.g., on defaultScriptsLocation())
    return url.toString(QUrl::RemoveFilename | QUrl::RemoveQuery | QUrl::RemoveFragment);
}

Qt::CaseSensitivity PathUtils::getFSCaseSensitivity() {
    static Qt::CaseSensitivity sensitivity { Qt::CaseSensitive };
    static std::once_flag once;
    std::call_once(once, [&] {
            QString path = defaultScriptsLocation().toLocalFile();
            QFileInfo upperFI(path.toUpper());
            QFileInfo lowerFI(path.toLower());
            sensitivity = (upperFI == lowerFI) ? Qt::CaseInsensitive : Qt::CaseSensitive;
        });
    return sensitivity;
}

bool PathUtils::isDescendantOf(const QUrl& childURL, const QUrl& parentURL) {
    QString child = stripFilename(childURL);
    QString parent = stripFilename(parentURL);
    return child.startsWith(parent, PathUtils::getFSCaseSensitivity());
}


QString PathUtils::getInstanceName() {
    std::lock_guard<std::mutex> guard(_lock);
    return _instance_name;
}

QString PathUtils::getDataPath() {
    std::lock_guard<std::mutex> guard(_lock);
    QDir data_dir(QStandardPaths::writableLocation(QStandardPaths::DataLocation));
    data_dir.mkdir(_instance_name);
    qInfo() << "Returning: " << data_dir.absoluteFilePath(_instance_name) + "/";
    return data_dir.absoluteFilePath(_instance_name) + "/";
}

QString PathUtils::getServerDataPath() {
    std::lock_guard<std::mutex> guard(_lock);
    return _appdata_path + "/" + _instance_name;
}

QString PathUtils::getServerDataFilePath(const QString& filename) {
    std::lock_guard<std::mutex> guard(_lock);
    return QDir(_appdata_path + "/" + _instance_name).absoluteFilePath(filename);
}

QString PathUtils::getSettingsDescriptionPath() {
    std::lock_guard<std::mutex> guard(_lock);
    return _server_resources_path + "/describe-settings.json";
}

QString PathUtils::getAccountFileDirPath() {
#if defined(Q_OS_ANDROID)
    return QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + "/../files";
#else
    std::lock_guard<std::mutex> guard(_lock);
    return _appdata_path + "/" + _instance_name;
#endif
}

QString PathUtils::getConfigFilePath(const QString &filename) {
    std::lock_guard<std::mutex> guard(_lock);

    QDir configDir(_config_path);
    if (!configDir.exists()) {
        if (configDir.mkpath(".")) {
            qCInfo(pathutils_log) << "Created config directory:" << configDir.absolutePath();
        } else {
            qCCritical(pathutils_log) << "Failed to create config directory:" << configDir.absolutePath();
        }
    }

    return configDir.absoluteFilePath(filename);
}

QString PathUtils::getServerContentPath(const QString &dir_name) {
    std::lock_guard<std::mutex> guard(_lock);
    return _server_resources_path + "/" + dir_name + "/";
}

QString PathUtils::getPluginsPath() {
    std::lock_guard<std::mutex> guard(_lock);
    return _plugins_path + "/";
}

QString PathUtils::makePath(const QStringList &paths, bool create) {
    QString concatenated;

    for(const QString &path : paths) {
        if (!path.isEmpty()) {
            concatenated.append(QDir::separator());
        }

        concatenated.append(path);
    }

    concatenated = QDir::cleanPath(concatenated);

    if (create) {
        if (!QDir(concatenated).exists()) {
            QDir(concatenated).mkpath(".");
        }
    }

    return concatenated;
}


void PathUtils::uninitialize() {
    _initialized = false;
}

bool PathUtils::initialize(FilesystemLayout type, DataStorage ds, const QString &instance) {
    /*********************************************************************
     * Checks
     *********************************************************************/

    if (_initialized) {
        return true;
    }

    // We need the QApplication to be instantiated and have the name and directory set.
    // Abort in debug mode if this isn't done.
    Q_ASSERT_X(QCoreApplication::instance() != nullptr, Q_FUNC_INFO, "QApplication must be created before calling this function");

    if (QCoreApplication::applicationName().isEmpty()) {
        qCCritical(pathutils_log) << "Please set QCoreApplication::applicationName and related fields first!";
        return false;
    }

    if (QCoreApplication::applicationDirPath().isEmpty()) {
        qCCritical(pathutils_log) << "Please ensure a QApplication object exists first!";
        return false;
    }

    /*********************************************************************
     * Auto-detection
     *********************************************************************/

    qCDebug(pathutils_log) << "Initializing, type" << type << "; storage" << ds << "; instance" << instance;

    _instance_name = instance;

    QDir build_base_dir;
    QDir fhs_base_dir;


    if (type == FilesystemLayout::Auto) {
        qCInfo(pathutils_log) << "Detecting filesystem layout";

        QDir appdir(QCoreApplication::applicationDirPath());
        QString lastDirName = appdir.dirName();

        qCDebug(pathutils_log) << "Application binary directory: " << appdir << "; dirname" << appdir.dirName();

        if (lastDirName == "bin") {
            // In FHS, the bin directory is always 'bin', and there aren't any in the build tree
            fhs_base_dir = appdir;
            fhs_base_dir.cdUp();
            qCDebug(pathutils_log) << "Detected FHS layout, we're in a 'bin' directory. Root at" << fhs_base_dir;

            type = FilesystemLayout::FHS;
        } else {
            // In the build tree, things may or not be present depending on what got built, but the
            // 'libraries' directory should always be there.
            qCDebug(pathutils_log) << "We should be in a build directory, trying to locate the root. Descending, looking for 'libraries' directory.";

            QDir build_base_dir = appdir;
            while(!build_base_dir.isRoot()) {
                QFileInfo libraries_info(build_base_dir, "libraries");
                if (libraries_info.exists() && libraries_info.isDir()) {
                    qCDebug(pathutils_log) << "Found base build directory:" << build_base_dir;
                    break;
                }

                build_base_dir.cdUp();
            }

            if (build_base_dir.isRoot()) {
                qCCritical(pathutils_log) << "Descended down to filesystem root, but still failed to find base build directory";
                return false;
            }

            type = FilesystemLayout::BuildDir;
        }
    }

    if (ds == DataStorage::Auto) {
        if ( type == FilesystemLayout::FHS && isSystemUser() ) {
            qCDebug(pathutils_log) << "We're in a FHS layout, running as a system user. Using system settings paths";
            ds = DataStorage::System;
        } else {
            qCDebug(pathutils_log) << "Using home paths for settings storage";
            ds = DataStorage::Home;
        }

        if ( QFile::exists(QCoreApplication::applicationDirPath() + "/portable.txt") ) {
            qCDebug(pathutils_log) << "Using portable data storage";
            ds = DataStorage::Portable;
        }
    }


    /*********************************************************************
     * Path setting
     *********************************************************************/


    QDir resources_dir = fhs_base_dir;
    QDir scripts_dir = fhs_base_dir;
    QDir lib_dir = fhs_base_dir;
    QDir plugins_dir = fhs_base_dir;


    switch(type) {
        case FilesystemLayout::Auto:
            qCCritical(pathutils_log) << "Failed to detect filesystem layout";
            return false;
        case FilesystemLayout::FHS:
            resources_dir.cd("usr");
            resources_dir.cd("share");
            resources_dir.cd("overte");
            resources_dir.cd(QCoreApplication::applicationName().toLower());

            _static_resources_path = resources_dir.canonicalPath();

            scripts_dir = resources_dir;
            scripts_dir.cd("scripts");

            qCDebug(pathutils_log) << "Resources: " << _static_resources_path;

            _default_scripts_path = scripts_dir.canonicalPath();

            if (!lib_dir.cd("lib64")) {
                if (!lib_dir.cd("lib")) {
                    qCCritical(pathutils_log) << "Can't find library directory under" << lib_dir;
                }
            }

            if (!lib_dir.cd("overte")) {
                qCCritical(pathutils_log) << "Can't find 'overte' library directory under" << lib_dir;
            }

            qCDebug(pathutils_log) << "Library dir:" << lib_dir;

            plugins_dir = lib_dir;

            if (!plugins_dir.cd("plugins")) {
                qCCritical(pathutils_log) << "Can't find 'plugins' directory under" << plugins_dir;
            }


            break;
        case FilesystemLayout::BuildDir:

            /* fall-through */
        case FilesystemLayout::BuildDirSourceResources:
            resources_dir = QDir(QCoreApplication::applicationDirPath());
            _static_resources_path = resources_dir.canonicalPath();

            scripts_dir = resources_dir;
            scripts_dir.cd("scripts");
            _default_scripts_path = scripts_dir.canonicalPath();

            plugins_dir = resources_dir;
            if (!plugins_dir.cd("plugins")) {
                qCCritical(pathutils_log) << "Can't find 'plugins' directory under" << plugins_dir;
            }

            break;
    }

    switch (ds) {
        case DataStorage::Auto:
            qCCritical(pathutils_log) << "Failed to detect data storage layout";
            return false;
            break;
        case DataStorage::System:
            break;
        case DataStorage::Home:
            _config_path = QDir::cleanPath(QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) + QDir::separator()
                         + QCoreApplication::organizationName() + QDir::separator()
                         + QCoreApplication::applicationName() + QDir::separator()
                         + _instance_name);
            break;
        case DataStorage::Portable:
            // Unix layout, relative to the application directory
            _config_path = QDir::cleanPath(QCoreApplication::applicationDirPath() + "/../etc");
            break;
    }


    QString envVal;

    _server_resources_path = qgetenv("OVERTE_SERVER_RESOURCES_PATH");
    if ( _server_resources_path.isEmpty() ) {
        if (isSystemInstall() || isSystemUser()) {
            _server_resources_path = OVERTE_DEFAULT_RESOURCES_PATH;
        } else {
            _server_resources_path = QCoreApplication::applicationDirPath() + "/resources";
        }
    }

    envVal = qgetenv("OVERTE_CONFIG_PATH");
    if ( !envVal.isEmpty() ) {
        qCDebug(pathutils_log) << "Config path overriden by OVERTE_CONFIG_PATH:" << envVal;
        _config_path = envVal;
    }



    _appdata_path = qgetenv("OVERTE_APPDATA_PATH");
    if ( _appdata_path.isEmpty()) {
        if (isSystemUser()) {
            _appdata_path = OVERTE_DEFAULT_APPDATA_PATH;
        } else {
            _appdata_path =  QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        }
    }

    _local_appdata_path = qgetenv("OVERTE_LOCAL_APPDATA_PATH");
    if ( _local_appdata_path.isEmpty()) {
        if (isSystemUser()) {
            _local_appdata_path = OVERTE_DEFAULT_APPDATA_PATH;
        } else {
            _local_appdata_path =  QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
        }
    }

    //_plugins_path = findFirstDir({qgetenv("OVERTE_PLUGINS_PATH");
    if ( _plugins_path.isEmpty()) {
        if (isSystemInstall()) {
            _plugins_path = OVERTE_DEFAULT_PLUGINS_PATH;
        } else {
#if defined(Q_OS_ANDROID)
            _plugins_path = QCoreApplication::applicationDirPath() + "/";
#elif defined(Q_OS_MAC)
            _plugins_path = QCoreApplication::applicationDirPath() + "/../PlugIns/";
#else
            _plugins_path = QCoreApplication::applicationDirPath() + "/plugins/";
#endif
        }
    }


    _plugins_path = plugins_dir.canonicalPath();

    qInfo() << "Path system initialized:";
    qInfo() << "\tRunning as system user      :" << isSystemUser();
    qInfo() << "\tRunning from system location:" << isSystemInstall();
    qInfo() << "\tOrganization name           :" << QCoreApplication::organizationName();
    qInfo() << "\tOrganization domain         :" << QCoreApplication::organizationDomain();
    qInfo() << "\tApplication name            :" << QCoreApplication::applicationName();

    qInfo() << "Initialized paths:";
    qInfo() << "\tResource base path          :" << _static_resources_path;
    qInfo() << "\tRCC path                    :" << getRccPath();
    qInfo() << "\tResources path              :" << resourcesPath();

    qInfo() << "\tConfig base path            :" << _config_path;
    qInfo() << "\tApp data path               :" << getAppDataPath();
    qInfo() << "\tApp local data path         :" << getAppLocalDataPath();
    qInfo() << "\tDefault scripts path        :" << defaultScriptsLocation();

    qInfo() << "\tData base path              :" << _appdata_path;
    qInfo() << "\tLocal data base path        :" << _local_appdata_path;
    qInfo() << "\tPlugins path                :" << getPluginsPath();

    qInfo() << "Initialized URLs:";
    qInfo() << "\tResources URL               :" << resourcesUrl();
    qInfo() << "\tQML base URL                :" << qmlBaseUrl();

    _initialized = true;

    return true;
}

QString PathUtils::findFirstDir(const QStringList &paths, const QString &description) {
    for(const auto &path : paths ) {
        QFileInfo fi(path);
        if ( fi.exists() && fi.isDir() ) {
            qInfo() << "Found directory for" << description << ":" << fi.absoluteFilePath();
            return fi.absoluteFilePath() + QDir::separator();
        }
    }

    qCritical() << "Failed to find directory for " << description << "; looked in" << paths;
    return "";
}

QString findFirstDir(const QString &base, const QStringList &subpaths, const QString &description) {
    QDir basedir{base};


    if (!basedir.exists()) {
        qCritical() << "Failed to find directory for " << description << "; base dir " << base << " doesn't exist";
        return "";
    }


    for(const auto &path : subpaths ) {
        QDir d = basedir;
        if ( d.cd(path) ) {
            qInfo() << "Found directory for" << description << ":" << d.canonicalPath();
            return d.canonicalPath() + QDir::separator();
        }
    }

    qCritical() << "Failed to find directory for " << description << "; looked in base" << base << "; subpaths" << subpaths;
    return "";
}
