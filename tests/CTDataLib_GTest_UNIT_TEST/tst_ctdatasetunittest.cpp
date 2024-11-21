//
// Created by christian on 21.11.24.
//

#include <QString>
#include "gtest/gtest.h
#include "ctdataset.h"
#include <algorithm>

class MyLibTestClass : public QObject
{
    Q_OBJECT

public:
    MyLibTestClass() {};

    private Q_SLOTS:
        void initTestCase();
    void windowingTest();
    void cleanupTestCase();
};

void MyLibTestClass::initTestCase()
{
    // if necessary do some initialization stuff here before the tests start
}

void MyLibTestClass::cleanupTestCase()
{
    // if necessary do some clean up stuff here after all tests have finished
}

void MyLibTestClass::windowingTest()
{
    // VALID case 1: testing clean zero for bottom HU boundary
    ReturnCode retCode;
    int greyValue = 0;
    retCode = CTDataset::windowing(-34, -34 + 50, 100, greyValue);
    QVERIFY2(retCode == ReturnCode::OK, "returns an error although input is valid");
    QVERIFY2(greyValue == 0, "windowing function lower bound");

    // VALID case 2: testing center of windowed domain
    greyValue = -1;
    retCode = CTDataset::windowing(50, 50, 100, greyValue);
    QVERIFY2(retCode == ReturnCode::OK, "returns an error although input is valid");
    QVERIFY2(greyValue == 128, qPrintable(QString("windowing function medium value, was %1 instead of 128").arg(greyValue)));

    // INVALID case 1: HU input too low
    retCode = CTDataset::windowing(-4100, -1000, 2000, greyValue);
    QVERIFY2(retCode == ReturnCode::HU_OUT_OF_RANGE, "No error code returned although input HU value was <-1024");

    // ADD FURTHER Testcases here
}

QTEST_APPLESS_MAIN(MyLibTestClass)

#include "tst_mylibunittest.moc"
