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


void PathUtilsTests::initTestCase() {
    QCoreApplication::setApplicationName(TEST_APP_NAME);
    QCoreApplication::setOrganizationName(TEST_ORG_NAME);
    QCoreApplication::setOrganizationDomain(TEST_ORG_DOMAIN);

    QVERIFY(PathUtils::initialize());
}

void PathUtilsTests::testPathUtils() {
    QString result = PathUtils::qmlBaseUrl();
    QVERIFY(result.startsWith("qrc:///"));
    QVERIFY(result.endsWith("/"));
}

void PathUtilsTests::testRccPaths() {

    QString result = PathUtils::getRccPath();
    QVERIFY(!result.isEmpty());

    QFileInfo fi(result);
    QVERIFY(fi.exists());
    QVERIFY(fi.isFile());
    QVERIFY(fi.size() > 0);

}

void PathUtilsTests::testPluginsPath() {
    QString result = PathUtils::getPluginsPath();
    QVERIFY(!result.isEmpty());

    QFileInfo fi(result);
    QVERIFY(fi.exists());
    QVERIFY(fi.isDir());
}
