//
//  Created by Bradley Austin Davis on 2017/11/08
//  Copyright 2013-2017 High Fidelity, Inc.
//
//  Distributed under the Apache License, Version 2.0.
//  See the accompanying file LICENSE or http://www.apache.org/licenses/LICENSE-2.0.html
//


#include "PathUtilsTests.h"

#include <QtTest/QtTest>
#include <PathUtils.h>
#include <QCoreApplication>

QTEST_MAIN(PathUtilsTests)

const QString TEST_ORG_NAME = "OverteTestOrg";
const QString TEST_APP_NAME = "PathUtilsTests";
const QString TEST_ORG_DOMAIN = "overte.org";
const QString TEST_INSTANCE = "testInstance";


void PathUtilsTests::initTestCase() {
    QCoreApplication::setApplicationName(TEST_APP_NAME);
    QCoreApplication::setOrganizationName(TEST_ORG_NAME);
    QCoreApplication::setOrganizationDomain(TEST_ORG_DOMAIN);

    QVERIFY(PathUtils::initialize(PathUtils::FilesystemLayout::Auto, PathUtils::DataStorage::Auto, TEST_INSTANCE));
}

void PathUtilsTests::testPathUtils() {
    QString result = PathUtils::qmlBaseUrl();
    QVERIFY(result.startsWith("qrc:///"));
    QVERIFY(result.endsWith("/"));
}

// Qt RCC resource files
void PathUtilsTests::testRccPaths() {

    QString result = PathUtils::getRccPath();
    QVERIFY(!result.isEmpty());

    QFileInfo fi(result);
    QVERIFY(fi.exists());
    QVERIFY(fi.isFile());
    QVERIFY(fi.size() > 0);

}

// Qt plugins -- loadable at runtime. In this test we have
// nothing to load, but the directory is still created by CMake.
void PathUtilsTests::testPluginsPath() {
    QString result = PathUtils::getPluginsPath();
    QVERIFY(!result.isEmpty());

    QFileInfo fi(result);
    QVERIFY(fi.exists());
    QVERIFY(fi.isDir());
}

void PathUtilsTests::testOrganization() {
    // Config file (~/.config/OverteTestOrg/main/test.cfg)
    QVERIFY(PathUtils::getConfigFilePath("test.cfg").contains(TEST_ORG_NAME));

    QVERIFY(PathUtils::getAppDataPath().contains(TEST_ORG_NAME));

    QVERIFY(PathUtils::getAppLocalDataPath().contains(TEST_ORG_NAME));

}

void PathUtilsTests::testInstance() {
    QVERIFY(PathUtils::getConfigFilePath("test.cfg").contains(TEST_INSTANCE));
}

void PathUtilsTests::testConfigFile() {
    QString result = PathUtils::getConfigFilePath("test.cfg");
    QVERIFY(!result.isEmpty());
    QVERIFY(result.contains(TEST_ORG_NAME));
    QVERIFY(result.contains(TEST_INSTANCE));
    QVERIFY(result.endsWith("test.cfg"));

    QString dirName = QFileInfo(result).path();
    QFileInfo dirInfo(dirName);
    QVERIFY(dirInfo.exists());
    QVERIFY(dirInfo.isDir());
}
