/*
 * Author: karpicsi
 *
 * Created on November 23, 2026, 08:21 AM
 * from template 'minimal cpp' of Karabo 3.0.13
 *
 * This file is intended to be used together with Karabo:
 *
 * http://www.karabo.eu
 *
 * IF YOU REQUIRE ANY LICENSING AND COPYRIGHT TERMS, PLEASE ADD THEM HERE.
 * Karabo itself is licensed under the terms of the MPL 2.0 license.
 */

#include <gtest/gtest.h>

#include <memory>
#include <thread>
#include <utility>

#include "SurfaceConceptDelayLineDetector.hh"
#include "karabo/data/types/Hash.hh"
#include "testrunner.hh"

#define TEST_DEVICE_ID "testSurfaceConceptDelayLineDetector"

using namespace ::testing;

/**
 * @brief Test fixture for the SurfaceConceptDelayLineDetector device class.
 *        Any mandatory configuration for the device needs to be
 *        added here. Additionally, one can derive other test fixtures
 *        from this default one to create fixtures with different
 *        instantiation configurations or different mocking behaviour.
 */
class SurfaceConceptDelayLineDetectorDefaultCfg : public KaraboDeviceFixture {
   protected:
    SurfaceConceptDelayLineDetectorDefaultCfg() : KaraboDeviceFixture() {}

    void SetUp() override {
        /**
         * Add configuration for this 'DefaultCfg' test fixture
         * to the devCfg hash here
         */

        karabo::data::Hash devCfg;

        /**
         * Instantiate device without device server so the device pointer
         * is returned and accessible for use with googlemock
         *
         * Because some features are not fully supported in this case, the device under
         * test will behave differently compared to one instantiated within a device server
         *
         * Known limitations of the unit test device
         *
         *   - It does not receive time ticks since the device server calls slotTimeTick directly
         *     (which is not exposed as a slot...)
         *   - onTimeTick(tracinId, seco, frac, period) will never get called
         *   - onTimeUpdate will never get called
         */
        // instantiate the device to be tested
        // karabo::core::Device::Pointer baseDevice;
        // baseDevice = instantiateAndGetPointer("SurfaceConceptDelayLineDetector", TEST_DEVICE_ID, devCfg);
        // cast the Device::Pointer to the derived class Pointer
        // deviceUnderTest = std::dynamic_pointer_cast<karabo::SurfaceConceptDelayLineDetector>(baseDevice);

        /**
         * Instantiate device inside a device server
         *
         * Recommended method if not using googletest/googlemock expectations
         */
        // instantiate the device to be tested
        instantiateWithDeviceServer("SurfaceConceptDelayLineDetector", TEST_DEVICE_ID, devCfg);

        /**
         * Add default expectations for this test fixture here
         */
    }

    void TearDown() override {
        /**
         * Shutdown the device
         */
        // test the preDestruction() hook
        m_deviceCli->execute(TEST_DEVICE_ID, "slotKillDevice");
        // test device class destruction
        deviceUnderTest.reset();
    }

    karabo::SurfaceConceptDelayLineDetector::Pointer deviceUnderTest;
};


// test only that device instantiates
TEST_F(SurfaceConceptDelayLineDetectorDefaultCfg, testDeviceInstantiation) {
    karabo::data::Hash result = m_deviceCli->get(TEST_DEVICE_ID);
    std::string cls = result.get<std::string>("classId");
    std::string clsVer = result.get<std::string>("classVersion");

    std::cout << std::endl;
    std::cout << "Device under test is class " << cls;
    std::cout << ", version " << clsVer;
    std::cout << std::endl;
    std::cout << std::endl;

    ASSERT_STREQ(cls.c_str(), "SurfaceConceptDelayLineDetector");
}
