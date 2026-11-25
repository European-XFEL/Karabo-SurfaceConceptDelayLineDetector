/*
 * Copyright (c) European XFEL GmbH Schenefeld. All rights reserved.
 */

#include <gtest/gtest.h>

#include <chrono>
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

        karabo::data::Hash devCfg("deviceId", TEST_DEVICE_ID,
                                  "configType", "Simulation",
                                  "exposureTime", 1000,
                                  "numMeasurements", 10,
                                  "continuousMode", false,
                                  "pipeSettings", std::vector<karabo::data::Hash>{
                karabo::data::Hash(
                    "name", "xy", "type", "XY", "pixelDepth", "BS32", "modulo", 0, "channel", -1, "xyOffset",
                    std::vector<int>{0, 0}, "xySize", std::vector<unsigned int>{494, 494},
                    "tOffset", 0.0, "tSize", 10.0, "binningX", 8, "binningY", 8, "binningT", 524288, "accumulation", 0, "readTimeout", 1000)});

        instantiateWithDeviceServer("SurfaceConceptDelayLineDetector", TEST_DEVICE_ID, devCfg);
    }

    void TearDown() override {
        // A failed acquisition assertion may leave the device acquiring.
        const auto state = m_deviceCli->get<karabo::data::State>(TEST_DEVICE_ID, "state");
        if (state == karabo::data::State::ACQUIRING) {
            m_deviceCli->execute(TEST_DEVICE_ID, "stop");
        }
        m_deviceCli->execute(TEST_DEVICE_ID, "slotKillDevice");
    }

    testing::AssertionResult waitForState(const karabo::data::State& expected,
                                         std::chrono::seconds timeout = std::chrono::seconds(5)) {
        const auto deadline = std::chrono::steady_clock::now() + timeout;
        karabo::data::Hash config;
        do {
            config = m_deviceCli->get(TEST_DEVICE_ID);
            const auto state = karabo::data::State::fromString(config.get<std::string>("state"));
            if (state == expected) return testing::AssertionSuccess();
            if (state == karabo::data::State::ERROR) break;
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        } while (std::chrono::steady_clock::now() < deadline);
        return testing::AssertionFailure() << "Expected " << expected << ", got "
                                           << karabo::data::State::fromString(config.get<std::string>("state"))
                                           << ": " << config.get<std::string>("status");
    }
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

TEST_F(SurfaceConceptDelayLineDetectorDefaultCfg, testStartAcquisition) {
    using namespace karabo::util;
    using namespace karabo::data;
    ASSERT_TRUE(waitForState(State::OFF));
    ASSERT_NO_THROW(m_deviceCli->execute(TEST_DEVICE_ID, "initTDC"));
    ASSERT_TRUE(waitForState(State::ON));
    EXPECT_EQ(m_deviceCli->get<std::string>(TEST_DEVICE_ID, "status"), "TDC initialized");

    // Statistics and DAQ output require advancing train IDs. Seed the test
    // server's clock so it can extrapolate IDs without an external time server.
    const Epochstamp now;
    m_deviceSrv->request(DEVICE_SERVER_ID, "slotTimeTick", 1ull, now.getSeconds(),
                         now.getFractionalSeconds(), 100000ull)
          .timeout(DEV_CLI_TIMEOUT_SEC * 1000).receive();

    // Start ten one-second exposures and observe both state transitions.
    ASSERT_NO_THROW(m_deviceCli->execute(TEST_DEVICE_ID, "start"));
    ASSERT_TRUE(waitForState(State::ACQUIRING));
    ASSERT_TRUE(waitForState(State::ON, std::chrono::seconds(30)));

    const Hash result = m_deviceCli->get(TEST_DEVICE_ID);
    EXPECT_EQ(result.get<unsigned int>("numMeasurementsDone"), 10u);
    EXPECT_GT(result.get<double>("stats.ratio"), 0.5);
    EXPECT_NEAR(result.get<double>("stats.binSize"), 0.00686, 0.0001);
    ASSERT_NO_THROW(m_deviceCli->execute(TEST_DEVICE_ID, "deinitTDC"));
    ASSERT_TRUE(waitForState(State::OFF));
}
