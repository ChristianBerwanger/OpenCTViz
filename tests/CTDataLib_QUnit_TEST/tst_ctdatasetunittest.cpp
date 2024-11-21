//
// Created by christian on 21.11.24.
//

#include <QString>
#include <QtTest>
#include "CTDataset.h"
#include <algorithm>

class CTDataLibQTestClass : public QObject
{
    Q_OBJECT

public:
    CTDataLibQTestClass() {};

    private Q_SLOTS:
        void initTestCase();
    void windowingTest();
    void cleanupTestCase();
};

void CTDataLibQTestClass::initTestCase()
{
    // if necessary do some initialization stuff here before the tests start
}

void CTDataLibQTestClass::cleanupTestCase()
{
    // if necessary do some clean up stuff here after all tests have finished
}

void CTDataLibQTestClass::windowingTest()
{
    // VALID case 1: testing clean zero for bottom HU boundary
    ReturnCode retCode;
    uchar greyValue = 0;
    retCode = CTDataset::applyWindow(-34, -34 + 50, 100, greyValue);
    QVERIFY2(retCode == ReturnCode::OK, "returns an error although input is valid");
    QVERIFY2(greyValue == 0, "windowing function lower bound");

    // VALID case 2: testing center of windowed domain
    greyValue = -1;
    retCode = CTDataset::applyWindow(50, 50, 100, greyValue);
    QVERIFY2(retCode == ReturnCode::OK, "returns an error although input is valid");
    QVERIFY2(greyValue == 128, qPrintable(QString("windowing function medium value, was %1 instead of 128").arg(greyValue)));

    // INVALID case 1: HU input too low
    retCode = CTDataset::applyWindow(-4100, -1000, 2000, greyValue);
    QVERIFY2(retCode == ReturnCode::HU_OUT_OF_RANGE, "No error code returned although input HU value was <-1024");

    // ADD FURTHER Testcases here
    // Already tested Cases are not tested anymore: Including: greyValue already set before passing it to function

    // Check for correct results
    // VALID case 3: testing clean 255 for upper HU boundary
    retCode = CTDataset::applyWindow(300,  200, 200, greyValue);
    QVERIFY2(retCode == ReturnCode::OK, "returns an error although input is valid");
    QVERIFY2(greyValue == 255, "windowing function upper bound");

    // VALID case 4: testing upper bound Capping
    retCode = CTDataset::applyWindow(301,  200, 200, greyValue);
    QVERIFY2(retCode == ReturnCode::OK, "returns an error although input is valid");
    QVERIFY2(greyValue == 255, "windowing function upper bound (Capped)");

    // VALID case 5: testing lower bound Capping
    retCode = CTDataset::applyWindow(-35, -34 + 50, 100, greyValue);
    QVERIFY2(retCode == ReturnCode::OK, "returns an error although input is valid");
    QVERIFY2(greyValue == 0, "windowing function lower bound (Capped)");

    // VALID case 6: testing rounding down
    retCode = CTDataset::applyWindow(49,  55, 100, greyValue);
    QVERIFY2(retCode == ReturnCode::OK, "returns an error although input is valid");
    QVERIFY2(greyValue == 112, qPrintable(QString("windowing function Rounding down Test, was %1 instead of 112").arg(greyValue)));

    // Check for correct error codes
    // INVALID case 2: HU input too high
    retCode = CTDataset::applyWindow(3072, -1000, 100, greyValue);
    QVERIFY2(retCode == ReturnCode::HU_OUT_OF_RANGE, "No error code returned although input HU value was > 3071");

    // VALID case 7: HU input at higher boundary
    retCode = CTDataset::applyWindow(3071, -1000, 100, greyValue);
    QVERIFY2(retCode == ReturnCode::OK, "returns an error although input is valid");

    // VALID case 8: HU input at lower boundary (Invalid case tested by given test from moodle code)
    retCode = CTDataset::applyWindow(-1024, -1000, 100, greyValue);
    QVERIFY2(retCode == ReturnCode::OK, "returns an error although input is valid");

    // VALID case 9: Window Center at lower boundary
    retCode = CTDataset::applyWindow(-100, -1024, 100, greyValue);
    QVERIFY2(retCode == ReturnCode::OK, "returns an error although input is valid");

    // INVALID case 3: Window Center too low
    retCode = CTDataset::applyWindow(-100, -1025, 100, greyValue);
    QVERIFY2(retCode == ReturnCode::CENTER_OUT_OF_RANGE, "No error code returned although input Center value was < -1024");

    // VALID case 10: Window Center at higher boundary
    retCode = CTDataset::applyWindow(-100, 3071, 100, greyValue);
    QVERIFY2(retCode == ReturnCode::OK, "returns an error although input is valid");

    // INVALID case 4: Window Center too low
    retCode = CTDataset::applyWindow(-100, 3072, 100, greyValue);
    QVERIFY2(retCode == ReturnCode::CENTER_OUT_OF_RANGE, "No error code returned although input Center value was > 3071");

    // VALID case 11: Window Width at lower boundary
    retCode = CTDataset::applyWindow(200, 100, 1, greyValue);
    QVERIFY2(retCode == ReturnCode::OK, "returns an error although input is valid");

    // Invalid case 5: Window Width too low
    retCode = CTDataset::applyWindow(200, 100, 0, greyValue);
    QVERIFY2(retCode == ReturnCode::WIDTH_OUT_OF_RANGE, "No error code returned although input HU value was <1");

    // VALID case 12: Window Width at higher boundary
    retCode = CTDataset::applyWindow(200, 100, 4095, greyValue);
    QVERIFY2(retCode == ReturnCode::OK, "returns an error although input is valid");

    // INVALID case 6: Window Width too high
    retCode = CTDataset::applyWindow(200, 100, 4096, greyValue);
    QVERIFY2(retCode == ReturnCode::WIDTH_OUT_OF_RANGE, "No error code returned although input Width value was > 4095");

    // Test cases for variable overflows
    // Integer Overflow Test: Max Int: 2147483647
    /* Auskommentiert, da Integer Overflows eh nicht im Nachhinein erkannt werden können Hu ist aber =0 :)
    retCode = CTDataset::applyWindow(4294967296, 100, 4096, greyValue);
    QVERIFY2(retCode == ReturnCode::HU_OUT_OF_RANGE, "No error code returned although input HU value was > 3071");
    */

/* Nicht Teil der Aufgabe :(
    // Invalid case 4: Window Size too large even though center and width are valid (lower boundary)
    retCode = CTDataset::applyWindow(200, 0, 1024*2+1, greyValue);
    QVERIFY2(retCode == ReturnCode::WINDOW_OUT_OF_RANGE, "No error code returned although Window Size is too large");

    // Valid case 5: Window Size is exactly at the boundary (lower boundary)
    retCode = CTDataset::applyWindow(200, 0, 1024*2, greyValue);
    QVERIFY2(retCode == ReturnCode::OK, "returns an error although input is valid");

    // Invalid case 6: Window Size too large even though center and width are valid (Upper Bound)
    retCode = CTDataset::applyWindow(200, 2000, 1071*2+1, greyValue);
    QVERIFY2(retCode == ReturnCode::WINDOW_OUT_OF_RANGE, "No error code returned although Window Size is too large");

    // Valid case 6: Window Size is exactly at the boundary (Upper Bound)
    retCode = CTDataset::applyWindow(200, 2000, 1071*2, greyValue);
    QVERIFY2(retCode == ReturnCode::OK, "returns an error although input is valid");
*/
}

QTEST_APPLESS_MAIN(CTDataLibQTestClass)

#include "tst_ctdatasetunittest.moc"
